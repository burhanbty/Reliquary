"""A photographed-strip look, rendered from a textured parametric ribbon."""

import math

import cv2
import numpy as np
from PIL import Image


WIDTH, HEIGHT = 1920, 1080
CELL, GAUGE = 384, 240
REPEAT = 6


def _negative(frame):
    """Bake the data, edge printing and actual transparent sprocket holes."""
    rng = np.random.default_rng(35)
    film = np.full((GAUGE, CELL * REPEAT, 4), [204, 135, 66, 224], np.uint8)
    left, top, window_w, window_h = 8, 38, CELL - 16, GAUGE - 76
    gray = np.asarray(frame.convert("L"))
    patch = cv2.resize(gray, (window_w, window_h), interpolation=cv2.INTER_AREA)
    # Preserve the reference frame. Mapping its luminance through the print stock
    # gives the same signal a copper / smoky-brown photochemical palette.
    lo, hi = np.percentile(patch, [8, 93])
    density = np.clip((patch.astype(np.float32) - lo) / max(1, hi - lo), 0, 1)
    colors = (np.array([22, 18, 16]) + density[..., None] * [150, 112, 76]).astype(np.uint8)
    for n in range(REPEAT):
        begin = n * CELL
        film[top - 2 : top + window_h + 2, begin + left - 2 : begin + left + window_w + 2] = [65, 38, 22, 250]
        window = film[top : top + window_h, begin + left : begin + left + window_w]
        window[:, :, :3] = colors
        window[:, :, 3] = 237
        cv2.putText(film, f"RQY   {301+n}", (begin + 30, 12), cv2.FONT_HERSHEY_SIMPLEX,
                    0.30, (56, 32, 20, 246), 1, cv2.LINE_AA)
        cv2.putText(film, f"{n+11}   >", (begin + 215, GAUGE - 3), cv2.FONT_HERSHEY_SIMPLEX,
                    0.33, (61, 33, 19, 246), 1, cv2.LINE_AA)
        # Eight perforations per frame give the wide horizontal pull-through.
        for j in range(8):
            x = begin + j * (CELL // 8) + 18
            for y in (24, GAUGE - 25):
                cv2.rectangle(film, (x-8, y-5), (x+8, y+5), (31, 20, 12, 0), -1)
                cv2.rectangle(film, (x-6, y-7), (x+6, y+7), (31, 20, 12, 0), -1)
                cv2.line(film, (x-6, y+7), (x+6, y+7), (232, 153, 84, 243), 1)
    film[0, :, :3] = [239, 174, 113]
    film[-2:, :, :3] = [217, 138, 71]
    grain = rng.normal(0, 2.2, (GAUGE, CELL*REPEAT, 1))
    film[:, :, :3] = np.clip(film[:, :, :3] + grain, 0, 255)
    return film


def _backdrop():
    yy, xx = np.mgrid[0:HEIGHT, 0:WIDTH].astype(np.float32)
    glow = np.exp(-(((xx - 1465) / 720) ** 2 + ((yy - 450) / 770) ** 2))
    color = np.array([10, 12, 12]) + glow[..., None] * [24, 16, 9]
    rng = np.random.default_rng(71)
    color += rng.normal(0, .60, (HEIGHT, WIDTH, 1))
    return color.astype(np.uint8)


def _unit(vector):
    return vector / np.maximum(np.linalg.norm(vector, axis=-1, keepdims=True), 1e-8)


def make_film(frame_rgb):
    """Return an RGB image renderer; t is local time within the chosen shot."""
    stock = _negative(frame_rgb)
    distant_stock = cv2.GaussianBlur(stock, (5, 5), 1.15)
    background = _backdrop()
    stock_w = stock.shape[1]
    # The centreline travels around a slightly irregular pitched spiral. The side
    # vector follows its tangent, and acquires its own gradual torsion.
    phase = np.linspace(-11, 11, 250)
    film_u = (phase - phase[0]) * 295
    transverse = np.linspace(-1, 1, GAUGE, dtype=np.float32)[:, None]

    def render(t, outro=False):
        angle = phase + (0.82 if outro else 0.04) + .095 * t
        radius = 344 + 26 * np.sin(.64 * phase - .6)
        axial = phase * (545 if outro else 602) / (2 * np.pi)
        center = np.column_stack([radius*np.cos(angle), axial, radius*np.sin(angle)])
        tangent = _unit(np.gradient(center, axis=0))
        radial = np.column_stack([np.cos(angle), np.zeros_like(angle), np.sin(angle)])
        vertical = _unit(np.cross(tangent, radial))
        twist = .46*np.sin(.75*phase - .2) + .21*np.cos(phase + .8)
        side = _unit(vertical*np.cos(twist[:, None]) + radial*np.sin(twist[:, None]))

        # Position the helix like a physical object in a studio. The lens sees
        # its broad faces, glints along the rim, and the darker reverse side.
        yaw = -.40 if outro else -.30
        tilt = -.20 if outro else -.27
        rz = np.array([[math.cos(yaw), -math.sin(yaw), 0],
                       [math.sin(yaw), math.cos(yaw), 0], [0, 0, 1]])
        rx = np.array([[1, 0, 0], [0, math.cos(tilt), -math.sin(tilt)],
                       [0, math.sin(tilt), math.cos(tilt)]])
        rotation = rz @ rx
        center = center @ rotation.T
        side = side @ rotation.T
        across = (125 if outro else 139) * side
        edges = np.stack([center - across, center + across], axis=1)
        lens = (1770 if outro else 1830) + 10*t
        mag = lens / (1720 - edges[:, :, 2])
        anchor = np.array([1468 if outro else 1420, (497 if outro else 532) - 5*t])
        screen = (anchor + edges[:, :, :2]*mag[:, :, None]).astype(np.float32)
        normal = _unit(np.cross(_unit(np.gradient(center, axis=0)), side))
        normal = np.where(normal[:, 2, None] < 0, -normal, normal)
        softbox = np.array([-.44, -.56, .70])
        alignment = np.clip(normal @ softbox, 0, 1)
        edge_light = np.clip(np.abs(normal @ np.array([.81, .09, .58])), 0, 1)
        depth = np.clip((center[:, 2] + 430)/750, 0, 1)
        level = .13 + .61*depth + .40*alignment**2 + .13*edge_light**4
        spec = 75 * alignment**23 + 37 * edge_light**27
        # An elongated light panel reflected in the acetate draws a bright band
        # across the curved emulsion as the camera moves.
        panel = (1+np.cos(angle-.99-.16*t))/2
        key = depth**2 * (105*panel**7 + 46*panel**37)
        rim = depth * (18 + 75*panel**9)
        canvas = background.copy()
        shift = (t * (47 if outro else 76) + (380 if outro else 0))
        # Painter ordering preserves transmission through the cut-outs.
        order = np.argsort((center[:-1, 2] + center[1:, 2]) / 2)
        for i in order:
            quad = np.array([screen[i, 0], screen[i+1, 0], screen[i+1, 1], screen[i, 1]])
            x0, y0 = np.maximum(np.floor(quad.min(axis=0)).astype(int)-1, [0, 0])
            x1, y1 = np.minimum(np.ceil(quad.max(axis=0)).astype(int)+2, [WIDTH, HEIGHT])
            if x1 <= x0 or y1 <= y0:
                continue
            u0 = int(film_u[i] + shift)
            u1 = max(u0+1, int(film_u[i+1] + shift))
            # One texel of bleed keeps adjacent pieces continuous at grazing angles.
            span = (np.arange(u0-1, u1+2) % stock_w).astype(int)
            texture = distant_stock if depth[i] < .28 else stock
            tex = texture[:, span].copy()
            across_u = np.linspace(0, 1, len(span), dtype=np.float32)[None, :]
            light = level[i] + (level[i+1]-level[i])*across_u
            sheen = spec[i] + (spec[i+1]-spec[i])*across_u
            glint = sheen * (.52 + .48*np.exp(-((transverse-.22)**2)/.44))
            lamp = key[i] + (key[i+1]-key[i])*across_u
            glint += lamp * (.36+.64*np.exp(-((transverse-.28)**2)/.28))
            edge = rim[i] + (rim[i+1]-rim[i])*across_u
            glint += edge*(np.exp(-((np.abs(transverse)-.991)**2)/.00018))
            tex[:, :, :3] = np.clip(tex[:, :, :3] * light[..., None]
                                      + glint[..., None]*[1, .84, .62], 0, 255)
            source = np.float32([[1, 0], [len(span)-2, 0], [len(span)-2, GAUGE-1], [1, GAUGE-1]])
            target = quad - np.float32([x0, y0])
            transform = cv2.getPerspectiveTransform(source, target)
            rendered = cv2.warpPerspective(tex, transform, (x1-x0, y1-y0), flags=cv2.INTER_LINEAR)
            mask = np.zeros(rendered.shape[:2], np.uint8)
            cv2.fillConvexPoly(mask, np.rint(target*16).astype(np.int32), 255, shift=4)
            mask = cv2.bitwise_and(mask, rendered[:, :, 3])
            roi = canvas[y0:y1, x0:x1]
            alpha = mask.astype(np.float32) / 255
            roi[:] = cv2.blendLinear(roi, rendered[:, :, :3].copy(), 1-alpha, alpha)
        return Image.fromarray(canvas)

    return render
