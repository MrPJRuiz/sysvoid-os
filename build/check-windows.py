"""Compare the synthetic Windows disk with a powered-off QA overlay."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from plain_root import check_plain_root

base = Path("/build/test-layout/disk.raw")
assert base.is_file() and Path(sys.argv[1]).is_file()


def table(path):
    data = json.loads(subprocess.check_output(["sfdisk", "--json", path]))["partitiontable"]
    del data["device"]
    for p in data["partitions"]:
        p["node"] = p["node"].removeprefix(str(path))
    return data


def digest(path, part):
    h = hashlib.sha256()
    with path.open("rb") as f:
        f.seek(part["start"] * 512)
        remain = part["size"] * 512
        while remain:
            block = f.read(min(4 * 1024 * 1024, remain))
            assert block
            remain -= len(block)
            h.update(block)
    return h.hexdigest()


with tempfile.TemporaryDirectory(dir="/build") as tmp:
    raw = Path(tmp) / "after.raw"
    subprocess.run(["qemu-img", "convert", "-f", "qcow2", "-O", "raw", sys.argv[1], raw], check=True)
    before, after = table(base), table(raw)
    old, new = before.pop("partitions"), after.pop("partitions")
    assert before == after and new[:len(old)] == old
    for p in old:
        checksum = digest(base, p)
        assert checksum == digest(raw, p), p
        print(p["name"], checksum, "unchanged")
    if sys.argv[2] == "shared":
        assert len(new) == len(old)+2
        check_plain_root(raw, new[-1], after["sectorsize"])
        assert new[-2]["start"] >= old[2]["start"]+old[2]["size"]
        assert new[-1]["start"]+new[-1]["size"] <= old[3]["start"]
        subprocess.run(["sgdisk", "--verify", raw], check=True)
    else:
        assert old == new
        subprocess.run(["cmp", base, raw], check=True)
        print("Entire disk unchanged")
