"""Read back a powered-off NTFS resize fixture. Never repair it."""
import hashlib
import json
from pathlib import Path
import subprocess as sp
import tempfile
import sys
from plain_root import check_plain_root

base = Path("/build/shrinktest/disk.raw")
overlay = Path(sys.argv[1])
gib = int(sys.argv[2])
assert __debug__ and base.is_file() and overlay.is_file() and 32 <= gib <= 48

def table(path):
    doc = json.loads(sp.check_output(["sfdisk", "--json", path]))["partitiontable"]
    del doc["device"]
    for p in doc["partitions"]:
        p["node"] = p["node"].removeprefix(str(path))
    return doc

def digest(path, part):
    h = hashlib.sha256()
    with path.open("rb") as f:
        f.seek(part["start"] * 512)
        remain = part["size"] * 512
        while remain:
            data = f.read(min(remain, 1048576))
            assert data
            h.update(data)
            remain -= len(data)
    return h.hexdigest()

with tempfile.TemporaryDirectory(dir="/build") as tmp:
    raw = Path(tmp) / "after.raw"
    sp.run(["qemu-img", "convert", "-f", "qcow2", "-O", "raw", overlay, raw], check=True)
    before, after = table(base), table(raw)
    old, new = before.pop("partitions"), after.pop("partitions")
    assert before == after and len(new) == 6
    check_plain_root(raw, new[-1], after["sectorsize"])
    for i in (0, 1, 3):
        assert old[i] == new[i]
        assert digest(base, old[i]) == digest(raw, new[i])
        print(old[i]["name"], "unchanged")
    assert new[2] == dict(old[2], size=old[2]["size"] - gib * 2097152)
    for i,j in ((2,4),(4,5),(5,3)):
        assert new[i]["start"] + new[i]["size"] == new[j]["start"]
    assert new[4]["size"] + new[5]["size"] == gib * 2097152
    print("Windows partition properties preserved except requested size change")
    ntfs = Path(tmp) / "short.ntfs"
    sp.run(["qemu-img","convert","-O","raw",
            "json:" + json.dumps({"driver":"raw","offset":new[2]["start"]*512,
            "size":new[2]["size"]*512,"file":{"driver":"file","filename":str(raw)}}),ntfs], check=True)
    for path in ("/sentinel", "/tailfile", "/far", "/high", "/Windows/System32/config/SYSTEM", "/Windows/System32/winload.efi"):
        def read(device):
            return sp.check_output(["ntfscat", "-f", device, path])
        data = read(ntfs)
        assert data and data == read(base.parent / "data")
        print(path,hashlib.sha256(data).hexdigest(),"unchanged")
    sp.run(["sgdisk","--verify",raw],check=True)
