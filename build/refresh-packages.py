"""Use signed Debian binary packages as packaging templates for local builds."""
from pathlib import Path
import os, re, sys, hashlib, tempfile, subprocess, shutil

root=Path('/build/root')
cache=root/'var/cache/apt/archives'
out=root/'tmp/sysvoid-updates'
out.mkdir(exist_ok=True)
os.chdir('/build/up25')
os.environ['SOURCE_DATE_EPOCH']='1798243200'

def run(*args,**kw):
    subprocess.run(args,check=True,**kw)

def update(tree,old,new):
    for path in (tree/'DEBIAN').iterdir():
        if path.is_file() and path.name!='md5sums':
            path.write_text(path.read_text().replace(old,new))

def pack(tree,output):
    ctl=tree/'DEBIAN/control'
    txt=re.sub('^Installed-Size: .*\\n','',ctl.read_text(),flags=re.M)
    txt=re.sub('^Maintainer: .*','Maintainer: sysVoid OS <packages@localhost>',txt,flags=re.M)
    ctl.write_text(txt)
    with (tree/'DEBIAN/md5sums').open('w') as sums:
        for p in sorted(tree.rglob('*')):
            rel=p.relative_to(tree)
            if rel.parts[0]!='DEBIAN' and not p.is_symlink() and p.is_file():
                print(hashlib.md5(p.read_bytes(),usedforsecurity=False).hexdigest(),rel,sep='  ',file=sums)
    run('dpkg-deb','--root-owner-group','-Zzstd','-z5','-b',tree,output)

def replace(tree,old,new,source):
    dst=old.with_name(old.name.replace(*new))
    shutil.copyfile(source,old)
    if dst!=old:old.rename(dst)

def refresh(deb,tree):
    run('dpkg-deb','-R',deb,tree)
    name=deb.name.split('_')[0]
    if name=='dkms':
        update(tree,'3.2.2-1','3.5.2-0sysvoid1')
        run('make','-C','dkms-3.5.2','install-debian','DESTDIR='+str(tree))
        (tree/'usr/share/man/man8/dkms.8.gz').unlink(missing_ok=True)
        shutil.copyfile('dkms-3.5.2/COPYING',tree/'usr/share/doc/dkms/copyright')
    elif name.startswith('qemu-'):
        update(tree,'11.2.0~rc2+ds','11.2.0+ds')
        update(tree,'11.2.0+ds-1','11.2.0+ds-0sysvoid1')
        q=Path('qemu-11.2.0')
        for p in tree.rglob('*'):
            if p.is_symlink() or not p.is_file():continue
            with p.open('rb') as f: elf=f.read(4)==b'\x7fELF'
            if elf and not p.is_relative_to(tree/'usr/share'):
                src=q/'regular'/p.name
                if p.name=='qemu-storage-daemon':src=q/'regular/storage-daemon/qemu-storage-daemon'
                if p.name=='qemu-system-x86_64-microvm':src=q/'micro/qemu-system-x86_64'
                shutil.copyfile(src,p)
                run('strip','--strip-unneeded',p)
    elif name.startswith('firmware-'):
        fw=Path('linux-firmware-20261224')
        base=tree/'usr/lib/firmware'
        update(tree,'20261124-1','20261224-0sysvoid1')
        changed=missing=total=0
        for p in base.rglob('*'):
            if not p.is_file() or p.is_symlink():continue
            total+=1
            src=fw/p.relative_to(base)
            if not src.is_file():
                missing+=1
                continue
            if src.read_bytes()!=p.read_bytes():
                shutil.copyfile(src,p)
                changed+=1
        print(name,'changed',changed,'of',total,'kept for compatibility',missing)
        if total and missing==total:raise RuntimeError(name)
        if name=='firmware-linux-nonfree':
            doc=tree/'usr/share/doc'/name
            for p in [fw/'WHENCE',*fw.glob('LICEN[CS]E*')]:
                if p.is_file():shutil.copy(p,doc)
    elif name.startswith('libnvidia-egl-'):
        way='wayland' in name
        old,new=('1.0.2','1.0.3') if way else ('1.0.6','1.0.7')
        bits='32' if '_i386' in deb.name else '64'
        update(tree,old+'-1',new+'-0sysvoid1')
        for p in (tree/'usr/lib').rglob('*.so.*'):
            if p.is_symlink():
                dest=os.readlink(p)
                p.unlink()
                p.symlink_to(dest.replace(old,new))
            elif p.is_file():
                src,=Path('.').glob('egl-*-'+new+'-'+bits+'/src/*/'+p.name.replace(old,new))
                replace(tree,p,(old,new),src)
        result=deb.with_name(deb.name.replace(old+'-1',new+'-0sysvoid1'))
        pack(tree,result)
        deb.unlink()
        return
    else: raise ValueError(name)
    pack(tree,out/(name+'.deb'))

if __name__=='__main__':
    for pattern,count in [('dkms_3.2.2*',1),('qemu-*_1*11.2.0~rc2*.deb',4),('firmware-*_20261124-1_all.deb',11)]:
        pkgs=sorted(cache.glob(pattern))
        assert len(pkgs)==count,pattern
        for d in pkgs:
            with tempfile.TemporaryDirectory() as t:refresh(d,Path(t))
    for group in ('nvidia','nv32'):
        folder=root/'opt/sysvoid'/group
        for d in sorted(folder.glob('libnvidia-egl-*.deb')):
            if '-0sysvoid1' in d.name or 'gbm' in d.name:continue
            with tempfile.TemporaryDirectory() as t:refresh(d,Path(t))
