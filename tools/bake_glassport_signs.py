#!/usr/bin/env python3
"""Bake the additional Glassport shop color and emission atlases with Pillow."""
from argparse import ArgumentParser
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

# The first twenty stores fill five groups of four neighbourhood businesses.
STORES = (
    ("PENNY & INK", "BOOKS AND STATIONERY", "book"),
    ("QUAY OVEN", "BREAD BAKED HERE", "bread"),
    ("VINE COURTYARD", "FLORIST AND PLANTS", "leaf"),
    ("HEM HOUSE", "ALTERATIONS AND REPAIRS", "cloth"),
    ("CHAIN YARD", "CYCLES AND WORKSHOP", "cycle"),
    ("RIVET SUPPLY", "TOOLS AND HARDWARE", "tool"),
    ("STILL FRAME", "CAMERAS AND FILM", "camera"),
    ("COPPER BEAN", "COFFEE AND ROASTERY", "coffee"),
    ("CIVIC PRESS", "PRINT AND DESIGN", "book"),
    ("GLASSNOTE", "RECORDS AND AUDIO", "sound"),
    ("MINT CANOPY", "HOUSEPLANTS AND POTS", "leaf"),
    ("AFTERIMAGE", "CAMERA SHOP", "camera"),
    ("BLUE THREAD", "FABRIC AND HABERDASHERY", "cloth"),
    ("PIXEL DOCK", "ELECTRONICS AND SERVICE", "sound"),
    ("SWITCHBACK", "BIKES AND OUTDOOR GEAR", "cycle"),
    ("LANTERN CAFE", "COFFEE AND PASTRIES", "coffee"),
    ("ORCHARD PANTRY", "PRESERVES AND PRODUCE", "bread"),
    ("SPADE & SEED", "GARDEN SUPPLIES", "leaf"),
    ("WILLOW PAGES", "BOOKS AND ZINES", "book"),
    ("FIELD & LOOM", "TEXTILES AND WORKWEAR", "cloth"),
    ("SOUTH LOAF", "BAKERY", "bread"),
    ("HUM & HISS", "HI-FI AND RECORDS", "sound"),
    ("LENS WORKS", "PHOTO SUPPLIES", "camera"),
    ("COAST CYCLES", "BIKES AND SPARES", "cycle"),
)

PALETTES = {
    "book": ((30, 25, 56), (212, 170, 255), (246, 202, 132)),
    "bread": ((60, 26, 20), (255, 195, 106), (255, 114, 94)),
    "leaf": ((13, 47, 42), (157, 250, 159), (255, 185, 140)),
    "cloth": ((49, 24, 49), (255, 159, 217), (158, 197, 250)),
    "cycle": ((16, 44, 58), (93, 224, 252), (240, 238, 131)),
    "tool": ((47, 37, 22), (255, 205, 86), (160, 221, 255)),
    "camera": ((28, 27, 55), (180, 191, 255), (255, 155, 204)),
    "coffee": ((52, 33, 25), (255, 202, 151), (247, 158, 99)),
    "sound": ((16, 30, 57), (119, 246, 229), (255, 143, 191)),
}


def symbol(draw, kind, color):
    def line(points):
        draw.line(points, fill=color, width=3, joint="curve")

    def arc(box, start=0, end=360):
        draw.arc(box, start, end, fill=color, width=3)

    if kind == "book":
        line([(44, 63), (24, 54), (24, 29), (44, 37), (63, 29), (63, 54), (44, 63), (44, 37)])
    elif kind == "bread":
        arc((21, 33, 67, 59), 0, 360)
        for x in (34, 43, 52):
            line([(x, 39), (x - 5, 47)])
    elif kind == "leaf":
        arc((24, 26, 61, 58), 0, 360)
        line([(28, 63), (53, 34)])
        line([(42, 47), (37, 37)])
    elif kind == "cloth":
        arc((25, 28, 63, 43))
        arc((25, 48, 63, 63))
        for x in (31, 57):
            line([(x, 40), (x, 52)])
        line([(34, 48), (54, 43)])
    elif kind == "cycle":
        arc((19, 42, 42, 64))
        arc((48, 42, 71, 64))
        line([(30, 52), (40, 35), (51, 52), (30, 52)])
        line([(37, 34), (45, 34)])
        line([(51, 52), (57, 34), (60, 52)])
    elif kind == "tool":
        line([(28, 57), (44, 41), (42, 34), (48, 27), (49, 35), (56, 38), (62, 33),
              (61, 43), (51, 46), (34, 63), (28, 57)])
    elif kind == "camera":
        draw.rounded_rectangle((24, 33, 64, 59), radius=4, outline=color, width=3)
        arc((35, 38, 53, 55))
        line([(33, 32), (37, 28), (50, 28), (55, 32)])
    elif kind == "coffee":
        line([(27, 37), (55, 37), (53, 54), (47, 61), (35, 61), (29, 54), (27, 37)])
        arc((48, 38, 65, 53), 270, 90)
        line([(23, 65), (62, 65)])
        line([(40, 32), (36, 27), (41, 22)])
    else:
        arc((24, 25, 64, 65))
        arc((39, 40, 49, 50))
        arc((29, 30, 59, 60), 170, 287)
        arc((32, 33, 56, 57), 20, 111)


def face(index, fonts, emissive):
    name, subtitle, kind = STORES[index]
    back, bright, accent = PALETTES[kind]
    screen = Image.new("RGB", (496, 88), (1, 2, 4) if emissive else back)
    draw = ImageDraw.Draw(screen)
    # Thick strokes retain colour when the in-game texture is sampled at a distance.
    border = tuple(round(v * (.67 if emissive else .76)) for v in accent)
    draw.rounded_rectangle((5, 5, 489, 82), radius=(9, 20, 4)[index % 3], outline=border, width=2)
    if index % 3 == 0:
        draw.ellipse((14, 14, 74, 74), outline=bright, width=2)
    elif index % 3 == 1:
        draw.rounded_rectangle((12, 14, 76, 73), radius=8, outline=bright, width=2)
    else:
        draw.polygon(((44, 10), (77, 44), (44, 78), (11, 44)), outline=bright, width=2)
    symbol(draw, kind, bright)
    headline = fonts[0 if kind in ("book", "bread", "coffee") else 1]
    width = draw.textlength(name, font=headline)
    if width > 312:
        headline = headline.font_variant(size=int(headline.size * 312 / width))
    draw.text((96, 11), name, fill=bright, font=headline)
    draw.text((99, 56), subtitle, fill=accent, font=fonts[2])
    if index % 2:
        draw.line((386, 64, 466, 64), fill=border, width=3)
        for x in (428, 442, 456):
            draw.line((x, 30, x + 7, 37, x, 44), fill=bright, width=3)
    else:
        draw.line((420, 26, 468, 26), fill=border, width=2)
        draw.line((435, 36, 468, 36), fill=border, width=2)
    return screen


def bake(directory, font_directory):
    fonts = (
        ImageFont.truetype(str(font_directory / "DejaVuSerif-Bold.ttf"), 32),
        ImageFont.truetype(str(font_directory / "DejaVuSans-Bold.ttf"), 32),
        ImageFont.truetype(str(font_directory / "DejaVuSans.ttf"), 14),
    )
    directory.mkdir(parents=True, exist_ok=True)
    for page in range(3):
        for suffix in ("color", "emission"):
            atlas = Image.new("RGB", (1024, 416))
            for cell in range(8):
                tile = face(page * 8 + cell, fonts, suffix == "emission")
                x, y = (cell % 2) * 512, (cell // 2) * 104
                # Extend the tile edges through the mipmap gutters.
                atlas.paste(tile.getpixel((0, 0)), (x, y, x + 512, y + 104))
                atlas.paste(tile, (x + 8, y + 8))
            atlas.save(directory / f"shops-{page+3}-{suffix}.png", optimize=True)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--fonts", type=Path, default=Path("/usr/share/fonts/truetype/dejavu"))
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parents[2] / "game-assets/assets/glassport/signs")
    args = parser.parse_args()
    bake(args.output, args.fonts)
