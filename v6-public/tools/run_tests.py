"""Run every portable C++ regression and the mocked flasher suite. No hardware I/O."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx",nargs="+",default=["g++"],help="Compiler command, e.g. --cxx zig c++")
    parser.add_argument("--report",type=Path)
    args=parser.parse_args();root=Path(__file__).resolve().parents[1];results=[]
    with tempfile.TemporaryDirectory(prefix="mesh-pilot-tests-") as tmp:
        for source in sorted((root/"tests").glob("*.cpp")):
            output=Path(tmp)/(source.stem+(".exe" if sys.platform=="win32" else ""))
            command=args.cxx+["-std=c++11","-O0","-I",str(root/"src"),str(source),"-o",str(output)]
            built=subprocess.run(command,capture_output=True,text=True)
            if built.returncode:
                sys.stderr.write(built.stderr);raise SystemExit("Compile failed: "+source.name)
            tested=subprocess.run([str(output)],capture_output=True,text=True)
            if tested.returncode:
                sys.stderr.write(tested.stdout+tested.stderr);raise SystemExit("Test failed: "+source.name)
            results.append({"name":source.name,"status":"passed","output":tested.stdout.strip()})
            print("PASS "+source.name+": "+tested.stdout.strip(),flush=True)
    python=subprocess.run([sys.executable,str(root/"test_flasher.py")],capture_output=True,text=True)
    if python.returncode:
        sys.stderr.write(python.stdout+python.stderr);raise SystemExit("Flasher regressions failed")
    results.append({"name":"test_flasher.py","status":"passed","output":(python.stdout+python.stderr).strip()})
    print("PASS test_flasher.py",flush=True)
    audit=subprocess.run([sys.executable,str(root/"tests/test_release_audit.py")],capture_output=True,text=True)
    if audit.returncode:
        sys.stderr.write(audit.stdout+audit.stderr);raise SystemExit("Release audit regressions failed")
    results.append({"name":"test_release_audit.py","status":"passed","output":(audit.stdout+audit.stderr).strip()})
    print("PASS test_release_audit.py",flush=True)
    if args.report:
        args.report.parent.mkdir(parents=True,exist_ok=True)
        args.report.write_text(json.dumps({"status":"passed","tests":results},indent=2)+"\n",encoding="utf-8")


if __name__=="__main__":main()
