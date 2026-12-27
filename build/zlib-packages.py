"""Install the same zlib build in the base image and the offline i386 pool."""
from pathlib import Path
import runpy, tempfile, shutil

tools = runpy.run_path('/work/build/refresh-packages.py')
pack, update, run, cache, root = (tools[x] for x in ('pack','update','run','cache','root'))
pool = root/'opt/sysvoid/compat32'
for arch, bits, folder in [('amd64',64,cache), ('i386',32,pool)]:
    deb, = folder.glob('zlib1g_*_'+arch+'.deb')
    with tempfile.TemporaryDirectory() as tmp:
        tree = Path(tmp)
        run('dpkg-deb','-R',deb,tree)
        update(tree, '1:1.3.dfsg+really1.3.2-4','1:1.4-0sysvoid1')
        old, = tree.glob('usr/lib/*/libz.so.1.3.2')
        new = old.with_name('libz.so.1.4')
        old.unlink()
        shutil.copy2(f'base/z{bits}/libz.so.1.4',new)
        link = new.with_name('libz.so.1')
        link.unlink()
        link.symlink_to(new.name)
        if bits == 64:
            pack(tree,root/'tmp/zlib1g.deb')
        else:
            pack(tree,pool/'zlib1g_1%3a1.4-0sysvoid1_i386.deb')
            shutil.move(deb, Path('base')/deb.name)
