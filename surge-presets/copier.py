# Copie les presets Surge choisis (liste.tsv) dans un dossier « Presets Surge ».
# python copier.py <libs/surge/resources/data> <liste.tsv> <dossier>
import os, shutil, sys
src, lst, dest = sys.argv[1:4]
os.makedirs(dest, exist_ok=True)
shutil.copyfile(lst, os.path.join(dest, "liste.tsv"))
n = 0
for line in open(lst, encoding="utf-8"):
    line = line.rstrip("\r\n")
    if line.startswith("#") or not line.strip():
        continue
    f = line.split("\t")
    if len(f) < 4:
        continue
    out = os.path.join(dest, f[3])
    os.makedirs(os.path.dirname(out), exist_ok=True)
    shutil.copyfile(os.path.join(src, f[3]), out)
    n += 1
print("Presets Surge copies :", n)
