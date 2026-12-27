"""Check a powered-off sysVoid test image without mounting it."""
import json
from pathlib import Path
import subprocess
import sys


def check_plain_root(raw, root, sector):
    # The installer appends its ESP and root as the final two GPT entries.
    fields = subprocess.check_output([
        "blkid", "-p", "-o", "export",
        "-O", str(root["start"] * sector),
        "-S", str(root["size"] * sector), raw,
    ], text=True)
    info = dict(line.split("=", 1) for line in fields.splitlines() if "=" in line)
    if info.get("TYPE") != "ext4" or info.get("LABEL") != "sysVoid":
        raise ValueError("Expected plain sysVoid ext4 directly on the root partition")
    print("Verified unencrypted sysVoid ext4 root")


if __name__ == "__main__":
    raw = Path(sys.argv[1])
    if not raw.is_file():
        raise SystemExit("Expected a regular raw disk image")
    table = json.loads(subprocess.check_output(["sfdisk", "--json", raw]))
    disk = table["partitiontable"]
    check_plain_root(raw, disk["partitions"][-1], disk["sectorsize"])
