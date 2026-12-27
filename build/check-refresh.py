"""Compare shared object interfaces before adding the refresh to the image."""

from pathlib import Path
import subprocess as sp
import csv, sys, tempfile, shutil, os, runpy
from collections import defaultdict

tools = runpy.run_path("/work/build/refresh-packages.py")
os.chdir("/build/u26")
root = Path("/build/root")
out = root / "tmp/refresh26"
out.mkdir(exist_ok=True)
packages = defaultdict(list)
with open("/work/docs/beta25-versions.tsv") as f:
    for row in csv.reader(f, delimiter="\t"):
        group, name, arch, version, source = row[:5]
        if row[12] == "Newer reported":
            packages[source].append((group, name, arch, version))


def symbols(path):
    text = sp.check_output(["nm", "-D", "--defined-only", path], text=True)
    return {x.split()[-1] for x in text.splitlines() if x.strip()}


def verify(base, new):
    for p in new.glob("usr/lib/*/*.so.*"):
        if p.is_symlink() or not p.is_file():
            continue
        info = sp.check_output(["readelf", "-d", p], text=True)
        (line,) = [x for x in info.splitlines() if "(SONAME)" in x]
        old = base / p.parent.relative_to(new) / line.split("[")[1].split("]")[0]
        if not old.is_file():
            raise ValueError("changed SONAME " + old.name)
        missing = symbols(old) - symbols(p)
        if missing:
            raise ValueError("removed symbols " + str(sorted(missing)[:3]))
        for x in info.splitlines():
            if "(NEEDED)" in x:
                lib = x.split("[")[1].split("]")[0]
                if (
                    not (base / p.parent.relative_to(new) / lib).exists()
                    and not (base / "usr/lib" / lib).exists()
                ):
                    raise ValueError("extra dependency " + lib)


def candidate(n):
    d = Path(n)
    if not packages[n]:
        raise ValueError("missing baseline for " + n)
    result = []
    if not (d / "done").is_file():
        raise ValueError("not built")
    for group, name, arch, v in packages[n]:
        if group == "system":
            (deb,) = d.glob(name + "_*_" + arch + ".deb")
            with tempfile.TemporaryDirectory() as tmp:
                sp.run(["dpkg-deb", "-x", deb, tmp], check=True)
                verify(root, Path(tmp))
            result.append((deb, out / deb.name))
        elif group == "steam":
            (old,) = (root / "opt/sysvoid/steam").glob(name + "_*_" + arch + ".deb")
            if arch == "amd64":
                (deb,) = d.glob(name + "_*_amd64.deb")
                with tempfile.TemporaryDirectory() as tmp:
                    sp.run(["dpkg-deb", "-x", deb, tmp], check=True)
                    with tempfile.TemporaryDirectory() as t:
                        sp.run(["dpkg-deb", "-x", old, t], check=True)
                        for p in Path(tmp).glob("usr/lib/*/*.so.*"):
                            if p.is_symlink():
                                continue
                            (prev,) = [
                                x
                                for x in Path(t).glob("usr/lib/*/*.so.*")
                                if not x.is_symlink()
                            ]
                            if symbols(prev) - symbols(p):
                                raise ValueError("removed offline symbols")
                            for f in (prev, p):
                                info = sp.check_output(["readelf", "-d", f], text=True)
                                assert "[libnice.so.10]" in info
            else:
                if not (d / "ready32").exists():
                    raise ValueError("i386 test incomplete")
                newver = versions[n] + "-0sysvoid1"
                deb = d / old.name.replace(v, newver)
                with tempfile.TemporaryDirectory() as tmp:
                    tree = Path(tmp)
                    sp.run(["dpkg-deb", "-R", old, tree], check=True)
                    tools["update"](tree, v, newver)
                    (link,) = [
                        p for p in tree.glob("usr/lib/*/*.so.*") if p.is_symlink()
                    ]
                    src = d / "i386/installed" / link.relative_to(tree)
                    if symbols(link) - symbols(src):
                        raise ValueError("removed i386 symbols")
                    assert link.resolve().is_relative_to(tree)
                    link.resolve().unlink()
                    link.unlink()
                    link.symlink_to(os.readlink(src))
                    shutil.copy2(src.resolve(), link.parent / src.resolve().name)
                    # Multi-Arch: same packages must ship byte-identical common files.
                    (native,) = d.glob(name + "_*_amd64.deb")
                    with tempfile.TemporaryDirectory() as tmp_native:
                        sp.run(["dpkg-deb", "-x", native, tmp_native], check=True)
                        docs = Path("usr/share/doc") / name
                        shutil.copytree(
                            Path(tmp_native) / docs, tree / docs, dirs_exist_ok=True
                        )
                    tools["pack"](tree, deb)
            result.append((deb, old.parent / deb.name))
        else:
            raise ValueError("requires paired update in " + group)
        version = sp.check_output(["dpkg-deb", "-f", deb, "Version"], text=True).strip()
        sp.run(["dpkg", "--compare-versions", version, "gt", v], check=True)
    if not result:
        raise ValueError("no packages")
    for deb, path in result:
        if path.parent == out:
            shutil.copyfile(deb, path)
        elif "--apply" in sys.argv:
            shutil.move(old, d / old.name)
            shutil.copyfile(deb, path)


versions = dict(
    l.split() for l in open("selected" if "--apply" in sys.argv else "list")
)
for n in sorted(versions):
    if not Path(n, "done").exists():
        if "--apply" in sys.argv:
            raise ValueError("missing build " + n)
        continue
    try:
        candidate(n)
    except (ValueError, FileNotFoundError) as err:
        if "--apply" in sys.argv:
            raise
        print("BLOCK", n, err, flush=True)
    else:
        print("PASS", n, flush=True)
