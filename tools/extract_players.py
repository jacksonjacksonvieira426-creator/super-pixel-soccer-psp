#!/usr/bin/env python3
"""Recorta os 12 jogadores genericos novos das 4 imagens (parado/corrida, 2 conjuntos)
e grava cada um como PNG RGBA 40x40 (pes na linha 38) em work/players/.
Uso: python3 tools/extract_players.py <pasta_das_jpg> <pasta_saida>"""
import sys, os
import numpy as np
from PIL import Image
from scipy import ndimage as ndi

SRC = {  # (conjunto, pose) -> arquivo
    ('A', 'idle'): '392670.jpg', ('A', 'run'): '392669.jpg',
    ('B', 'idle'): '392671.jpg', ('B', 'run'): '392672.jpg',
}
CELL = 40
TARGET_H = 32          # altura do sprite em pixels (cabelo ate a chuteira)
FEET_ROW = 38          # ultima linha ocupada, igual aos sprites antigos

def load(path):
    im = np.array(Image.open(path).convert('RGB')).astype(np.float32)
    h, w, _ = im.shape
    border = np.concatenate([im[:12].reshape(-1, 3), im[-12:].reshape(-1, 3), im[:, :12].reshape(-1, 3)])
    bg = np.median(border, axis=0)
    d = np.linalg.norm(im - bg, axis=2)
    a = np.clip((d - 16.0) / 34.0, 0, 1)
    r, g, b = im[..., 0], im[..., 1], im[..., 2]
    grass = ((g - b) > 4) & ((g - r) > 26)
    a[grass] = 0
    a[int(h * 0.88):, int(w * 0.9):] = 0          # marca d'agua no canto
    # remove cor do fundo misturada nas bordas
    aa = np.maximum(a, 0.15)[..., None]
    rgb = np.clip((im - (1 - a[..., None]) * bg) / aa, 0, 255)
    return rgb, a, bg

def split_players(a):
    mask = a > 0.35
    lab, n = ndi.label(mask)
    sizes = ndi.sum(mask, lab, range(1, n + 1))
    keep = [i + 1 for i, s in enumerate(sizes) if s > 4000]
    boxes = []
    for k in keep:
        ys, xs = np.where(lab == k)
        boxes.append((xs.min(), xs.max(), ys.min(), ys.max(), k))
    boxes.sort()
    return lab, boxes

if __name__ == '__main__':
    src, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    for (s, pose), fn in SRC.items():
        rgb, a, bg = load(os.path.join(src, fn))
        lab, boxes = split_players(a)
        print(s, pose, fn, 'componentes:', len(boxes), [(int(b[0]), int(b[1]), int(b[2]), int(b[3])) for b in boxes])
