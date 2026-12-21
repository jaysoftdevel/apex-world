#!/usr/bin/env python3
"""Bake original furnished, recessed window backgrounds for Glassport."""
from argparse import ArgumentParser
from pathlib import Path
from math import cos, sin
from random import Random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

from bake_glassport_materials import Tile, material_maps, save_tile

# Matches the second and third suites of finishes.hpp in decoration family order.
SUITES = (
    "hearth galley library drafting tool lift boardroom network bakery orchid strings utility",
    "cinema pantry study newsroom machine landing lecture electronics espresso nursery mixing laundromat"
)
NAMES = " ".join(SUITES).split()
OAK, WALNUT, INK, SLATE, IVORY = "b58053", "664134", "202734", "4b5c69", "f9edda"
GOLD, MINT, OCEAN, WINE, LAMP = "d1aa68", "74a69a", "446476", "a54543", "fff0bc"
SWATCHES = [OAK, WALNUT, IVORY, GOLD, MINT, OCEAN, WINE, "839758", "db8255", "bdcbbe"]
SIDE = 256
SS = 3  # Fine cords, book edges and stair rails survive downsampling.


class Room:
    """Draw in bay coordinates, y increasing towards the ceiling."""
    def __init__(self, name):
        self.rng = Random(name)
        self.palette = []
        self.buffer = Image.new("I", (SIDE*SS, SIDE*SS))
        self.draw = ImageDraw.Draw(self.buffer)
        self.cool = name in "drafting tool lift boardroom network newsroom machine lecture electronics mixing laundromat".split()
        self.tile = Tile(SIDE, "room-"+name)
        self.illumination = np.zeros((SIDE, SIDE, 3), np.float32)
        plaster = self.rng.choice(["9faeb0", "baced4", "87949d"] if self.cool else
                                  ["c5ad8b", "c4bcaa", "c39d81", "b1bdad"])
        self.rect(0, 0, 256, 256, plaster, 0)
        self.rect(0, 244, 256, 256, IVORY, .11)
        self.rect(0, 234, 256, 239, SLATE if self.cool else WALNUT, .19)
        self.rect(0, 0, 256, 28, SLATE if self.cool else WALNUT, .22)
        self.rect(0, 28, 256, 34, IVORY, .17)
        for x in range(-50, 320, 27):
            self.line(x, 0, 128+(x-128)*.78, 28, INK, 1)
        if self.cool:
            for x in (56, 184):
                self.rect(x-31, 228, x+31, 236, INK)
                self.light(x, 227, 56, 4, "dcf8ff")
        else:
            for x in (self.rng.randint(35, 88), self.rng.randint(158, 218)):
                h = self.rng.randint(212, 231)
                self.line(x, 252, x, h, WALNUT)
                self.poly([(x-14, h), (x-6, h+10), (x+6, h+10), (x+14, h)], OAK)
                self.light(x, h, 24, 4, LAMP)

    def paint(self, color, depth, glow):
        self.palette.append((*bytes.fromhex(color), depth, glow))
        return len(self.palette)-1

    def rect(self, x, y, x1, y1, color, z=.22, glow=0):
        self.draw.rectangle((x*SS, y*SS, x1*SS, y1*SS), fill=self.paint(color, z, glow))

    def oval(self, x, y, rx, ry, color, z=.26, glow=0):
        self.draw.ellipse(((x-rx)*SS, (y-ry)*SS, (x+rx)*SS, (y+ry)*SS), fill=self.paint(color, z, glow))

    def line(self, x, y, x1, y1, color, width=1.5, z=.29):
        self.draw.line((x*SS, y*SS, x1*SS, y1*SS), fill=self.paint(color, z, 0), width=round(width*SS))

    def poly(self, points, color, z=.26):
        self.draw.polygon([(x*SS, y*SS) for x,y in points], fill=self.paint(color, z, 0))

    def light(self, x, y, width, height, color, gain=1):
        self.rect(x-width/2, y-height/2, x+width/2, y+height/2, color, .30, .85*gain)
        u, v = self.tile.u*SIDE-x, self.tile.v*SIDE-y
        # A soft cone extending from the fixture, plus a short bloom at the source.
        diffuse = np.exp(-(u/(width+.38*abs(v)+20))**2 - ((v+37)/88)**2)
        hot = np.exp(-(u/(width*.69+7))**2 - (v/(height+8))**2)
        tint = np.array(tuple(bytes.fromhex(color)), np.float32)/255
        self.illumination += ((.53*diffuse+.59*hot)*gain)[..., None]*tint

    def panel(self, x, y, w, h, color=OCEAN, rim=INK, edge=4):
        self.rect(x, y, x+w, y+h, rim, .33)
        self.rect(x+edge, y+edge, x+w-edge, y+h-edge, color, .18)

    def cabinet(self, x, y, w, h, color):
        self.panel(x, y, w, h, color, WALNUT if not self.cool else INK, 2)
        self.line(x+3, y+h-3, x+w-3, y+h-3, IVORY, 1)
        self.rect(x+w*.6, y+h*.72, x+w*.88, y+h*.72+2, GOLD, .42)

    def shelf(self, x, y, w):
        self.rect(x, y-5, x+w, y+1, WALNUT, .44)
        self.rect(x, y, x+w, y+2, GOLD, .39)

    def books(self, x, y, w, h=26):
        limit = x+w
        self.shelf(x, y, w)
        x += 2
        while x<limit-10:
            b = self.rng.randint(3, 10)
            top = y + self.rng.randint(h//2, h)
            self.rect(x, y+2, x+b-1, top, self.rng.choice(SWATCHES), .32)
            self.rect(x+1, top-5, x+b-2, top-4, IVORY, .32)
            if self.rng.random()<.14:
                x += 5
            x += b

    def plant(self, x, y, h, bloom=False):
        for i in range(13):
            end = x+self.rng.uniform(-.42,.42)*h
            top = y+h*self.rng.uniform(.36,1)
            self.line(x, y+h*.16, end, top, "476343", 1.1)
            self.poly([(x+(end-x)*.58, y+(top-y)*.57), (end-h*.11, top-h*.05),
                       (end, top+h*.09), (end+h*.09, top-h*.06)],
                      self.rng.choice(["46583f", "658957", "93b543", "2e544a", "789858"]))
            if bloom and i%2:
                for d in (-4,0,4):
                    self.oval(end+d, top, 3, 5, "e6a3bd")
                self.oval(end, top, 2, 2, LAMP)
        self.poly([(x-.14*h,y), (x+.14*h,y), (x+.19*h,y+.23*h), (x-.19*h,y+.23*h)], OAK)
        self.rect(x-.21*h, y+h*.215, x+.21*h, y+h*.27, IVORY)

    def desk(self, x, y, w):
        for s in [x+7, x+w-11]:
            self.rect(s, 22, s+4, y, INK, .42)
        self.shelf(x,y,w)

    def screen(self, x, y, w, h, theme="4a98b4"):
        self.rect(x-3, y, x+3, y+11, INK)
        self.rect(x-12, y, x+12, y+2, INK)
        self.panel(x-w/2, y+9, w, h, theme, INK, 3)
        self.light(x, y+9+h*.5, w-7, h-7, theme, .68)
        for c in range(3):
            for i in range(5):
                left = x-w*.4+c*w*.28
                line = y+9+h*(.2+i*.14)
                self.rect(left, line, left+w*.23*self.rng.uniform(.35,1), line+1.5, IVORY, .19, .45)

    def picture(self, x, y, w, h):
        self.panel(x, y, w, h, "a5c7c1", WALNUT)
        self.oval(x+w*.68, y+h*.69, w*.11, w*.11, LAMP)
        for c in (OCEAN, "43665b"):
            points=[(x+4, y+4), (x+w-4, y+4)]
            for i in range(7):
                points.append((x+4+(w-8)*(1-i/6), y+h*self.rng.uniform(.2,.72)))
            self.poly(points,c)

    def export(self, target):
        data = np.array(self.palette, np.float32)[np.asarray(self.buffer)]
        data = data.reshape(SIDE, SS, SIDE, SS, 5).mean((1, 3))
        color, depth, lum = data[..., :3]/255, data[..., 3], data[..., 4]
        tile = self.tile
        # Shallow, offset occlusion around furniture and skirting. Do not bake
        # the glass or the foreground sill into the room's parallax surface.
        relief = Image.fromarray((depth*255).astype('uint8'))
        shadow = np.asarray(relief.filter(ImageFilter.GaussianBlur(4)), np.float32)/255
        grain = (tile.noise(94,71)-.5)*.045+(tile.fine-.5)*.033
        ao = np.clip(1-1.6*np.maximum(0,np.roll(shadow,-3,axis=0)-depth), .57, 1)
        falloff = (.73+.27*np.sin(tile.u*np.pi))*(.62+.38*np.sin(tile.v*2.7))
        albedo = color*(falloff+grain)[...,None]
        # The PBR importer takes sRGB diffuse plus linear, untonemapped emission.
        emission = color*(lum[...,None]+(.165+self.illumination)*(falloff*ao)[...,None])
        rough = .89-.47*depth+grain*1.6-.23*lum
        maps = material_maps(tile,(albedo, depth+grain, rough, ao, 0, 1, np.clip(emission,0,1)))
        save_tile(target,maps)


def homes(r, name):
    if name == "hearth":
        # Stone hearth, brass grate, mantelpiece and floor-to-ceiling bookshelves.
        r.rect(55, 24, 164, 238, "9e8170", .09)
        for y in range(35,230,11):
            for x in range(57+(y//11%2)*14,141,25):
                r.rect(x, y, x+23, y+9, r.rng.choice(["947062","b18a69","845849"]))
        r.panel(68, 24, 83, 68, INK, WALNUT, 8)
        r.shelf(49, 103, 120)
        r.picture(76,127,68,71)
        r.light(110,49,60,8,"ff954e")
        for i in range(33):
            x = r.rng.randint(83,137)
            r.oval(x, 49, 4, r.rng.randint(5,20), r.rng.choice(["ffc171","e87432","f9db95"]), .25, .65)
        for x in range(77, 148, 8):
            r.line(x, 31, x, 53, INK, 2)
        r.plant(28, 29, 86)
        for y in (40,80,120,160):
            r.books(169,y,75,35)
    elif name == "cinema":
        r.panel(36, 90, 181, 111, INK, SLATE, 3)
        r.light(126,145,168,92,"52658d",.77)
        r.oval(163,165,14,14,"ffb785",.2,.72)
        for x in range(43,208,9):
            top = r.rng.randint(108,150)
            r.rect(x,99,x+9,top,INK)
            for y in range(103,top-5,6):
                if r.rng.random()<.54:
                    r.rect(x+3,y,x+5,y+2,GOLD,.19,.8)
        for x in (4,223):
            r.rect(x,27,x+26,149,INK)
            for y in (59,103,132):
                r.oval(x+13,y,10,10,SLATE)
                r.oval(x+13,y,6,6,INK)
        for i in range(4):
            r.cabinet(33+i*47,27,47,38,OAK)
        r.light(127,66,182,2,"ff9372",.52)
    elif name == "galley":
        for y in range(90,149,12):
            for x in range(0,256,17):
                r.rect(x,y,x+16,y+11,r.rng.choice([MINT,"9ac5b9","cadace"]))
        for x in range(4,240,41):
            r.cabinet(x,26,41,58,OCEAN)
            if x not in (86,127):
                r.cabinet(x,149,41,60,IVORY)
        r.shelf(2,85,251)
        r.poly([(85,149),(104,177),(104,212),(147,212),(147,177),(168,149)],SLATE)
        r.light(126,147,84,4,"fff5d5")
        for x in (105,147):
            r.rect(x-13,88,x+13,102,INK)
            r.oval(x,102,15,3,SLATE)
        r.plant(210,87,46)
    elif name == "pantry":
        for j in range(5):
            r.cabinet(8+j*48,20,48,53,WALNUT)
        for y in (78,121,164):
            r.shelf(9,y,238)
            for x in range(21,224,21):
                h = r.rng.randint(19,34)
                r.rect(x,y+3,x+15,y+h,r.rng.choice(SWATCHES))
                r.rect(x-1,y+h,x+16,y+h+3,GOLD)
                r.rect(x+3,y+8,x+13,y+15,IVORY)
            r.light(217 if y==121 else 53,y-6,56,2,LAMP,.47)
    elif name == "library":
        for x in (5,87,169):
            r.rect(x,24,x+82,218,WALNUT)
            r.rect(x+5,28,x+77,214,INK)
            for level in range(30,209,36):
                r.books(x+6,level,71,32)
        r.shelf(0,219,256)
        for x in (93,124):
            r.line(x,21,x+46,201,GOLD,4)
        for y in range(36,200,19):
            r.line(90+y*.25,y,121+y*.25,y,OAK,3)
    elif name == "study":
        r.picture(44,118,86,63)
        r.desk(30,75,192)
        r.books(38,77,69)
        for i in range(2):
            r.books(147,139+i*31,96)
        r.line(188,78,201,105,INK,3)
        r.line(201,105,166,121,INK,3)
        r.poly([(148,107),(159,124),(174,123),(179,107)],MINT)
        r.light(162,107,28,5,LAMP)
        r.plant(21,26,45)
    elif name in ("orchid","nursery"):
        for x in range(0,256,42):
            r.rect(x,28,x+2,235,"496859")
        for y in range(31,234,50):
            r.rect(0,y,256,y+2,"496859")
        if name=="orchid":
            for y in (35,120):
                r.shelf(15,y,226)
                for x in (45,108,155,214):
                    r.plant(x,y+2,r.rng.randint(49,78),True)
                r.light(134,y+87,113,3,"ffdfd2",.50)
        else:
            for x in (28,128,220):
                r.plant(x,28,r.rng.randint(108,162))
            for x in (69,172):
                r.line(x,239,x-12,166,WALNUT)
                r.line(x,239,x+12,166,WALNUT)
                r.plant(x,153,62)
            r.light(122,100,46,3,"f6d5aa",.47)
    elif name == "utility":
        r.panel(17,97,128,89,MINT,IVORY)
        r.line(13,163,151,163,INK,3)
        for i in range(5):
            x = 19+26*i
            r.line(x+10,163,x+10,156,WALNUT)
            r.poly([(x,139),(x-3,148),(x+10,157),(x+23,148),(x+20,139),
                    (x+18,143),(x+19,110),(x+1,110),(x+1,143)],SWATCHES[i+2])
        for y in (35,82,129,176):
            r.shelf(167,y,72)
            for i in range(4):
                r.rect(177+i,y+2+i*7,220+i,y+8+i*7,SWATCHES[i+1])
        for x in (4,57,110):
            r.cabinet(x,27,53,55,IVORY)
        r.light(78,95,80,2,"f5ead8",.45)
    elif name == "laundromat":
        for x in (3,66,129,192):
            for y in (26,101):
                r.panel(x,y,62,75,"b5c5ce",SLATE,2)
                for radius,color in [(23,INK),(20,IVORY),(18,OCEAN),(14,INK)]:
                    r.oval(x+31,y+29,radius,radius,color)
                r.oval(x+26,y+35,5,3,MINT,.12,.43)
                r.rect(x+7,y+59,x+53,y+70,SLATE)
                r.rect(x+9,y+62,x+19,y+67,"8affdc",.25,.78)
        r.light(128,184,235,5,"88dbf8",.55)
    else:
        raise ValueError(name)


def work(r, name):
    if name == "drafting":
        r.panel(12,101,154,103,"315876",IVORY)
        for x in range(24,160,14):
            r.line(x,108,x,196,"7796ab",.7)
        for y in range(111,198,12):
            r.line(21,y,159,y,"7796ab",.7)
        for x,y,w,h in [(32,121,113,64),(59,122,1,29),(85,123,1,52),(113,137,28,18)]:
            for j in (0,h):
                r.line(x,y+j,x+w,y+j,IVORY,2)
            for j in (0,w):
                r.line(x+j,y,x+j,y+h,IVORY,2)
        r.desk(15,76,237)
        r.screen(204,77,76,54)
        for x in (42,49,58,66):
            r.line(x-7,35,x,97,IVORY,6)
    elif name == "newsroom":
        for x in (44,126,208):
            r.screen(x,124,80,60,r.rng.choice([MINT,OCEAN,"5983bb"]))
        r.desk(7,70,239)
        for x in (69,190):
            r.screen(x,72,77,47,"4769a0")
        r.light(121,196,160,5,"ff9589",.62)
    elif name == "tool":
        r.panel(29,98,195,102,"965639",INK)
        for x in range(41,221,10):
            for y in range(104,195,10):
                r.oval(x,y,1,1,INK)
        for i in range(11):
            x = 45+i*16
            y = 110+i*3
            r.line(x,y,x,174,IVORY,4)
            r.oval(x,176,6,6,"cdcfca")
            r.oval(x,179,3,5,INK)
            r.oval(x,y,3,6,INK)
        for x in range(8,244,60):
            for y in (28,47,66):
                r.cabinet(x,y,60,19,WINE)
        r.shelf(0,87,256)
        r.light(137,201,170,4,"ffdeb9",.57)
    elif name == "machine":
        r.rect(13,38,243,185,OCEAN)
        r.panel(26,82,151,90,INK,SLATE)
        for x in (67,129):
            for radius,color in [(27,GOLD),(23,OCEAN),(14,SLATE),(6,IVORY)]:
                r.oval(x,134,radius,radius,color)
        r.panel(186,69,46,100,IVORY)
        r.rect(196,123,223,159,INK)
        r.light(208,141,19,21,"82d6b3",.65)
        for x in (198,210,220):
            for y in (85,95,105):
                r.oval(x,y,4,4,WINE if x==220 else INK)
        for x in range(25,164,9):
            r.rect(x,44,x+4,74,INK)
        for x in (24,230):
            r.rect(x,185,x+5,229,SLATE)
    elif name == "lift":
        r.panel(45,28,147,176,"a6b0ad",INK,9)
        for i in (0,1):
            x = 57+i*62
            r.rect(x,39,x+61,188,"849a9b")
            r.rect(x+6,39,x+12,187,"91a9a8")
        r.line(118,32,118,193,INK,3)
        r.panel(203,92,16,36,SLATE,INK,2)
        r.oval(211,115,4,4,"83ffc5",.24,.90)
        r.light(119,208,50,6,"a9ebca",.75)
    elif name == "landing":
        r.picture(30,115,64,69)
        for i in range(10):
            x,y = 26+21*i,38+13*i
            r.rect(x,y-16,x+23,y,WALNUT)
            r.shelf(x,y,24)
            r.line(x,y,x,y+44,INK,2)
        r.line(12,74,234,211,GOLD,6)
        for i in (1,4,7):
            r.light(28+21*i,37+13*i,18,3,LAMP,.36)
    elif name in ("boardroom","lecture"):
        r.panel(36,100,182,103,"d6dedf" if name=="boardroom" else "284846",INK)
        if name=="boardroom":
            r.light(127,152,170,91,"93c9da",.61)
            r.line(51,119,51,189,SLATE,2)
            r.line(51,119,206,119,SLATE,2)
            for i in range(9):
                x = 56+17*i
                r.rect(x,120,x+10,124+r.rng.randint(5,24)+4*i,OCEAN if i<5 else WINE)
            r.plant(18,30,69)
        else:
            for i in range(8):
                y = 118+i*10
                for x in (47,131):
                    r.line(x,y,x+r.rng.randint(16,54),y,IVORY,1)
            r.rect(168,33,218,101,WALNUT)
            r.shelf(162,101,61)
            r.light(128,204,173,4,"c4f6db",.52)
        r.desk(47,70,161)
    elif name == "network":
        for x in range(8,249,61):
            r.panel(x,28,58,176,INK,SLATE)
            for y in range(37,194,12):
                r.rect(x+7,y,x+51,y+7,OCEAN)
                for i in range(6):
                    r.rect(x+9+7*i,y+2,x+11+7*i,y+4,r.rng.choice([MINT,GOLD,INK]),.15,.85)
            for i in range(3):
                y = 60+40*i
                r.line(x+8,y,x+36,y-14,OAK,2)
                r.line(x+36,y-14,x+43,y+13,OAK,2)
        r.light(128,204,230,4,"50c6fe",.43)
    elif name == "electronics":
        for x in (8,70,132,194):
            r.panel(x,127,56,58,MINT,INK)
            for j in range(5):
                r.line(x+6,131+10*j,x+50,131+10*j,"5a8678",1)
            for i in range(39):
                y = 154+14*sin(i*.36)
                r.rect(x+8+i,y,x+9+i,y+2,LAMP,.1,.76)
        r.desk(4,82,248)
        for i in range(9):
            x = i*27+13
            r.rect(x,84,x+18,113,SLATE)
            r.rect(x+3,103,x+15,110,"92def0",.28,.6)
            r.oval(x+9,93,4,4,INK)
        r.light(124,193,163,4,"fffbea",.55)
    else:
        raise ValueError(name)


def retail(r,name):
    if name=="bakery":
        r.panel(12,117,129,84,"2d433f",WALNUT)
        for i in range(7):
            y = 131+i*9
            r.line(21,y,r.rng.randint(59,100),y,IVORY,1)
            r.line(108,y,128,y,IVORY,1)
        for y in (67,113,159):
            r.shelf(143,y,106)
            for x in (161,195,228):
                r.oval(x,y+15,14,12,OAK)
                for d in (-8,-1,6):
                    r.line(x+d,y+18,x+d+5,y+24,LAMP,2)
            r.light(195,y+36,89,2,LAMP,.47)
        r.panel(7,28,133,77,"97afae",WALNUT)
        for y in (40,71):
            r.shelf(14,y,120)
            for x in range(26,130,21):
                r.oval(x,y+9,9,7,GOLD)
                r.oval(x,y+13,5,4,IVORY)
    elif name=="espresso":
        for y in (135,176):
            r.shelf(38,y,173)
            for x in range(53,208,23):
                r.oval(x+7,y+11,5,5,IVORY)
                r.oval(x+7,y+11,3,3,WALNUT)
                r.rect(x-8,y+5,x+6,y+20,IVORY)
                r.rect(x-10,y+3,x+10,y+5,GOLD)
            r.light(124,y+28,162,3,"ffdaae",.45)
        r.rect(46,71,198,122,WINE)
        r.rect(50,78,194,108,INK)
        for x in (76,121,165):
            r.oval(x,110,7,7,IVORY)
            r.rect(x-6,99,x+6,103,OAK)
            r.rect(x-9,78,x+9,91,IVORY)
        r.shelf(7,67,242)
        r.plant(222,69,69)
    elif name=="strings":
        r.rect(13,127,245,135,OAK)
        r.shelf(17,48,222)
        for i,color in enumerate([GOLD,OAK,WINE]):
            x=52+i*72
            r.oval(x,87,25,30,color)
            r.oval(x,118,20,20,color)
            r.oval(x,106,11,11,INK)
            r.rect(x-6,121,x+6,195,WALNUT)
            r.rect(x-10,187,x+10,211,color)
            r.rect(x-11,75,x+11,79,WALNUT)
            for d in (-3,0,3):
                r.line(x+d,78,x+d,201,IVORY,.8)
            for y in range(131,187,7):
                r.line(x-6,y,x+6,y,GOLD,1)
            r.light(x,217,25,4,LAMP,.49)
    elif name=="mixing":
        for x in range(0,240,28):
            r.rect(x,117,x+24,219,"37344b")
            for y in range(121,216,7):
                r.rect(x,y,x+21,y+2,INK)
        r.panel(32,93,191,92,INK,SLATE)
        for i in range(34):
            x = 43+5*i
            h = 8+abs(cos(i*.22))*42+r.rng.randint(0,16)
            r.rect(x,103,x+3,103+h,"82d0ea",.21,.93)
            r.rect(x,105+h,x+3,108+h,WINE,.21,.9)
        r.light(128,197,192,3,"d692fe",.71)
        r.desk(35,65,194)
    else:
        raise ValueError(name)


def bake(target):
    target.mkdir(exist_ok=True,parents=True)
    for i,name in enumerate(NAMES):
        r=Room(name)
        decorate=(homes,homes,homes,work,work,work,work,work,retail,homes,retail,homes)[i%12]
        decorate(r,name)
        r.export(target/f"room-{name}.png")
    print(f"Baked {len(NAMES)} room backgrounds to {target}")


if __name__=="__main__":
    parser=ArgumentParser(description=__doc__)
    parser.add_argument("--output",type=Path,default=Path(__file__).resolve().parents[2]/"game-assets/assets/glassport/materials")
    bake(parser.parse_args().output)
