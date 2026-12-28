"""Reject ELF consumers of removed libraries, including plugins and offline packages."""
from pathlib import Path
import mmap
import os
import shutil
import subprocess
import tempfile

retired = {"libcfitsio.so.10", "libkpmcore.so.13", "libsimdutf.so.39", "libjbig.so.0"}
retired.update({"libicui18n.so.78", "libicuuc.so.78", "libicudata.so.78", "libicuio.so.78", "libicutu.so.78", "libicutest.so.78"})
retired.update({"libnettle.so.8", "libhogweed.so.6", "libboost_locale.so.1.92.0", "libboost_thread.so.1.92.0",
                "libxmlsec1.so.10312", "libxmlsec1-nss.so.10312", "libxmlsec1-openssl.so.10312"})
retired.update({"libbox2d.so.2", "libdisplay-info.so.3", "libpoppler.so.166"})
retired.update({"libcbor.so.0.10", "libgit2.so.1.9", "libllhttp.so.9.4", "libxapian.so.30",
                "libdc1394.so.25", "libcdio.so.19", "libOpenEXR-3_4.so.33",
                "libOpenEXRCore-3_4.so.33", "libOpenEXRUtil-3_4.so.33"})
retired.update({"libphonenumber.so.8", "libarrow.so.2600", "libarrow_compute.so.2600", "libparquet.so.2600",
                "libsimdjson.so.36", "libcodec2.so.1.2", "libmarkdown.so.2",
                "libnfs.so.14", "libwebrtc-audio-processing-1.so.3"})
retired.update("libical" + suffix + ".so.3" for suffix in ("", "-glib", "ss", "vcal", "_cxx", "ss_cxx"))
count = 0
errors = []


def inspect(tree, origin):
    global count
    for parent, _, names in os.walk(tree):
        for name in names:
            path = Path(parent) / name
            if path.is_symlink() or not path.is_file():
                continue
            with path.open("rb") as f:
                header = f.read(18)
                if header[:4] != b"\x7fELF" or header[16:18] not in (b"\x02\0", b"\x03\0"):
                    continue
                count += 1
                # Only ask readelf to parse candidates. Debug strings alone are harmless.
                with mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
                    if all(data.find(lib.encode() + b"\0") == -1 for lib in retired):
                        continue
                for line in subprocess.check_output(["readelf", "-dW", path], text=True).splitlines():
                    if "(NEEDED)" in line and any(f"[{lib}]" in line for lib in retired):
                        errors.append((origin, path, line))


root = Path.cwd() / "root"
inspect(root / "usr", "system")
inspect(root / "opt" / "sysvoid-qt", "Qt runtime")
with tempfile.TemporaryDirectory(dir="/build") as tmp:
    dest = Path(tmp) / "contents"
    for deb in sorted((root / "opt/sysvoid").glob("*/*.deb")):
        subprocess.run(["dpkg-deb", "-x", deb, dest], check=True)
        inspect(dest, deb.name)
        shutil.rmtree(dest)
print(f"Checked {count} ELF files for retired dependencies")
if errors or not count:
    raise SystemExit(str(errors))
