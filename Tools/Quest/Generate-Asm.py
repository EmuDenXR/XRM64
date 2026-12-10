"""Extract cross-compiled structure offsets using mupen64plus ASM_DEFINE records."""
from pathlib import Path
import re, sys
records = re.findall(rb'@ASM_DEFINE\s+(\w+)\s+(0x[0-9a-fA-F]+)', Path(sys.argv[1]).read_bytes())
if not records:
    raise SystemExit('No target ABI offset records in object')
out=Path(sys.argv[2]);out.parent.mkdir(parents=True,exist_ok=True)
out.write_text('/* Generated from Android ARM64 object, not host offsets. */\n'+''.join('#define '+a.decode()+' '+b.decode()+'\n' for a,b in records),encoding='utf-8')
print(f'Generated {len(records)} ARM64 offsets')
