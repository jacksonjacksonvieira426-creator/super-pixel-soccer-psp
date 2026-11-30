#!/usr/bin/env python3
"""Monta gfx/crests.png (8 colunas x 5 linhas, 32x32 cada) a partir de tools/crests_base_32.png:
slots 0-29 iguais, 30-35 = clubes novos (desenhados aqui), 36-37 = LENDAS e IMORTAIS (antes 30 e 31)."""
import sys, os, math
from PIL import Image, ImageDraw
ROOT = sys.argv[1]
base = Image.open(os.path.join(ROOT, 'tools', 'crests_base_32.png')).convert('RGBA')
out = Image.new('RGBA', (256, 160), (0, 0, 0, 0))
def slot(i): return ((i % 8) * 32, (i // 8) * 32)
def old(i): x, y = (i % 8) * 32, (i // 8) * 32; return base.crop((x, y, x + 32, y + 32))
for i in range(30): out.paste(old(i), slot(i))
out.paste(old(30), slot(36)); out.paste(old(31), slot(37))

BLACK = (12, 14, 24, 255)
def mask_shape(kind):
    m = Image.new('L', (32, 32), 0); d = ImageDraw.Draw(m)
    if kind == 'shield':   d.polygon([(3, 2), (28, 2), (28, 17), (16, 30), (3, 17)], fill=255)
    elif kind == 'circle': d.ellipse([2, 2, 29, 29], fill=255)
    elif kind == 'diamond': d.polygon([(16, 1), (30, 16), (16, 31), (2, 16)], fill=255)
    elif kind == 'pennant': d.polygon([(3, 2), (28, 2), (28, 22), (16, 30), (3, 22)], fill=255)
    return m
def star(d, cx, cy, r, col):
    pts = []
    for k in range(10):
        a = -math.pi / 2 + k * math.pi / 5; rr = r if k % 2 == 0 else r * 0.42
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    d.polygon(pts, fill=col)
def crest(kind, c1, c2, sym):
    shape = mask_shape(kind)
    art = Image.new('RGBA', (32, 32), c1); d = ImageDraw.Draw(art)
    sym(d, c1, c2)
    res = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); res.paste(art, (0, 0), shape)
    # contorno preto de 1 px
    px = res.load(); sp = shape.load(); o = res.copy(); op = o.load()
    for y in range(32):
        for x in range(32):
            if sp[x, y] == 0: continue
            edge = any(not (0 <= x + dx < 32 and 0 <= y + dy < 32) or sp[x + dx, y + dy] == 0 for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if edge: op[x, y] = BLACK
    return o
def s_star(d, c1, c2):
    d.rectangle([0, 0, 31, 8], fill=c2); star(d, 16, 17, 10, (250, 200, 40, 255))
def s_claw(d, c1, c2):
    for k in (-8, 0, 8): d.line([(8 + k, 4), (22 + k, 28)], fill=c2, width=3)
def s_wave(d, c1, c2):
    for yy in (9, 16, 23):
        pts = [(x, yy + (3 if (x // 4) % 2 else -3)) for x in range(2, 31, 4)]
        d.line(pts, fill=c2, width=2)
def s_teeth(d, c1, c2):
    d.rectangle([0, 11, 31, 20], fill=c2)
    for x in range(2, 31, 6): d.polygon([(x, 11), (x + 3, 17), (x + 6, 11)], fill=(240, 240, 240, 255)); d.polygon([(x, 20), (x + 3, 14), (x + 6, 20)], fill=(240, 240, 240, 255))
def s_horns(d, c1, c2):
    d.rectangle([0, 16, 31, 31], fill=c2)
    d.arc([4, 2, 16, 18], 180, 360, fill=BLACK, width=3); d.arc([16, 2, 28, 18], 180, 360, fill=BLACK, width=3)
    d.ellipse([12, 14, 20, 22], fill=BLACK)
def s_flake(d, c1, c2):
    for a in (0, 60, 120):
        r = math.radians(a); d.line([(16 - 11 * math.cos(r), 16 - 11 * math.sin(r)), (16 + 11 * math.cos(r), 16 + 11 * math.sin(r))], fill=(255, 255, 255, 255), width=2)
    d.ellipse([13, 13, 18, 18], fill=(255, 255, 255, 255))
new = [
    crest('shield',  (25, 40, 110, 255), (250, 200, 40, 255), s_star),     # ESTRELAS
    crest('diamond', (225, 50, 140, 255), (20, 20, 28, 255), s_claw),      # PANTERAS
    crest('circle',  (28, 48, 130, 255), (235, 240, 255, 255), s_wave),    # TORMENTA
    crest('pennant', (130, 205, 40, 255), (20, 20, 28, 255), s_teeth),     # CAIMANS
    crest('shield',  (240, 240, 240, 255), (200, 30, 40, 255), s_horns),   # TOUROS
    crest('circle',  (95, 160, 225, 255), (255, 255, 255, 255), s_flake),  # POLARES
]
for k, c in enumerate(new): out.paste(c, slot(30 + k))
# alfa binario como os escudos antigos
px = out.load()
for y in range(out.height):
    for x in range(out.width):
        r, g, b, a = px[x, y]; px[x, y] = (r, g, b, 255 if a > 127 else 0)
out.save(os.path.join(ROOT, 'gfx', 'crests.png'), optimize=True)
print('crests ok', out.size)
