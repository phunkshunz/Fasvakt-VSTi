#!/usr/bin/env python3
"""Demo-only native packaging. Artifact only; never publishes or touches full product."""
import hashlib,io,json,os,pathlib,plistlib,re,stat,subprocess,sys,zipfile
P=pathlib.Path
VENDOR='Phunkshunz Audio'
CONF={
 'FASVAKT':dict(version='1.4.0',target='Fasvakt',smoke='fasvakt_format_smoke',suffix='46737664',au='Fsvd',limits='Six utility presets, two in each SUB/BASS/WIDE band. Manual MONO, MAX SHIFT, OFFSET, RESPONSE, POLARITY and HOLD are locked to the selected recipe in Demo. ALIGN, role/group and direct sidechain, LEARN/RESET, A/B, audition and output remain available. Automatic corrections require matched reference evidence.'),
 'MINDBENDER':dict(version='3.3.1',target='Mindbender',smoke='mindbender_format_smoke',suffix='4D626464',au='Mbdd',limits='Eight ACID journeys. NEW JOURNEY, independent DEPTH/CURVE/GLIDE and MOVEMENT controls are PRO locked. BEND, MIX, output, bottom protection, ramp and transport release stay available.')}
NAME=sys.argv[2];C=CONF[NAME];V=C['version'];DEMO=NAME+' DEMO';ROOT=NAME+'_DEMO';FORMATS={'OSX':{'VST3':'.vst3','CLAP':'.clap','AU':'.component'},'WIN':{'VST3':'.vst3','CLAP':'.clap'},'LINUX':{'VST3':'.vst3','CLAP':'.clap'}}
def sha(p):return hashlib.sha256(P(p).read_bytes()).hexdigest()
def jsonlike(s):return json.loads(re.sub(r',\s*([}\]])',r'\1',s))
def exe(name):
 found=[p for p in P('build').rglob(name+'*') if p.is_file() and p.name in (name,name+'.exe')]
 assert len(found)==1,found;return found[0].resolve()
def arch(p,platform,ext):
 if platform=='OSX':
  if p.is_file():return p
  candidates=list((p/'Contents/MacOS').iterdir());assert len(candidates)==1,candidates;return candidates[0]
 if ext=='.clap' and p.is_file():return p
 sub='x86_64-win' if platform=='WIN' else 'x86_64-linux'
 candidates=[f for f in (p/'Contents'/sub).iterdir() if f.is_file() and f.suffix in ('.vst3','.so','.clap','.dll')]
 assert len(candidates)==1,candidates;return candidates[0]
def zip_path(z,p,arc):
 for f in ([p] if p.is_file() else sorted(p.rglob('*'))):
  if not (f.is_file() or f.is_symlink()):continue
  name=arc+('/'+f.relative_to(p).as_posix() if f!=p else '')
  if f.is_symlink():
   dest=os.readlink(f);assert not pathlib.PurePath(dest).is_absolute() and (f.parent/dest).resolve().is_relative_to(p.resolve())
   info=zipfile.ZipInfo(name);info.create_system=3;info.external_attr=(stat.S_IFLNK|0o777)<<16;z.writestr(info,dest)
  else:z.write(f,name)
def safezip(p):
 with zipfile.ZipFile(p) as z:
  assert z.testzip() is None
  assert len(z.namelist())==len(set(z.namelist()))
  for n in z.namelist():
   q=pathlib.PurePosixPath(n)
   assert not q.is_absolute() and '..' not in q.parts and '\\' not in n
def native(platform):
 out=P('native');out.mkdir(exist_ok=True)
 art=P(f'build/{C["target"]}_artefacts/Release');sm=exe(C['smoke']);recs=[]
 for fmt,ext in FORMATS[platform].items():
  p=art/fmt/(DEMO+ext);assert p.exists(),p
  binary=arch(p,platform,ext)
  if platform=='OSX':
   subprocess.run(['codesign','--force','--deep','--sign','-',str(p)],check=True)
   subprocess.run(['codesign','--verify','--deep','--strict',str(p)],check=True)
   assert {'x86_64','arm64'}<=set(subprocess.check_output(['lipo','-archs',str(binary)],text=True).split())
  check=fmt
  if fmt=='VST3':
   mi=jsonlike((p/'Contents/Resources/moduleinfo.json').read_text(encoding='utf-8-sig'))
   assert mi['Factory Info']['Vendor']==VENDOR
   classes=mi['Classes'];assert classes and all(x['Name']==DEMO and x['Version']==V and x['CID'].upper().endswith(C['suffix']) for x in classes),classes
   assert len({x['CID'] for x in classes})==len(classes)
  if fmt=='AU':
   info=plistlib.loads((p/'Contents/Info.plist').read_bytes());comp=info['AudioComponents'][0]
   assert comp['manufacturer']=='Phnk' and comp['subtype']==C['au'] and DEMO in comp['name']
   assert info['CFBundleShortVersionString']==V
   check='AU:'+comp['factoryFunction']
  subprocess.run([str(sm),check,str(binary.resolve())],check=True)
  zpath=out/f'{ROOT}_NATIVE_{platform}_{fmt}_{V}.zip'
  with zipfile.ZipFile(zpath,'w',zipfile.ZIP_DEFLATED) as z:zip_path(z,p,p.name)
  safezip(zpath)
  recs.append(dict(name=zpath.name,sha256=sha(zpath),bytes=zpath.stat().st_size,format=fmt,platform=platform,binary_sha256=sha(binary),demo=DEMO,version=V,vendor=VENDOR,commit=os.environ['GITHUB_SHA']))
 (out/f'{ROOT}_{platform}_receipt.json').write_text(json.dumps(recs,indent=2))
def manual(out,panel,logo):
 from reportlab.pdfgen import canvas
 from reportlab.lib.pagesizes import A4
 from reportlab.lib.colors import HexColor
 from PIL import Image
 Image.open(panel).verify();Image.open(logo).verify()
 c=canvas.Canvas(str(out),pagesize=A4);c.setTitle(f'{DEMO} {V} - Quick Start');c.setAuthor(VENDOR)
 def page(title):
  c.setFillColor(HexColor('#f8f6f0'));c.rect(0,0,*A4,fill=1,stroke=0);c.drawImage(str(logo),40,762,width=150,height=42,preserveAspectRatio=True,mask='auto');c.setFillColor(HexColor('#252b2d'));c.setFont('Helvetica-Bold',22);c.drawString(40,732,title);c.setFont('Helvetica',10);c.drawString(40,28,f'{VENDOR} | {DEMO} {V} | phunkshunzaudio.se')
 def paragraph(text,y):
  c.setFont('Helvetica',11);line=''
  for word in text.split():
   n=(line+' '+word).strip()
   if c.stringWidth(n,'Helvetica',11)>508:c.drawString(40,y,line);y-=16;line=word
   else:line=n
  if line:c.drawString(40,y,line);y-=16
  return y-18
 page(f'{DEMO} {V}')
 y=paragraph('Current release engine and real panel, with intentionally restricted premium controls. The demo installs alongside the full plug-in using a distinct product identifier. No license key is required.',690)
 y=paragraph(C['limits'],y)
 y=paragraph('Choose the ZIP for your OS and format. Extract the entire folder and run the enclosed installer, or copy the named demo plug-in to your DAW plug-in folder and rescan. Mac binaries are universal and ad-hoc signed, not notarized. Windows and Linux x64.',y)
 y=paragraph('The demo never replaces the paid plug-in. Existing demo versions are backed up by the installer. Your DAW may need an explicit rescan. Use your own audio, and check the effect using headphones or a suitable monitoring setup.',y)
 y=paragraph('This is a demo, not a time-limited trial of the complete paid product. PRO-marked controls and restricted presets require the full product. No automatic contact or network account is required to use the demo.',y)
 assert y>70;c.showPage()
 page('Actual native panel');im=Image.open(panel);w,h=im.size;scale=min(515/w,630/h);c.drawImage(str(panel),(A4[0]-w*scale)/2,680-h*scale,width=w*scale,height=h*scale,preserveAspectRatio=True);c.showPage();c.save()
def combine():
 inp=P('downloaded');out=P('final');out.mkdir(exist_ok=True);panel=P('panel')/(ROOT+'_native.png');minimum=P('panel')/(ROOT+'_min.png');logo=P('logo.png')
 assert panel.is_file() and minimum.is_file() and logo.is_file()
 receipts=[]
 for p in sorted(inp.glob(f'{ROOT}_*_receipt.json')):receipts+=json.loads(p.read_text())
 want={(o,f) for o,fs in FORMATS.items() for f in fs}
 assert len(receipts)==7 and {(r['platform'],r['format']) for r in receipts}==want
 assert all(r['demo']==DEMO and r['version']==V and r['vendor']==VENDOR and r['commit']==os.environ['GITHUB_SHA'] for r in receipts)
 pdf=out/f'{ROOT}_{V}_USER_MANUAL.pdf';manual(pdf,panel,logo)
 files=[];customer=[]
 for r in receipts:
  o,f=r['platform'],r['format'];ext=FORMATS[o][f];plug=DEMO+ext
  raw=inp/r['name'];assert raw.is_file() and sha(raw)==r['sha256'] and raw.stat().st_size==r['bytes'];safezip(raw)
  name=f'{ROOT}_{o}_{f}_{V}';zpath=out/(name+'.zip');installname,script,mode=installer(o,plug,ext,f)
  with zipfile.ZipFile(raw) as zin,zipfile.ZipFile(zpath,'w',zipfile.ZIP_DEFLATED) as z:
   assert zin.namelist() and all(n==plug or n.startswith(plug+'/') for n in zin.namelist())
   for it in zin.infolist():
    clone=zipfile.ZipInfo(name+'/'+it.filename,date_time=it.date_time);clone.external_attr=it.external_attr;clone.create_system=it.create_system;clone.compress_type=zipfile.ZIP_DEFLATED;z.writestr(clone,zin.read(it))
   ii=zipfile.ZipInfo(name+'/'+installname);ii.create_system=3;ii.external_attr=mode<<16;z.writestr(ii,script)
   z.writestr(name+'/README.txt',f'{DEMO} {V}\r\n{VENDOR}\r\n{C["limits"]}\r\nInstall: close DAW, extract entire folder, run {installname}, rescan. Mac universal; ad-hoc signed, not notarized. Windows x64; admin may be required. Linux x64. No key required. Existing full product untouched.\r\n')
   z.write(pdf,name+'/'+pdf.name)
  safezip(zpath);assert zpath.stat().st_size<95_000_000;customer.append(dict(file=zpath.name,bytes=zpath.stat().st_size,sha256=sha(zpath)));files.append(zpath)
 receipt=out/'QA_DEMO_PACKAGE.json';receipt.write_text(json.dumps(dict(demo=DEMO,version=V,vendor=VENDOR,native=receipts,customer=customer,source=os.environ['GITHUB_SHA'],run=os.environ.get('GITHUB_RUN_ID',''),note='Native checks; actual DAW listening not verified.'),indent=2))
 allz=out/f'{ROOT}_{V}_ALL_FORMATS.zip'
 with zipfile.ZipFile(allz,'w',zipfile.ZIP_STORED) as z:
  for p in files:z.write(p,p.name)
  z.write(pdf,pdf.name);z.write(receipt,receipt.name)
  for folder in ('WEBB','PAYHIP'):
   z.write(panel,folder+'/'+panel.name);z.write(minimum,folder+'/'+minimum.name)
   z.writestr(folder+'/Product.txt',f'{DEMO} {V}\n{C["limits"]}\nCurrent engine / panel, free demo. Seven formats: Mac VST3/CLAP/AU, Win and Linux VST3/CLAP. No account/license key.\n')
 safezip(allz)
 print('PASS seven distinct demo customer ZIPs, receipts, English PDF and genuine images',allz.stat().st_size,sha(allz))
def installer(osname,plug,ext,fmt):
    if osname=="OSX":
        sub={"VST3":"VST3","CLAP":"CLAP","AU":"Components"}[fmt]
        script=f'''#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
src="{plug}"
[ -d "$src" ] || {{ echo "Missing $src"; exit 1; }}
dest="$HOME/Library/Audio/Plug-Ins/{sub}"
backup="$HOME/Library/Application Support/Phunkshunz Audio/Plugin Backups/PHKNZ-DEMO-$(date +%Y%m%d-%H%M%S)-$$"
mkdir -p "$dest"
temp="$(mktemp -d "$dest/.PHKNZ-DEMO-install.XXXXXX")"
trap 'rm -rf "$temp"' EXIT
ditto "$src" "$temp/$src"
codesign --verify --deep --strict "$temp/$src"
if [ -e "$dest/$src" ]; then
  mkdir -p "$backup"
  mv "$dest/$src" "$backup/$src"
fi
if ! mv "$temp/$src" "$dest/$src"; then
  [ ! -e "$backup/$src" ] || mv "$backup/$src" "$dest/$src"
  exit 1
fi
echo "Installed $dest/$src. Rescan in the DAW."
'''
        return "installera.command",script,0o100755
    if osname=="LINUX":
        sub={"VST3":".vst3","CLAP":".clap"}[fmt]
        script=f'''#!/bin/sh
set -eu
cd "$(dirname "$0")"
src="{plug}"
[ -e "$src" ] || {{ echo "Missing $src"; exit 1; }}
dest="$HOME/{sub}"
backup="$HOME/.local/share/Phunkshunz Audio/Plugin Backups/PHKNZ-DEMO-$(date +%Y%m%d-%H%M%S)-$$"
mkdir -p "$dest"
temp="$(mktemp -d "$dest/.PHKNZ-DEMO-install.XXXXXX")"
trap 'rm -rf "$temp"' EXIT HUP INT TERM
cp -a "$src" "$temp/$src"
if [ -e "$dest/$src" ]; then
  mkdir -p "$backup"
  mv "$dest/$src" "$backup/$src"
fi
if ! mv "$temp/$src" "$dest/$src"; then
  [ ! -e "$backup/$src" ] || mv "$backup/$src" "$dest/$src"
  exit 1
fi
printf '%s\\n' "Installed $dest/$src. Rescan in the DAW."
'''
        return "installera.sh",script,0o100755
    sub={"VST3":"VST3","CLAP":"CLAP"}[fmt]
    script=f'''@echo off
setlocal
cd /d "%~dp0"
set "src={plug}"
set "dest=%CommonProgramFiles%\\{sub}"
set "backup=%LOCALAPPDATA%\\Phunkshunz Audio\\Plugin Backups\\PHKNZ-DEMO-%RANDOM%-%RANDOM%"
set "stage=%dest%\\.PHKNZ-DEMO-install-%RANDOM%-%RANDOM%"
if not exist "%src%" goto fail
if not exist "%dest%" mkdir "%dest%" || goto fail
mkdir "%stage%" || goto fail
if exist "%src%\\" (
  robocopy "%src%" "%stage%\\%src%" /E /COPY:DAT /R:1 /W:1 >nul
  if errorlevel 8 goto fail
) else (
  copy /Y "%src%" "%stage%\\%src%" >nul || goto fail
)
if exist "%dest%\\%src%" (
  mkdir "%backup%" || goto fail
  move "%dest%\\%src%" "%backup%\\%src%" >nul || goto fail
)
move "%stage%\\%src%" "%dest%\\%src%" >nul || goto rollback
rmdir "%stage%"
echo Installed "%dest%\\%src%". Rescan in your DAW.
pause
exit /b 0
:rollback
if exist "%backup%\\%src%" move "%backup%\\%src%" "%dest%\\%src%"
:fail
echo Install failed. Close the DAW; run as administrator if the destination needs permission.
echo No existing plug-in was deliberately deleted. If present, a backup is at "%backup%".
pause
exit /b 1
'''
    return "installera.bat",script.replace("\n","\r\n"),0o100644
if __name__=='__main__':
 if sys.argv[1]=='native':native(sys.argv[3])
 elif sys.argv[1]=='combine':combine()
 else:raise SystemExit('native|combine')
