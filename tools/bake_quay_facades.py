#!/usr/bin/env python3
"""Bake the 60 Quay facades for Glassport. Requires NumPy and Pillow.

Each 8 by 8 atlas has a 64-pixel pitch. A bay starts at the sill end (v=0).
Window light is linear and unoccluded by occupancy here. The map loader
switches complete rooms on and off before building the emissive mip chain.
"""
from argparse import ArgumentParser
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from bake_glassport_materials import Tile, blend, material_maps, ramp, rectangle, rgb, save_tile

PREFIX = "facade-quay-"
TARGET = Path(__file__).resolve().parents[2] / "game-assets/assets/glassport/materials"


@dataclass(frozen=True)
class Elevation:
    name: str
    shell: str
    cladding: str
    glass: str
    trim: str
    width: int
    sill: int
    head: int
    sash: str
    detail: str


# Opening dimensions are in percent of one lease bay. The last group
# follows the four curtain walls, four concrete frames and four landmarks.
OFFICE = (
    Elevation("stratus",  "panel",   "ADC0C7","426681","D9E5E5",94,12,95,"triple","visor"),
    Elevation("aurora",   "fold",    "647C7C","3C6968","B3B7A7",86,18,98,"twin","pilaster"),
    Elevation("titanium", "metal",   "A6A39C","605C56","534A42",93,23,95,"quarter","vent"),
    Elevation("arctic",   "enamel",  "D4DFDF","5B7783","607785",89,12,89,"overlight","band"),
    Elevation("brass",    "fold",    "9D805C","4E5B5B","E6BB7A",83,10,94,"tercet","fins"),
    Elevation("mineral",  "slab",    "A2AAA2","4A6362","324649",95,26,93,"sliding","drip"),
    Elevation("graphite", "metal",   "52575D","3D4D5C","738692",90, 8,93,"picture","rail"),
    Elevation("alabaster","tile",    "E8E2CD","71909A","655346",72,17,92,"fan","brow"),
    Elevation("ginger",   "copper",  "B37F5C","416468","27363A",88,22,93,"split","ribs"),
    Elevation("fogbank",  "zinc",    "A3AFBA","4C6376","E2E7E6",96,24,92,"four","band"),
    Elevation("carbon",   "rib",     "525355","363E4D","AFA595",92,15,96,"pivot","fins"),
    Elevation("ivory",    "enamel",  "DCD5C6","637A7F","414646",76,19,88,"corner","lintel"),
)
MASONRY = (
    Elevation("merlot",    "brick",  "9C5541","475365","DDD0B3",66,15,89,"sash","arch"),
    Elevation("buff",      "stock",  "DBBC85","586973","3B4043",74,21,91,"casement","lintel"),
    Elevation("shale",     "ashlar", "615F61","3F5263","BC9867",59,12,93,"quarter","pilaster"),
    Elevation("kiln",      "flute",  "CE7150","3D535D","413B37",78,18,87,"twin","band"),
    Elevation("oolite",    "ashlar", "D6C7A8","5F7179","3A4747",64,14,92,"fan","arch"),
    Elevation("celadon",   "tile",   "89A9A1","4A6467","D7DADE",71,17,91,"picture","drip"),
    Elevation("oxblood",   "stock",  "873C34","434350","DCAC72",80,24,94,"tercet","corbel"),
    Elevation("butter",    "glaze",  "DEC590","667075","7B624B",62,17,83,"overlight","brow"),
    Elevation("ash",       "slab",   "888986","374955","242B31",85,22,87,"clerestory","belt"),
    Elevation("travertine","flute",  "DBD5C5","536474","816A56",69,20,96,"split","rail"),
    Elevation("chestnut",  "brick",  "AC784E","45565F","252728",80,19,91,"mill","segment"),
    Elevation("lazuli",    "glaze",  "436581","4C6276","D8C6A7",63,11,89,"sash","corbel"),
)
RESIDENTIAL = (
    Elevation("willow",   "stucco",  "BCCAB4","60716F","F3E6CC",61,18,90,"corner","shutter"),
    Elevation("oatmeal",  "lap",     "D9C5A5","576B71","655143",74,25,84,"sliding","sill"),
    Elevation("teak",     "wood",    "A67751","464F54","362F2C",70,13,91,"pivot","visor"),
    Elevation("blush",    "lap",     "D7A592","70696A","EAE2CB",58,16,85,"sash","brow"),
    Elevation("mint",     "stucco",  "ADCBB9","4E656C","346056",53,22,89,"casement","shutter"),
    Elevation("walnut",   "stucco",  "D6C8AE","405257","6E4A36",69,13,92,"fan","arch"),
    Elevation("birch",    "shake",   "BFA78B","4D636E","E8DDCB",71,26,86,"triple","vent"),
    Elevation("dovetail", "wood",    "979D9A","556676","3C4447",79,12,85,"split","rail"),
    Elevation("flint",    "pebble",  "CAC8C1","647177","375664",81,23,88,"picture","hood"),
    Elevation("marsh",    "stucco",  "C0BDA9","556966","363533",60,16,89,"tercet","segment"),
    Elevation("honey",    "lap",     "D1A36D","4A5D66","F7E5CB",68,22,82,"cross","lintel"),
    Elevation("juniper",  "shake",   "607976","485A59","DDD6BA",63,16,86,"overlight","corbel"),
)
INDUSTRIAL = (
    Elevation("dockyard",   "rib",   "80949D","465C68","253742",92,39,89,"mill","belt"),
    Elevation("railyard",   "fold",  "A19988","414F5C","C6BDA8",78,32,93,"clerestory","visor"),
    Elevation("silos",      "slab",  "C4BBAC","5F7276","2F4449",72,42,90,"four","drip"),
    Elevation("ironworks",  "zinc",  "75868B","476269","643C2E",91,25,86,"mill","brow"),
    Elevation("warehouse",  "metal", "AEAAA1","424F5E","3A4345",89,47,94,"split","vent"),
    Elevation("mill",       "slab",  "BEB2A5","58696B","384243",94,30,86,"pivot","ribs"),
    Elevation("boilerhouse","rib",   "A1ACB7","3C515D","687276",85,36,95,"six","band"),
    Elevation("sawmill",    "rust",  "B46742","454F55","201F20",76,32,85,"tercet","hood"),
    Elevation("turbine",    "fold",  "A6B7B7","46636C","476668",94,54,94,"clerestory","stripe"),
    Elevation("workshop",   "enamel","738888","5C666D","C2B27C",83,27,83,"cross","lintel"),
    Elevation("freight",    "ashlar","8D877A","425364","363C45",88,48,92,"overlight","belt"),
    Elevation("foundry",    "panel", "D6CFC0","4F6064","505553",94,37,93,"mill","stripe"),
)
DISTRICT = (
    Elevation("icefall", "metal",    "889DAA","4D718C","C9D2D1",96, 7,92,"sliding","fins"),
    Elevation("estuary", "copper",   "698F89","336362","B2B696",93,22,96,"triple","vent"),
    Elevation("nacre",   "enamel",   "EBE6D8","6B7C83","5E6D6F",90,14,86,"twin","visor"),
    Elevation("topaz",   "fold",     "BCA079","464A51","D9B575",95,11,97,"picture","fins"),
    Elevation("atelier", "slab",     "B6B8B8","4A6574","323C42",76,12,88,"overlight","pilaster"),
    Elevation("museum",  "slab",     "CCC9B9","5B6769","273133",94,26,86,"quarter","ribs"),
    Elevation("loggia",  "flute",    "D8CEBC","405764","5D5051",72, 9,92,"twin","rail"),
    Elevation("pavilion","slab",     "A7A7A0","4C6674","C6AA85",78,19,91,"corner","hood"),
    Elevation("hangar",  "panel",    "7C8189","455773","47535C",92,44,86,"six","ribs"),
    Elevation("aspen",   "wood",     "C39D70","4A5C5F","2A2F30",65,21,84,"cross","brow"),
    Elevation("merchant","stock",    "A75D48","4C5362","EAE4D0",63,16,88,"mill","arch"),
    Elevation("bazaar",  "tile",     "CCC4AC","485C5F","A28355",91,16,92,"tercet","visor"),
)


def schedule():
    for group, usage in ((OFFICE, "office"), (MASONRY, "mixed"), (RESIDENTIAL, "home"),
                         (INDUSTRIAL, "plant"), (DISTRICT, "office")):
        for i, elevation in enumerate(group):
            use = ("plant", "home", "mixed", "mixed")[i-8] if group is DISTRICT and i >= 8 else usage
            yield elevation, use


def tone(code):
    return np.frombuffer(bytes.fromhex(code), np.uint8).astype(np.float32)/255


@lru_cache(maxsize=1)
def suites():
    """Occlusion, direct light and indirect light in 36 furnished rooms.

    Draw the silhouettes at 3x resolution once per bake. Behind the glass a
    narrow lampshade or computer can be only two pixels high, even at full mip.
    The first twelve rooms are offices, then homes, then industrial units.
    """
    scenes = []
    rng = np.random.default_rng(31179)
    for n in range(36):
        image = Image.new("RGB", (192,192), (248,0,0))
        draw = ImageDraw.Draw(image)

        def paint(k):
            return (int(k), 0, 0) if k <= 255 else (255, int(k-255), 0)

        def box(x0,y0,x1,y1,k=42):
            draw.rectangle((x0*3,y0*3,x1*3,y1*3), fill=paint(k))

        def line(x0,y0,x1,y1,k=42,weight=1):
            draw.line((x0*3,y0*3,x1*3,y1*3), fill=paint(k), width=weight*3)

        def disk(x,y,r,k):
            draw.ellipse(((x-r)*3,(y-r)*3,(x+r)*3,(y+r)*3), fill=paint(k))

        def pendant(x,y):
            line(x,64,x,y,72)
            disk(x,y,3,471)
            box(x-3,y,x+3,y+1,60)

        def table(x,y,w):
            box(x,y,x+w,y+2,37)
            for x1 in (x+2,x+w-3):
                box(x1,0,x1+1,y,51)

        def fern(x,base,h):
            box(x-3,base,x+3,base+h//4,80)
            line(x,base+3,x,base+h,41)
            for sign in (-1,1):
                for i in range(4):
                    length = int(rng.integers(3,8))
                    start = base + (6+i*2)*h/14
                    end = start+length*.64
                    line(x,start,x+sign*length,end,51,2)
                    disk(x+sign*length,end,1+length*.18,57)

        def cabinet(x,y,w,h,panels=3):
            box(x,y,x+w,y+h,70)
            for i in range(panels):
                y1 = y+i*h/panels
                box(x+1,y1+1,x+w-1,y1+h/panels-1,145)
                line(x+w-4,y1+3,x+w-2,y1+3,36)

        def monitor(x,base,w):
            line(x,base,x,base+5,35,2)
            box(x-w/2,base+3,x+w/2,base+11,27)
            box(x-w/2+1,base+4,x+w/2-1,base+10,341)

        def seats(y,*places):
            for x in places:
                box(x-3,y-8,x+3,y,51)
                disk(x,y,3,45)
                line(x,y-8,x,0,45,2)
                box(x-3,1,x+3,2,54)

        def shelves(x,y,w,h):
            box(x,y,x+w,y+h,41)
            for y0 in range(y+2,y+h-5,9):
                box(x+1,y0,x+w-1,y0+7,189)
                for x0 in range(x+2,x+w-3,3):
                    if rng.random()>.3:
                        box(x0,y0,x0+2,y0+rng.integers(3,8),rng.integers(48,135))

        def picture(x,y,w,h):
            box(x,y,x+w,y+h,66)
            box(x+1,y+1,x+w-1,y+h-1,157)
            disk(x+w*.33,y+h*.63,h*.18,102)
            line(x+3,y+2,x+w-2,y+h*.56,80,2)

        def shade(x,y):
            line(x,0,x,y,42,2)
            box(x-5,y-3,x+5,y+3,414)
            box(x-5,y-3,x+5,y-2,504)

        def truss():
            for x in range(-4,65,21):
                line(x,61,x+10,48,50,2)
                line(x+10,48,x+21,61,50,2)
            box(0,47,64,49,71)

        # Ceiling wash and the darker edge at the junction of wall and floor.
        box(0,0,64,6,104)
        box(0,61,64,64,171)
        if n in (1,3,7,9,10,26,32,34):
            for x in (14,42):
                box(x-6,55,x+8,57,474)
        elif n in (0,4,6,8,11,15,20,24,27,30,31,35):
            box(13,54,51,56,493)
        else:
            pendant(18 if n%2 else 44, 44+n%8)

        if n == 0:  # paired consoles
            table(3,14,57)
            monitor(17,16,15)
            monitor(44,16,15)
            seats(20,25,55)
        elif n == 1:  # boardroom
            box(18,26,47,44,74)
            box(20,28,45,42,317)
            table(6,15,53)
            seats(20,6,17,29,41,53)
        elif n == 2:  # library
            shelves(3,0,27,51)
            fern(56,0,36)
            table(13,12,42)
            seats(23,35)
        elif n == 3:  # server cabinets
            for x in (5,24,43):
                box(x,0,x+16,46,22)
                for y in range(5,44,4):
                    box(x+1,y,x+14,y+1,84)
                    box(x+2,y,x+4,y+1,475)
        elif n == 4:  # presentation
            box(7,22,47,46,136)
            for y in (28,34,40):
                box(10,y,y-1,y+1,80)
            cabinet(44,0,18,24)
            fern(53,24,15)
        elif n == 5:  # stair hall
            for x in range(0,65,5):
                box(x,0,x+5,45-.67*x,71)
                line(x,45-.67*x,x,61-.67*x,72)
            line(0,61,64,18,50,2)
        elif n == 6:  # reception
            fern(8,0,40)
            cabinet(13,0,51,18,1)
            monitor(28,18,14)
            box(44,18,60,21,76)
        elif n == 7:  # records office
            cabinet(5,0,15,45,5)
            cabinet(21,0,15,45,5)
            cabinet(37,0,15,26,3)
            box(40,26,49,36,105)
        elif n == 8:  # plotting table
            line(8,14,52,27,43,4)
            line(11,14,11,0,48,3)
            line(46,25,46,0,48,3)
            line(50,27,54,41,45)
            line(54,41,40,44,45)
            disk(38,42,3,395)
            seats(16,23)
        elif n == 9:  # drafting wall
            for x in (3,23,43):
                picture(x,24,17,17)
            table(5,12,54)
            seats(19,15,38)
        elif n == 10:  # break room
            cabinet(0,0,33,18,2)
            cabinet(0,34,33,11,1)
            for x in (10,19):
                box(x,18,x+5,26,38)
            fern(51,0,35)
        elif n == 11:  # directors' office
            shelves(0,0,15,45)
            table(9,17,53)
            monitor(47,19,21)
            seats(24,22)
        elif n == 12:  # sitting room
            picture(24,26,26,15)
            box(9,0,48,15,40)
            for x in (14,27,40):
                disk(x,15,6,54)
            shade(56,32)
        elif n == 13:  # dining alcove
            table(6,15,48)
            seats(21,9,23,37,51)
            pendant(38,45)
        elif n == 14:  # fitted kitchen
            cabinet(0,0,64,14)
            cabinet(0,34,24,13,1)
            cabinet(41,34,23,13,1)
            box(27,34,38,38,57)
            box(30,38,35,64,66)
            fern(12,14,11)
        elif n == 15:  # piano
            box(4,6,41,29,37)
            box(6,12,43,14,155)
            table(17,8,16)
            fern(54,0,42)
        elif n == 16:  # hanging plants
            for x,h in ((10,27),(25,40),(39,29),(55,37)):
                fern(x,0,h)
            line(18,64,18,37,61)
            fern(18,36,12)
        elif n == 17:  # reading corner
            shelves(36,0,28,44)
            shade(9,30)
            seats(18,22)
            box(15,0,32,11,66)
        elif n == 18:  # media cabinet
            cabinet(9,0,44,11,1)
            box(12,14,53,37,15)
            box(14,16,51,35,304)
            fern(7,0,24)
        elif n == 19:  # bed and headboard
            box(11,0,57,19,81)
            box(15,7,54,15,159)
            box(12,0,56,10,39)
            shade(8,19)
            picture(24,25,28,11)
        elif n == 20:  # clothes rail
            box(6,38,58,40,37)
            for x in range(9,58,6):
                line(x,39,x,35,70)
                box(x-3,rng.integers(8,20),x+2,35,rng.integers(30,118))
        elif n == 21:  # sideboard
            cabinet(3,0,46,16,2)
            fern(12,16,21)
            picture(20,25,21,15)
            shade(54,29)
        elif n == 22:  # studio easel
            line(18,1,29,45,24,2)
            line(40,1,29,45,24,2)
            picture(16,15,28,23)
            table(44,12,19)
            box(49,12,55,18,48)
        elif n == 23:  # shelving wall
            shelves(0,0,18,46)
            shelves(46,0,18,46)
            box(17,0,47,12,39)
            pendant(31,40)
        elif n == 24:  # assembly bench
            table(3,20,58)
            cabinet(7,0,20,16,3)
            monitor(47,22,16)
        elif n == 25:  # belt drive
            truss()
            for x in (10,30,50):
                disk(x,24,10,44)
                disk(x,24,7,129)
                disk(x,24,3,47)
            box(0,0,64,14,26)
        elif n == 26:  # parts supply
            shelves(3,0,25,49)
            shelves(34,0,25,49)
        elif n == 27:  # storage racks
            for y in (0,17,34):
                box(0,y,64,y+2,34)
                for x in (4,25,46):
                    box(x,y+3,x+15,y+rng.integers(10,16),rng.integers(52,127))
        elif n == 28:  # crane
            truss()
            box(15,39,34,48,40)
            line(24,39,24,20,46,2)
            disk(24,18,3,60)
            box(33,0,64,14,64)
        elif n == 29:  # switchgear
            for x in (2,23,44):
                cabinet(x,0,18,44,1)
                box(x+3,25,x+14,31,24)
                box(x+4,27,x+8,29,408)
        elif n == 30:  # mezzanine
            for x in range(0,65,6):
                line(x,16,x,33,46)
            box(0,13,64,18,39)
            box(0,32,64,34,51)
            line(10,16,28,0,44,4)
            line(57,16,39,0,44,4)
        elif n == 31:  # air ducts
            box(0,37,64,47,67)
            box(24,19,36,47,62)
            box(15,14,45,21,27)
            for x in (6,20,38,55):
                box(x,36,x+2,48,39)
        elif n == 32:  # tanks
            for x in (13,32,51):
                disk(x,30,8,60)
                box(x-8,0,x+8,30,60)
                line(x-4,9,x-4,31,107,2)
                box(x-2,37,x+2,42,48)
        elif n == 33:  # inspection table
            truss()
            table(8,11,49)
            line(14,12,23,25,29,3)
            line(23,25,18,37,29,3)
            box(17,32,33,36,40)
            monitor(46,13,12)
        elif n == 34:  # pipe runs
            for x in range(8,59,12):
                box(x-2,0,x+2,64,57)
                box(x-3,17,x+3,20,33)
            box(0,9,64,14,43)
        else:  # skylit packing hall
            truss()
            for x in range(0,64,15):
                box(x,0,x+14,rng.integers(9,26),54)
        p = image.resize((64,64), Image.Resampling.LANCZOS)
        light = p.getchannel(1).filter(ImageFilter.GaussianBlur(radius=6))
        p = Image.merge("RGB",(p.getchannel(0),p.getchannel(1),light))
        scenes.append(np.asarray(p, np.float32)/255)
    return np.stack(scenes)


def shell_maps(t, e, x, y, dye):
    """Model the substrate independently of the opening and metalwork."""
    kind = e.shell
    grit = t.fine-.5
    grain = t.noise(211,208)-.5
    streaks = t.noise(117,16)-.5
    rowshade = t.noise(8,24)-.5
    edge = np.minimum(np.minimum(x,1-x),np.minimum(y,1-y))
    seam = 1-ramp(edge, .003,.018)
    colour = tone(e.cladding)
    board = .97 + .08*(dye-.5) + .089*streaks + .061*rowshade
    metal = 0.
    rough = .76+.12*grain
    relief = .59+.02*grit
    shadow = .99-.08*seam
    if kind in ("stock","brick","ashlar","tile","glaze","shake"):
        cols,rows,offset = {
            "brick": (7,13,.5), "stock": (8,11,.5), "ashlar": (4,6,.5),
            "tile": (6,7,0), "glaze": (5,10,.5), "shake": (7,6,.5),
        }[kind]
        a,b,unit = t.course(8*cols,8*rows,offset)
        joint = np.minimum(np.minimum(a,1-a)/cols,np.minimum(b,1-b)/rows)
        bevel = ramp(joint,.0005,.016)
        if kind == "shake":
            bevel *= .63+.37*ramp(b,.015,.88)
        speckle = .099*grain+.091*grit
        board = .99+.205*(unit-.5)+.058*rowshade+speckle
        if kind in ("glaze","tile"):
            rough = .27 + .42*(1-bevel) + .093*(unit-.5)
            board = .99+.13*(unit-.5)+.029*grain
            speckle *= .2
        mortar = np.array([.56,.52,.45]) if kind == "stock" else colour*.66
        pigment = blend(mortar,rgb(board,colour),bevel[...,None])
        relief += .051*(unit-.5)+.25*speckle-.142*(1-bevel)
        shadow -= .13*(1-bevel)
    elif kind in ("slab","stucco","flute","pebble"):
        pits = 1-ramp(grain*.68+grit*.32,-.37,-.25)
        board += .11*grain+.04*grit-.104*pits
        relief += .05*grain-.069*pits
        if kind == "slab":
            bore = np.hypot(abs(x-.5)-.44, abs(y-.5)-.426)
            tie = 1-ramp(bore,.010,.023)
            board -= .27*tie+.18*seam
            relief -= .145*tie+.126*seam
        if kind == "flute":
            wave = .5+.5*np.cos(2*np.pi*x*13)
            relief += .095*wave-.082*seam
            board += .145*(wave-.59)-.16*seam
        if kind == "pebble":
            chip = .58*grit+.42*grain
            board += .21*chip
            relief += .15*chip
        pigment = rgb(board,colour)
    elif kind in ("wood","lap"):
        along,across = (x,y) if kind=="lap" else (y,x)
        direction = (37,332) if kind=="lap" else (332,37)
        fibre = t.noise(*direction)-.5
        slat = across*9 % 1
        seam = 1-ramp(np.minimum(slat,1-slat),.015,.15)
        bevel = slat if kind=="lap" else np.zeros_like(slat)
        board += .145*fibre+.094*np.sin(9*along+32*fibre)*fibre-.26*seam-.071*bevel
        pigment = rgb(board,colour)
        relief += .11*fibre-.095*seam-.069*bevel
        rough -= .162
        shadow -= .17*seam
    else:
        # Continuous sheet cladding, raised folds and open joints.
        assert kind in ("panel","fold","metal","enamel","copper","zinc","rib","rust")
        metal = .68 if kind!="enamel" else .019
        rough = .36+.075*grain
        shadow -= .15*seam
        groove = seam
        if kind in ("fold","rib","zinc","copper"):
            pitch = {"fold":5,"rib":14,"zinc":6,"copper":4}[kind]
            cord = abs((x*pitch)%1-.5)
            profile = 1-ramp(cord,.20,.46) if kind=="fold" else ramp(cord,.25,.44)
            relief += .097*profile
            groove = np.maximum(.44*(1-profile),seam)
        elif kind=="panel":
            groove = np.maximum(seam,1-ramp(abs(x-.5),.004,.016))
        rivet = 1-ramp(np.hypot(abs(x-.5)-.455,abs(y-.5)-.452),.009,.019)
        relief += .068*rivet-.14*seam+.013*streaks
        board += .035*grain-.31*groove-.20*rivet
        pigment = rgb(board,colour)
        if kind in ("rust","copper"):
            bloom = ramp(.6*streaks+.29*grain+.4*(t.noise(54,73)-.5),-.11,.28)
            oxide = (.40,.24,.14) if kind=="rust" else (.26,.48,.435)
            pigment = blend(pigment,np.array(oxide),(.63*bloom)[...,None])
            metal *= 1-.75*bloom
            rough += .35*bloom
            relief += .042*bloom
    wash = ramp(streaks+.19*grain,.07,.45)*(1-ramp(y,.05,.79))
    return pigment*(1-.128*wash)[...,None],relief,rough+.032*wash,shadow,metal


def glazing_bars(u,v,pattern):
    # Recessed main frame, thin opening lights and small ventilators.
    def bar(x, width=.015):
        return 1-ramp(abs(x),width*.43,width+.010)

    def even(cols):
        return bar(((u*cols+.5)%1-.5)/cols,.012)

    if pattern == "twin":
        return bar(u-.5)
    if pattern == "triple":
        return even(3)
    if pattern == "four":
        return even(4)
    if pattern == "tercet":
        return np.maximum(bar(abs(u-.5)-.30),bar(v-.71))
    if pattern == "picture":
        return np.maximum(bar(abs(u-.5)-.295),bar(v-.59)*(abs(u-.5)>.295))
    if pattern == "overlight":
        return np.maximum(bar(v-.74),bar(u-.50)*(v<.74))
    if pattern == "mill":
        return np.maximum(even(4),bar(((v*3+.5)%1-.5)/3,.012))
    if pattern == "clerestory":
        return np.maximum(even(5),bar(v-.46,.022))
    if pattern == "fan":
        return np.maximum(bar(v-.72),np.where(v>.72,bar(abs(u-.5)-1.2*(v-.72)),bar(u-.5)))
    if pattern == "cross":
        return np.maximum(bar(u-.5),bar(v-.57))
    if pattern == "pivot":
        return np.maximum(bar(v-.33),np.where(v<.33,even(4),bar(u-.5)))
    if pattern == "corner":
        return np.maximum(bar(u-.29),bar(v-.62)*(u<.29))
    if pattern == "split":
        return np.maximum(bar(v-.68),np.where(v<.68,even(3),bar(u-.5)))
    if pattern == "sash":
        return np.maximum(bar(v-.47,.026),np.where(v>.47,even(3),bar(u-.5)))
    if pattern == "casement":
        return np.maximum(even(3),bar(v-.57)*(abs(u-.5)>.167))
    if pattern == "quarter":
        return np.maximum(even(4),bar(v-.73))
    if pattern == "sliding":
        return np.maximum(bar(u-.58,.02),bar(v-.77)*(u>.58))
    assert pattern == "six"
    return np.maximum(even(6),bar(v-.71,.021))


def lease_plan(rng,start,end):
    # Balance room frequencies without repeating a furnished suite in
    # a neighbouring bay. Include corners and the wrapping atlas seams.
    rooms = np.full((8,8),-1,dtype=int)
    frequency = np.zeros(36,dtype=int)
    for r in range(8):
        for c in range(8):
            adjacent = {rooms[(r+i)%8,(c+j)%8] for i in (-1,0,1) for j in (-1,0,1)}
            candidates = [s for s in range(start,end) if s not in adjacent]
            pick = min(rng.permutation(candidates), key=lambda s: frequency[s])
            rooms[r,c] = pick
            frequency[pick] += 1
    return rooms


def interiors(t,e,use,u,v,dye):
    # Group adjoining windows into lighting zones but give every room
    # its own curtain, blinds, brightness, and interior. Avoid hard-coded
    # dark windows so occupancy always acts on a complete suite.
    col,row = (t.u*8).astype(int),(t.v*8).astype(int)

    def draw():
        return t.rng.random((8,8),dtype=np.float32)[row,col]

    families = {"office":(0,12),"home":(12,24),"plant":(24,36),"mixed":(0,24)}
    start,end = families[use]
    index = lease_plan(t.rng,start,end)[row,col]
    uu = np.where(draw()>.5,u,1-u)
    ui = np.clip(uu*64,0,63).astype(int)
    vi = np.clip(v*64,0,63).astype(int)
    surface,source,halo = np.moveaxis(suites()[index,vi,ui],-1,0)
    # Partly drawn curtains and ribbed roller shades occlude the light fixture.
    style = draw()
    drop = .19+.68*draw()
    roller = (style<.32)*ramp(v-drop,-.016,.016)
    pleat = .64+.36*np.sin(2*np.pi*u*13.0)
    slat = .68+.32*np.cos(2*np.pi*v*13.0)
    drape = (style>.70)*ramp(abs(u-.5)+.045*v-(.31+.118*draw()),-.015,.015)
    if use in ("office","plant"):
        # Venetian blinds on one side of the window only.
        drape = (style>.84)*ramp(uu,.72,.75)
    reveal = .72+.28*ramp(np.minimum(uu,1-uu),.01,.14)
    veil = .74*roller*(.64+.36*slat)+.78*drape*(.61+.39*pleat)
    falloff = np.exp(-((u-.51)**2*2.7 + (v-.79)**2*2.2))
    # Match the two irradiance ranges of the existing city. The core
    # renderer uses a lower multiplier and a brighter pane texture.
    bounce = (.199+.461*falloff) if e in DISTRICT else (.121+.282*falloff)
    luminosity = bounce*surface+.61*source+1.82*halo
    luminosity *= reveal*(.64+.56*dye)*(1-veil)
    # Tungsten glow and cool fluorescent spill mix along the same floor.
    warmth = t.rng.random((8,3),dtype=np.float32)[row,col//3]*.49+.51*draw()
    if use == "office":
        warmth *= .86
    elif use in ("mixed","home"):
        warmth = .35+.65*warmth
    ambient = blend(np.array([.58,.79,1.]),np.array([1.,.51,.19]),warmth[...,None])
    accent = np.where((index[...,None]%3)==0,np.array([.54,.81,1.]),np.array([1.,.86,.59]))
    # Preserve the source temperature even in exceptionally bright rooms.
    luminosity = np.minimum(.80,luminosity)+.2*(1-np.exp(-5*np.maximum(luminosity-.80,0)))
    lights = blend(ambient,accent,(.69*source)[...,None])*luminosity[...,None]
    # The reflected sky is evaluated by the renderer. The low contrast here
    # represents what a driver can see through the glazing during daylight.
    density = (.56+.34*surface+.17*v+.12*source+.054*halo+.14*dye)*reveal
    glazing = rgb(density,tone(e.glass))
    glazing = blend(glazing,rgb(.46+.12*slat+.14*pleat,(.89,.84,.72)),(.69*veil)[...,None])
    return glazing,lights


def facade(t,e,use):
    x,y,dye = t.course(8,8)
    width,sill,head = e.width*.01,e.sill*.01,e.head*.01
    u,v = (x-.5)/width+.5,(y-sill)/(head-sill)
    x_edge = abs(x-.5)
    side = x_edge-width*.5
    crown = head
    if e.detail in ("arch","segment"):
        rise = .196 if e.detail=="arch" else .087
        crown = head-rise*(1-np.sqrt(np.clip(1-((x-.5)*2/width)**2,0,1)))
    distance = np.minimum(-side,np.minimum(y-sill,crown-y))
    opening = ramp(distance,.013,.032)
    bars = glazing_bars(u,v,e.sash)
    pane = opening*(1-bars)
    frame = ramp(distance,-.015,.002)*(1-opening)+bars*opening
    shadow = ramp(distance,-.061,-.012)
    panel,height,rough,ao,metal = shell_maps(t,e,x,y,dye)
    panel *= (1-.32*shadow)[...,None]
    height -= .162*shadow
    ao -= .14*shadow
    plaster = np.array([.865,.842,.773])
    trim = tone(e.trim)

    def course(mask,colour,lift=.13,alloy=.04,r=.62):
        nonlocal panel,height,rough,metal,ao
        panel = blend(panel,colour,mask[...,None])
        height = blend(height,.59+lift,mask)
        rough = blend(rough,r,mask)
        metal = blend(metal,alloy,mask)
        ao = blend(ao,.965,mask)

    def strip(tangent,start,stop):
        return ramp(tangent-start,-.010,.010)*(1-ramp(tangent-stop,-.010,.010))

    # Blunt front edge below the glass. Weep stains follow the sill ends.
    reveal = 1-ramp(side,.035,.057)
    cap = strip(y,sill-.049,sill-.008)*reveal
    rain = np.exp(-((side-.013)/.041)**2)*ramp(sill-y,.029,.094)*(.4+.6*t.noise(124,37))
    panel *= (1-.22*rain)[...,None]
    course(cap,trim*.76,.091,.53,.42)
    if e.detail in ("arch","segment"):
        stone = strip(y-crown,.003,.054)*(1-ramp(side,.005,.033))
        if e.detail=="arch":
            groove = abs(np.sin(11*np.arctan2(y-head+.19,x-.5)))
            stone *= .60+.40*ramp(groove,.1,.25)
        course(stone,plaster*.88)
    elif e.detail == "drip":
        apron = strip(y,sill-.089,sill-.054)*reveal
        course(apron,plaster*.88,.123,.19,.57)
        drain = strip(abs(x-.5),.378,.419)*strip(y,sill-.074,sill-.055)
        course(drain,trim*.31,.028,.27,.68)
    elif e.detail == "band":
        course(strip(y,.012,sill-.055),tone(e.glass)*.65,.054,.21,.23)
    elif e.detail == "belt":
        course(strip(y,sill*.40,sill*.40+.053),trim,.096,.44,.47)
    elif e.detail == "shutter":
        shutter = strip(side,.032,.162)*strip(y,sill-.03,head+.02)
        louvre = .69+.27*np.cos(2*np.pi*y*15)
        course(shutter,rgb(louvre,trim*.78),.092*louvre,.05,.67)
    elif e.detail == "stripe":
        course(strip(y,.08,.137),np.array([.85,.56,.27]),.016,.12,.43)
        course(strip(y,.16,.194),trim,.031,.13,.48)
    elif e.detail == "vent":
        grille = strip(y,.018,sill-.068)*strip(x,.23,.77)
        fin = .42+.21*np.sin(2*np.pi*y*22)
        course(grille,rgb(fin,trim),.049*fin,.68,.39)
    elif e.detail in ("visor","brow","lintel","hood"):
        wide = np.ones_like(y) if e.detail=="visor" else (1-ramp(side,.046,.069))
        cap_height = .091 if e.detail=="hood" else .053
        hood = strip(y,head+.009,min(.998,head+cap_height))*wide
        course(hood,plaster*.98 if e.detail=="lintel" else trim,.204,.28,.48)
        edge = strip(y,head+.005,head+.018)*wide
        course(edge,trim*.44,.114,.28,.48)
    elif e.detail=="ribs":
        corrugation = strip(y,.018,sill-.067)
        rib = .5+.5*np.cos(2*np.pi*x*19)
        course(corrugation,rgb(.53+.33*rib,trim),.077*rib,.31,.52)
    elif e.detail=="pilaster":
        course(strip(side,.015,.066),plaster*.89,.19,.04,.57)
    elif e.detail=="corbel":
        bracket = strip(side,-.066,.018)*strip(y,sill-.103,sill-.04)
        course(bracket,plaster*.84,.137)
    else:
        assert e.detail in ("sill","fins","rail")
    glass,light = interiors(t,e,use,u,v,dye)
    # Sealed panes bend very slightly. Do not copy the shape of the room
    # onto the outer specular surface.
    panel = blend(panel,glass,pane[...,None])
    curvature = np.sin(np.pi*u)**2*np.sin(np.pi*v)**2
    height = blend(height,.284+.061*curvature,pane)
    gasket = strip(distance,.021,.039)
    panel *= (1-.28*gasket)[...,None]
    ao = blend(ao,.86-.19*gasket,pane)
    metal = blend(metal,0,pane)
    rough = blend(rough,.099+.071*dye+.041*gasket,pane)
    rail_colour = rgb(.75+.19*ramp(y,.023,.82),trim)
    course(frame,rail_colour,-.027,.69,.32)
    if e.detail=="rail":
        railing = strip(y,.29,.327)
        pickets = strip(y,.038,.31)*(1-ramp(abs((x*9)%1-.5),.03,.14))
        barrier = np.maximum(railing,pickets)*reveal
        course(barrier,trim*.62,.186,.76,.29)
        pane *= 1-barrier
    if e.detail=="fins":
        shade = 1-ramp(abs((x*5)%1-.50),.044,.112)
        course(shade,trim,.199,.62,.34)
        pane *= 1-shade
    # Full metalwork occlusion and squared edge coverage keep emitted
    # light inside the opening even on the first few mip levels.
    return panel,height,rough,ao,metal,pane,light*pane[...,None]**2


def bake(destination, only):
    recipes = {PREFIX+e.name:(e,use) for e,use in schedule()}
    if len(recipes)!=60:
        raise ValueError("Expected 60 unique elevations")
    if set(only)-recipes.keys():
        raise ValueError("Unknown elevations: " + ", ".join(sorted(set(only)-recipes.keys())))
    destination.mkdir(parents=True,exist_ok=True)
    for name in only or recipes:
        tile = Tile(512,name)
        maps = material_maps(tile,facade(tile,*recipes[name]))
        if not all(np.isfinite(m).all() for m in maps):
            raise ValueError(f"{name} has a non-finite pixel")
        lamps = maps[3].reshape(8,64,8,64,3).sum(axis=(1,3,4))
        if np.min(lamps)<=0:
            raise ValueError(f"{name} is missing one or more room interiors")
        save_tile(destination / (name+".png"),maps)
        print(name,flush=True)


if __name__=="__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,default=TARGET)
    parser.add_argument("--only",nargs="+",default=[],metavar="MATERIAL")
    args = parser.parse_args()
    bake(args.output,args.only)
