from pathlib import Path
import shutil
root=Path(__file__).resolve().parents[1]/"Firmware"/"SouthernCross"
target=root/"WifiPrivate.h"
if target.exists(): print("Existing local configuration preserved / Configuration locale conservée")
else: shutil.copyfile(root/"WifiPrivate.example.h",target); print("Edit locally / Modifier localement:",target)
