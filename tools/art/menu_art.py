"""Draws the overlay menus' pictures into assets/menu/<title>/: a frame, a cursor and the value arrows per game.

They are our own drawings: lashed timber and a leaf for Crash 1, a carved stone slab and a crystal for Crash 2, riveted
pipes and a clock hand for Crash 3. Run: uv run --with pillow --with numpy python tools/art/menu_art.py
"""
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = Path(__file__).resolve().parents[2] / "assets/menu"
SS = 3  # supersampling
SIZE = 384  # the frame; menu.rcss.in stretches everything inside its 96-pixel borders
DARK = (26, 12, 4, 255)


def noise(height: int, width: int, cells: tuple[int, int], seed: int) -> np.ndarray:
    """Smooth noise in 0..1, `cells` lumps down and across."""
    grid = np.random.default_rng(seed).integers(0, 256, cells, dtype=np.uint8)
    return np.asarray(Image.fromarray(grid).resize((width, height), Image.BICUBIC), dtype=float) / 255


def textured(low, high, value: np.ndarray, alpha: int = 255) -> Image.Image:
    value = np.clip(value, 0, 1)[..., None]
    rgb = np.array(low) * (1 - value) + np.array(high) * value
    return Image.fromarray(np.dstack([rgb, np.full(value.shape[:2], alpha)]).astype(np.uint8), "RGBA")


def shrink(image: Image.Image) -> Image.Image:
    return image.resize((image.width // SS, image.height // SS), Image.LANCZOS)


def backing(low, high, seed: int, alpha: int, inset: int) -> Image.Image:
    n = SIZE * SS
    image = Image.new("RGBA", (n, n))
    # Smooth down the page only: the middle is stretched, and lumps would show it.
    fill = textured(low, high, np.linspace(1, 0, n)[:, None].repeat(n, 1), alpha)
    mask = Image.new("L", (n, n))
    ImageDraw.Draw(mask).rounded_rectangle([inset * SS, inset * SS, n - inset * SS, n - inset * SS], 14 * SS, fill=255)
    image.paste(fill, (0, 0), mask)
    return image


def beam(length: int, width: int, seed: int) -> Image.Image:
    """A timber along x: grain, rounded shading, ragged ends."""
    w, h = length * SS, width * SS
    across = np.linspace(-1, 1, h)[:, None]
    grain = 0.55 * noise(h, w, (18, 5), seed) + 0.45 * noise(h, w, (40, 9), seed + 1)
    image = textured((58, 28, 10), (190, 116, 50), (1 - across**2) ** 0.6 * 0.62 + grain * 0.42 - 0.12)
    rng = np.random.default_rng(seed + 2)
    mask = Image.new("L", (w, h))
    left = [(int(rng.integers(0, 9) * SS), int(h * i / 7)) for i in range(8)]
    right = [(w - int(rng.integers(0, 9) * SS), int(h * i / 7)) for i in range(7, -1, -1)]
    ImageDraw.Draw(mask).polygon(left + right, fill=255)
    image.putalpha(mask)
    return image


def lay(canvas: Image.Image, piece: Image.Image, x: float, y: float) -> None:
    """The piece at (x, y) with a dark rim and a soft shadow."""
    alpha = Image.new("L", canvas.size)
    alpha.paste(piece.getchannel("A"), (round(x * SS), round(y * SS)))
    rim = alpha.filter(ImageFilter.MaxFilter(2 * SS + 1))
    shadow = Image.new("L", canvas.size)
    shadow.paste(rim, (2 * SS, 4 * SS))
    shadow = shadow.filter(ImageFilter.GaussianBlur(3 * SS)).point(lambda v: v * 150 // 255)
    canvas.alpha_composite(Image.merge("RGBA", [Image.new("L", canvas.size, 0)] * 3 + [shadow]))
    canvas.paste(Image.new("RGBA", canvas.size, DARK), (0, 0), rim)
    canvas.paste(piece, (round(x * SS), round(y * SS)), piece)


def timber_frame() -> Image.Image:
    canvas = backing((22, 16, 6), (58, 38, 14), 1, 226, 26)
    for y, seed in ((12, 10), (SIZE - 44, 20)):
        lay(canvas, beam(SIZE - 8, 32, seed), 4, y)
    for x, seed in ((14, 30), (SIZE - 46, 40)):
        lay(canvas, beam(SIZE - 8, 32, seed).rotate(90, expand=True), x, 4)
    draw = ImageDraw.Draw(canvas)
    for cx in (30, SIZE - 30):
        for cy in (28, SIZE - 28):
            for sign in (1, -1):  # the lashing, two crossed bands of rope
                for band in range(-2, 3):
                    ends = [(cx - 24, cy - sign * 24 + band * 7), (cx + 24, cy + sign * 24 + band * 7)]
                    line = [(px * SS, py * SS) for px, py in ends]
                    draw.line(line, fill=DARK, width=7 * SS)
                    draw.line(line, fill=(196, 160, 96, 255), width=5 * SS)
                    draw.line([(px, py - SS) for px, py in line], fill=(236, 210, 150, 255), width=2 * SS)
    return shrink(canvas)


def stone_frame() -> Image.Image:
    n, rim = SIZE * SS, 40
    canvas = backing((20, 22, 16), (46, 48, 36), 2, 232, 8)
    value = 0.45 + 0.35 * noise(n, n, (12, 12), 3) + 0.3 * (noise(n, n, (90, 90), 4) - 0.5)
    slab = textured((62, 62, 44), (182, 178, 138), value)
    mask = Image.new("L", (n, n))
    draw = ImageDraw.Draw(mask)
    draw.rounded_rectangle([4 * SS, 4 * SS, n - 4 * SS, n - 4 * SS], 7 * SS, fill=255)
    draw.rectangle([rim * SS, rim * SS, n - rim * SS, n - rim * SS], fill=0)
    slab.putalpha(mask)
    lay(canvas, slab, 0, 0)
    draw = ImageDraw.Draw(canvas)

    def carve(points, width=4):
        scaled = [(x * SS, y * SS) for x, y in points]
        draw.line([(x + SS, y + SS) for x, y in scaled], fill=(214, 210, 172, 255), width=width * SS, joint="curve")
        draw.line(scaled, fill=(38, 36, 24, 255), width=width * SS, joint="curve")

    def key(turn: int) -> None:
        """A stepped spiral in each corner and a bar along the side, turned a quarter at a time."""
        c = SIZE / 2

        def at(x, y):
            for _ in range(turn):
                x, y = c - (y - c), c + (x - c)
            return x, y

        carve([at(*p) for p in ((90, 12), (12, 12), (12, 90))])
        carve([at(*p) for p in ((90, 32), (32, 32), (32, 22), (80, 22))])
        carve([at(100, 22), at(SIZE - 100, 22)])

    for turn in range(4):
        key(turn)
    draw.rectangle([rim * SS, rim * SS, n - rim * SS, n - rim * SS], outline=(222, 216, 176, 255), width=2 * SS)
    return shrink(canvas)


def pipe(length: int, width: int) -> Image.Image:
    w, h = length * SS, width * SS
    across = np.linspace(0, 1, h)[:, None].repeat(w, 1)
    shine = np.exp(-(((across - 0.3) / 0.16) ** 2)) + 0.32 * np.exp(-(((across - 0.82) / 0.1) ** 2))
    return textured((22, 40, 92), (190, 226, 255), 0.18 + 0.8 * shine)


def pipe_frame() -> Image.Image:
    n = SIZE * SS
    canvas = backing((10, 8, 40), (34, 22, 92), 5, 230, 22)
    glow = Image.new("RGBA", (n, n))
    ImageDraw.Draw(glow).rounded_rectangle([38 * SS, 38 * SS, n - 38 * SS, n - 38 * SS], 10 * SS,
                                           outline=(70, 240, 220, 255), width=5 * SS)
    canvas.alpha_composite(glow.filter(ImageFilter.GaussianBlur(6 * SS)))
    canvas.alpha_composite(glow.filter(ImageFilter.GaussianBlur(SS)))
    for y in (14, SIZE - 36):
        lay(canvas, pipe(SIZE - 40, 22), 20, y)
    for x in (14, SIZE - 36):
        lay(canvas, pipe(SIZE - 40, 22).rotate(90, expand=True), x, 20)
    draw = ImageDraw.Draw(canvas)
    for cx in (25, SIZE - 25):
        for cy in (25, SIZE - 25):  # a bolted joint, its ring in brass
            for r, color in ((24, DARK), (22, (206, 142, 40, 255)), (17, (92, 52, 14, 255)), (15, (52, 84, 156, 255))):
                draw.ellipse([(cx - r) * SS, (cy - r) * SS, (cx + r) * SS, (cy + r) * SS], fill=color)
            draw.ellipse([(cx - 10) * SS, (cy - 11) * SS, (cx + 2) * SS, (cy - 1) * SS], fill=(150, 196, 246, 255))
            for i in range(8):
                x, y = cx + 19.5 * math.cos(i * math.pi / 4), cy + 19.5 * math.sin(i * math.pi / 4)
                draw.ellipse([(x - 2) * SS, (y - 2) * SS, (x + 2) * SS, (y + 2) * SS], fill=(255, 226, 140, 255))
    return shrink(canvas)


def shape(size: int, parts) -> Image.Image:
    """Filled polygons on a dark rim; coordinates are 0..1."""
    image = Image.new("RGBA", (size * SS, size * SS))
    body = Image.new("L", image.size)
    for points, _ in parts:
        ImageDraw.Draw(body).polygon([(x * size * SS, y * size * SS) for x, y in points], fill=255)
    rim = body.filter(ImageFilter.MaxFilter(6 * SS + 1))
    image.paste(Image.new("RGBA", image.size, DARK), (0, 0), rim)
    draw = ImageDraw.Draw(image)
    for points, color in parts:
        draw.polygon([(x * size * SS, y * size * SS) for x, y in points], fill=color)
    return shrink(image)


def leaf() -> Image.Image:
    upper, lower, back = [], [], [(0.08, 0.5)]
    for i in range(9):
        t = i / 8
        x, half = 0.12 + 0.8 * t, 0.3 * math.sin(math.pi * t**0.8)
        notch = 0.05 if i % 2 else 0.0
        upper.append((x, 0.5 - half + notch))
        lower.append((x, 0.5 + half - notch))
    return shape(128, [(back + upper + [(0.94, 0.5)], (122, 206, 48, 255)), (back + lower + [(0.94, 0.5)], (66, 146, 30, 255)),
                       ([(0.08, 0.48), (0.88, 0.495), (0.88, 0.505), (0.08, 0.53)], (214, 246, 130, 255))])


def crystal() -> Image.Image:
    top, low, left, right, mid = (0.94, 0.5), (0.06, 0.5), (0.3, 0.24), (0.3, 0.76), (0.72, 0.5)
    return shape(128, [([low, left, (0.72, 0.28), mid], (255, 168, 246, 255)), ([low, mid, (0.72, 0.72), right], (150, 30, 168, 255)),
                       ([(0.72, 0.28), top, mid], (236, 96, 226, 255)), ([mid, top, (0.72, 0.72)], (104, 14, 128, 255)),
                       ([low, (0.4, 0.42), (0.66, 0.46), mid], (255, 226, 255, 255))])


def clock_hand() -> Image.Image:
    hub = [(0.2 + 0.13 * math.cos(a * math.pi / 12), 0.5 + 0.13 * math.sin(a * math.pi / 12)) for a in range(24)]
    return shape(128, [([(0.2, 0.44), (0.6, 0.44), (0.56, 0.26), (0.94, 0.5)], (255, 232, 110, 255)),
                       ([(0.2, 0.5), (0.94, 0.5), (0.56, 0.74), (0.6, 0.56), (0.2, 0.56)], (232, 150, 20, 255)),
                       (hub, (206, 34, 30, 255))])


def arrow() -> Image.Image:
    return shape(64, [([(0.8, 0.14), (0.2, 0.5), (0.8, 0.5)], (255, 150, 40, 255)), ([(0.8, 0.86), (0.2, 0.5), (0.8, 0.5)], (222, 62, 10, 255))])


for title, frame, cursor in (("crash1", timber_frame, leaf), ("crash2", stone_frame, crystal), ("crash3", pipe_frame, clock_hand)):
    folder = OUT / title
    folder.mkdir(parents=True, exist_ok=True)
    frame().save(folder / "frame.png", optimize=True)
    cursor().save(folder / "cursor.png", optimize=True)
arrow().save(OUT / "arrow_left.png", optimize=True)
arrow().transpose(Image.FLIP_LEFT_RIGHT).save(OUT / "arrow_right.png", optimize=True)
