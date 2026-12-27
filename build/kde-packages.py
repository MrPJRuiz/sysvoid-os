"""Build local KDE updates while retaining the distribution package splits."""
from pathlib import Path
import sys, tempfile, shutil, re, subprocess, os, runpy
from collections import defaultdict

tools=runpy.run_path('/work/build/refresh-packages.py')
pack,run,cache,root=(tools[x] for x in ('pack','run','cache','root'))
kind=sys.argv[1]
wanted={line.split()[1].rsplit('-',1)[0] for line in Path('/work/build',kind+'.sha256').read_text().splitlines()}
# Package KPMcore 14 separately with its rebuilt Calamares consumer.
wanted.discard("kpmcore")
if len(sys.argv)>2:wanted &= set(sys.argv[2:])
stage=Path('kde-stage')
dest=root/'tmp'/('update-'+kind)
dest.mkdir(exist_ok=True)
fmt='@{Package}\t@{Architecture}\t@{source:Package}\t@{Version}\n'.replace('@','$')
lst=subprocess.check_output(['chroot',root,'dpkg-query','-W','-f',fmt],text=True)
groups=defaultdict(list)
for line in lst.splitlines():
    name,arch,source,v=line.split('\t')
    key=source.removeprefix('kf6-').replace('elisa-player','elisa')
    if key not in wanted:continue
    if kind=='kf' and not source.startswith('kf6-'):continue
    if not (Path('kde-build')/key/'done').exists():raise RuntimeError('Missing build: '+key)
    deb=cache/(name+'_'+v.replace(':','%3a')+'_'+arch+'.deb')
    if not deb.is_file():raise RuntimeError('Missing packaging input: '+str(deb))
    groups[key].append((name,v,deb))

for k in sorted(groups):
    src=stage/k
    with tempfile.TemporaryDirectory() as work:
        base=Path(work)
        seen=set()
        counts=defaultdict(int)
        owners={}
        for name,v,deb in groups[k]:
            tree=base/name
            run('dpkg-deb','-R',deb,tree)
            target='6.33.0' if kind=='kf' else '26.12.0'
            version=target+'-0sysvoid1'
            for p in (tree/'DEBIAN').iterdir():
                if p.name=='md5sums':continue
                data=p.read_text().replace(v.split(':')[-1],version)
                if kind=='kf':
                    data=re.sub(r'6\.32\.0-[12](\+b1)?(?=\))',version,data)
                else:
                    data=re.sub(r'26\.08\.[23](\+dfsg)?-[123](\+b1)?(?=\))',version,data)
                    data=data.replace('-26.08','-26.12')
                    # Gear retired KCalUtils. Its old plugins depend on the 26.08 PIM ABI.
                    if p.name=='control':
                        data=re.sub(r', libkpim6calendarutils6( \(>= 4:26\.08\.2\)|-26\.12)(?=,|\n)','',data)
                    if k=='gwenview' and p.name=='control':
                        data=data.replace('libcfitsio10t64','libcfitsio11')
                    if k=='okular':
                        data=data.replace('libokular6core4','libokular6core5').replace('libOkular6Core 4 ','libOkular6Core 5 ')
                    if p.name=='symbols':
                        p.unlink()
                        continue
                    if p.name=='shlibs':
                        data=re.sub(r'^(lib\S+) 6 ',lambda m: m.group(1)+' 6.9 ' if list(src.rglob(m.group(1)+'.so.6.9')) else m.group(),data,flags=re.M)
                p.write_text(data)
            for p in sorted(tree.rglob('*')):
                rel=p.relative_to(tree)
                if rel.parts[0]=='DEBIAN' or (p.is_dir() and not p.is_symlink()):continue
                path=src/rel
                if kind=="kf":path=path.with_name(path.name.replace(".so.6.32.0",".so.6.33.0"))
                if kind=="gear":
                    if p.name.startswith('libOkular6Core.so.4'):
                        new=p.with_name(p.name.replace('.so.4','.so.5'))
                        p.rename(new)
                        p=new
                        path=path.with_name(p.name)
                    if p.name in ("katebacktracebrowserplugin.so","kcm_netpref.so","messageviewer_bodypartformatter_application_mstnef.so"):
                        p.unlink()
                        continue
                    if p.name=="libpimcalendarsplugin.so":
                        p.unlink()
                        rel=Path("usr/lib/x86_64-linux-gnu/qt6/qml/org/kde/CalendarEventsPlugin")/p.name
                        path=src/rel
                        p=tree/rel
                        p.parent.mkdir(parents=True,exist_ok=True)
                        shutil.copy2(path,p)
                    if p.name=="kcm_proxy.so":
                        p.unlink()
                        rel=rel.parent.parent/'systemsettings'/p.name
                        path=src/rel
                        p=tree/rel
                        p.parent.mkdir(exist_ok=True)
                        shutil.copy2(path,p)
                    if '.so.' in p.name:
                        path=path.with_name(re.sub(r'\.so\.26\.08\.[23]$', '.so.26.12.0',path.name.replace('.so.6.8.2','.so.6.9.0')))
                        if p.name.endswith('.so.6') and path.with_name(p.name+'.9').is_symlink():
                            p.unlink()
                            path=path.with_name(p.name+'.9')
                            p=p.with_name(path.name)
                            p.symlink_to(os.readlink(path))
                if p.name=="kauth_ktexteditor_helper":
                    path=src/"usr/lib/x86_64-linux-gnu/libexec/kf6/kauth"/p.name
                if not path.exists() and '.so.' in p.name:
                    soname=re.sub(r'(\.so\.\d+)\..*',r'\1',p.name)
                    link=path.with_name(soname)
                    if link.is_symlink() and link.is_file():path=link.resolve()
                if not path.exists() or path.is_dir():
                    if not p.is_symlink() and p.is_file():
                        with p.open('rb') as f:
                            if f.read(4)==b'\x7fELF':raise RuntimeError(f'{k} missing {rel}')
                    continue
                if path.is_absolute():path=path.relative_to(Path.cwd())
                if not path.is_relative_to(src):raise RuntimeError(str(path))
                seen.add(path)
                if p.is_symlink() and path.is_symlink():
                    p.unlink()
                    p.symlink_to(os.readlink(path))
                elif p.is_file() and not p.is_symlink():
                    counts[name]+=1
                    owners[rel.parent]=name
                    if p.name!=path.name:
                        p.unlink()
                        p=p.with_name(path.name)
                    shutil.copyfile(path,p)
                    if p.name=='org.kde.ktexteditor6.katetextbuffer.service':
                        p.write_text(p.read_text().replace('/usr/lib/x86_64-linux-gnu/libexec/kf6/kauth/','/usr/lib/kf6/kauth/libexec/'))
        for p in src.rglob('*'):
            if p in seen or p.is_symlink() or not p.is_file():continue
            rel=p.relative_to(src)
            if not str(rel).startswith(('usr/share/','usr/lib/x86_64-linux-gnu/qt6/qml/','usr/lib/x86_64-linux-gnu/qt6/plugins/')):continue
            if rel.parent not in owners or (root/rel).exists():continue
            shutil.copy2(p,base/owners[rel.parent]/rel)
        if k=='okular':
            docs=base/'libokular6core4/usr/share/doc/libokular6core4'
            docs.rename(docs.with_name('libokular6core5'))
        if k=='kdepim-addons':
            for lib in src.glob('usr/lib/*/libadblockplugin.so.6*'):
                shutil.copy2(lib,base/k/lib.relative_to(src),follow_symlinks=False)
        if k=='elisa':
            for lib in Path('dstage/usr/lib/x86_64-linux-gnu').glob('libDragonMediaBackend.so.0*'):
                destlib=base/'elisa'/lib.relative_to('dstage')
                destlib.parent.mkdir(parents=True,exist_ok=True)
                shutil.copy2(lib,destlib,follow_symlinks=False)
        print(k,dict(counts),flush=True)
        if not counts:raise RuntimeError('Empty replacement: '+k)
        for name,v,deb in groups[k]:
            pack(base/name,dest/(name+'.deb'))
