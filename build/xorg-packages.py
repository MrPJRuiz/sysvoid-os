"""Ship matching X libraries for native and 32-bit offline installs."""
from pathlib import Path
import runpy, tempfile, shutil, os

tools=runpy.run_path('/work/build/refresh-packages.py')
pack,update,run,cache,root=(tools[k] for k in ('pack','update','run','cache','root'))
out=root/'tmp/update-xorg'
out.mkdir(exist_ok=True)
for line in Path('xorg/list').read_text().splitlines():
    name,arch,version,archive,group=line.split()
    folder=cache if group=='system' else root/'opt/sysvoid'/group
    deb=folder/(name+'_'+version.replace(':','%3a')+'_'+arch+'.deb')
    src=Path('xorg')/archive.removesuffix('.tar.xz')/arch/'out/usr/lib'
    target=archive.split('-')[-1].removesuffix('.tar.xz')+'-0sysvoid1'
    with tempfile.TemporaryDirectory() as tmp:
        tree=Path(tmp)
        run('dpkg-deb','-R',deb,tree)
        update(tree,version.split(':')[-1],target)
        link,=[p for p in tree.glob('usr/lib/*/*.so.*') if p.is_symlink()]
        new=src/link.name
        assert new.is_symlink() and new.is_file(),new
        old=link.resolve()
        assert old.is_relative_to(tree)
        old.unlink()
        link.unlink()
        link.symlink_to(os.readlink(new))
        shutil.copy2(new.resolve(),link.parent/new.resolve().name)
        if group=='system':
            pack(tree,out/(name+'.deb'))
        else:
            pack(tree,deb.with_name(deb.name.replace(version.split(':')[-1],target)))
            shutil.move(deb, Path('xorg')/deb.name)
