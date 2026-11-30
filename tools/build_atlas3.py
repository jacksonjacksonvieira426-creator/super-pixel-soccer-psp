#!/usr/bin/env python3
"""Gera gfx/atlas3.png (jogadores genericos novos, camisas recoloridas por time)
e src/frames3.h. Uso: python3 tools/build_atlas3.py <pasta_jpg> <raiz_do_repo>"""
import sys, os
import numpy as np
from PIL import Image
from scipy import ndimage as ndi
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from extract_players import load, split_players, SRC, CELL, TARGET_H

# time novo: (camisa, calcao, meiao). None = mantem branco original
PALETTES = [
    ((250, 200, 40), (25, 40, 110), (250, 200, 40)),     # ESTRELAS
    ((225, 50, 140), (25, 25, 32), (225, 50, 140)),      # PANTERAS
    ((28, 48, 130), None, (28, 48, 130)),                # TORMENTA
    ((130, 205, 40), (25, 25, 32), (130, 205, 40)),      # CAIMANS
    (None, (200, 30, 40), None),                         # TOUROS
    ((150, 205, 245), None, (150, 205, 245)),            # POLARES
]
SHIRT_END, SHORTS_END = 462, 548     # limites (y da imagem original) camisa / calcao / meiao
NECK_Y = 320

def faces():
    """Devolve 12 rostos: lista de dicts {idle:(rgb,a), run:(rgb,a)} em janelas 640x640 alinhadas pelos pes."""
    out = []
    for s in 'AB':
        per = {}
        for pose in ('idle', 'run'):
            rgb, a, bg = load(os.path.join(SRCDIR, SRC[(s, pose)]))
            lab, boxes = split_players(a)
            lst = []
            for (x0, x1, y0, y1, k) in boxes:
                comp = ndi.binary_dilation(lab == k, iterations=3) & (a > 0)
                al = np.where(comp, a, 0.0)
                m = al > 0.01
                cx = (np.where(m)[1] * al[m]).sum() / al[m].sum()      # centroide x ponderado
                lst.append((rgb, al, cx, y1))
            per[pose] = lst
        for i in range(6):
            out.append({'idle': per['idle'][i], 'run': per['run'][i], 'name': f'{s}{i+1}'})
    return out

def clean_numbers(rgb, al):
    """Apaga os numeros pretos do calcao (componentes escuros pequenos e internos)."""
    lum = rgb @ np.array([0.299, 0.587, 0.114])
    dark = (lum < 105) & (al > 0.7)
    lab, n = ndi.label(dark)
    ys_abs = np.arange(rgb.shape[0])[:, None]
    solid = ndi.binary_erosion(al > 0.5, iterations=6)
    for k in range(1, n + 1):
        m = lab == k
        area = int(m.sum())
        if area > 2600 or area < 30: continue
        yy, xx = np.where(m)
        cy = yy.mean()
        if not (SHIRT_END + 6 < cy < SHORTS_END - 4): continue
        if not solid[m].all(): continue
        ring = ndi.binary_dilation(m, iterations=9) & ~ndi.binary_dilation(m, iterations=5) & (lum > 170)
        if ring.sum() < 20: continue
        fill = np.median(rgb[ring], axis=0)
        rgb[ndi.binary_dilation(m, iterations=5)] = fill
    return rgb

def recolor(rgb, al, pal):
    rgb = rgb.copy()
    mx, mn = rgb.max(2), rgb.min(2)
    lum = rgb @ np.array([0.299, 0.587, 0.114])
    sat = (mx - mn) / np.maximum(mx, 1)
    ys = np.arange(rgb.shape[0])[:, None] * np.ones((1, rgb.shape[1]))
    white = (al > 0.5) & (sat < 0.17) & (lum > 70) & (ys >= NECK_Y)
    lab, n = ndi.label(white)
    ref = np.percentile(lum[white], 92) if white.any() else 235.0
    for k in range(1, n + 1):
        m = lab == k
        if m.sum() < 60: continue
        cy = np.where(m)[0].mean()
        part = 0 if cy < SHIRT_END else (1 if cy < SHORTS_END else 2)
        col = pal[part]
        if col is None: continue
        s = np.clip(lum[m] / ref, 0, 1.08)
        s = np.clip(1 - (1 - s) * 1.45, 0.30, 1.08)
        rgb[m] = np.clip(np.array(col, np.float32)[None, :] * s[:, None], 0, 255)
    return rgb

def to_cell(rgb, al, cx, feet_y, scale):
    """Reduz para 40x40 com media de area (premultiplicado), pes na linha 38."""
    PAD = 700
    pre = np.dstack([rgb * al[..., None], al * 255.0]).astype(np.float32)
    pre = np.pad(pre, ((PAD, PAD), (PAD, PAD), (0, 0)))
    box_w = CELL / scale
    x0 = cx - box_w / 2.0 + PAD
    y1 = (feet_y + 1) + 1.0 / scale + PAD      # linha 39 e a base da celula
    y0 = y1 - CELL / scale
    box = (float(x0), float(y0), float(x0 + box_w), float(y1))
    chans = [np.array(Image.fromarray(pre[..., c], mode='F').resize((CELL, CELL), Image.BOX, box=box)) for c in range(4)]
    a = np.clip(chans[3] / 255.0, 0, 1)
    rgbo = np.stack(chans[:3], -1) / np.maximum(a[..., None] * 255.0, 1e-3) * 255.0
    a2 = np.clip((a - 0.30) / 0.45, 0, 1)      # alfa mais firme (visual de pixel art)
    out = np.zeros((CELL, CELL, 4), np.uint8)
    out[..., :3] = np.clip(rgbo, 0, 255).astype(np.uint8)
    out[..., 3] = (a2 * 255).astype(np.uint8)
    out[..., :3][a2 < 0.01] = 0
    return out

def outline(cell):
    """Escurece de leve os pixels de borda para dar leitura no campo."""
    a = cell[..., 3] > 128
    er = ndi.binary_erosion(a, structure=np.ones((3, 3)), border_value=0)
    edge = a & ~er
    c = cell.copy()
    c[..., :3][edge] = (c[..., :3][edge] * 0.62).astype(np.uint8)
    return c

if __name__ == '__main__':
    SRCDIR, ROOT = sys.argv[1], sys.argv[2]
    fs = faces()
    top = min(f['idle'][3] for f in fs)
    scale = None
    # escala unica: o mais alto (cabelo ate chuteira) vira TARGET_H pixels
    heights = []
    for f in fs:
        rgb, al, cx, fy = f['idle']
        ys = np.where((al > 0.3).any(1))[0]
        heights.append(fy - ys.min() + 1)
    scale = TARGET_H / max(heights)
    print('escala', scale, 'altura max', max(heights))
    NT, NF = len(PALETTES), 5
    cols, rows = 12, (NT * NF * 2 + 11) // 12
    atlas = np.zeros((rows * CELL, cols * CELL, 4), np.uint8)
    kitcells = []
    cell_i = 0
    team_faces = []
    for t, pal in enumerate(PALETTES):
        idxs = [(t * NF + j) % 12 for j in range(NF)]
        team_faces.append(idxs)
        for fi in idxs:
            f = fs[fi]
            pair = []
            for pose in ('idle', 'run'):
                rgb, al, cx, fy = f[pose]
                rgb2 = clean_numbers(rgb.copy(), al)
                rgb2 = recolor(rgb2, al, pal)
                cell = outline(to_cell(rgb2, al, cx, fy, scale))
                r, c = divmod(cell_i, cols); cell_i += 1
                atlas[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL] = cell
                pair.append((c * CELL, r * CELL))
            kitcells.append(pair)
    Image.fromarray(atlas, 'RGBA').save(os.path.join(ROOT, 'gfx', 'atlas3.png'), optimize=True)
    print('atlas3', atlas.shape, 'kits', len(kitcells), 'rostos por time', team_faces)
    with open(os.path.join(ROOT, 'src', 'frames3.h'), 'w') as fh:
        fh.write('/* gerado por tools/build_atlas3.py: jogadores genericos novos (atlas3.png), [parado, corrida] */\n')
        fh.write('#ifndef FRAMES3_H\n#define FRAMES3_H\n')
        fh.write('#define N_NEWKITS %d\n' % len(kitcells))
        fh.write('static const short KFR3[N_NEWKITS][2][2] = {\n')
        for pair in kitcells:
            fh.write('  {{%d,%d}, {%d,%d}},\n' % (pair[0][0], pair[0][1], pair[1][0], pair[1][1]))
        fh.write('};\n#endif\n')
