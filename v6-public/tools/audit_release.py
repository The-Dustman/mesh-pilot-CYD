"""Scan a clean public payload and nested ZIPs without printing matched secrets.

Optional --deny-json accepts a LOCAL, non-distributed JSON array of private
literal strings. This is a heuristic audit, not a proof that arbitrary data is safe.
"""
import argparse
import io
import json
from pathlib import Path, PurePosixPath
import re
import struct
import zipfile

RULES = {
    # Crypto libraries contain PEM delimiter strings; require a key body too.
    "private-key": rb"-----BEGIN (?:RSA |EC |OPENSSH |DSA |ENCRYPTED )?PRIVATE KEY-----[\r\n]+[A-Za-z0-9+/=\r\n]{64,}-----END (?:RSA |EC |OPENSSH |DSA |ENCRYPTED )?PRIVATE KEY-----",
    "github-token": rb"(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,})",
    "aws-access-key": rb"(?:AKIA|ASIA)[A-Z0-9]{16}",
    "private-ipv4": rb"(?<![\d.])(?:10(?:\.\d{1,3}){3}|192\.168(?:\.\d{1,3}){2}|172\.(?:1[6-9]|2\d|3[01])(?:\.\d{1,3}){2})(?![\d.])",
    "workstation-home": rb"(?:[A-Z]:[/\\]Users[/\\][^/\\\s\x00]+|/(?:home|Users)/[^/\s\x00]+)",
    "assigned-credential": rb"(?:password|passwd|wifi_?pass|api_?key|secret_?key)\s*[:=]\s*[\"'][^\"'\r\n]{8,}[\"']",
}
RULES = {key: re.compile(value, re.I) for key, value in RULES.items()}
FORBIDDEN_PARTS = {".git", ".pio", "__pycache__", "backups", "node_modules"}
LIMIT = 512 * 1024 * 1024


def scan(root, deny=()):
    findings = []; budget = [0]

    def flag(name, rule):
        item = {"path": name, "rule": rule}
        if item not in findings: findings.append(item)

    def inspect(name, data, depth=0):
        budget[0] += len(data)
        if budget[0] > LIMIT or depth > 4: raise ValueError("Audit size/depth limit exceeded")
        parts = PurePosixPath(name.replace("\\", "/")).parts
        if any(part.lower() in FORBIDDEN_PARTS for part in parts): flag(name, "private-build-or-backup-directory")
        if any(part in {".."} for part in parts) or name.startswith(("/", "\\")): flag(name, "unsafe-path")
        if re.search(r"(?:full-flash|original-flash|nvs-dump|startup-log|\.env$)", name, re.I): flag(name, "private-runtime-file")
        for rule, pattern in RULES.items():
            if pattern.search(data): flag(name, rule)
        lowered = data.lower()
        for literal in deny:
            if literal in lowered: flag(name, "local-deny-policy")
        if name.lower().endswith(".png"):
            if not data.startswith(b"\x89PNG\r\n\x1a\n"): flag(name, "invalid-png")
            else:
                offset = 8
                while offset < len(data):
                    if offset + 12 > len(data): flag(name, "invalid-png"); break
                    size = struct.unpack(">I", data[offset:offset+4])[0]
                    if data[offset+4:offset+8] not in (b"IHDR", b"IDAT", b"IEND"): flag(name, "image-metadata")
                    offset += size + 12
                if offset != len(data): flag(name, "invalid-png")
        if name.lower().endswith(".zip"):
            with zipfile.ZipFile(io.BytesIO(data)) as archive:
                if sum(item.file_size for item in archive.infolist()) > LIMIT: raise ValueError("Archive size limit exceeded")
                for item in archive.infolist():
                    if not item.is_dir(): inspect(name + "!" + item.filename, archive.read(item), depth+1)

    for path in sorted(root.rglob("*")):
        if path.is_symlink(): flag(path.relative_to(root).as_posix(), "symlink"); continue
        if path.is_file(): inspect(path.relative_to(root).as_posix(), path.read_bytes())
    return {"status": "passed" if not findings else "failed", "findings": findings,
            "scope": "Loose files and recursively expanded ZIP entries; heuristic rules and supplied local deny policy."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--deny-json", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    deny = json.loads(args.deny_json.read_text(encoding="utf-8")) if args.deny_json else []
    if not isinstance(deny, list) or any(not isinstance(x, str) or not x for x in deny):
        raise SystemExit("Deny policy must be an array of nonempty strings")
    report = scan(args.root, [x.lower().encode() for x in deny])
    result = json.dumps(report, indent=2) + "\n"
    if args.report: args.report.write_text(result, encoding="utf-8")
    print(result, end="")
    raise SystemExit(0 if report["status"] == "passed" else 1)


if __name__ == "__main__": main()
