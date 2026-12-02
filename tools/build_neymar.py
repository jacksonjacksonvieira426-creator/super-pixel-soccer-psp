#!/usr/bin/env python3
"""Gera gfx/atlas4.png (extras do Neymar, celulas 48x48) e src/frames4.h.
Uso: python3 tools/build_neymar.py <pasta_das_imagens> <raiz_do_repo>
 175415.jpg = reacoes (parado, cansaco)   181107.png = 4 quadros de embaixadinha   181108.png = 5 quadros"""
import sys, os
import numpy as np
from PIL import Image
from scipy import ndimage as ndi
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from extract_players import load
CELL = 48
HEIGHT = 31          # altura do Neymar parado, em pixels
# (arquivo, x0, x1, y0, y1) regioes de cada quadro; y0 corta rotulos de cima, y1 rotulos de baixo
R = '175415.jpg'; A = '181107.png'; B = '181108.png'
FRAMES = [
    ('stand',  R, 40, 215, 70, 410), ('panting', R, 150, 360, 430, 722), ('exhausted', R, 500, 690, 430, 722),
    ('worn1',  R, 820, 1000, 410, 722), ('worn2', R, 1120, 1300, 410, 722),
    ('sk0', A, 40, 340, 100, 690), ('sk1', B, 40, 290, 120, 640), ('sk2', A, 380, 680, 100, 690), ('sk3', B, 560, 830, 120, 640),
    ('sk4', A, 700, 1010, 40, 690), ('sk5', B, 830, 1090, 60, 640), ('sk6', B, 1100, 1370, 120, 640), ('sk7', B, 285, 560, 120, 640),
    ('sk8', A, 1040, 1370, 100, 690),
]

def frame(src, x0, x1, y0, y1, cache={}):
    if src not in cache: cache[src] = load(os.path.join(SRC, src))
    rgb, a, bg = cache[src]
    sub = np.zeros_like(a); sub[y0:y1, x0:x1] = a[y0:y1, x0:x1]
    lab, n = ndi.label(sub > 0.35)
    if n == 0: raise SystemExit('quadro vazio ' + src)
    sizes = ndi.sum(sub > 0.35, lab, range(1, n + 1))
    big = int(np.argmax(sizes)) + 1
    keep = np.zeros_like(sub, bool)
    ys, xs = np.where(lab == big); body = (xs.min(), xs.max(), ys.min(), ys.max())
    for k in range(1, n + 1):
        if sizes[k - 1] >= 700: keep |= (lab == k)          # personagem e bola; letras e respingos ficam de fora
    keep = ndi.binary_dilation(keep, iterations=3) & (sub > 0)
    al = np.where(keep, sub, 0.0)
    return rgb, al, body

def to_cell(rgb, al, cx, feet, scale):
    PAD = 600
    pre = np.dstack([rgb * al[..., None], al * 255.0]).astype(np.float32)
    pre = np.pad(pre, ((PAD, PAD), (PAD, PAD), (0, 0)))
    bw = CELL / scale
    x0 = cx - bw / 2 + PAD; y1 = (feet + 1) + 1.0 / scale + PAD; y0 = y1 - CELL / scale
    box = (float(x0), float(y0), float(x0 + bw), float(y1))
    ch = [np.array(Image.fromarray(pre[..., c], mode='F').resize((CELL, CELL), Image.BOX, box=box)) for c in range(4)]
    a = np.clip(ch[3] / 255.0, 0, 1)
    rgbo = np.stack(ch[:3], -1) / np.maximum(a[..., None] * 255.0, 1e-3) * 255.0
    a2 = np.clip((a - 0.30) / 0.45, 0, 1)
    out = np.zeros((CELL, CELL, 4), np.uint8)
    out[..., :3] = np.clip(rgbo, 0, 255).astype(np.uint8); out[..., 3] = (a2 * 255).astype(np.uint8)
    out[..., :3][a2 < 0.01] = 0
    edge = (a2 > 0.5) & ~ndi.binary_erosion(a2 > 0.5, structure=np.ones((3, 3)), border_value=0)
    out[..., :3][edge] = (out[..., :3][edge] * 0.62).astype(np.uint8)
    return out

if __name__ == '__main__':
    SRC, ROOT = sys.argv[1], sys.argv[2]
    # escala: o Neymar parado (quadro 'stand') mede HEIGHT pixels; cada imagem tem sua escala (o quadro 'sk0'/'sk2' parte do mesmo tamanho)
    scales = {}
    for name, f, x0, x1, y0, y1 in FRAMES:
        if name in ('stand', 'sk0', 'sk1'):
            rgb, al, body = frame(f, x0, x1, y0, y1)
            h = body[3] - body[2] + 1
            scales[f] = HEIGHT / h if name != 'sk1' else scales.get(f, HEIGHT / h)
    # a imagem 181108 nao tem quadro parado: usa a mesma escala da 181107 (mesma proporcao de desenho)
    scales[B] = scales[A]
    cols = 7; rows = (len(FRAMES) + cols - 1) // cols
    atlas = np.zeros((rows * CELL, cols * CELL, 4), np.uint8)
    pos = []
    for i, (name, f, x0, x1, y0, y1) in enumerate(FRAMES):
        rgb, al, body = frame(f, x0, x1, y0, y1)
        cx = (body[0] + body[1]) / 2.0
        cell = to_cell(rgb, al, cx, body[3], scales[f])
        r, c = divmod(i, cols)
        atlas[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL] = cell
        pos.append((c * CELL, r * CELL))
    Image.fromarray(atlas, 'RGBA').save(os.path.join(ROOT, 'gfx', 'atlas4.png'), optimize=True)
    with open(os.path.join(ROOT, 'src', 'frames4.h'), 'w') as fh:
        fh.write('/* gerado por tools/build_neymar.py: extras do Neymar (atlas4.png, celulas de 48 px) */\n#ifndef FRAMES4_H\n#define FRAMES4_H\n#define NEY_CELL %d\n' % CELL)
        fh.write('enum { NF_STAND, NF_PANT, NF_EXH, NF_WORN1, NF_WORN2, NF_SK0, NF_SK1, NF_SK2, NF_SK3, NF_SK4, NF_SK5, NF_SK6, NF_SK7, NF_SK8, NF_COUNT };\n#define NF_SKILL_FRAMES 9\n')
        fh.write('static const short NEYX[NF_COUNT][2] = {\n' + ''.join('  {%d,%d},\n' % p for p in pos) + '};\n#endif\n')
    print('atlas4', atlas.shape, len(pos), 'quadros; escalas', {k: round(v, 4) for k, v in scales.items()})
