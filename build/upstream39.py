"""Advisory comparison with Debian's upstream alerts. Reads a staged dpkg database."""
import apt_pkg
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
import csv
import json
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import quote

apt_pkg.init()
groups = defaultdict(dict)
source_versions = defaultdict(set)
with (Path(sys.argv[1]) / "var/lib/dpkg/status").open("rb") as stream:
    for pkg in apt_pkg.TagFile(stream):
        if pkg["Status"].endswith(" installed"):
            source = pkg.get("Source", pkg["Package"]).split()[0]
            groups[source][pkg["Package"]] = pkg["Version"]
            # Binary versions can follow a different scheme (e.g. dmsetup).
            match = re.search(r"\(([^)]+)\)", pkg.get("Source", ""))
            source_versions[source].add(match[1] if match and source == "lvm2" else pkg["Version"])

def fetch(batch):
    url = "https://udd.debian.org/dmd/?packages=" + quote(" ".join(batch)) + "&format=json"
    data = subprocess.check_output(["curl", "-fsSL", "--retry", "3", "--max-time", "60", url])
    rows = json.loads(data)
    if not isinstance(rows, list):
        raise ValueError("Unexpected UDD response")
    return {row[":source"]: row[":details"].split()[0] for row in rows
            if row[":type"] == "new upstream" and row[":source"] in batch}

def release(version):
    return version.split(":")[-1].rsplit("-", 1)[0].split("+dfsg")[0].split("~dfsg")[0]

names = sorted(groups)
with ThreadPoolExecutor(3) as pool:
    alerts = {}
    for data in pool.map(fetch, (names[i:i+45] for i in range(0, len(names), 45))):
        alerts.update(data)

out = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
out.writerow(["Source", "Installed binary versions", "UDD alert", "Assessment", "Reference"])
for name in names:
    versions = sorted(set(groups[name].values()))
    newer = alerts.get(name, "")
    status = "No UDD alert"
    if newer:
        if name in ("libpciaccess", "libxi") and newer.startswith("86vm-"):
            status = "Unrelated Xorg signal"
        elif (name, newer) in {("gtkmm4.0", "4.25.0"), ("pango1.0", "1.59.0"),
                               ("pygobject", "3.59.0")}:
            status = "Development series"
        elif re.search(r"(?:rc|alpha|beta|~b)[0-9]", newer):
            status = "Prerelease"
        elif all(apt_pkg.version_compare(release(ver), newer) >= 0 for ver in source_versions[name]):
            status = "At or above signal"
        elif name.startswith("qt6-"):
            status = "Check distribution and private Qt modules separately"
        else:
            status = "Review"
    out.writerow([name, ", ".join(versions), newer, status, "https://udd.debian.org/dmd/?packages=" + quote(name)])
