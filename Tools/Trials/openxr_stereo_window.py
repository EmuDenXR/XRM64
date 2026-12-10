"""Isolated OpenXR source-camera stereo window; no saved configuration changes."""
from pathlib import Path
import argparse,hashlib,os,subprocess
EXPECTED_HOST='1fc202d9e52202ea096948578e1670293bfa5c018aec352287fded66813beeae'
EXPECTED_GFX='7cd6a1c3c1acd68e5dd807cd38fcbda46e1f7e5792b753fdc422655e0f18c060'
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 parser=argparse.ArgumentParser()
 parser.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
 parser.add_argument('--depth',type=float,default=2.0,help='Stereo depth0(flat)..6; default2')
 parser.add_argument('--dry-run',action='store_true')
 options=parser.parse_args()
 if not 0<=options.depth<=6:parser.error('--depth must be between0 and6')
 root=options.root.resolve();binary=root/'Bin/Release';host=binary/'RMG.exe';gfx=binary/'Plugin/GFX/mupen64plus-video-GLideN64.dll'
 if sha(host)!=EXPECTED_HOST or sha(gfx)!=EXPECTED_GFX:raise RuntimeError('Stereo-window build mismatch; no emulator or files changed')
 launcher=root/'RUN-RSP-COMPAT-VR-CHECK.cmd'
 if not launcher.is_file():raise RuntimeError('Normal play launcher missing')
 environment=os.environ.copy();environment['RMG_XR_OPENXR_STEREO_WINDOW']='1';environment['RMG_XR_OPENXR_WINDOW_DEPTH']=str(options.depth)
 command=['cmd.exe','/d','/c',str(launcher),'--source-frame-complete','--play']
 if options.dry_run:command.append('--dry-run')
 print(f'OpenXR stereo window1.17H: depth{options.depth:g}; World controls place/rotate/resize the whole window; source game camera retained.',flush=True)
 print('Saved settings untouched. Close, then use the normal play launcher to return to open VR.',flush=True)
 subprocess.run(command,cwd=root,env=environment,check=True)
if __name__=='__main__':main()
