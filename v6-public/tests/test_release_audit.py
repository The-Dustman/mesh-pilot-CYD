"""The public audit must inspect archive contents and distinguish PEM parsers."""
import importlib.util
import io
from pathlib import Path
import tempfile
import unittest
import zipfile

spec = importlib.util.spec_from_file_location("audit_release", Path(__file__).resolve().parents[1]/"tools/audit_release.py")
audit = importlib.util.module_from_spec(spec); spec.loader.exec_module(audit)


class AuditTests(unittest.TestCase):
    def test_nested_archive_and_deny_policy(self):
        with tempfile.TemporaryDirectory() as tmp:
            inner = io.BytesIO()
            with zipfile.ZipFile(inner, "w") as archive: archive.writestr("sample.txt", "ExamplePrivateValue")
            with zipfile.ZipFile(Path(tmp)/"outer.zip", "w") as archive: archive.writestr("inner.zip", inner.getvalue())
            report = audit.scan(Path(tmp), [b"exampleprivatevalue"])
            self.assertEqual(report["status"], "failed")
            self.assertIn("outer.zip!inner.zip!sample.txt", [item["path"] for item in report["findings"]])

    def test_parser_string_is_not_key_material(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"sample.bin"
            delimiter = b"-----BEGIN " + b"PRIVATE KEY-----"
            path.write_bytes(delimiter + b"\0parser string")
            self.assertEqual(audit.scan(Path(tmp))["status"], "passed")
            path.write_bytes(delimiter + b"\n" + b"A"*80 + b"\n-----END " + b"PRIVATE KEY-----")
            self.assertEqual(audit.scan(Path(tmp))["findings"][0]["rule"], "private-key")

    def test_backup_directory_and_image_metadata(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp); (root/"backups").mkdir(); (root/"backups/data.bin").write_bytes(b"data")
            (root/"picture.png").write_bytes(b"not a PNG")
            rules = {item["rule"] for item in audit.scan(root)["findings"]}
            self.assertIn("private-build-or-backup-directory", rules)
            self.assertIn("invalid-png", rules)


if __name__ == "__main__": unittest.main()
