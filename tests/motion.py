"""How much the tree twitches in a breeze: pixels that change and are back as they were within 0.4 s.
   python tests/motion.py out/shots"""
import sys
from PIL import Image
def rd(i): return Image.open(f"{sys.argv[1]}/mo{i:03d}.png").convert("RGB").crop((136, 82, 240, 156)).resize((52, 37), Image.NEAREST).tobytes()
f = [rd(i) for i in range(160)]
n = len(f[0]) // 3
g = [[f[i][3 * p:3 * p + 3] for i in range(160)] for p in range(n)]
ch = back = 0
for p in g:
    at = [i for i in range(1, 160) if p[i] != p[i - 1]]
    ch += len(at)
    back += sum(1 for a in at if p[a - 1] in p[a + 1:a + 17])
print(f"4 s: {ch} pixel changes, {back} of them undone within 0.4 s")
