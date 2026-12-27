"""Build sysVoid packages from NVIDIA's Debian integration and upstream payload."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

old = "620.70.10"
new = "620.85.02"
version = new + "-0sysvoid1"
vendor = Path("NVIDIA-Linux-x86_64-" + new)
kernel = Path("open-gpu-kernel-modules-" + new)
os.environ["SOURCE_DATE_EPOCH"] = "1796083200"


def update(text):
    return text.replace(old + "-1", version).replace(old, new)


def package(deb, out, tree):
    subprocess.run(["dpkg-deb", "-R", deb, tree], check=True)
    src = tree / "usr/src" / ("nvidia-" + old)
    if src.exists():
        for item in kernel.iterdir():
            if item.name in ("src", "kernel-open"):
                shutil.rmtree(src / item.name)
                shutil.copytree(item, src / item.name, symlinks=True)
            elif item.is_file() and (src / item.name).exists():
                shutil.copyfile(item, src / item.name)
    # Rename versioned directories last. Keep Debian-specific paths, units,
    # alternatives and scripts, never carry forward an old binary or firmware.
    for path in sorted(tree.rglob("*"), reverse=True):
        if path.is_symlink():
            dest = os.readlink(path)
            if old in dest:
                path.unlink()
                path.symlink_to(update(dest))
        elif path.is_file():
            base = vendor / ("32" if "_i386" in deb.name else "")
            payload = base / update(path.name)
            if "firmware" in path.parts:
                payload = vendor / "firmware" / path.name
            if payload.is_file() and not path.is_relative_to(src) and "DEBIAN" not in path.parts:
                shutil.copyfile(payload, path)
            elif path.is_relative_to(src) and path.name != "dkms.conf":
                continue
            else:
                data = path.read_bytes()
                if data.startswith(b"\x7fELF") or path.suffix == ".bin":
                    raise RuntimeError(f"No upstream replacement for {path}")
                if old.encode() in data:
                    path.write_text(update(data.decode()))
        if old in path.name:
            path.rename(path.with_name(update(path.name)))

    control = tree / "DEBIAN/control"
    lines = control.read_text().splitlines()
    control.write_text("\n".join(
        "Maintainer: sysVoid OS <packages@localhost>" if line.startswith("Maintainer:") else line
        for line in lines if not line.startswith("Installed-Size:")) + "\n")
    with (tree / "DEBIAN/md5sums").open("w") as sums:
        for path in sorted(tree.rglob("*")):
            rel = path.relative_to(tree)
            if rel.parts[0] != "DEBIAN" and not path.is_symlink() and path.is_file():
                digest = hashlib.md5(path.read_bytes(), usedforsecurity=False).hexdigest()
                print(digest, rel, sep="  ", file=sums)
    subprocess.run(["dpkg-deb", "-Zzstd", "-z5", "--root-owner-group",
                    "--build", tree, out / update(deb.name)], check=True)


for group in ("nvidia", "nv32"):
    out = Path(group)
    out.mkdir()
    for deb in sorted((Path("/build/root/opt/sysvoid") / group).glob("*.deb")):
        # graphics.sh builds and installs this library from nvidia-settings.
        if deb.name.startswith("libxnvctrl0_"):
            continue
        if old not in deb.name:
            shutil.copyfile(deb, out / deb.name)
            continue
        with tempfile.TemporaryDirectory(dir=".") as tmp:
            package(deb, out, Path(tmp))
