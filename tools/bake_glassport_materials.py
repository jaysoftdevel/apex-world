#!/usr/bin/env python3
"""Bake the original Glassport PBR tiles and facade arrays. Requires NumPy and Pillow."""
from argparse import ArgumentParser
from dataclasses import dataclass
from pathlib import Path
import re
from zlib import crc32

import numpy as np
from PIL import Image, ImageDraw


PI = np.pi


def ramp(value, low, high):
    t = np.clip((value - low) / (high - low), 0, 1)
    return t * t * (3 - 2 * t)


def blend(a, b, fraction):
    return a + (b - a) * fraction


def rgb(value, tone):
    return value[..., None] * np.asarray(tone, dtype=np.float32)


def rectangle(x, y, left, right, bottom, top, feather=.016):
    distance = np.minimum(np.minimum(x - left, right - x), np.minimum(y - bottom, top - y))
    return ramp(distance, -feather, feather)


class Tile:
    def __init__(self, size, name):
        self.size = size
        self.rng = np.random.default_rng(crc32(name.encode()))
        axis = (np.arange(size, dtype=np.float32) + .5) / size
        self.u, self.v = np.meshgrid(axis, axis)
        self.fine = self.rng.random((size, size), dtype=np.float32)

    def noise(self, columns, rows):
        u, v = self.u * columns, self.v * rows
        x, y = u.astype(int), v.astype(int)
        dx, dy = u - x, v - y
        dx, dy = dx * dx * (3 - 2 * dx), dy * dy * (3 - 2 * dy)
        field = self.rng.random((rows, columns), dtype=np.float32)
        return blend(
            blend(field[y, x], field[y, (x + 1) % columns], dx),
            blend(field[(y + 1) % rows, x], field[(y + 1) % rows, (x + 1) % columns], dx),
            dy,
        ).astype(np.float32)

    def course(self, columns, rows, offset=0):
        v = self.v * rows
        row = v.astype(int)
        u = self.u * columns + (row % 2) * offset
        col = u.astype(int)
        tiles = self.rng.random((rows, columns), dtype=np.float32)
        return u - col, v - row, tiles[row, col % columns]

    def mineral_chips(self, columns, rows):
        x, y = self.u * columns, self.v * rows
        col, row = x.astype(int), y.astype(int)
        p, q = x - col, y - row
        centers = self.rng.random((rows, columns, 3), dtype=np.float32)
        closest = np.full_like(self.fine, 9.0)
        second = closest.copy()
        tint = np.zeros_like(closest)
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                cell = centers[(row + dy) % rows, (col + dx) % columns]
                u, v = p - dx - (.14 + .72 * cell[..., 0]), q - dy - (.14 + .72 * cell[..., 1])
                # Blend round and diamond distances to get fractured mineral faces.
                distance = .66 * np.hypot(u, v) + .34 * (np.abs(u + .31 * v) + np.abs(v - .26 * u))
                tint = np.where(distance < closest, cell[..., 2], tint)
                second = np.minimum(second, np.maximum(closest, distance))
                closest = np.minimum(closest, distance)
        return closest, second - closest, tint


def blocks(t, tone, layout, columns, rows, worn=.35):
    grit = t.noise(113, 117)
    color = t.noise(38, 39)
    broad = t.noise(7, 9)
    erosion = t.noise(61, 59)
    aggregate = .66 * grit + .34 * t.fine
    x, y, chip = t.course(columns, rows, 0 if layout == "square" else .5)
    edge = np.minimum(np.minimum(x, 1 - x) * min(1, rows / columns),
                      np.minimum(y, 1 - y) * min(1, columns / rows))
    gap = .014 + .012 * worn
    joint = ramp(edge + (erosion - .5) * .056 * worn, gap, gap + .055)
    bevel = ramp(edge, gap, gap + .153)
    moss = ramp(broad * .64 + color * .36, .54, .74) * (1 - bevel) * worn
    base = .67 + .25 * chip + .09 * (aggregate - .5) - .11 * worn * broad
    gritShade = .46 + .17 * erosion - .18 * moss
    shade = blend(gritShade, base, joint)
    value = rgb(shade, tone) + rgb(moss * .085, (.43, .8, .27))
    height = .36 * joint + .23 * bevel + (aggregate * .12 + color * .17) * joint
    rough = .79 + .081 * aggregate + .12 * (1 - joint) + .043 * worn * moss
    occlusion = .60 + .22 * joint + .18 * bevel
    retention = .20 + .58 * (1 - bevel) + .12 * broad
    return value, height, rough, occlusion, 1, retention


def wall_masonry(t, tone, layout, columns, rows, worn, glaze=0):
    color, height, rough, occlusion, metal, retention = blocks(t, tone, layout, columns, rows, worn)
    freckles = t.noise(211, 191)
    pits = ramp(t.noise(176, 173), .63, .93) * (1 - .73 * glaze)
    face = ramp(height, .37, .68)
    kiln = t.noise(38, 67)
    salt = ramp(t.noise(64, 13) * t.noise(17, 26), .24, .62) * worn
    color *= (1 + face * (.12 * (kiln - .5) + .075 * (freckles - .5) - .16 * pits))[..., None]
    color += rgb(.096 * salt * (1 - .57 * face), (.90, .85, .74))
    return (color, height + face * (.058 * freckles - .078 * pits - .037 * glaze * kiln),
            rough - .41 * glaze * face + .067 * pits + .025 * salt,
            occlusion - .083 * pits * face, metal, np.clip(retention + .12 * salt - .28 * glaze * face, 0, 1))


def rolled_asphalt(t):
    # Keep distinctive features below a metre. Road-scale patching and tire
    # wear belong to the world-space mesh so their silhouettes never tile.
    distance, boundary, mineral = t.mineral_chips(379, 397)
    mortar = t.noise(211, 197)
    fines = t.noise(487, 541)
    packing = blend(t.noise(43, 47), t.noise(127, 139), .44)
    chippings = (1 - ramp(distance + (fines - .5) * .09, .18, .48)) * ramp(boundary, .029, .139)
    granite = ramp(mineral, .32, .91) * chippings
    pores = (1 - ramp(boundary, .047, .148)) * ramp(1 - packing, .25, .79) * (1 - .55 * fines)
    bitumen = ramp(.64 * packing + .36 * mortar, .48, .83)
    dust = ramp(.71 * fines + .29 * mortar, .53, .87) * (1 - .59 * chippings)
    shade = .397 + .043 * mortar + .030 * packing + chippings * (.030 + .144 * mineral)
    shade += .027 * (fines - .5) - .081 * pores - .045 * bitumen
    color = rgb(shade, (.992, 1., 1.016))
    color += rgb(.057 * granite + .031 * dust, (1., .888, .748))
    height = .28 + .106 * mortar + .037 * fines + .237 * chippings - .116 * pores - .028 * bitumen
    rough = .859 + .072 * mortar + .069 * pores + .047 * dust - .11 * bitumen - .062 * granite
    retention = .16 + .50 * pores + .30 * bitumen + .11 * packing - .074 * granite - .093 * dust
    return color, height, rough, 1 - .13 * pores, 1, retention


def worn_paving(t, tone, layout, columns, rows, worn):
    color, height, rough, occlusion, metal, retention = blocks(t, tone, layout, columns, rows, worn)
    grain = t.noise(98, 113)
    dist, edge, tint = t.mineral_chips(82, 91)
    mineral = (1 - ramp(dist, .19, .40)) * ramp(edge, .04, .16) * (.44 + .56 * tint)
    streak = ramp(t.noise(58, 12) * .63 + t.noise(12, 12) * .37, .49, .76)
    pits = (1 - ramp(t.noise(137, 129), .20, .43)) * ramp(grain, .4, .72)
    eased = ramp(height, .41, .66)
    polish = ramp(t.noise(18, 19), .50, .79) * eased
    lichen = ramp(t.noise(27, 21), .56, .84) * (1 - eased) * worn
    color *= (1 + (.096 * mineral - .084 * streak - .067 * (1 - eased) - .095 * pits))[..., None]
    color += rgb(.08 * lichen, (.51, .61, .38))
    return (color, height + .076 * mineral - .036 * streak - .10 * pits,
            rough - .129 * polish + .051 * streak + .065 * pits,
            occlusion * (1 - .085 * pits), metal,
            np.clip(retention + .142 * streak - .13 * polish + .18 * pits, 0, 1))


def sidewalk_slab(t):
    color, height, roughness, occlusion, metal, retention = worn_paving(
        t, (.97, .963, .92), "staggered", 4, 4, .36)
    distance, boundary, pigment = t.mineral_chips(117, 129)
    grain = (1 - ramp(distance, .18, .35)) * ramp(boundary, .055, .18) * ramp(height, .46, .74)
    trowel = t.noise(118, 49) * .54 + t.noise(91, 77) * .46
    salt = ramp(t.noise(17, 26) * .58 + t.noise(93, 91) * .42, .56, .80)
    polish = ramp(height, .59, .76) * ramp(t.noise(13, 17), .40, .80)
    color *= (1 + .20 * grain * (pigment - .57) + .11 * (trowel - .5) - .035 * polish)[..., None]
    color += rgb(.055 * salt, (.93, .95, .88))
    return (color, height + grain * (.059 - .11 * pigment) + .072 * (trowel - .5),
            np.clip(roughness + .078 * salt - .095 * polish + .11 * grain, .66, 1),
            occlusion, metal, np.clip(retention + .12 * salt - .21 * polish, 0, 1))


def plaster(t, tone, grain, streaks, formed=0):
    pinholes = ramp(t.noise(121, 131), .62, .94)
    splatter = t.noise(62, 57)
    patch = t.noise(7, 11)
    rain = t.noise(33, 5) * t.noise(7, 13)
    runs = ramp(rain, .31, .59) * streaks
    # Concrete cast in boards retains horizontal seams and occasional tie holes.
    x, y, tile = t.course(4, 9)
    seam = 1 - ramp(np.minimum(y, 1 - y), .006, .066)
    ties = 1 - ramp(np.hypot(x - .46, y - .35), .057, .12)
    tooling = np.sin((t.u * 31 + patch * .12) * 2 * PI) * .5 + .5
    relief = .17 + (.28 * splatter - .16 * pinholes + .075 * t.fine) * grain
    shade = .83 + .09 * patch + .065 * splatter - .098 * grain * pinholes - .26 * runs
    relief += formed * (.11 * tooling - .25 * seam - .24 * ties)
    shade += formed * (.11 * (tile - .5) - .17 * seam - .18 * ties)
    return rgb(shade, tone), relief, .82 + .15 * splatter, 1 - .11 * grain * pinholes - .24 * formed * ties, 1, .62 + rain * .28


def board_cast_concrete(t, tone):
    color, height, rough, occlusion, metal, retention = plaster(t, tone, .51, .58, .65)
    ridges = t.noise(14, 167)
    small = t.noise(124, 115)
    seams = 1 - ramp(np.abs(np.sin(t.v * 9 * PI)), .009, .083)
    streak = ramp(.64 * t.noise(71, 8) + .36 * small, .55, .81)
    pinholes = ramp(ridges * .68 + small * .32, .63, .89)
    color *= (1 + .058 * (ridges - .5) - .10 * streak - .061 * seams)[..., None]
    return (color, height + .063 * ridges - .062 * pinholes, rough - .09 * streak + .055 * pinholes,
            occlusion - .037 * pinholes, metal, np.clip(retention + .11 * seams - .096 * streak, 0, 1))


def panels(t, tone, form, divisions, ageing, metal=1):
    grain = t.noise(111, 17) if form != "lap" else t.noise(19, 137)
    run = t.noise(7, 31) * t.noise(17, 6)
    patch = t.noise(13, 11)
    u, v = t.u, t.v
    if form == "lap":
        x, phase, tint = t.course(2, divisions, .5)
        rib = ramp(phase, 0, .12) * (1 - .52 * phase)
        join = ramp(np.minimum(x, 1 - x), .004, .017)
    else:
        phase = (u * divisions) % 1
        if form in ("corrugated", "roof"):
            rib = .5 - .5 * np.cos(phase * 2 * PI)
        elif form == "standing":
            rib = np.power(np.cos(phase * PI), 18)
        else:
            rib = rectangle(phase, np.full_like(phase, .5), .26, .74, 0, 1, .052)
        seam = np.abs(np.sin(v * 3 * PI))
        join = ramp(seam, .014, .085)
        tint = t.noise(divisions, 3)
    eroded = ramp(run * .67 + grain * .33, .38, .68) * ageing
    height = .49 * rib + .22 * join + .18 * grain - .19 * eroded
    shade = .71 + .13 * (rib - .4) + .12 * (grain - .5) + .14 * (tint - .5) - .29 * eroded - .15 * (1 - join)
    value = rgb(shade, tone) + rgb(.13 * eroded, (.78, .77, .69))
    rough = .68 + .17 * patch + .16 * eroded
    return value, height, rough, .75 + .20 * join + .05 * rib, np.clip(metal - .42 * eroded, 0, 1), .86 - .25 * grain


def metal_panels(t, tone, form, divisions, ageing):
    color, height, rough, occlusion, metal, retention = panels(t, tone, form, divisions, ageing)
    dist, edge, tint = t.mineral_chips(53, 61)
    blooms = ramp(t.noise(16, 23), .50, .77) * ageing
    crystalline = ramp(edge, .04, .20) * (1 - ramp(dist, .17, .55))
    brush = t.noise(183, 15) - .5
    color *= (1 + .127 * crystalline * (tint - .37) + .043 * brush - .11 * blooms)[..., None]
    return (color, height + .037 * brush + .040 * crystalline - .034 * blooms,
            rough - .148 * crystalline + .12 * blooms, occlusion, metal * (1 - .28 * blooms),
            np.clip(retention + .10 * blooms, 0, 1))


def wood(t, tone, planks, horizontal=False, parquet=False):
    u, v = (t.v, t.u) if horizontal else (t.u, t.v)
    if parquet:
        flip = (np.floor(u * 4) + np.floor(v * 4)) % 2 == 1
        u, v = np.where(flip, v, u), np.where(flip, u, v)
    patch = t.noise(9, 7)
    line = (u * planks) % 1
    grain = t.noise(124, 13) if not horizontal else t.noise(14, 121)
    arc = .5 + .5 * np.sin((u * 35 + patch * .48 + .073 * np.sin(v * 4 * PI)) * 2 * PI)
    knot = ramp(t.noise(17, 9), .72, .92)
    slats = ramp(np.minimum(line, 1 - line), .007, .037)
    end = 1 - ramp(abs((v * 3 + np.floor(u * planks) * .25) % 1 - .5), .001, .013)
    edge = slats * end
    shade = .67 + .13 * grain + .11 * arc - .28 * (1 - edge) - .127 * knot + .13 * (patch - .5)
    return rgb(shade, tone), .44 * edge + .20 * grain + .145 * arc - .19 * knot, .79 + .15 * patch, .73 + .27 * edge, 1, .85 - .32 * edge


def bark(t, tone, kind):
    fissures = t.noise(38 if kind != "fruit" else 61, 8 if kind != "fruit" else 16)
    scales = t.noise(32, 49)
    lichen = ramp(t.noise(27, 19) * .70 + t.noise(77, 81) * .30, .53, .83)
    grain = t.noise(139, 65)
    if kind == "birch":
        lenticel = ramp(t.noise(14, 111), .69, .87) * ramp(scales, .39, .76)
        shade = .84 + .12 * scales - .61 * lenticel - .12 * lichen
        relief = .39 * scales + .17 * grain - .29 * lenticel
    elif kind == "plane":
        # Thin scales peel off to reveal paler bark beneath. Fine fractures follow the trunk grain.
        _, join, plate_tone = t.mineral_chips(9, 14)
        edge = ramp(join + (scales - .5) * .16, .025, .24)
        peeled = ramp(plate_tone * .73 + scales * .27, .38, .77)
        fissure = (1 - edge) * ramp(fissures, .31, .75)
        old_bark = rgb(.46 + .12 * scales + .073 * grain, (.92, .85, .72))
        exposed = rgb(.65 + .13 * scales + .054 * grain, (1., .94, .79))
        color = blend(old_bark, exposed, peeled[..., None])
        color += rgb(.102 * lichen, (.51, .67, .39))
        color *= (1 - .27 * fissure)[..., None]
        relief = .25 * edge + .22 * (1 - peeled) + .14 * grain - .092 * fissure
        return color * np.asarray(tone), relief, .78 + .15 * grain + .07 * (1 - peeled), .90 - .21 * fissure, 1, 1
    else:
        ridges = ramp(fissures + .22 * scales, .29, .69)
        shade = .38 + .31 * ridges + .18 * scales - .074 * lichen
        relief = .54 * ridges + .24 * scales
    color = rgb(shade, tone) + rgb(.072 * lichen, (.65, .79, .42))
    return color, relief, .85 + .12 * grain, .67 + .18 * scales + .15 * fissures, 1, 1


def leaves(t, tone, columns, rows, shape):
    # Each tile contains many leaflets with curl, a midrib and layered silhouettes.
    base = t.noise(11, 13)
    ripple = t.noise(71, 73)
    x, y, tint = t.course(columns, rows, .5)
    x, y = x - .5, y - .5
    tilt = np.where(tint > .5, .42, -.42)
    xx, yy = x * .90 + y * tilt, y * .89 - x * tilt
    blade = 1 - ramp((xx * shape) ** 2 + (yy * 2.17) ** 2, .57, 1.16)
    midrib = (1 - ramp(abs(xx), .012, .060)) * blade
    sideVeins = (1 - ramp(abs(np.sin((np.abs(xx) + yy * .76) * 16 * PI)), .07, .36)) * blade
    top = .49 + .22 * tint + .18 * ripple + .10 * base
    shade = .39 + .12 * ripple + .074 * base + blade * (top - .39) + .07 * midrib + .028 * sideVeins
    relief = .56 * blade + .19 * midrib + .09 * sideVeins + .12 * ripple + .04 * t.fine
    return rgb(shade, tone), relief, .79 + .17 * ripple - .12 * blade, .54 + .46 * blade, 1, 1


def earth(t, tone, grass, grains, ripples=0):
    patches = t.noise(7, 9)
    coarse = t.noise(41, 38)
    individual = t.noise(92, 123)
    stone, edge, pigment = t.mineral_chips(82, 76)
    chips = (1 - ramp(stone, .16, .40)) * ramp(edge, .031, .16)
    fibers = t.noise(121, 62) * .61 + t.noise(77, 41) * .39
    roots = t.noise(27, 62) * .68 + t.noise(39, 41) * .32
    blades = ramp(.73 * fibers + .27 * patches, .44, .70)
    sediment = .5 + .5 * np.sin((t.v * 13 + patches * .42) * 2 * PI)
    organic = ramp(.46 * coarse + .54 * patches, .34, .68) * grass
    thatch = grass * ramp(roots, .54, .77) * (1 - .7 * blades)
    lip = .10 + .19 * pigment
    shade = .47 + .129 * coarse + grains * lip * chips + .144 * organic + .11 * blades * grass
    shade += ripples * .071 * sediment + .063 * individual
    height = .22 * coarse + grains * .36 * chips + grass * (.31 * blades + .10 * roots)
    height += .105 * individual + ripples * .185 * sediment
    color = rgb(shade, tone) + rgb(organic * .078, (.50, .83, .33)) + rgb(.09 * thatch, (.79, .63, .32))
    return (color, height, .85 + .11 * individual - .074 * chips * grains + .053 * thatch,
            .76 + .13 * chips + .11 * blades, 1, .47 + .38 * coarse - .13 * chips * grains)


def cut_turf(t):
    # Cross the short blade directions so the turf never has one combed grain.
    clumps = t.noise(29, 33)
    moisture = t.noise(9, 11)
    blades = np.maximum(t.noise(117, 59), t.noise(63, 123))
    blades = ramp(.84 * blades + .16 * clumps, .52, .87)
    thatch = ramp(t.noise(46, 61) * .61 + (1 - moisture) * .39, .53, .78) * (1 - .86 * blades)
    shade = .42 + .099 * clumps + .12 * blades + .061 * t.fine
    color = rgb(shade, (.76, 1., .53)) + rgb(.18 * thatch, (.90, .69, .34))
    color *= (1 - .12 * moisture)[..., None]
    relief = .22 * clumps + .32 * blades + .061 * t.fine
    return color, relief, .95 - .13 * blades + .038 * thatch, .78 + .19 * blades, 1, .46 + .42 * moisture


def stamped(t, tone, profile, divisions):
    x, y, tint = t.course(divisions, divisions)
    grain = t.noise(111, 97)
    broad = t.noise(11, 13)
    if profile == "studs":
        top = 1 - ramp(np.hypot(x - .5, y - .5), .19, .39)
    elif profile == "ribs":
        top = ramp(y, .17, .34) * (1 - ramp(y, .70, .86))
    else:
        turn = np.where((x > .5) == (y > .5), 1, -1)
        top = rectangle(x + turn * .46 * (y - .5), y, .33, .67, .09, .91, .11)
    shade = .51 + .15 * top + .12 * tint + .10 * broad + .06 * t.fine
    return rgb(shade, tone), .70 * top + .17 * grain, .83 + .145 * grain - .097 * top, .71 + .29 * top, .83 + .16 * top, .70 + .26 * top


def ripples(t, tone, pace, roughness):
    u, v = t.u, t.v
    bands = t.noise(7, 11)
    chop = t.noise(23, 19)
    trough = np.cos(2 * PI * (u * pace + v * (pace + 2)) + bands * 3.08)
    cross = np.sin(2 * PI * (u * (pace + 7) - v * pace) + chop * 1.63)
    drift = np.cos(2 * PI * (u * (pace - 4) + v * 3) + bands * 1.78)
    capillary = np.sin(2 * PI * (u * (pace + 18) + v * (pace - 3)) + chop * 2.3)
    swell = .47 + .208 * trough + .066 * cross + .092 * drift + .017 * capillary * chop
    return (rgb(.915 + .036 * bands - .033 * chop, tone), swell,
            roughness + .073 * bands + .028 * chop, .992 + .008 * bands, 1, .93 + .07 * bands)


def finish(t, tone, family):
    broad = t.noise(7, 11)
    grain = t.noise(97, 101)
    drip = t.noise(41, 6) * t.noise(6, 11)
    if family == "paint":
        edge, seam, tint = t.mineral_chips(57, 48)
        flake = (1 - ramp(edge, .14, .35)) * ramp(tint + .18 * broad, .63, .89)
        wear = ramp(t.noise(16, 43), .44, .75) * ramp(t.noise(27, 24), .42, .78)
        beads = ramp(.81 * t.noise(111, 121) + .19 * t.fine, .63, .91) * (1 - flake)
        fine_seams = (1 - ramp(seam, .012, .047)) * wear
        value = .91 + .062 * beads - .37 * flake - .17 * wear - .095 * fine_seams
        return (rgb(value, tone), .46 - .24 * flake + .083 * beads - .08 * wear - .054 * fine_seams,
                .82 + .095 * grain - .129 * beads + .070 * wear, .995 - .09 * flake,
                1, .43 + .42 * flake + .15 * wear)
    if family == "glass":
        smear = ramp(drip, .38, .67)
        film = ramp(.79 * t.noise(48, 7) + .21 * grain, .55, .84)
        value = .98 - .062 * smear - .021 * broad - .037 * film
        return (rgb(value, tone), .59 + .015 * grain + .038 * smear + .010 * film,
                .78 + .13 * smear + .073 * film, .993 + .007 * grain, 1, 1)
    if family == "sign":
        dist, _, tint = t.mineral_chips(42, 48)
        beads = (1 - ramp(dist, .16, .40)) * (.44 + .56 * tint)
        film = ramp(.52 * broad + .48 * drip, .44, .75)
        return (rgb(.951 + .039 * beads - .084 * film, tone), .46 + .042 * beads - .017 * film,
                .877 - .15 * beads + .084 * film, 1, 1, .52 + .26 * film)
    if family in ("rubber", "roof"):
        x, y, _ = t.course(5, 8, .5)
        seam = ramp(np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)), .006, .025)
        pepper = ramp(grain * .7 + t.fine * .3, .57, .79)
        value = .49 + .25 * grain + .095 * pepper - .079 * (1 - seam) - .09 * drip
        return rgb(value, tone), .23 * seam + .35 * pepper + .09 * t.fine, .85 + .13 * grain, .79 + .20 * seam, 1, .67 + .26 * drip
    oxidized = ramp(.58 * t.noise(23, 26) + .20 * grain + .22 * drip, .42, .72)
    crystal = ramp(t.noise(57, 59) * .78 + grain * .22, .39, .74)
    shade = .71 + .16 * crystal - .21 * oxidized + .12 * grain
    return rgb(shade, tone), .28 * crystal + .17 * grain - .115 * oxidized, .65 + .28 * oxidized, .82 + .17 * crystal, .91 - .47 * oxidized, .56 + .31 * oxidized


def interior(t, tone, family):
    grain = t.noise(113, 109)
    dye = t.noise(13, 11)
    u, v = t.u, t.v
    if family == "blind":
        y = (v * 15) % 1
        relief = ramp(y, .12, .32) * (1 - .47 * y)
        braid = t.noise(23, 101)
        shade = .68 + .21 * relief + .075 * braid
    elif family == "linen":
        fold = .5 + .5 * np.sin(2 * PI * (u * 16 + dye * .25))
        weave = (np.sin(u * 142 * PI) * np.cos(v * 134 * PI) + 1) * .5
        relief = .49 * fold + .13 * weave
        shade = .62 + .23 * fold + .08 * weave
    elif family == "paper":
        x, y, ink = t.course(10, 11, .5)
        floral = ramp((np.cos(x * 4 * PI) * np.sin(y * 3 * PI) + 1) * .5, .66, .89)
        relief = .12 * floral
        shade = .94 - .30 * floral + .047 * ink
    else:
        x, y, ink = t.course(3 if family == "stock" else 4, 4)
        large = rectangle(x, y, .09, .91, .10, .90)
        label = rectangle(x, y, .14, .84, .18, .50)
        type_rows = rectangle(x, y, .21, .77, .21, .44) * ((y * 33) % 1 < .27)
        if family == "packaging":
            relief = .24 * large
            shade = .62 + .22 * ink + .27 * label - .29 * type_rows
        elif family == "files":
            relief = .32 * large
            shade = .66 + .11 * large + .17 * label - .16 * type_rows
        elif family == "acoustic":
            d = np.hypot((u * 28) % 1 - .5, (v * 36) % 1 - .5)
            hole = 1 - ramp(d, .11, .33)
            relief = .39 * large - .25 * hole
            shade = .63 + .19 * large - .25 * hole
        else:
            relief = .33 * large
            shade = .69 + .19 * large - .13 * dye
    return rgb(shade + .07 * (grain - .5), tone), relief + .075 * grain, .79 + .19 * grain, .77 + .21 * np.clip(shade, 0, 1), 1, 1


@dataclass(frozen=True)
class FacadePattern:
    name: str
    cladding: str
    wall: tuple
    glass: tuple
    opening: tuple
    panes: int
    transom: float
    glass_roughness: float


URBAN_FACADES = {
    "curtain": (
        FacadePattern("blue-steel", "steel", (.40, .52, .66), (.59, .78, .96), (.059, .095, .957), 3, .81, .21),
        FacadePattern("bronze-louvers", "louvers", (.69, .54, .38), (.94, .80, .61), (.105, .180, .869), 2, .65, .25),
        FacadePattern("jade-spandrel", "spandrel", (.44, .64, .57), (.69, .95, .86), (.032, .273, .965), 2, .64, .19),
        FacadePattern("smoked-mullion", "fins", (.29, .33, .39), (.64, .70, .83), (.067, .071, .929), 4, .77, .16),
        FacadePattern("opal-glass", "porcelain", (.82, .88, .91), (.92, .99, 1.0), (.052, .197, .953), 2, .93, .38),
        FacadePattern("copper-fins", "fins", (.79, .53, .36), (.93, .88, .79), (.167, .095, .932), 1, .61, .24),
        FacadePattern("silver-ribbon", "ribbon", (.72, .79, .84), (.78, .91, .99), (.037, .329, .877), 4, .81, .24),
        FacadePattern("midnight-glass", "spandrel", (.21, .29, .37), (.43, .66, .90), (.034, .136, .937), 3, .66, .14),
        FacadePattern("porcelain-grid", "porcelain", (.76, .83, .78), (.90, .95, .87), (.19, .113, .935), 2, .74, .22),
    ),
    "brick": (
        FacadePattern("terracotta", "brick", (.85, .54, .38), (.83, .91, .94), (.171, .170, .912), 2, .52, .29),
        FacadePattern("limestone", "ashlar", (.90, .85, .71), (.84, .89, .95), (.154, .143, .860), 3, .71, .31),
        FacadePattern("glazed-ceramic", "tile", (.45, .58, .63), (.72, .87, .96), (.119, .151, .885), 2, .61, .24),
        FacadePattern("red-sandstone", "sandstone", (.78, .46, .33), (.91, .86, .73), (.193, .151, .916), 3, .68, .28),
        FacadePattern("basalt-ashlar", "splitface", (.39, .43, .47), (.77, .86, .97), (.166, .243, .873), 2, .72, .29),
        FacadePattern("cream-glazed-brick", "glazed-brick", (.92, .84, .62), (.89, .88, .81), (.141, .189, .844), 2, .54, .27),
        FacadePattern("fluted-limestone", "fluted", (.87, .80, .67), (.81, .88, .94), (.257, .151, .925), 1, .75, .30),
        FacadePattern("yellow-stock", "stock-brick", (.83, .69, .43), (.84, .89, .85), (.166, .156, .861), 3, .64, .32),
        FacadePattern("blue-faience", "porcelain", (.36, .51, .65), (.84, .90, .96), (.127, .213, .898), 2, .73, .24),
    ),
    "home": (
        FacadePattern("cream-clapboard", "clapboard", (.91, .89, .77), (.92, .91, .85), (.176, .213, .784), 3, .55, .28),
        FacadePattern("sage-shutters", "shutters", (.74, .82, .72), (.79, .91, .88), (.271, .182, .865), 2, .43, .30),
        FacadePattern("lime-arch", "render", (.94, .91, .85), (.91, .92, .95), (.192, .142, .941), 2, .72, .32),
        FacadePattern("cedar-shingle", "shingles", (.76, .55, .39), (.88, .86, .78), (.225, .185, .814), 2, .52, .29),
        FacadePattern("painted-batten", "batten", (.54, .64, .75), (.87, .93, .99), (.200, .212, .907), 2, .53, .27),
        FacadePattern("ivory-roughcast", "roughcast", (.88, .84, .73), (.92, .88, .83), (.193, .149, .868), 2, .74, .35),
        FacadePattern("brick-arch", "arched-brick", (.73, .44, .40), (.88, .85, .80), (.167, .200, .944), 2, .72, .30),
        FacadePattern("seafoam-siding", "siding", (.58, .77, .71), (.81, .93, .91), (.172, .255, .842), 2, .64, .27),
        FacadePattern("slate-hung", "slate", (.45, .51, .58), (.86, .92, .97), (.248, .210, .905), 2, .74, .31),
    ),
    "industrial": (
        FacadePattern("zinc-clerestory", "zinc", (.59, .68, .75), (.76, .88, .92), (.093, .582, .926), 4, .58, .34),
        FacadePattern("warehouse", "clapboard", (.70, .62, .52), (.88, .81, .71), (.123, .245, .807), 3, .60, .35),
        FacadePattern("precast-ribbon", "precast", (.76, .78, .76), (.76, .82, .92), (.043, .359, .690), 4, .84, .33),
        FacadePattern("ribbed-aluminum", "ribbed", (.63, .73, .79), (.87, .93, .96), (.116, .405, .704), 5, .76, .28),
        FacadePattern("weathering-steel", "corten", (.64, .36, .25), (.85, .82, .70), (.182, .463, .829), 2, .64, .34),
        FacadePattern("sawtooth-clerestory", "sawtooth", (.55, .61, .62), (.87, .95, .96), (.077, .593, .947), 4, .92, .31),
        FacadePattern("enamel-trim", "enamel", (.35, .50, .48), (.85, .93, .89), (.136, .298, .734), 3, .66, .30),
        FacadePattern("splitface-block", "splitface", (.60, .57, .51), (.84, .87, .87), (.237, .284, .877), 3, .78, .35),
        FacadePattern("insulated-panel", "insulated", (.77, .78, .70), (.90, .93, .90), (.056, .367, .774), 5, .58, .32),
    ),
}


def urban_cladding(t, x, y, detail, grain):
    masonry = {
        "brick": (6, 9, .044), "ashlar": (2, 4, .081), "tile": (4, 6, .069),
        "sandstone": (3, 5, .10), "splitface": (3, 4, .12), "glazed-brick": (5, 8, .064),
        "stock-brick": (6, 11, .049), "arched-brick": (5, 8, .060), "porcelain": (3, 4, .083),
    }
    if detail in masonry:
        columns, rows, ridge = masonry[detail]
        course = y * rows
        stagger = 0 if detail in ("tile", "porcelain") else .5
        brick = (x * columns + (np.floor(course) % 2) * stagger) % 1
        joint = np.minimum(np.minimum(brick, 1 - brick), abs(np.sin(course * PI)) * .27)
        rugged = .052 if detail in ("sandstone", "splitface", "stock-brick") else .014
        relief = ramp(joint + (grain - .5) * rugged, .012, ridge)
        if detail in ("sandstone", "splitface", "stock-brick"):
            relief *= .68 + .27 * grain + .05 * t.noise(124, 163)
        return relief
    if detail in ("render", "roughcast"):
        return .67 + .33 * grain if detail == "render" else .49 + .34 * grain + .17 * t.noise(221, 193)
    if detail in ("clapboard", "siding"):
        phase = (y * (9 if detail == "clapboard" else 6) + .04) % 1
        return (.60 + .40 * ramp(phase, 0, .19)) * (1 - .24 * phase)
    if detail in ("shingles", "slate"):
        course = y * (6 if detail == "shingles" else 4)
        edge = abs((x * (4 if detail == "shingles" else 3) + .5 * np.floor(course)) % 1 - .5)
        course -= np.floor(course)
        split = ramp(edge + (grain - .5) * .014, .432, .47)
        fiber = t.noise(189, 12) if detail == "shingles" else grain
        return (.56 + .31 * ramp(course, .025, .24) + .13 * fiber) * (1 - .27 * split)
    if detail == "shutters":
        span = np.maximum(1 - ramp(abs(x - .18), .084, .113), 1 - ramp(abs(x - .82), .084, .113))
        return .68 + .32 * span * (.5 + .5 * np.sin(y * 36 * PI))
    if detail in ("batten", "fins", "fluted", "ribbed", "sawtooth"):
        count, sharpness = {"batten": (6, 14), "fins": (4, 13), "fluted": (9, 3), "ribbed": (10, 7),
                            "sawtooth": (5, 4)}[detail]
        phase = (x * count) % 1
        ridge = np.sin(PI * phase) ** sharpness
        if detail == "sawtooth":
            ridge = phase * (1 - ramp(phase, .89, .99))
        return .48 + .45 * ridge + .07 * grain
    if detail == "zinc":
        return .64 + .36 * np.cos(x * 13 * PI) ** 16
    if detail == "louvers":
        return .52 + .48 * np.cos(y * 12 * PI) ** 8
    join = ramp(np.minimum(x, 1 - x), .013, .054)
    if detail in ("ribbon", "insulated"):
        band = ramp(np.minimum(y, 1 - y), .014, .060)
        panel = band if detail == "ribbon" else ramp(abs((y * 3) % 1 - .5), .414, .474)
        return .46 + .17 * join + .30 * panel + .07 * grain
    if detail == "corten":
        oxide = t.noise(62, 18)
        fasteners = 1 - ramp(np.hypot(abs(x - .5) - .41, abs(y - .5) - .37), .028, .072)
        return .42 + .33 * oxide + .15 * join + .10 * fasteners
    if detail == "enamel":
        trim = 1 - ramp(abs(y - .18), .021, .051)
        return .57 + .25 * join + .18 * trim
    if detail == "precast":
        anchor = 1 - ramp(np.hypot(abs(x - .5) - .34, y - .18), .021, .046)
        return (.68 + .32 * join - .18 * anchor) * (1 - .22 * (1 - ramp(abs(y - .25), .010, .039)))
    if detail == "spandrel":
        return .66 + .19 * join + .15 * ramp(abs(y - .27), .011, .06)
    return .66 + .21 * join + .13 * t.noise(117, 9)


def residential_dividers(u, v, seed):
    source = Path(__file__).resolve().parents[1] / "src/residential_window_layouts.inc"
    layouts = [line.partition("//")[0].strip() for line in source.read_text(encoding="utf-8").splitlines()]
    layouts = [layout for layout in layouts if layout]
    choice = (seed * len(layouts)).astype(int)
    grid = np.zeros_like(u)
    left = np.zeros_like(u)
    right = np.ones_like(u)
    for index, layout in enumerate(layouts):
        prefix, bars = layout.split(",", 1)
        gauge = float(prefix.removeprefix("windowLayout(").removesuffix("f"))
        cell = choice == index
        for kind, arguments in re.findall(r"(mullion|transom)\(([^()]*)\)", bars):
            coordinates = [float(value.strip().removesuffix("f")) for value in arguments.split(",")]
            position, begin, end = coordinates + [0., 1.][len(coordinates) - 1:]
            vertical = kind == "mullion"
            axis, length = (u, v) if vertical else (v, u)
            edge = 1 - ramp(abs(axis - position), gauge * .38, gauge * .69)
            span = ramp(length, begin - .012, begin + .012) * (1 - ramp(length, end - .012, end + .012))
            grid = np.maximum(grid, edge * span * cell)
            if vertical:
                meets = cell & (v >= begin) & (v <= end)
                left = np.where(meets & (u > position), np.maximum(left, position), left)
                right = np.where(meets & (u <= position), np.minimum(right, position), right)
    return grid, np.clip((u - left) / (right - left), 0, 1)


def facade_array(t, style, revision, pattern=None):
    x, y, seed = t.course(8, 12) if pattern else t.course(12, 18)
    grain = t.noise(92, 111)
    run = ramp(t.noise(40, 9) * t.noise(9, 11), .26, .58)
    aggregate = t.noise(203, 199)
    pores = (1 - ramp(t.noise(289, 307), .20, .42)) * ramp(aggregate, .35, .63)
    curtain = style == "curtain"
    industrial = style == "industrial"
    middle = .5 + .035 * (seed - .5)
    margin, sill, head = {
        "curtain": ((.044, .092, .957), (.064, .161, .949), (.039, .112, .964))[revision],
        "brick": ((.128, .163, .889), (.151, .158, .905), (.117, .141, .873))[revision],
        "home": (.239, .167, .89),
        "industrial": (.156, .409, .88),
    }[style]
    if pattern:
        margin, sill, head = pattern.opening
    elif not curtain:
        margin += (revision - 1) * .022
    px = x - middle + .5
    arch = (.15 * np.sqrt(np.clip(1 - ((px - .5) / (.5 - margin)) ** 2, 0, 1)) - .15
            if pattern and pattern.cladding in ("render", "arched-brick") else 0)
    distance = np.minimum(np.minimum(px - margin, 1 - margin - px), np.minimum(y - sill, head + arch - y))
    interior_mask = ramp(distance, .010, .034)
    frame = ramp(distance, -.047, .019) * (1 - interior_mask)
    gasket = rectangle(distance, y, .016, .051, 0, 1, .013)
    sill_stone = rectangle(px, y, margin - .037, 1 - margin + .037, sill - .057, sill - .014)
    sill_edge = rectangle(px, y, margin - .040, 1 - margin + .040, sill - .030, sill - .011, .008)
    rain_marks = rectangle(px, y, margin - .048, 1 - margin + .048, .052, sill - .038) * run
    frame_pin = (1 - ramp(np.hypot(np.abs(px - .5) - (1 - 2 * margin) * .54,
                                    np.minimum(abs(y - sill), abs(y - head)) - .014), .009, .029)) * frame
    u = (px - margin) / (1 - 2 * margin)
    v = (y - sill) / (head - sill)
    if style == "home":
        divider, pane_u = residential_dividers(u, v, seed)
    else:
        pane_u = (u * pattern.panes if pattern else px * (3 if industrial else 2)) % 1
        vertical = 1 - ramp(np.minimum(pane_u, 1 - pane_u), .011, .045)
        transom_height = pattern.transom if pattern else (.81, .49, .69)[revision] if curtain or style == "brick" else .48
        transom = 1 - ramp(abs(y - blend(sill, head, transom_height)), .008, .023)
        divider = np.maximum(vertical, transom)
    mullion = divider * interior_mask
    choice = np.floor(seed * 7).astype(int)
    back = .36 + .20 * (1 - np.abs(u - .5)) + .14 * v
    desk = rectangle(u, v, .11, .93, .22, .29)
    chair = rectangle(u, v, .14, .37, .18, .47) * (1 - .59 * desk)
    screen = rectangle(u, v, .49, .80, .30, .58)
    shelving = rectangle(u, v, .09, .89, .26, .68) * (1 - ramp(abs((v * 10) % 1 - .5), .043, .17))
    books = shelving * ramp(t.noise(48, 47), .29, .72)
    couch = rectangle(u, v, .21, .87, .17, .37)
    art = rectangle(u, v, .44, .83, .57, .80)
    plant = (1 - ramp(np.hypot((u - .19) * 1.8, (v - .46) * 1.2), .073, .17)) * (.56 + .44 * grain)
    fixture = rectangle(u, v, .20, .79, .775, .863)
    lamp = rectangle(u, v, .70, .88, .47, .63)
    shelves = industrial | (choice == 3)
    furnished = np.where(curtain, desk + .76 * chair + .85 * screen, 1.01 * couch + .54 * art)
    furnished = np.where(shelves, .31 * books + .76 * shelving, furnished)
    light = fixture * np.where(curtain | shelves, 1.0, .37) + lamp * np.where(curtain, .16, .82)
    blind = ((choice + revision) % 5 == 1) * ramp(v, .51 + .13 * seed, .58 + .13 * seed)
    fabric = ((choice + revision) % 4 == 2) * ramp(np.abs(u - .5), .26, .43)
    slat = .52 + .48 * np.cos(v * 38 * PI) ** 2
    glass_color = rgb(back - .17 * furnished + .12 * light, (.70, .83, .91))
    glass_color += rgb((blind * slat + .67 * fabric) * .26, (.88, .81, .67))
    glass_color += rgb(plant * .14, (.37, .55, .24))
    glass_color += rgb(.061 * screen * curtain, (.28, .81, 1.))
    spandrel = 0
    if curtain:
        dyes = ((.71, .85, .98), (.70, .91, .84), (.96, .83, .68))
        spandrel = 1 - ramp(v, .086 + .063 * revision, .103 + .063 * revision)
        roller = ((choice + revision) % 4 == 1) * ramp(v, .29 + seed * .51, .32 + seed * .51)
        tint_panels = (.89 + .15 * seed) * (1 - .20 * spandrel) * (1 - .16 * roller)
        glass_color = glass_color * tint_panels[..., None] * np.array(dyes[revision])
        glass_color += rgb(.026 * spandrel + .029 * roller * slat, dyes[revision])
    if pattern:
        glass_color *= np.asarray(pattern.glass)
    glass_color *= (1 - .34 * gasket + .055 * run + .019 * (t.fine - .5))[..., None]
    # Cladding seams, stone courses, and sunken mullions inform AO independently of sun direction.
    brick = (px * (7 + revision) + .5 * (np.floor(y * (9 + revision)).astype(int) % 2)) % 1
    mortar = np.minimum(np.minimum(brick, 1 - brick), np.abs(np.sin(y * (9 + revision) * PI)) * .21)
    rock = ramp(mortar, .007, .043)
    corrugation = .5 + .5 * np.sin(x * (10 + 2 * revision) * 2 * PI)
    joint = ramp(np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)), .012, .044)
    cladding = rock if style == "brick" else corrugation if industrial else joint
    if style == "home":
        boards = 1 - ramp(abs((y * (5 + revision) + .17) % 1 - .5), .37, .49)
        cladding = cladding * (.71 + .29 * boards)
    tone = {
        "curtain": ((.48, .58, .65), (.54, .66, .64), (.69, .61, .52))[revision],
        "brick": ((.78, .55, .40), (.73, .68, .57), (.63, .58, .51))[revision],
        "home": ((.85, .81, .71), (.69, .73, .68), (.75, .66, .55))[revision],
        "industrial": ((.63, .69, .70), (.65, .62, .54), (.62, .66, .53))[revision],
    }[style]
    if pattern:
        tone = pattern.wall
        cladding = urban_cladding(t, x, y, pattern.cladding, grain)
    mineral = .111 * (aggregate - .5) - .085 * pores
    finish = mineral if style in ("brick", "home") else .086 * (aggregate - .5) * run
    # Water runs down piers and collects below the sill instead of staining each course equally.
    downwash = run * (1 - ramp(y, .18, .77))
    damp_mortar = (1 - rock) * downwash if style == "brick" else 0
    paint = .82 + .15 * cladding + .08 * grain + finish - .13 * downwash - .17 * rain_marks - .064 * damp_mortar
    paint *= .93 + .14 * seed
    paint += .14 * sill_stone + .16 * sill_edge
    color = rgb(paint * (1 - interior_mask), tone) + glass_color * (interior_mask * (1 - .77 * mullion))[..., None]
    if style == "brick":
        metal_tone = ((.24, .28, .31), (.44, .36, .29), (.29, .38, .42))[revision]
        cladding_band = 1 - ramp(np.minimum(y, 1 - y), .018, .046)
        color *= (1 - .57 * np.maximum(frame, cladding_band))[..., None]
        color += rgb(.63 * frame + .55 * mullion + .53 * cladding_band, metal_tone)
    else:
        color += rgb(.23 * frame + .28 * mullion, (.89, .92, .90))
    color -= rgb(.08 * frame_pin, (.56, .64, .70))
    # Baked RGB represents bounced indoor light in linear space. Runtime occupancy
    # switches whole rooms, while mullions and opaque spandrels stay dark.
    bounce = np.exp(-((u - .53) ** 2 * 3.4 + (v - .77) ** 2 * 3.2))
    intensity = .65 + .35 * seed
    lightmask = intensity * (.075 + .24 * bounce + .55 * light - .09 * furnished)
    clear_area = interior_mask * (1 - mullion)
    lightmask *= clear_area ** 2 * (1 - .84 * blind) * (1 - .72 * fabric) * (1 - .985 * spandrel)
    warm = ((choice + revision) % 4 != 0) if style in ("brick", "home") else ((choice + revision) % 3 == 0)
    tint = np.where(warm[..., None], (1., .70, .44), (.66, .83, 1.))
    emission = np.clip(lightmask, 0, 1)[..., None] * tint
    ground = .31 + .22 * cladding + .14 * sill_stone + .10 * sill_edge + .42 * finish
    # Flat glass receives a shallow pane-scale deflection. Avoid adding the
    # high-frequency cladding height to reflective glass or its normals.
    pane_profile = (1 - (2 * pane_u - 1) ** 2) * ramp(v, .03, .17) * (1 - ramp(v, .81, .98))
    relief = ground * (1 - interior_mask) + .25 * frame + .24 * mullion
    relief += (-.33 + .050 * pane_profile) * interior_mask
    relief -= .07 * gasket + .02 * frame_pin
    glass_roughness = (.15 + .088 * run + .15 * spandrel) if curtain else (.21 + .12 * run)
    if pattern:
        glass_roughness = pattern.glass_roughness + .095 * run + .04 * fabric + .12 * spandrel
    wall_roughness = .86 + .11 * grain + .07 * pores - .12 * sill_edge
    if industrial or curtain:
        wall_roughness -= .18 + .14 * cladding
    if pattern and pattern.cladding in ("tile", "porcelain", "glazed-brick", "enamel"):
        wall_roughness -= .41 * cladding
    rough = blend(wall_roughness, glass_roughness, interior_mask * (1 - mullion))
    ao = .95 - .30 * interior_mask + .065 * frame + .10 * mullion - .10 * gasket - .11 * (1 - cladding) * (1 - interior_mask)
    # Glass and painted, cementitious and ceramic cladding are dielectric.
    # Only exposed metal panels and hardware use the metallic BRDF.
    metal_cladding = (curtain and (not pattern or pattern.cladding != "porcelain")) or (
        industrial and (not pattern or pattern.cladding in ("zinc", "ribbed", "corten", "sawtooth")))
    metal_wall = (.58 + .24 * cladding) * (1 - .31 * downwash) if metal_cladding else 0
    metal = np.maximum(metal_wall * (1 - interior_mask), .77 * np.maximum(frame, mullion))
    return color, relief, rough, ao, metal, 1, emission


def room_wall(t, use):
    x, y = t.u, t.v
    grain = t.noise(85, 79)
    bounce = .63 + .27 * (1 - np.clip(np.hypot(x - .48, (y - .72) * .95), 0, 1)) + .055 * grain
    colors = {
        "lounge": (.88, .77, .63), "kitchen": (.84, .88, .81), "reading": (.76, .83, .76),
        "studio": (.79, .84, .87), "workroom": (.72, .73, .70), "stairs": (.83, .84, .76),
        "conference": (.58, .69, .77), "server": (.40, .51, .65), "cafe": (.90, .77, .57),
        "conservatory": (.73, .85, .67), "music": (.69, .59, .77), "laundry": (.78, .82, .84),
    }
    color = rgb(bounce, colors[use])
    door = rectangle(x, y, .672, .947, -.02, .83)
    field = rectangle(x, y, .698, .920, -.01, .78)
    skirting = rectangle(x, y, 0, 1, .04, .115)
    relief = .09 * grain + .20 * skirting
    color = color * (1 - .36 * door[..., None]) + rgb(field * .22, (.63, .57, .43))
    color += rgb(.18 * skirting + .48 * rectangle(x, y, .720, .756, .30, .343), (.78, .73, .57))
    if use in ("reading", "workroom"):
        bookcase = rectangle(x, y, .063, .595, .10, .80)
        shelf = rectangle(x, y, .073, .582, .14, .76) * (1 - ramp(abs((y * 6) % 1 - .49), .026, .090))
        objects = rectangle(x, y, .092, .564, .18, .74) * ramp((y * 6) % 1, .53, .70) * ramp(t.noise(48, 6), .23, .59)
        color = color * (1 - .57 * bookcase[..., None]) + rgb(.29 * shelf, (.95, .74, .52))
        color += rgb(objects * .42, (.88, .46, .30)) + rgb(objects * .25 * t.noise(49, 19), (.34, .85, .92))
        relief += .24 * shelf + .14 * objects
    elif use in ("studio", "lounge"):
        frame = rectangle(x, y, .15, .57, .43, .77)
        image = rectangle(x, y, .175, .543, .455, .744)
        silhouette = ramp(y + .044 * np.sin(x * 19) + .025 * np.cos(x * 37), .56, .59)
        paint = np.where(silhouette[..., None], (.56, .76, .83), (.38, .53, .44))
        color = color * (1 - .73 * frame[..., None]) + paint * (image * .65)[..., None]
        relief += .23 * frame
    elif use == "kitchen":
        cabinet = rectangle(x, y, .059, .603, .17, .46)
        seams = ramp(abs(np.sin(x * 6 * PI)), .019, .073)
        tile = rectangle(x, y, .052, .617, .47, .75)
        grout = ramp(np.minimum(abs(np.sin(x * 10 * PI)), abs(np.sin(y * 8 * PI))), .024, .101)
        color = color * (1 - .53 * cabinet[..., None]) + rgb(.19 * cabinet * seams, (.51, .71, .65))
        color += rgb(.19 * tile * grout + .23 * rectangle(x, y, .047, .614, .433, .48), (.93, .94, .82))
        relief += .16 * grout * tile + .20 * cabinet
    elif use in ("conference", "server"):
        panel = rectangle(x, y, .069, .62, .28, .81)
        color *= 1 - .63 * panel[..., None]
        if use == "server":
            bays = rectangle(x, y, .096, .59, .31, .76) * ramp((x * 9) % 1, .10, .22)
            vents = 1 - ramp((y * 52) % 1, .19, .36)
            lamps = bays * vents * (1 - ramp((x * 38) % 1, .11, .33))
            color += rgb(.27 * bays * vents, (.52, .69, .86)) + rgb(.86 * lamps, (.36, 1, .79))
            relief += .24 * bays
        else:
            slides = rectangle(x, y, .087, .602, .31, .785)
            charts = slides * ramp((x * 16) % 1, .38, .52) * ramp((y * 7) % 1, .64, .75)
            color += rgb(.31 * slides, (.49, .69, .78)) + rgb(.34 * charts, (.61, .84, 1))
            relief += .19 * slides
    elif use in ("cafe", "conservatory", "music", "laundry"):
        if use == "cafe":
            counter = rectangle(x, y, .04, .62, .10, .48)
            grille = ramp((x * 22) % 1, .12, .29)
            chalkboard = rectangle(x, y, .095, .49, .56, .82)
            chalk = chalkboard * ramp((y * 28) % 1, .53, .69) * ramp(t.noise(34, 12), .39, .55)
            color *= 1 - .62 * chalkboard[..., None]
            color += rgb(counter * (.24 + .14 * grille), (.94, .59, .32)) + rgb(.46 * chalk, (.91, .88, .75))
            relief += .23 * counter + .16 * chalkboard
        elif use == "conservatory":
            frames = 1 - ramp(np.minimum((x * 8) % 1, (y * 5) % 1), .04, .12)
            growth = ramp(t.noise(11, 13) * .70 + .30 * t.noise(49, 38), .43, .69)
            growth *= rectangle(x, y, .02, .64, .09, .73)
            color += rgb(.21 * frames, (.88, .91, .75)) + rgb(.46 * growth, (.34, .74, .41))
            relief += .18 * frames + .18 * growth
        elif use == "music":
            disks = 1 - ramp(np.hypot((x * 6) % 1 - .50, (y * 5) % 1 - .52), .30, .44)
            art = rectangle(x, y, .05, .61, .39, .80)
            color *= 1 - .64 * (disks * art)[..., None]
            color += rgb(.32 * art * (1 - disks), (.64, .43, .92))
            relief += .22 * art
        else:
            cabinets = rectangle(x, y, .062, .61, .10, .48)
            doors = 1 - ramp(np.hypot(((x - .08) * 4.1) % 1 - .50, (y - .29) * 3.8), .30, .40)
            color = color * (1 - .57 * (doors * cabinets)[..., None]) + rgb(.26 * cabinets, (.64, .83, .90))
            relief += .22 * cabinets + .10 * doors * cabinets
    else:
        rail = rectangle(x, y, .046, .64, 0, 1) * (1 - ramp(abs(y - .29 - x * .62), .01, .037))
        grille = ramp(abs(np.sin(x * 10 * PI)), .033, .095)
        color *= (1 - .53 * rail[..., None]) * (1 - .14 * (1 - grille * 1.) * (y < .39))[..., None]
        relief += .28 * rail
    upper_light = rectangle(x, y, .24, .55, .885, .928)
    bounce_light = np.exp(-((x - .39) ** 2 * 10 + (y - .72) ** 2 * 6))
    emission = color * (.18 + .39 * bounce_light)[..., None] + rgb(.61 * upper_light, (1., .83, .62))
    return color, relief, .81 + .15 * grain, .79 + .21 * bounce, 0, 1, emission


def material_maps(tile, samples):
    color, height, roughness, occlusion, metalness, retention, *extra = samples
    strength = tile.size / 540
    dx = (np.roll(height, 1, axis=1) - np.roll(height, -1, axis=1)) * strength
    dy = (np.roll(height, 1, axis=0) - np.roll(height, -1, axis=0)) * strength
    normal = np.stack((dx, dy, np.ones_like(height)), axis=2)
    normal /= np.linalg.norm(normal, axis=2)[..., None]
    orm = np.stack(np.broadcast_arrays(occlusion, roughness, metalness, retention), axis=2)
    # Store sRGB color and, when present, the linear emissive intensity.
    return [color, normal * .5 + .5, orm, *extra]


def viaduct_soffit(t):
    grout_x, grout_y, casting = t.course(3, 5, .5)
    edge = np.minimum(np.minimum(grout_x, 1 - grout_x), np.minimum(grout_y, 1 - grout_y))
    panel = ramp(edge, .009, .036)
    grain = t.noise(124, 69) * .68 + t.fine * .32
    boards = t.noise(17, 81)
    damp = ramp(t.noise(15, 3) * .61 + t.noise(27, 11) * .39, .48, .81)
    anchor_x, anchor_y, _ = t.course(6, 5, 0)
    bore = 1 - ramp(np.hypot(anchor_x - .38, anchor_y - .31), .037, .067)
    pore, _, grit_tint = t.mineral_chips(119, 111)
    pinholes = (1 - ramp(pore, .12, .29)) * ramp(grit_tint, .69, .94)
    pigment = .53 + .15 * casting + .10 * boards + .072 * grain - .16 * damp - .14 * bore - .17 * pinholes
    color = rgb(pigment * (.79 + .21 * panel), (.937, .964, 1.))
    color += rgb(.052 * damp * boards, (.70, .44, .24))
    height = .36 * panel + .089 * boards + .111 * grain - .15 * bore - .14 * pinholes
    return color, height, .78 + .13 * grain - .19 * damp, .83 + .16 * panel - .32 * bore, 0, .34 + .58 * damp


def coated_girder(t):
    brush = t.noise(13, 118)
    temper = t.noise(6, 13)
    oxidation = ramp(t.noise(39, 5) * .48 + t.noise(43, 41) * .32 + temper * .20, .58, .77)
    x, y, section = t.course(4, 2)
    join = 1 - ramp(np.minimum(x, 1 - x), .009, .028)
    scratches = (1 - ramp(brush, .11, .26)) * ramp(t.noise(16, 29), .59, .77)
    coating = rgb(.64 + .14 * brush + .071 * temper + .072 * section, (.91, .973, 1.))
    corrosion = rgb(.32 + .15 * temper + .12 * t.fine, (1., .57, .33))
    color = blend(coating, corrosion, oxidation[..., None] * .92)
    color = color * (1 - .13 * join[..., None]) + rgb(.079 * scratches, (.86, .98, 1.))
    height = .25 + .16 * brush + .14 * join + .24 * oxidation - .11 * scratches + .052 * t.fine
    rough = .42 + .15 * brush + .28 * oxidation + .07 * join
    return color, height, rough, .91 + .088 * y - .17 * join, .32 + .53 * scratches, .38 + .47 * oxidation


def tidal_granite(t):
    color, height, rough, ao, _, _ = blocks(t, (.92, .95, .96), "staggered", 5, 6, .75)
    aggregate, cleft, mineral = t.mineral_chips(95, 91)
    deposits = ramp(t.noise(12, 21), .52, .78) * (.54 + .46 * t.noise(43, 55))
    speckle = .16 * ramp(cleft, .019, .125) - .077 * aggregate + (mineral - .5) * .12
    color = color * (.91 + speckle[..., None]) + rgb(.15 * deposits, (.56, .63, .43))
    height += .14 * ramp(cleft, .02, .10) + .09 * mineral + .14 * deposits
    return color, height, rough - .20 * deposits, ao, 0, .58 + .36 * deposits


def storefront_ceramic(t):
    x, y, glaze = t.course(12, 7, .5)
    edge = np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y))
    joint = ramp(edge, .021, .051)
    bevel = ramp(edge, .038, .132)
    impurity = t.noise(102, 91) * .76 + t.fine * .24
    crazing = (1 - ramp(t.mineral_chips(82, 77)[1], .016, .073)) * ramp(t.noise(22, 18), .52, .79)
    clay = .59 + .25 * glaze + .085 * impurity - .091 * crazing
    color = rgb(blend(.34 + .13 * impurity, clay, joint), (.961, .98, 1.))
    relief = .43 * joint + .19 * bevel + .085 * impurity - .062 * crazing
    rough = blend(.91, .28 + .24 * glaze + .13 * crazing, bevel)
    return color, relief, rough, .62 + .38 * joint, 0, .49 + .19 * (1 - bevel)


def civic_paving(t):
    x, y, tile = t.course(5, 4, .5)
    stone = t.noise(15, 13)
    coarse, cleft, chip = t.mineral_chips(82, 77)
    fine, _, fleck = t.mineral_chips(173, 167)
    aggregate = (1 - ramp(coarse, .29, .46)) * ramp(cleft, .018, .15)
    mica = (1 - ramp(fine, .10, .25)) * ramp(fleck, .63, .86)
    joint = ramp(np.minimum(np.minimum(x, 1 - x), np.minimum(y, 1 - y)), .017, .051)
    worn = ramp(t.noise(21, 17) * .63 + stone * .37, .44, .80)
    face = .57 + .16 * tile + .09 * stone + .11 * aggregate * (chip - .35) + .13 * mica - .13 * worn
    color = rgb(blend(.38 + .09 * t.fine, face, joint), (.942, .965, 1.))
    color += rgb(worn * .063, (.90, .68, .47))
    relief = .31 * joint + .22 * aggregate + .075 * t.fine - .090 * worn
    return color, relief, .77 + .13 * (1 - joint) + .09 * aggregate - .13 * worn, .70 + .29 * joint, 0, .51 + .37 * worn


def roundabout_setts(t):
    # U wraps by an integral number of repeats around the island. Three
    # staggered rows span the mountable apron. The outside course is polished.
    x, y, stone = t.course(8, 3, .50)
    grit = .48*t.fine + .52*t.noise(167, 107)
    chip, edge, mica = t.mineral_chips(117, 61)
    d = np.minimum(np.minimum(x, 1-x), 1.07*np.minimum(y, 1-y))
    face = ramp(d + .028*(grit-.5), .021, .056)
    bevel = ramp(d, .036, .153)
    polish = face*ramp(t.v, .42, .94)*(.52+.48*t.noise(11, 6))
    coarse = ramp(edge,.016,.097)*(1-ramp(chip,.23,.47))
    shade = .62+.18*stone+.16*grit+.18*coarse*(mica-.5)-.08*polish
    tint = rgb(face*shade,(1.,.72,.59))+rgb((1-face)*(.32+.15*grit),(.83,.82,.78))
    relief = .32*face+.21*bevel+.082*grit+.047*coarse-.105*polish
    return tint, relief, .91-.14*face-.23*polish+.07*grit, .55+.44*face, 0, .51+.33*(1-face)+.12*polish


def regatta_canvas(t):
    # Three wakes and a sun disc on woven polyester. The reverse side uses the same fabric.
    u, v = t.u, t.v
    weave = .5 + .5 * np.cos(u*2*PI*89)*np.cos(v*2*PI*113)
    hem = 1 - ramp(np.minimum.reduce((u, v, 1-u, 1-v)), .014, .022)
    thread = (np.cos(v*PI*126) > .0)*rectangle(u,v,.026,.032,.01,.99,.002)
    wake = np.zeros_like(u)
    for line in (.25, .36, .47):
        wake += 1 - ramp(abs(v-line-.115*np.cos(PI*(u-.12))),.021,.025)
    disc = 1 - ramp(np.hypot(u-.46, 1.94*(v-.724)),.235,.243)
    band = rectangle(u,v,.0,1.,.925,.97,.002)
    cloth = rgb(.93+.08*weave, (.045,.214,.286))
    color = blend(cloth,rgb(.92+.08*t.fine,(.105,.913,.795)),wake[..., None])
    color = blend(color,rgb(.92+.08*weave,(1.,.53,.145)),(disc+band)[..., None])
    color *= (1-.32*hem+.18*thread)[..., None]
    return color, .30+.12*weave+.18*hem+.16*thread, .87-.20*disc-.12*wake, 1-.17*hem, 0, .28+.1*weave


def channel_silt(t):
    # Roadside runoff. V runs from the traffic lane towards the curb.
    grit, edge, hue = t.mineral_chips(201, 53)
    grit = (1-ramp(grit,.18,.44))*ramp(edge,.017,.106)
    flow = .52*t.noise(11, 5) + .28*t.noise(41,11) + .20*t.fine
    silt = ramp(t.v + .47*(flow-.5), .21, .94)
    joint = 1 - ramp(np.minimum(t.u,1-t.u), .005,.013)
    shade = .249 + .092*flow + .065*grit + .086*hue*grit - .096*joint
    pigment = rgb(shade,(.936,.96,1.)) + rgb(silt*.105,(1.,.76,.39))
    return (pigment,.33+.21*grit+.18*flow-.19*joint,.76+.14*grit+.04*silt-.18*flow,
            .94-.22*joint-.07*silt,0,.39+.47*silt+.22*joint+.12*flow)


def fluted_zinc(t):
    rib = .5 + .5*np.cos(t.u*2*PI*16)
    seam = 1-ramp(np.minimum(t.v,1-t.v),.009,.024)
    oxide = ramp(t.noise(33,4)*.60+t.noise(157,9)*.40,.43,.80)
    shade = .48 + .19*rib + .05*t.fine - .18*seam
    pigment = rgb(shade,(.71,.834,.94)) + rgb(.16*oxide,(.14,.91,.77))
    return (pigment,.16+.49*rib-.10*seam+.03*t.fine,.28+.36*oxide+.05*t.fine,
            .72+.27*rib-.18*seam,.86-.45*oxide,.20+.25*seam+.14*(1-rib))


# Each cell is one storey by one bay, and each variant carries its own
# metallization, profiles, recessed fittings and glazing coverage. Colours are
# sRGB. Window light and the material response are linear.
CORE_SKINS = (
    # name, wall tint, IGU tint, clear width, sill, head, vertical divisions
    ("glacier",  (.56, .71, .78), (.36, .55, .66), .957, .086, .977, 2),
    ("viridian", (.27, .49, .49), (.28, .52, .55), .935, .139, .958, 3),
    ("pearl",    (.87, .89, .88), (.52, .65, .71), .936, .055, .900, 2),
    ("aurum",    (.82, .71, .53), (.49, .54, .58), .918, .134, .984, 2),
    ("loft",     (.83, .83, .81), (.32, .47, .54), .803, .166, .869, 2),
    ("gallery",  (.85, .824, .76),(.40, .52, .59), .962, .207, .812, 3),
    ("portico",  (.78, .81, .81), (.28, .44, .51), .740, .074, .925, 1),
    ("modular",  (.74, .75, .76), (.34, .50, .59), .850, .128, .872, 2),
    ("depot",    (.48, .55, .59), (.30, .40, .43), .891, .333, .845, 4),
    ("larch",    (.86, .73, .55), (.36, .50, .58), .716, .194, .855, 2),
    ("heritage", (.69, .41, .30), (.30, .36, .41), .574, .198, .852, 2),
    ("arcade",   (.83, .80, .73), (.36, .51, .58), .884, .129, .923, 2),
)


def core_elevation(t, recipe):
    name, wall, glass, width, sill, head, divisions = recipe
    x, y, dye = t.course(8, 8)
    row = (t.v * 8).astype(int)
    col = (t.u * 8).astype(int)
    def unit():
        return t.rng.random((8, 8), dtype=np.float32)[row, col]

    # Recessed render, cast tie holes and quartz. Bronze and steel edges have
    # a softer grain and a continuous reflected highlight down the extrusion.
    cast = name in ("loft", "gallery", "portico", "modular")
    curtain = name in ("glacier", "viridian", "pearl", "aurum")
    left = (1 - width) * .5
    if name == "modular":
        left += np.where((row // 2 + col) % 2, .041, -.041)
    centre = left + .5 * width
    if name == "heritage":
        head -= .077 * ((x - centre) / (.5 * width)) ** 2
    distance = np.minimum(np.minimum(x - left, left + width - x), np.minimum(y - sill, head - y))
    edge = np.minimum(np.minimum(x, 1-x), np.minimum(y, 1-y))
    seam = 1 - ramp(edge, .002, .015)
    grain = t.fine - .5
    dust = t.noise(65, 16) - .5
    stain = .055 * dust + .038 * grain
    exposed = .98 + .056*(dye - .5) + stain
    pigment = rgb(exposed, wall)
    relief = .59 + .032*grain - .114*seam
    metal = .04 if cast else .63 if curtain else .05
    rough = .76 if cast else .31 if curtain else .71
    if cast:
        drill = np.hypot(np.minimum(x, 1-x) - .053, np.minimum(y, 1-y) - .06)
        tie = 1 - ramp(drill, .010, .022)
        rib = (np.cos(2 * PI * 19 * x) + 1) * .5 if name == "portico" else 0
        pigment *= (1 - .30*tie - .15*rib - .07*(t.fine < .065))[..., None]
        relief += .044*grain - .127*tie - .11*rib
    if name in ("depot", "larch"):
        batten = np.cos(2 * PI * x * (13 if name == "depot" else 9))
        relief += .066*batten
        pigment *= (.90 + .10*batten)[..., None]
        metal = .69 if name == "depot" else 0
    if name == "heritage":
        pigment, relief, rough, _, metal, _ = wall_masonry(t, wall, "staggered", 79, 181, .29)
        metal = 0
        sill_tile = rectangle(x, y, left-.08, left+width+.08, sill-.065, sill-.018)
        pigment = blend(pigment, np.array([.78, .71, .60]), sill_tile[..., None])
        relief += .17*sill_tile
    rebate = ramp(distance, -.046, -.012)
    gasket = ramp(distance, -.013, .005)
    open_area = ramp(distance, .008, .024)
    across = (x-left)/width
    mullion = np.abs((across*divisions + .5) % 1 - .5)/divisions
    bars = 1 - ramp(mullion, .006, .021)
    if name in ("viridian", "loft", "depot", "heritage", "arcade"):
        bars = np.maximum(bars, 1 - ramp(np.abs(y - (sill + (head-sill)*.692)), .007, .019))
    if name == "pearl":
        bars = np.maximum(bars, 1 - ramp(np.abs(y - .27), .007, .023))
    frame = np.maximum(bars * open_area, np.maximum(0, gasket-open_area))
    mask = open_area * (1-bars)

    # Suite by suite variation. Roller blinds, foil lights and desk silhouettes
    # survive low mips. Never bake sky or neighbours into the pane colour.
    light = unit()
    blind = ramp(y-(1.14-.68*unit()), -.006, .006)
    slat = .64 + .36*np.cos(2*PI*y*17)
    drop = .13 + .10*unit()
    desk = rectangle(x, y, .06+.21*unit(), .57+.37*unit(), sill, sill+drop)
    monitor = rectangle(x, y, .27, .49, sill+drop-.008, sill+drop+.101) * (unit()>.4)
    room = np.maximum(desk, monitor)
    jamb_shadow = ramp(distance, .01, .11)
    value = (.83+.22*light+.11*y-.105*room+.16*blind*slat)*(.78+.22*jamb_shadow)
    panel = rgb(value, glass)
    pigment *= ((1-.28*seam)*(1-.39*rebate))[..., None]
    pigment = blend(pigment, panel, mask[..., None])
    trim = (.78,.65,.46) if name in ("aurum","arcade") else (.27,.32,.35) if cast else (.57,.62,.65)
    pigment = blend(pigment, rgb(.70+.27*ramp(x-centre, -.24, .12), trim), frame[..., None])
    relief = blend(relief, .315, rebate) + .17*frame
    # Gentle convex warp within each sealed unit changes reflected direction.
    bow = (np.sin(PI*across*divisions) * np.sin(PI*(y-sill)/(head-sill)))**2
    relief += mask*(.12*bow+.05*light)
    roughness = blend(rough + .04*grain, .276, frame)
    roughness = blend(roughness, .097 + .038*dye + .031*(1-jamb_shadow), mask)
    occlusion = .98 - .20*seam - .21*rebate*(1-jamb_shadow)
    metallic = blend(blend(metal, .84, frame), 0, mask)
    wash = rectangle(x, y, .19, .81, head-.137, head-.110, .006)
    night = (.21+.39*y+.38*wash)*(1-.88*room)*(1-.32*blind*slat)
    warmth = unit()
    temperature = blend(np.array([1.,.61,.34]), np.array([.65,.86,1.]), warmth[...,None])
    emission = temperature * (night * mask * (.61 + .37*light))[...,None]
    # The fourth ORM channel is coating coverage on facade atlases.
    return pigment, relief, roughness, occlusion, metallic, mask, emission


def architectural_finish(t, kind):
    x, y, panel = t.course(3, 2 if kind == "terrazzo" else 1)
    seam = 1-ramp(np.minimum(np.minimum(x, 1-x), np.minimum(y, 1-y)), .003, .014)
    grain = t.fine-.5
    if kind == "concrete":
        pores = ramp(t.noise(207, 204), .74, .84)
        fleck = .08*grain+.05*(t.noise(36, 36)-.5)-.082*pores
        bore = 1-ramp(np.hypot((np.minimum(x,1-x)-.12)/3, np.minimum(y,1-y)-.084), .006,.009)
        value = .83+.045*panel+fleck-.27*seam-.25*bore
        return rgb(value,(1.,.993,.969)), .61+fleck-.21*seam-.19*bore, .71+.09*grain, .99-.25*seam-.27*bore, 0, .5
    if kind == "terrazzo":
        _, edge, chip = t.mineral_chips(116, 95)
        chips = ramp(edge,.26,.45)
        tone = .64 + .085*panel+.087*grain+chips*(chip-.6)*.51-.25*seam
        return rgb(tone,(.96,.97,1)), .63+.037*chips+.036*grain-.13*seam, .48-.13*chips, .97-.24*seam, 0, .67
    if kind == "alloy":
        brush = t.noise(16, 368)-.5
        tint = .91+.093*brush+.048*grain-.23*seam
        return rgb(tint,(1.,.83,.624)), .5-.16*seam+.024*brush, .27+.074*grain, .99-.21*seam, .85, .18
    bow = np.sin(PI*x)**2*np.sin(PI*y)**2
    return rgb(.76+.08*panel-.31*seam,(.53,.73,.81)), .47+.12*bow-.17*seam, .17+.04*panel, .99-.27*seam, .21, .22


def asphalt_inlay(t):
    # Freshly rolled repair compound, 2.4 m repeat. Share the height field
    # between aggregate relief, trapped water and the masking of binder.
    grain, joint, tint = t.mineral_chips(117, 129)
    gravel, edge, fleck = t.mineral_chips(217, 229)
    chips = (1 - ramp(grain, .24, .45)) * ramp(joint, .013, .106)
    grit = (1 - ramp(gravel, .11, .33)) * ramp(edge, .01, .08)
    roller = t.noise(6, 27) * .46 + t.noise(13, 9) * .54
    resin = ramp(roller * .55 + t.noise(41, 47) * .45, .41, .81)
    surface = .245 + .055 * roller + chips * (.13 * tint - .037) + .064 * grit * fleck
    pigment = rgb(surface + .046 * (t.fine - .5) - .043 * resin, (.948, .978, 1.))
    height = .26 + .20 * chips + .074 * grit + .067 * t.fine + .16 * roller
    rough = .78 + .13 * chips + .039 * grit - .18 * resin
    retention = .40 + .33 * (1 - roller) + .22 * (1 - chips) - .12 * grit
    return pigment, height, rough, .84 + .12 * chips + .035 * grit, 0, retention


def drainage_grating(t):
    x, y, section = t.course(4, 2, .5)
    u = np.maximum(0, np.abs(x - .5) - .116)
    v = np.maximum(0, np.abs(y - .5) - .28)
    aperture = 1 - ramp(np.hypot(u, v), .092, .127)
    rust = ramp(t.noise(22, 17) * .69 + t.noise(55, 37) * .31, .49, .77)
    surface = .47 + .15 * section + .09 * t.noise(103, 55)
    color = rgb(surface * (1 - .87 * aperture), (.83, .91, .96)) + rgb(rust * (1 - aperture) * .155, (.75, .37, .14))
    height = .035 + (1 - aperture) * (.48 + .11 * t.fine)
    return color, height, .57 + .19 * rust + .22 * aperture, .37 + .62 * (1 - aperture), .71 * (1 - aperture), .68 - .36 * aperture


def to_pixels(pixels):
    return np.rint(np.clip(pixels, 0, 1) * 255).astype(np.uint8)


def lower_mip(level, mode):
    edge = len(level) // 2
    if mode == 0:
        s = np.clip(level, 0, 1)
        work = np.where(s <= .04045, s / 12.92, ((s + .055) / 1.055) ** 2.4)
    elif mode == 1:
        work = level * 2 - 1
    else:
        work = level.copy()
        if mode == 2:
            work[..., 1] **= 2
    channels = work.shape[2]
    if len(level) == edge * 2:
        work = work.reshape(edge, 2, edge, 2, channels).mean(axis=(1, 3))
    else:
        work = np.stack([np.asarray(Image.fromarray(work[..., i].astype(np.float32))
                                    .resize((edge, edge), Image.Resampling.BOX))
                         for i in range(channels)], axis=2)
    if mode == 0:
        work = np.clip(work, 0, 1)
        return np.where(work <= .0031308, work * 12.92, 1.055 * work ** (1 / 2.4) - .055)
    if mode == 1:
        # Keep the shortened normal length as a measure of subpixel roughness.
        return work * .5 + .5
    if mode == 2:
        work[..., 1] = np.sqrt(work[..., 1])
    return work


def save_tile(target, maps):
    edge = len(maps[0])
    alpha = bool(np.any(maps[2][..., 3] < 1))
    strip = Image.new("RGBA" if alpha else "RGB", (len(maps) * edge, edge + edge // 2))
    for channel, channels in enumerate(maps):
        x, y = channel * edge, 0
        mip = channels.astype(np.float32)
        while True:
            pixels = Image.fromarray(to_pixels(mip))
            if alpha and pixels.mode == "RGB":
                pixels.putalpha(255)
            if not alpha and pixels.mode == "RGBA":
                pixels = pixels.convert("RGB")
            patch = len(mip)
            strip.paste(pixels, (x, y))
            if patch == 1:
                break
            if y == 0:
                y = edge
            else:
                x += patch
            mip = lower_mip(mip, channel)
    strip.save(target, optimize=False, compress_level=7)


def bake_tree_sprays(target):
    tile_edge = 1024
    canvas = Image.new("RGBA", (tile_edge * 2, tile_edge * 2))
    tones = ((94, 122, 60), (112, 137, 68), (91, 112, 71), (83, 112, 58))
    for species, aspect in enumerate((.48, .34, .15, .41)):
        rng = np.random.default_rng(31591 + species * 719)
        tile = Image.new("RGBA", (tile_edge, tile_edge))
        art = ImageDraw.Draw(tile)

        def branch(a, b, breadth):
            a, b = np.asarray(a) * tile_edge, np.asarray(b) * tile_edge
            width = max(1, round(breadth * tile_edge))
            art.line((tuple(a), tuple(b)), fill=(83, 86, 51, 255), width=width)
            art.line((tuple(a), tuple(b)), fill=(118, 115, 77, 255), width=max(1, width // 3))

        def leaf(center, angle, length, shade):
            axis = np.array((np.cos(angle), np.sin(angle)))
            side = np.array((-axis[1], axis[0]))
            margin = length * (.5 * np.abs(axis) + (aspect * 1.12 + .044) * np.abs(side)) + 1 / tile_edge
            bounded_center = np.clip(center, margin + .016, 1 - margin - .016)
            if np.linalg.norm(bounded_center - center) > .006:
                branch(center - axis * length * .35, bounded_center - axis * length * .48, .0016)
            center = bounded_center
            left, top = np.maximum(0, np.floor((center - margin) * tile_edge).astype(int))
            right, bottom = np.minimum(tile_edge, np.ceil((center + margin) * tile_edge).astype(int))
            if left >= right or top >= bottom:
                return
            x = ((np.arange(left, right) + .5) / tile_edge - center[0]) / length
            y = ((np.arange(top, bottom) + .5) / tile_edge - center[1]) / length
            u = .5 + x[None, :] * axis[0] + y[:, None] * axis[1]
            v = x[None, :] * side[0] + y[:, None] * side[1]
            t = np.clip(u, 0, 1)
            curl = rng.uniform(-.041, .041) * np.sin(PI * t)
            breadth = aspect * np.sin(PI * t) ** (.82 if species == 2 else .69) * (1.12 - .27 * t)
            tooth = np.abs(np.sin(PI * (t * (13 if species == 1 else 18) + v * 3.2)))
            if species == 0:
                lobes = .72 + .24 * np.cos((t - .23) * PI * 5.3) ** 2
                breadth *= lobes + .04 * tooth
            elif species != 2:
                breadth *= .88 + .12 * tooth
            rim = breadth - np.abs(v - curl)
            feather = .83 / (tile_edge * length)
            coverage = ramp(np.minimum(rim, np.minimum(u, 1 - u)), -feather, feather)
            along = v - curl
            across = np.abs(along) / np.maximum(breadth, .025)
            main_vein = np.exp(-(along / (.002 + .010 * (1 - t))) ** 2)
            fork = (t - np.abs(along) * (1.12 if species == 2 else .63)) * (10 if species == 2 else 8)
            side_vein = np.exp(-((fork - np.rint(fork)) / .059) ** 2) * np.exp(-1.5 * across)
            mottling = (.037 * np.sin(t * 41 - along * 62) + .027 * np.sin(t * 101 + along * 78) +
                         .014 * np.cos(t * 161 - along * 201 + shade * 89))
            edge_light = .067 * ramp(across, .72, 1) * (1 - .41 * t)
            pigment = shade * (1.036 - .13 * across ** 2 + mottling + edge_light)
            color = pigment[..., None] * tones[species] + (main_vein * 26 + side_vein * 13)[..., None] * (1.0, .90, .57)
            pixels = np.empty((*u.shape, 4), dtype=np.uint8)
            pixels[..., :3] = np.clip(np.rint(color), 0, 255).astype(np.uint8)
            pixels[..., 3] = np.rint(coverage * 255).astype(np.uint8)
            tile.alpha_composite(Image.fromarray(pixels), (left, top))

        stem = [(.50 + .047 * np.sin(i * .30 + species * .45), .956 - i * .052) for i in range(17)]
        for i, (start, end) in enumerate(zip(stem, stem[1:])):
            branch(start, end, .0093 - i * .00043)
        for i in range(2, 16):
            root = np.asarray(stem[i])
            side = 1 if i % 2 else -1
            span = (.175 + .17 * np.sin(PI * (i - 1) / 17)) * rng.uniform(.74, 1.03)
            tip = root + (side * span, -rng.uniform(.075, .132) if species != 2 else rng.uniform(.025, .098))
            bend = blend(root, tip, .62) + (0, -.024 if species != 2 else -.033)
            branch(root, bend, .0052)
            branch(bend, tip, .0031)
            for step in (.24, .45, .68, .84, .99):
                node = blend(root, bend, step / .62) if step < .62 else blend(bend, tip, (step - .62) / .38)
                length = rng.uniform(.086, .168) * (.84 + .24 * np.sin(PI * step))
                for bank in (-1, 1):
                    angle = -PI * .5 + side * (.75 + bank * .34) + rng.uniform(-.20, .20)
                    if species == 2:
                        angle = (PI * .5 if side > 0 else -PI * 1.5) + side * (-.68 + bank * .25) + rng.uniform(-.22, .22)
                        length_factor = 1.29
                    else:
                        length_factor = 1
                    tip_axis = np.array((np.cos(angle), np.sin(angle)))
                    leaf(node + tip_axis * length * .36, angle, length * length_factor, rng.uniform(.68, 1.19))
        for i in range(4):
            node = np.asarray(stem[i + 12])
            angle = -PI * .5 + rng.uniform(-.42, .42)
            leaf(node + (rng.uniform(-.025, .025), -.035), angle, rng.uniform(.10, .151), rng.uniform(.95, 1.13))
        gutter = 16
        inner = tile.resize((tile_edge - gutter * 2, tile_edge - gutter * 2), Image.Resampling.LANCZOS)
        canvas.paste(inner, (species % 2 * tile_edge + gutter, species // 2 * tile_edge + gutter))
    canvas.resize((1024, 1024), Image.Resampling.LANCZOS).save(target / "tree-sprays.png", compress_level=8)


def bake(target, only=None):
    target.mkdir(parents=True, exist_ok=True)
    recipes = [
        ("park-soil", 512, earth, (1, .96, .82), .56, .61),
        ("sandy-loam", 256, earth, (1, .95, .80), .31, .55),
        ("orchard-soil", 512, earth, (1, .91, .76), .43, .78),
        ("riparian-silt", 256, earth, (.93, .92, .77), .24, .36, .66),
        ("cut-lawn", 256, cut_turf),
        ("bank-grass", 256, earth, (.83, 1, .59), .94, .29, .21),
        ("orchard-grass", 256, earth, (.94, 1, .59), .74, .22),
        ("grass-blades", 256, leaves, (.89, 1, .55), 16, 7, 4.8),
        ("gravel-edge", 512, earth, (1, .96, .91), .19, 1),
        ("crushed-shell-path", 512, earth, (1, .987, .95), .11, .97),
        ("rolled-asphalt", 1024, rolled_asphalt),
        ("curbside-pavers", 512, sidewalk_slab),
        ("road-paint", 256, finish, (1., 1., .97), "paint"),
        ("sign-sheeting", 256, finish, (1., .998, .989), "sign"),
        ("sidewalk-concrete", 512, worn_paving, (1, .989, .96), "square", 4, 4, .49),
        ("quay-flags", 512, blocks, (1, .968, .88), "staggered", 6, 4, .54),
        ("quarry-setts", 512, blocks, (1, .955, .884), "staggered", 7, 8, .64),
        ("granite-kerb", 256, blocks, (.95, .97, 1), "square", 4, 1, .65),
        ("tactile-studs", 256, stamped, (1, .943, .79), "studs", 12),
        ("tactile-ribs", 256, stamped, (1, .91, .76), "ribs", 11),
        ("iron-tread", 256, stamped, (.85, .87, .86), "studs", 13),
        ("limestone-ashlar", 512, blocks, (1, .944, .837), "staggered", 5, 10, .60),
        ("rusticated-stone", 512, blocks, (1, .957, .884), "staggered", 3, 6, .41),
        ("quay-stone", 512, blocks, (.96, .982, 1), "staggered", 4, 5, .93),
        ("stratified-rock", 512, plaster, (1, .83, .67), .95, .79, .89),
        ("red-brick", 512, wall_masonry, (1, .63, .47), "staggered", 8, 22, .63),
        ("cream-brick", 512, wall_masonry, (1, .91, .78), "staggered", 8, 20, .25),
        ("glazed-brick", 512, wall_masonry, (.69, .83, 1), "square", 7, 18, .17, .78),
        ("soot-brick", 512, wall_masonry, (.84, .72, .67), "staggered", 8, 22, .95),
        ("roughcast", 512, plaster, (1, .967, .906), 1, .69),
        ("lime-render", 512, plaster, (1, .967, .86), .55, .41),
        ("board-concrete", 512, board_cast_concrete, (.95, .979, 1)),
        ("ribbed-precast", 512, panels, (.961, .974, 1), "ribbed", 14, .45, 1),
        ("timber-siding", 512, panels, (1, .94, .86), "lap", 12, .47),
        ("painted-clapboard", 512, panels, (.94, 1, .95), "lap", 18, .54),
        ("board-and-batten", 512, panels, (.94, .97, 1), "ribbed", 12, .61),
        ("corrugated-zinc", 512, panels, (.95, .97, 1), "corrugated", 18, .69),
        ("pressed-steel", 512, metal_panels, (.91, .96, 1), "ribbed", 15, .49),
        ("oxidized-zinc", 512, metal_panels, (.89, .967, 1), "standing", 9, .87),
        ("copper-panel", 512, metal_panels, (.78, 1, .91), "standing", 6, .76),
        ("slate-roof", 512, blocks, (.84, .898, 1), "staggered", 8, 12, .62),
        ("terracotta-roof", 512, panels, (1, .64, .49), "roof", 12, .52),
        ("standing-seam-roof", 512, panels, (.88, .94, 1), "standing", 8, .42),
        ("felt-roof", 256, finish, (.92, .965, 1), "roof"),
        ("gravel-roof", 256, earth, (.90, .93, .97), .05, .98),
        ("marine-steel", 256, finish, (.87, .96, 1), "metal"),
        ("pitted-galvanized", 256, finish, (.95, .975, 1), "metal"),
        ("weathered-rubber", 256, finish, (.91, .963, 1), "rubber"),
        ("weathered-timber", 512, wood, (1, .886, .72), 8),
        ("boardwalk", 512, wood, (1, .91, .78), 9),
        ("oak-bark", 256, bark, (1, .86, .71), "oak"),
        ("plane-bark", 256, bark, (1, .967, .86), "plane"),
        ("silver-birch", 256, bark, (1, .983, .91), "birch"),
        ("fruit-bark", 256, bark, (1, .89, .79), "fruit"),
        ("broadleaf", 512, leaves, (.76, 1, .61), 21, 19, 2.9),
        ("hedge-leaves", 256, leaves, (.75, 1, .62), 18, 22, 2.7),
        ("clear-glass", 256, finish, (.98, .995, 1), "glass"),
        ("satin-glass", 256, finish, (.99, 1, .96), "glass"),
        ("spandrel-glass", 256, finish, (.84, .946, 1), "glass"),
        ("painted-room", 256, plaster, (1, .981, .944), .23, .17),
        ("kitchen-tile", 256, blocks, (.95, .98, 1), "square", 5, 5, .08),
        ("parquet", 256, wood, (1, .83, .62), 15, True, True),
        ("curtain-linen", 256, interior, (1, .936, .848), "linen"),
        ("woven-blinds", 256, interior, (.98, .98, .91), "blind"),
        ("wallpaper", 256, interior, (.99, .91, .83), "paper"),
        ("acoustic-panels", 256, interior, (.87, .94, 1), "acoustic"),
        ("stock-room", 256, interior, (1, .95, .87), "stock"),
        ("retail-packaging", 256, interior, (.96, .985, 1), "packaging"),
        ("filing-board", 256, interior, (.968, .975, 1), "files"),
        ("puddle-ripples", 256, ripples, (.94, .98, 1), 11, .46),
        ("harbor-ripples", 512, ripples, (.88, .96, 1), 13, .26),
        ("viaduct-soffit", 1024, viaduct_soffit),
        ("coated-girder", 512, coated_girder),
        ("tidal-granite", 512, tidal_granite),
        ("storefront-ceramic", 512, storefront_ceramic),
        ("civic-paving", 1024, civic_paving),
        ("drainage-grating", 256, drainage_grating),
        ("roundabout-setts", 512, roundabout_setts),
        ("regatta-canvas", 512, regatta_canvas),
        ("channel-silt", 512, channel_silt),
        ("fluted-zinc", 512, fluted_zinc),
        ("asphalt-inlay", 512, asphalt_inlay),
        ("honed-concrete", 512, architectural_finish, "concrete"),
        ("plaza-terrazzo", 512, architectural_finish, "terrazzo"),
        ("silk-spandrel", 512, architectural_finish, "spandrel"),
        ("champagne-alloy", 512, architectural_finish, "alloy"),
        *((f"facade-core-{recipe[0]}", 1024 if recipe[0] in ("glacier","loft") else 512,
           core_elevation, recipe) for recipe in CORE_SKINS),
    ]
    recipes.extend(
        (f"facade-hd-{style}-{revision}", 1024, facade_array, style, revision)
        for style in ("curtain", "brick", "home", "industrial") for revision in range(3)
    )
    recipes.extend(
        (f"facade-urban-{pattern.name}", 512, facade_array, style, revision % 3, pattern)
        for style, patterns in URBAN_FACADES.items() for revision, pattern in enumerate(patterns)
    )
    recipes.extend(
        (f"room-{use}", 256, room_wall, use)
        for use in ("lounge", "kitchen", "reading", "studio", "workroom", "stairs", "conference", "server",
                    "cafe", "conservatory", "music", "laundry")
    )
    names = {recipe[0] for recipe in recipes} | {"tree-sprays"}
    if only and set(only) - names:
        raise ValueError(f"Unknown materials {', '.join(sorted(set(only) - names))}")
    selected = [recipe for recipe in recipes if not only or recipe[0] in only]
    for name, edge, generator, *options in selected:
        tile = Tile(edge, name)
        save_tile(target / f"{name}.png", material_maps(tile, generator(tile, *options)))
    sprites = not only or "tree-sprays" in only
    if sprites:
        bake_tree_sprays(target)
    print(f"Baked {len(selected) + int(sprites)} material textures to {target}")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parents[2] / "game-assets/assets/glassport/materials")
    parser.add_argument("--only", nargs="+", metavar="MATERIAL", help="bake only the named material tiles")
    args = parser.parse_args()
    bake(args.output, args.only)
