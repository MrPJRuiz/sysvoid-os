"""Build pinned KDE sources inside a dedicated disposable builder."""
import os
import re
import subprocess as sp
import sys
from pathlib import Path
import shutil
from concurrent.futures import ThreadPoolExecutor, wait, FIRST_COMPLETED

root = Path('/build/up25')
os.chdir(root)
assert Path('/.dockerenv').exists()
sources = {p.name.rsplit('-', 1)[0]: p for p in Path(sys.argv[1]).iterdir() if p.is_dir() and (p/'CMakeLists.txt').is_file()}
jobs = int(os.getenv('KDE_JOBS', '5'))
def needed(name):
    if name == 'extra-cmake-modules':
        return set()
    deps = {'extra-cmake-modules'}
    text=(sources[name]/'CMakeLists.txt').read_text()
    for entry in re.findall(r'find_package\(KF6\s+([^)]+)\)',text,re.I):
        for item in entry.split():
            i=item.lower()
            deps.add(i if i in sources else 'k'+i)
    for item in re.findall(r'find_package\(\s*KF6(\w+)', (sources[name]/'CMakeLists.txt').read_text(),re.I):
        i = item.lower()
        deps.add(i if i in sources else 'k'+i)
    group = {'frameworkintegration':['knewstuff'],'dolphin':['baloo-widgets'],'gwenview':['libkdcraw','libkexiv2'],'okular':['libkexiv2','kdegraphics-mobipocket'],'kdepim-addons':['kmail','kaddressbook','korganizer']}
    deps.update(group.get(name,[]))
    pim={'akonadi':'akonadi','akonadicalendar':'akonadi-calendar','akonadicalendarcore':'akonadi-calendar','akonadicontactcore':'akonadi-contacts','akonadicontactwidgets':'akonadi-contacts','akonadimime':'akonadi-mime','akonadisearch':'akonadi-search','gapi':'libkgapi','gravatar':'libgravatar','imap':'kimap','identitymanagementcore':'kidentitymanagement','identitymanagementwidgets':'kidentitymanagement','importwizard':'akonadi-import-wizard','itinerary':'kitinerary','ksieveui':'libksieve','ldapcore':'kldap','ldapwidgets':'kldap','mailimporterakonadi':'mailimporter','mailtransport':'kmailtransport','mailtransportdbusservice':'kmailtransport','mbox':'kmbox','pimcommonactivities':'pimcommon','pimcommonakonadi':'pimcommon','pkpass':'kpkpass','smtp':'ksmtp','textedit':'kpimtextedit','tnef':'ktnef','addressbookimportexport':'kaddressbook'}
    for item in re.findall(r'find_package\(\s*KPim6(\w+)', text, re.I):
        i=item.lower()
        deps.add('messagelib' if i.startswith(('message','templateparser','webengineviewer')) else pim.get(i,i))
    return (deps & sources.keys()) - {name}

def build(n):
    dest=root/'kde-stage'/n
    b=root/'kde-build'/n
    b.mkdir(parents=True, exist_ok=True)
    with (b/'log').open('w') as f:
        def run(*args,**kwargs):
            sp.run(args,stdout=f,stderr=sp.STDOUT,check=True,**kwargs)
        run('cmake','-GNinja','-S',sources[n],'-B',b,'-DCMAKE_INSTALL_PREFIX=/usr',
            '-DCMAKE_BUILD_TYPE=Release','-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG',
            '-DCMAKE_C_FLAGS_RELEASE=-O2 -DNDEBUG','-DBUILD_TESTING=OFF','-DBUILD_QCH=OFF','-DBUILD_PYTHON_BINDINGS=OFF','-DKIMAGEFORMATS_HEIF=ON',
            '-DKDE_INSTALL_LIBDIR=lib/x86_64-linux-gnu','-DKDE_INSTALL_USE_QT_SYS_PATHS=ON',
            '-DKDE_INSTALL_LIBEXECDIR=lib/x86_64-linux-gnu/libexec','-DCMAKE_INSTALL_LIBEXECDIR=lib/x86_64-linux-gnu/libexec',
            '-DKDE_INSTALL_SYSCONFDIR=/etc','-DKDE_INSTALL_SYSTEMDUSERUNITDIR=lib/systemd/user',
            '-DKDE_INSTALL_SYSTEMDSYSTEMUNITDIR=lib/systemd/system','-DKDE_INSTALL_QTPLUGINDIR=lib/x86_64-linux-gnu/qt6/plugins')
        run('ninja','-C',b,'-j'+str(jobs))
        run('cmake','--install',b,'--strip',env=dict(os.environ,DESTDIR=str(dest)))
        # Debian's -none imports otherwise reference test targets absent from release builds.
        for cm in dest.glob('usr/lib/*/cmake/*/*-release.cmake'):
            old=Path('/')/cm.relative_to(dest).with_name(cm.name.replace('-release.cmake','-none.cmake'))
            if old.is_file():
                backup=root/'oldcmake'/old.relative_to('/')
                backup.parent.mkdir(parents=True,exist_ok=True)
                shutil.move(old, backup)
        run('cp','-a',str(dest/'usr')+'/.','/usr/')
        (b/'done').touch()

done={n for n in sources if (root/'kde-build'/n/'done').exists()}
workers=int(os.getenv('KDE_WORKERS','4'))
pool=ThreadPoolExecutor(workers)
running={}
failed=set()
while True:
    for n in sorted(sources.keys()-done-running.keys()-failed,key=lambda n:(bool(needed(n)),n not in ('akonadi','kidentitymanagement','kmailtransport','messagelib','kcoreaddons','kconfig','ki18n','kwidgetsaddons','kio'),n)):
        if len(running)==workers: break
        if needed(n)<=done:
            print('start',n,flush=True)
            running[n]=pool.submit(build,n)
    if not running: break
    wait(running.values(),return_when=FIRST_COMPLETED)
    for n,f in list(running.items()):
        if not f.done():continue
        del running[n]
        if f.exception():
            print('failed',n,f.exception(),flush=True)
            failed.add(n)
        else:
            done.add(n)
            print('done',n,flush=True)
if sources.keys()-done:
    print('pending', {k:needed(k)-done for k in sources.keys()-done})
    sys.exit(1)
