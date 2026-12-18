import os, struct, pathlib, shutil, subprocess, plistlib, zipfile, tarfile
from pathlib import Path
d=Path(os.environ.get("DEPS","/tmp/stand"))
version=Path('../../VERSION').read_text().strip()
Path('../../Downloads').mkdir(exist_ok=True)
app=Path('out/Foundry.app/Contents')
fw=app/'Frameworks/SDL2.framework'
for folder in [app/'MacOS',app/'Resources',fw/'Versions/A/Resources']:
    folder.mkdir(parents=True,exist_ok=True)
def plist(p,name,identifier,kind,version):
    p.write_bytes(plistlib.dumps(dict(CFBundleExecutable=name,CFBundleIdentifier=identifier,
        CFBundleName=name,CFBundlePackageType=kind,CFBundleVersion=version,
        CFBundleShortVersionString=version,LSMinimumSystemVersion='11.0',NSHighResolutionCapable=True)))
plist(app/'Info.plist','Foundry','music.foundry.campana','APPL',version)
plist(fw/'Versions/A/Resources/Info.plist','SDL2','org.libsdl.SDL2','FMWK','2.32.10')
lib=fw/'Versions/A/SDL2'
shutil.copyfile(d/'mac/SDL2',lib)
lib.chmod(0o755)
for name,dest in [('Versions/Current','A'),('Resources','Versions/Current/Resources'),('SDL2','Versions/Current/SDL2')]:
    if not (fw/name).is_symlink():(fw/name).symlink_to(dest)
# FAT Mach-O with both slices on 16 KiB boundaries.
exe=app/'MacOS/Foundry'
with exe.open('wb') as f:
    f.write(struct.pack('>II',0xcafebabe,2))
    offset=16384
    for i,arch in enumerate(['x86_64','aarch64']):
        data=Path('out/Foundry-'+arch).read_bytes()
        cpu,sub=struct.unpack_from('<II',data,4)
        f.seek(8+i*20)
        f.write(struct.pack('>IIIII',cpu,sub,offset,len(data),14))
        f.seek(offset);f.write(data)
        offset=(f.tell()+16383)&~16383
exe.chmod(0o755)
licenses=app/'Resources/Notices.txt'
licenses.write_text('\n\n'.join(p.read_text() for p in (
    Path('../../LICENSE'), d/'SDL/LICENSE.txt', Path('../vendor/bgfx/3rdparty/stb/LICENSE'),
    Path('/usr/share/doc/fonts-dejavu-core/copyright'))))
shutil.copyfile('PLAY.txt',app/'Resources/PLAY.txt')
signer=next(d.glob('apple-codesign-*/rcodesign'))
subprocess.run([signer,'sign',app.parent],check=True)
from checkmac import check
for p in (lib,exe):check(p)
with zipfile.ZipFile('../../Downloads/Foundry-macOS-universal.zip','w',zipfile.ZIP_DEFLATED) as z:
    for f in app.parent.rglob('*'):
        name=str(f.relative_to('out'))
        if f.is_symlink():
            info=zipfile.ZipInfo(name);info.create_system=3;info.external_attr=0o120777<<16
            z.writestr(info,os.readlink(f))
        else:z.write(f,name)
    z.write('PLAY.txt')
    for f in ['fit1.txt','calibrate.py']:z.write('../'+f,f)
with zipfile.ZipFile('../../Downloads/Foundry-Windows-x64.zip','w',zipfile.ZIP_DEFLATED) as z:
    for f in ['fit1.txt','calibrate.py']:z.write('../'+f,'Foundry/'+f)
    for p in [Path('out/Foundry.exe'),d/'win/SDL2.dll',licenses,Path('PLAY.txt')]:z.write(p,'Foundry/'+p.name)
with tarfile.open('../../Downloads/Foundry-Linux-x64.tar.gz','w:gz') as z:
    for f in ['fit1.txt','calibrate.py']:z.add('../'+f,'Foundry/'+f)
    for p in [Path('out/Foundry'),licenses,Path('PLAY.txt')]:z.add(p,'Foundry/'+p.name)
    z.add(d/'linux/libSDL2-2.0.so','Foundry/libSDL2-2.0.so.0')
