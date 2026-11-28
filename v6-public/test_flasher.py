"""Offline flasher regression checks. Never opens serial ports."""
import contextlib
import hashlib
import importlib.util
import io
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import patch

SPEC = importlib.util.spec_from_file_location("flasher", Path(__file__).with_name("flash_cyd.py"))
f = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(f)


def stock(coredump):
    entries = [(1,2,0x9000,0x5000,b"nvs"),(1,0,0xe000,0x2000,b"otadata"),
               (0,16,0x10000,0x140000,b"app0"),(0,17,0x150000,0x140000,b"app1"),
               (1,130,0x290000,0x160000 if coredump else 0x170000,b"spiffs")]
    if coredump:
        entries.append((1,3,0x3f0000,0x10000,b"coredump"))
    body = b"".join(f.ENTRY.pack(0x50aa,*e,0) for e in entries)
    return (body+b"\xeb\xeb"+b"\xff"*14+hashlib.md5(body).digest()).ljust(4096,b"\xff")


class FlasherTests(unittest.TestCase):
    def setUp(self):
        transport=patch.object(f,"esptool_path",return_value=Path("mock-esptool.py"))
        transport.start();self.addCleanup(transport.stop)

    def test_both_stock_maps_and_repaired_maps(self):
        for coredump in (True,False):
            before=stock(coredump);after=f.prepare_table(before,1600000)
            self.assertIsNotNone(after)
            self.assertIsNone(f.prepare_table(after,1600000))
            # Only the application entries may change; data entries are identical.
            data=lambda table:[table[i:i+32] for i in range(0,192,32) if table[i:i+2]==b"\xaa\x50" and table[i+2]==1]
            self.assertEqual(data(before),data(after))

    def test_corrupt_unknown_oversized_refused(self):
        for table,size in ((b"\xff"*4096,1600000),(stock(True)[:100],1600000),(stock(False),0x280001)):
            with self.assertRaises(ValueError):f.prepare_table(table,size)
        bad=bytearray(stock(True));bad[80]^=1
        with self.assertRaises(ValueError):f.prepare_table(bytes(bad),1600000)

    def test_short_read_retries_at_lower_speed(self):
        with tempfile.TemporaryDirectory() as tmp:
            out=Path(tmp)/"backup.bin";speeds=[]
            def run(*args,baud):
                speeds.append(baud);Path(args[-1]).write_bytes(b"x"*(3 if baud==115200 else 8))
            with contextlib.redirect_stdout(io.StringIO()):f.read_with_retry(run,0,8,out)
            self.assertEqual(speeds,[115200,57600]);self.assertEqual(out.read_bytes(),b"x"*8)

    def run_flow(self,coredump,existing=False,fail=False,cancel=False,panel="ili9341"):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);image=b"firmware"*200000
            (root/("meshpilot-"+panel+".bin")).write_bytes(image)
            (root/"SHA256SUMS.txt").write_text(hashlib.sha256(image).hexdigest()+"  meshpilot-"+panel+".bin\n")
            original=bytearray(b"\xa5"*0x400000);table=stock(coredump)
            if existing:table=f.prepare_table(table,len(image))
            original[0x8000:0x9000]=table;device=bytearray(original);writes=[];boots=[]
            def run(args,check,**kwargs):
                op=args[8]
                if op=="flash_id":return SimpleNamespace(stdout="Chip is ESP32\nMAC: 02:00:00:00:00:01\nDetected flash size: 4MB\n",stderr="")
                elif op=="read_flash":
                    address,size=int(args[9],16),int(args[10],16)
                    if fail and address==0:raise subprocess.CalledProcessError(2,args)
                    Path(args[11]).write_bytes(device[address:address+size])
                elif op=="write_flash":
                    writes.append(args)
                    for i in range(9,len(args),2):
                        address=int(args[i],16);content=Path(args[i+1]).read_bytes();device[address:address+len(content)]=content
                else:raise AssertionError(op)
            with patch.object(f,"ROOT",root),patch.object(sys,"argv",["flash_cyd.py","COM123",panel]),patch("builtins.input",return_value="no" if cancel else "yes"),patch.object(f.subprocess,"run",side_effect=run),patch.object(f,"verify_startup",side_effect=lambda port,directory:boots.append(port)),contextlib.redirect_stdout(io.StringIO()):
                if fail:
                    with self.assertRaises(ValueError):f.main()
                else:f.main()
            if fail or cancel:self.assertEqual(writes,[]);self.assertEqual(boots,[])
            else:
                self.assertEqual(len(writes),1);self.assertEqual(boots,["COM123"])
                self.assertEqual(device[0x9000:0x10000],original[0x9000:0x10000])
                self.assertEqual(device[0x290000:],original[0x290000:])
                self.assertEqual(device[0x10000:0x10000+len(image)],image)
                self.assertEqual(next(root.glob("backups/*/full-flash-original.bin")).read_bytes(),original)

    def test_complete_first_model(self):self.run_flow(True)
    def test_complete_second_model(self):self.run_flow(False)
    def test_alternate_panel(self):self.run_flow(False,panel="st7789")
    def test_existing_repair(self):self.run_flow(False,existing=True)
    def test_cancel_does_not_write(self):self.run_flow(False,cancel=True)
    def test_backup_failure_does_not_write(self):self.run_flow(False,fail=True)

    def test_wrong_flash_size_stops_before_partition_read(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);image=b"firmware"
            (root/"meshpilot-ili9341.bin").write_bytes(image)
            (root/"SHA256SUMS.txt").write_text(hashlib.sha256(image).hexdigest()+"  meshpilot-ili9341.bin\n")
            with patch.object(f,"ROOT",root),patch.object(sys,"argv",["flash_cyd.py","COM123","ili9341"]),patch.object(f.subprocess,"run",return_value=SimpleNamespace(stdout="Detected flash size: 8MB\n",stderr="")) as run,contextlib.redirect_stdout(io.StringIO()):
                with self.assertRaises(ValueError):f.main()
                run.assert_called_once()
                self.assertEqual(run.call_args.args[0][-1],"flash_id")

    def test_startup_success_and_failure(self):
        import itertools
        class Connection:
            in_waiting=0
            def __init__(self,payload):self.payload=payload
            def __enter__(self):return self
            def __exit__(self,*args):pass
            def read(self,n):value=self.payload;self.payload=b"";return value
        for payload,ok in [(b"Mesh Pilot CYD 0.22.1-public\nCYD LCD fix: ILI9341\nGPS fixtures passed\nHistory storage: ready\n",True),
                           (b"Mesh Pilot 0.21.1\n",False),
                           (b"Mesh Pilot CYD 0.22.1-public\nCYD LCD fix: ILI9341\nGPS fixtures passed\nHistory storage: ready\nGuru Meditation\n",False)]:
            with tempfile.TemporaryDirectory() as tmp,patch.object(f,"PANEL","ili9341"),patch("serial.Serial",return_value=Connection(payload)),patch.object(f.time,"sleep"),patch.object(f.time,"monotonic",side_effect=itertools.count()),contextlib.redirect_stdout(io.StringIO()):
                if ok:f.verify_startup("COM123",Path(tmp))
                else:
                    with self.assertRaises(ValueError):f.verify_startup("COM123",Path(tmp))
                self.assertTrue((Path(tmp)/"startup.txt").exists())


if __name__=="__main__":unittest.main()
