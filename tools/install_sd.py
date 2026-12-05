from pathlib import Path
import argparse, shutil
p=argparse.ArgumentParser(description="Install Southern Cross SD resources / Installer les ressources SD")
p.add_argument("destination", help="SD root / racine SD, e.g. E:/")
p.add_argument("--overwrite", action="store_true", help="Replace existing files / remplacer les fichiers existants")
a=p.parse_args(); dst=Path(a.destination); src=Path(__file__).resolve().parents[1]/"SD_CARD"
if not dst.is_dir(): p.error("Destination must exist / Destination inexistante")
count=skip=0
for f in sorted(src.rglob("*")):
    if not f.is_file(): continue
    out=dst/f.relative_to(src)
    if out.exists() and not a.overwrite: skip+=1; continue
    out.parent.mkdir(parents=True,exist_ok=True); shutil.copy2(f,out); count+=1
print(f"Copied / copiés: {count}; skipped / ignorés: {skip}")
