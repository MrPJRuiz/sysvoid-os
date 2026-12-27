"""Compare installed versions with signed APT lists in the staged filesystem."""
import apt_pkg
import collections
import csv
from pathlib import Path
import subprocess
import sys

apt_pkg.init()
versions = collections.defaultdict(dict)
root = Path(sys.argv[1])
sources = [root / "var/lib/apt/lists", *map(Path, sys.argv[2:])]
for index in sorted(path for folder in sources for path in folder.glob("*_Packages*")):
    channel = ("NVIDIA" if "nvidia.com" in index.name else
               "experimental" if "_experimental_" in index.name else
               "sid" if "_sid_" in index.name else None)
    if channel is None:
        continue
    with subprocess.Popen(["/usr/lib/apt/apt-helper", "cat-file", index],
                          stdout=subprocess.PIPE) as stream:
        for item in apt_pkg.TagFile(stream.stdout):
            table = versions[item["Package"], item["Architecture"]]
            if channel not in table or apt_pkg.version_compare(item["Version"], table[channel]) > 0:
                table[channel] = item["Version"]
        if stream.wait():
            raise RuntimeError(index)
if {key for table in versions.values() for key in table} != {"sid", "experimental", "NVIDIA"}:
    raise RuntimeError("Incomplete APT lists")

out = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
out.writerow(["Location", "Package", "Architecture", "Shipped", "Sid", "NVIDIA", "Experimental", "Compared with sid and NVIDIA"])


def record(location, name, arch, installed):
    table = versions[name, arch]

    candidates = [apt_pkg.version_compare(installed, table[key]) for key in ("sid", "NVIDIA") if key in table]
    result = "unlisted" if not candidates else "behind" if min(candidates) < 0 else "matches" if min(candidates) == 0 else "ahead"
    out.writerow([location, name, arch, installed, *(table.get(k, "") for k in ("sid", "NVIDIA", "experimental")), result])


with (root / "var/lib/dpkg/status").open("rb") as status:
    for item in apt_pkg.TagFile(status):
        if item["Status"].split()[-1] != "installed":
            continue
        name, arch, installed = (item[key] for key in ("Package", "Architecture", "Version"))
        record("system", name, arch, installed)

if len(sources) > 1:
    if not any(arch == "i386" for _, arch in versions):
        raise RuntimeError("Supply fresh i386 indexes for the offline comparison")
    for file in sorted((root / "opt/sysvoid").glob("*/*.deb")):
        item = apt_pkg.TagSection(subprocess.check_output(["dpkg-deb", "-f", file]))
        record(file.parent.name, item["Package"], item["Architecture"], item["Version"])
