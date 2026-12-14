# writes src/sprite_data.h from every png in assets/
# run from anywhere: python tools/embed_sprites.py
import os
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
names = sorted(f[:-4] for f in os.listdir(os.path.join(root, "assets")) if f.endswith(".png"))
out = ["#pragma once", "// game sprites (png files from assets/, embedded so the exe needs no files)", ""]
for name in names:
    data = open(os.path.join(root, "assets", name + ".png"), "rb").read()
    out.append("static const unsigned char sprite_%s[] = {" % name)
    for i in range(0, len(data), 24):
        out.append(", ".join(str(b) for b in data[i:i + 24]) + ",")
    out.append("};")
out.append("")
out.append("struct SpriteFile { const char* name; const unsigned char* data; int size; };")
out.append("static const SpriteFile spriteFiles[] = {")
for name in names:
    out.append('    {"%s", sprite_%s, (int)sizeof(sprite_%s)},' % (name, name, name))
out.append("};")
out.append("static const int spriteFileCount = %d;" % len(names))
open(os.path.join(root, "src", "sprite_data.h"), "w", newline="\n").write("\n".join(out) + "\n")
print(len(names), "sprites")
