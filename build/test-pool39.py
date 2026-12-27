"""Verify the offline update set and resolve changed system binaries."""
import concurrent.futures
from pathlib import Path
import subprocess
import sys


root = Path("root")
manifest = Path(sys.argv[1] if len(sys.argv) > 1 else "/work/build/beta39.sha256")
# Later manifests supersede specific packages in historical checks.
updates = {}
for later in sys.argv[2:]:
    for row in Path(later).read_text().splitlines():
        package, version, arch = row.split()[1].split("_")
        updates[package, arch] = version
targets = set()
for row in manifest.read_text().splitlines():
    name, version, arch = row.split()[1].split("_")
    version = updates.get((name, arch), version)
    if arch == "i386.deb":
        continue  # The offline bundle is checked separately.
    installed = subprocess.check_output(["chroot", "root", "dpkg-query", "-W", "-f=${Version}", name],text=True)
    if installed.split(":")[-1] != version:  # Debian filenames omit the epoch.
        raise RuntimeError((name, version, installed))
    files = subprocess.check_output(["chroot", "root", "dpkg-query", "-L", name],text=True)
    for path in files.splitlines():
        file = root / path.lstrip("/")
        if file.is_symlink() or not file.is_file():
            continue
        with file.open("rb") as stream:
            header = stream.read(18)
        if header[:4] == b"\x7fELF" and header[16:] in [b"\x02\0",b"\x03\0"]:
            targets.add(path)

def check(path):
    command = ["ldd", "-r", path]
    # Discover loads backends with its private support library already loaded.
    if "/qt6/plugins/discover/" in path:
        command = ["env", "LD_LIBRARY_PATH=/usr/lib/x86_64-linux-gnu/plasma-discover", *command]
    # Python extension symbols are exported by their interpreter.
    if path.startswith("/usr/lib/python3/dist-packages/") and ".cpython-" in path:
        module, suffix = Path(path).name.split(".cpython-", 1)
        version = suffix.split("-")[0]
        command = ["python3." + version[1:], "-IB", "-c",
                   "import importlib,sys;assert importlib.import_module(sys.argv[1]).__file__==sys.argv[2]",
                   module, path]
    result = subprocess.run(["chroot","root",*command],capture_output=True,text=True)
    issues = [line for line in (result.stdout + result.stderr).splitlines()
              if "not found" in line or "undefined symbol" in line]
    if issues or result.returncode:
        print(path, result.returncode, *issues[:3])
        return False
    return True

with concurrent.futures.ThreadPoolExecutor(4) as pool:
    passed = sum(pool.map(check, sorted(targets)))
print(f"{passed}/{len(targets)} updated ELF objects passed dependency and relocation checks")
if not targets or passed != len(targets):
    raise SystemExit(1)
