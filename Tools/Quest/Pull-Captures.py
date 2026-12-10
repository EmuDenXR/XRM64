"""Binary-safe retrieval of app-generated diagnostics only (no ROM/saves)."""
from pathlib import Path
import subprocess, sys, tarfile, json
adb=(Path(__file__).resolve().parents[2] / 'Build/QuestToolchain/sdk/platform-tools/adb.exe')
out=Path(sys.argv[1]).resolve();out.mkdir(parents=True,exist_ok=True)
archive=out/'quest-captures.tar'
with archive.open('wb') as f:
    subprocess.run([str(adb),'exec-out','run-as','org.drm1986.xrmg64.quest','tar','-cf','-','files/captures'],stdout=f,check=True)
with tarfile.open(archive) as t:
    t.extractall(out,filter='data')
for p in sorted(out.rglob('frame.json')):
    print(p.parent.name,json.loads(p.read_text()))
