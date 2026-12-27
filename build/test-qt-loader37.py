"""Audit installed Qt clients inside the disposable build root, including plugins."""
import concurrent.futures
import mmap
import subprocess
from pathlib import Path

root = Path.cwd() / "root"
prefix = root / "opt/sysvoid-qt"
assert (prefix / "lib/libQt6Core.so.6").is_file()


def targets():
    for tree in ("usr/bin", "usr/lib", "usr/libexec", "usr/local", "usr/sbin", "opt/sysvoid-qt"):
        for path in (root / tree).rglob("*"):
            if path.is_symlink() or not path.is_file() or path.name.endswith(".sysvoid-original"):
                continue
            name = path.name
            guest = "/" + str(path.relative_to(root))
            # Skip shadowed distribution libraries and plugins. Scan their replacements.
            if guest.startswith("/usr/lib/x86_64-linux-gnu/"):
                if name.startswith(("libQt6", "libkwin.")) and (prefix / "lib" / (name.split(".so.")[0] + ".so.6")).exists():
                    continue
                if "/qt6/" in guest and (prefix / guest.split("/qt6/")[1]).is_file():
                    continue
            if name == "libQt6Core.so.6":
                continue
            with path.open("rb") as stream:
                header = stream.read(18)
                if header[:4] != b"\x7fELF" or header[16:18] not in (b"\x02\0", b"\x03\0"):
                    continue
                with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
                    if data.find(b"libQt6Core.so.6\0") != -1:
                        yield guest


def check(path):
    args = ["chroot", str(root)]
    # Discover loads these backends after loading its own private library.
    if "/plugins/discover/" in path:
        args += ["env", "LD_LIBRARY_PATH=/usr/lib/x86_64-linux-gnu/plasma-discover"]
    result = subprocess.run(args + ["ldd", "-r", path], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, timeout=30)
    errors = [line for line in result.stdout.splitlines() if "undefined symbol" in line or "not found" in line]
    if result.returncode or "libQt6Core.so.6 => /opt/sysvoid-qt/" not in result.stdout:
        errors.append("Qt Core resolution failed")
    if errors:
        print(path, *errors, sep="\n")
    return not errors


with concurrent.futures.ThreadPoolExecutor(max_workers=7) as workers:
    results = list(workers.map(check, targets()))
print(f"{sum(results)}/{len(results)} Qt consumers passed")
if len(results) < 1000 or not all(results):
    raise SystemExit(1)
