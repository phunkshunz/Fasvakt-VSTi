#!/usr/bin/env python3
"""FASVAKT final format split; only repack verified native binaries, never patch them."""
import copy, hashlib, io, json, os, pathlib, plistlib, re, stat, sys, zipfile
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.utils import ImageReader
from reportlab.pdfgen import canvas
from PIL import Image

VERSION = "1.4.0"
NAME = "FASVAKT"
VENDOR = "Phunkshunz Audio"
IN = pathlib.Path("downloaded")
OUT = pathlib.Path("final")
OUT.mkdir(exist_ok=True)
PANEL = pathlib.Path("panel/FASVAKT-native-EN-960x728.png")
LOGO = pathlib.Path("logo.png")
assert PANEL.is_file() and LOGO.is_file(), "Missing genuine panel or official brand logo"
Image.open(PANEL).verify()
Image.open(LOGO).verify()
FORMATS={"OSX":{"VST3":".vst3","CLAP":".clap","AU":".component"},
         "WIN":{"VST3":".vst3","CLAP":".clap"},
         "LINUX":{"VST3":".vst3","CLAP":".clap"}}
EXPECTED_CIDS = {"ABCDEF019182FAEB50686E6B4673766B", "ABCDEF011234ABCD50686E6B4673766B", "ABCDEF01C0DEF00D50686E6B4673766B"}
sha=lambda b:hashlib.sha256(b).hexdigest()
summary=[]
manual_path=OUT/f"{NAME}_{VERSION}_USER_MANUAL.pdf"

def wrap(c, text, x, y, w=480, size=10.4, leading=15.5):
    c.setFont("Helvetica",size); c.setFillColor(colors.HexColor("#2b3234"))
    for paragraph in text.split("\n"):
        line=""
        for word in paragraph.split():
            test=(line+" "+word).strip()
            if line and c.stringWidth(test,"Helvetica",size)>w:
                c.drawString(x,y,line);y-=leading;line=word
            else:line=test
        if line:c.drawString(x,y,line);y-=leading
        y-=5
    return y
def head(c, n, title, kicker="MASKINHALLEN  /  PHASE TOOL"):
    w,h=A4
    c.setFillColor(colors.HexColor("#f8f6f0"));c.rect(0,0,w,h,stroke=0,fill=1)
    c.drawImage(str(LOGO),40,h-103,width=160,height=50,mask="auto",preserveAspectRatio=True)
    c.setFillColor(colors.HexColor("#2f7288"));c.rect(40,h-122,w-80,3,stroke=0,fill=1)
    c.setFont("Helvetica-Bold",9);c.setFillColor(colors.HexColor("#596060"));c.drawString(40,h-148,kicker)
    c.setFont("Helvetica-Bold",28);c.setFillColor(colors.HexColor("#252b2d"));c.drawString(40,h-181,title)
    c.setFont("Helvetica",9);c.setFillColor(colors.HexColor("#596060"));c.drawString(40,26,f"FASVAKT {VERSION}  |  {VENDOR}   •   phunkshunzaudio.se");c.drawRightString(w-40,26,str(n))
    return h-220
def sec(c,y,title,body):
    c.setFillColor(colors.HexColor("#2f7288"));c.setFont("Helvetica-Bold",13);c.drawString(40,y,title)
    return wrap(c,body,40,y-19)-10
c=canvas.Canvas(str(manual_path),pagesize=A4)
c.setTitle(f"FASVAKT {VERSION} — English user manual")
c.setAuthor(VENDOR)
y=head(c,1,"FASVAKT — Quick start")
y=sec(c,y,"A low-band phase tool","FASVAKT helps a kick and bass interact coherently. It measures matched reference audio and cautiously delays or changes the polarity of the bass low band. This is an audio effect, not a synth. It does not claim to solve every changing note or mix.")
y=sec(c,y,"1  Install","Choose the ZIP for your OS and format. Extract the whole folder, close your DAW, then run its installer or copy the named plug-in into the folder in README.txt. Mac: Intel and Apple Silicon, macOS 11+, ad-hoc signed, not notarized. Windows and Linux: x64. Existing valid full-version licence required.")
y=sec(c,y,"2  Direct sidechain (recommended fallback)","Insert FASVAKT on the bass track. Select SIDECHAIN and feed the kick into its DAW sidechain input. Start playback. The reference audio is never mixed into the effect output.")
y=sec(c,y,"3  Paired mode","Insert one instance on the kick and select KICK REF, then another on the bass and select BASS ALIGN. Match GROUP (01–08). The kick instance is exact dry. Both must expose the same DAW sample-position clock and sample rate. Pairing is local only; if the host or sandbox prevents matching, use direct sidechain.")
y=sec(c,y,"4  Learn and compare","Start with moderate ALIGN and AUTO polarity; give LEARN time to collect consistent evidence. Check before/after, correlation and confidence. Use HOLD to retain a useful correction. A/B compares exact dry and corrected signal; listen level-matched.")
assert y>45
c.showPage()
y=head(c,2,"The working panel")
im=Image.open(PANEL);iw,ih=im.size
w=515;hh=min(w*ih/iw,315);w=hh*iw/ih
c.drawImage(str(PANEL),(A4[0]-w)/2,y-hh,width=w,height=hh,mask="auto");y-=hh+20
c.setFillColor(colors.HexColor("#596060"));c.setFont("Helvetica-Oblique",9);c.drawString(40,y,"Actual native paired-instance editor: measured diagnostic tones, not an illustrative graphic.")
y-=30
y=sec(c,y,"What the graph shows","The traces are actual filtered kick + bass before and after the correction, with a shared display scale. The meters compare measured low-band sums before output trim. CORR is the input correlation. Confidence is a normalized evidence score, not a probability. A gain in the sum does not guarantee a better mix.")
y=sec(c,y,"Role and band","Select KICK REF, BASS ALIGN or SIDECHAIN. SUB, BASS and WIDE monitor nominal 90, 160 or 300 Hz low-band ranges. The correction low-pass transition is broader than its analysis cutoff; higher frequencies retain the original dry complement.")
assert y>45
c.showPage()
y=head(c,3,"Controls and safety")
y=sec(c,y,"ALIGN / polarity","ALIGN blends the low-band correction, not the kick. At zero the entire output is exact dry, including output trim. AUTO needs strong and sustained positive alignment evidence and rejects large changes in bass self-level. NORM and FLIP explicitly select low-band polarity. Ambiguous or unrelated signals remain uncorrected; a previously learned automatic shift releases if evidence disappears.")
y=sec(c,y,"Learn / Hold / Reset / A/B","LEARN resets automatic history and starts analysis. HOLD freezes an accepted shift and polarity, including saved project recall; RESET clears the learned correction. A/B toggles exact dry vs corrected without discarding the learned setting. Compare at the same perceived level.")
y=sec(c,y,"Five fine controls","MONO independently narrows the stereo low band; zero disables it. MAX SHIFT bounds positive delay (up to 15 ms), including OFFSET. OFFSET is a manual positive delay. RESPONSE averages evidence over 0.3–5 seconds. OUTPUT is independent trim in corrected mode. AUDITION LOW BAND listens only to the corrected channel's low band, not the reference kick.")
y=sec(c,y,"Timing and latency","There is no full-band delay, lookahead or advertised processing latency. Only the corrected low-frequency branch receives a causal positive delay. Pairing reads matched earlier sample timestamps through analysis history (typically 120 ms) without delaying the audible signal. Host bypass is dry. Offline render or unsupported clock can make pairing unavailable; use direct sidechain.")
assert y>45
c.showPage()
y=head(c,4,"Workflow and help")
y=sec(c,y,"Use conservative correction","Start with a fixed, repeating kick and bass, narrow the band and keep MAX SHIFT short. Let the analysis settle. Some phase differences cannot be safely repaired with positive delay and low-band polarity alone: the tool intentionally leaves weak or marginal cases alone.")
y=sec(c,y,"Presets","Twelve utility recipes retain familiar names and order. The category arrows stay within the selected band. Polarity First allows no delay, and Mono Check uses a fixed normal-polarity zero-delay mono path. Preset changes keep role, group and output trim. Existing licence and project parameter identifiers are unchanged.")
y=sec(c,y,"Troubleshooting","GROUP BUSY: choose a different group or remove the extra KICK REF in that group. NO CLOCK or WAITING: play the transport, match sample rates and groups, and verify host routing. Pair links must only be shared between intended tracks in the same project; use a different group for other instances. If unavailable, use SIDECHAIN.")
y=sec(c,y,"Scope of verification","Native factory/descriptor, DSP diagnostics, actual host-buffer tests, cross-process reference, GUI and package checks are performed; they do not prove improvement on every track or replace listening. The Mac build has an ad-hoc signature, not notarization. Installers preserve existing same-format plugins as backups. Product support: phunkshunzaudio.se.")
assert y>45
c.showPage();c.save()

def installer(osname,plug,ext,fmt):
    if osname=="OSX":
        sub={"VST3":"VST3","CLAP":"CLAP","AU":"Components"}[fmt]
        script=f'''#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
src="{plug}"
[ -d "$src" ] || {{ echo "Missing $src"; exit 1; }}
dest="$HOME/Library/Audio/Plug-Ins/{sub}"
backup="$HOME/Library/Application Support/Phunkshunz Audio/Plugin Backups/FASVAKT-$(date +%Y%m%d-%H%M%S)-$$"
mkdir -p "$dest"
temp="$(mktemp -d "$dest/.FASVAKT-install.XXXXXX")"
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
backup="$HOME/.local/share/Phunkshunz Audio/Plugin Backups/FASVAKT-$(date +%Y%m%d-%H%M%S)-$$"
mkdir -p "$dest"
temp="$(mktemp -d "$dest/.FASVAKT-install.XXXXXX")"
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
set "backup=%LOCALAPPDATA%\\Phunkshunz Audio\\Plugin Backups\\FASVAKT-%RANDOM%-%RANDOM%"
set "stage=%dest%\\.FASVAKT-install-%RANDOM%-%RANDOM%"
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

def info(z, name, data, mode=0o100644):
    i=zipfile.ZipInfo(name);i.create_system=3;i.external_attr=mode<<16;i.compress_type=zipfile.ZIP_DEFLATED
    z.writestr(i,data)
for osname,fmts in FORMATS.items():
    srcpath=IN/f"{NAME}_{osname}_{VERSION}.zip"
    with zipfile.ZipFile(srcpath) as source:
        assert source.testzip() is None
        roots={p.split("/")[0] for p in source.namelist()}
        assert len(roots)==1,roots
        root=roots.pop()
        for fmt,ext in fmts.items():
            plug=f"{NAME}{ext}"
            full=root+"/"+plug
            picked=[i for i in source.infolist() if i.filename==full or i.filename.startswith(full+"/")]
            assert picked, (osname,fmt)
            data=[(i,source.read(i)) for i in picked]
            if fmt=="VST3":
                module=next(d.decode("utf-8") for i,d in data if i.filename.endswith("/moduleinfo.json"))
                assert set(re.findall(r'"CID"\s*:\s*"([A-F0-9]+)"',module))==EXPECTED_CIDS
                assert set(re.findall(r'"Vendor"\s*:\s*"([^"]+)"',module))=={VENDOR}
                assert set(re.findall(r'"Version"\s*:\s*"([^"]+)"',module))=={VERSION}
            if osname=="OSX":
                plist=plistlib.loads(next(d for i,d in data if i.filename.endswith("/Info.plist")))
                assert plist["CFBundleIdentifier"]=="com.phunkshunz.fasvakt" and plist["CFBundleShortVersionString"]==VERSION
                if fmt=="AU":
                    au=plist["AudioComponents"][0]
                    assert au["manufacturer"]=="Phnk" and au["subtype"]=="Fsvk" and au["name"]==VENDOR+": FASVAKT",au
                payload=next(d for i,d in data if "/Contents/MacOS/" in i.filename and not i.is_dir())
            elif fmt=="VST3":
                payload=next(d for i,d in data if i.filename.endswith(".so" if osname=="LINUX" else ".vst3") and not i.is_dir())
            else:
                payload=next(d for i,d in data if i.filename==full)
            if fmt=="CLAP":
                assert b"com.phunkshunz.fasvakt" in payload and VENDOR.encode() in payload
            folder=f"{NAME}_{osname}_{fmt}_{VERSION}"
            p=OUT/f"{folder}.zip"
            installer_name, script, mode=installer(osname,plug,ext,fmt)
            location={"OSX":"~/Library/Audio/Plug-Ins/"+{"VST3":"VST3","CLAP":"CLAP","AU":"Components"}[fmt],
                      "WIN":"C:\\Program Files\\Common Files\\"+fmt,
                      "LINUX":"~/."+fmt.lower()}[osname]
            readme=f"""{NAME} {VERSION} | {VENDOR}
{osname} / {fmt}
Close your DAW and extract the entire folder.
Run {installer_name} (Windows: administrator only if needed; macOS/Linux: terminal may be used).
Or copy only {plug} to: {location}
Restart your DAW or rescan plug-ins. Use your existing authorized license key if prompted.
Mac builds: universal Intel/Apple Silicon, macOS 11+, ad-hoc signed, not notarized.
Windows/Linux builds: x64. Install only the formats you need.
Do not globally disable operating-system security checks.
Read the included English manual. Product support: https://phunkshunzaudio.se
"""
            with zipfile.ZipFile(p,"w",compression=zipfile.ZIP_DEFLATED,compresslevel=6) as out:
                for i,d in data:
                    new=copy.copy(i);new.filename=folder+i.filename[len(root):]
                    out.writestr(new,d)
                info(out,f"{folder}/{installer_name}",script.encode(),mode)
                info(out,f"{folder}/README.txt",readme.encode())
                info(out,f"{folder}/FASVAKT_USER_MANUAL.pdf",manual_path.read_bytes())
            with zipfile.ZipFile(p) as out:
                assert out.testzip() is None
                assert {x.split("/")[0] for x in out.namelist()}=={folder}
                for i,d in data:
                    assert out.read(folder+i.filename[len(root):])==d
                assert not any(n.lower().endswith(".zip") for n in out.namelist())
            assert p.stat().st_size<=95_000_000
            summary.append({"file":p.name,"size":p.stat().st_size,"sha256":sha(p.read_bytes()),"plugin_payload_sha256":sha(payload),"source_native_zip_sha256":sha(srcpath.read_bytes()),"format":fmt,"os":osname})
assert len(summary)==7
(OUT/"QA_PACKAGE.json").write_text(json.dumps({"version":VERSION,"vendor":VENDOR,"source":"native CI artifacts from same commit","ui":"native editor snapshot","limits":"No real DAW listening or notarization claimed","verified":{"VST3_CIDs":sorted(EXPECTED_CIDS),"AU":"Phnk/Fsvk","CLAP_ID":"com.phunkshunz.fasvakt","ZIP_CRC":True,"plugin_bytes_unchanged":True},"files":summary},indent=2))
title="FASVAKT — low-band phase alignment"
description="A dedicated phase tool for kick and bass. Choose direct sidechain or pair KICK REF and BASS ALIGN instances in a matched group. Real before and after low-band sums, correlation, confidence, bounded positive delay, low-band polarity, mono, learn/hold and exact-dry A/B. It leaves uncertain or ambiguous audio uncorrected, and never mixes the reference track into the output. Twelve utility presets, scalable Swedish and English editor."
web=f"""# {title}\n\n{description}\n\n## Compatibility\nmacOS universal Intel / Apple Silicon (VST3, CLAP, AU), Windows x64 (VST3, CLAP), Linux x64 (VST3, CLAP). Mac version is ad-hoc signed, not notarized. Existing valid FASVAKT licence required for full version.\n\n## Version {VERSION}\nDedicated phase tool rebuilt with paired reference and conservative low-band correction; existing parameter identities, licence and plugin codes preserved. Native build and package validation completed; physical DAW listening remains separate.\n"""
payhip=f"""{title}\n\n{description}\n\nVersion {VERSION}\nSeven independent OS/format ZIPs. Extract the entire folder and follow its README and English manual. Existing purchase licence required. No keys are included.\nMac Intel/Apple Silicon, macOS 11+, ad-hoc signed, not notarized. Windows/Linux x64.\n"""
with zipfile.ZipFile(OUT/f"{NAME}_{VERSION}_ALL_FORMATS.zip","w",zipfile.ZIP_STORED) as allz:
    for s in summary: allz.write(OUT/s["file"],s["file"])
    allz.write(manual_path,manual_path.name)
    allz.write(OUT/"QA_PACKAGE.json","QA_PACKAGE.json")
    photos=sorted(PANEL.parent.glob("FASVAKT-native-*.png"))
    assert len(photos)==6
    for photo in photos:
        Image.open(photo).verify()
        allz.write(photo,"PAYHIP/"+photo.name)
        allz.write(photo,"WEBB/"+photo.name)
    allz.writestr("PAYHIP/PRODUCT_DESCRIPTION.txt",payhip.encode())
    allz.writestr("WEBB/PRODUCT_DESCRIPTION.md",web.encode())
    allz.writestr("README.txt",("Owner bundle: seven independent customer packages, English manual and PAYHIP/WEBB materials.\nNo licence keys are included. Upload individual customer ZIPs to Payhip, not the owner bundle.\n"+VERSION+"\n").encode())
    allz.write(LOGO,"WEBB/PHUNKSHUNZ_AUDIO_LOGO.png")
with zipfile.ZipFile(OUT/f"{NAME}_{VERSION}_ALL_FORMATS.zip") as allz:
    assert allz.testzip() is None
    assert len([n for n in allz.namelist() if n.endswith(".zip")])==7
print(json.dumps(summary,indent=2))
