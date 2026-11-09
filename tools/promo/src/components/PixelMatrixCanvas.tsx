import React, { useEffect, useRef, useState } from "react";
import {
  Easing,
  continueRender,
  delayRender,
  staticFile,
  useCurrentFrame,
} from "remotion";
import { COLORS, FONTS, clamp01 } from "../theme";

export interface PixelMatrixCanvasProps {
  width: number;
  height: number;
  progress: number; // 0..1 assembly of encoded pixel frame
  zoomPhase: number; // 0..1 zoom into 4x4 microscope detail
  lockBlock?: boolean;
}

const SRC_W = 1920;
const SRC_H = 1080;
const GRID_COLS = 48; // 48 * 40 = 1920
const GRID_ROWS = 27; // 27 * 40 = 1080
const CELL_PX = 40;

// Clean 4x4-aligned target region near center of real-frame.png (away from bottom padding)
const TARGET_SRC_X = 760; // block col 190
const TARGET_SRC_Y = 420; // block row 105
const LOCK_BLOCK_X = 760;
const LOCK_BLOCK_Y = 420;

function cellHash(col: number, row: number): number {
  let h = (col * 374761393 + row * 668265263) ^ 0x5bf03635;
  h = Math.imul(h ^ (h >>> 13), 1274126177);
  return ((h ^ (h >>> 16)) >>> 0) / 4294967296;
}

export const PixelMatrixCanvas: React.FC<PixelMatrixCanvasProps> = ({
  width,
  height,
  progress,
  zoomPhase,
  lockBlock = false,
}) => {
  const frame = useCurrentFrame();
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const imageRef = useRef<HTMLImageElement | null>(null);
  const pixelDataRef = useRef<Uint8ClampedArray | null>(null);
  const [imgReady, setImgReady] = useState(false);

  // Load real-frame.png deterministically with delayRender/continueRender
  useEffect(() => {
    let active = true;
    let settled = false;
    const handle = delayRender("real-frame");

    const finish = () => {
      if (!settled) {
        settled = true;
        continueRender(handle);
      }
    };

    const img = new Image();
    const onLoad = () => {
      if (active) {
        imageRef.current = img;
        try {
          const offscreen = document.createElement("canvas");
          offscreen.width = img.naturalWidth || SRC_W;
          offscreen.height = img.naturalHeight || SRC_H;
          const offCtx = offscreen.getContext("2d");
          if (offCtx) {
            offCtx.drawImage(img, 0, 0);
            pixelDataRef.current = offCtx.getImageData(
              0,
              0,
              offscreen.width,
              offscreen.height
            ).data;
          }
        } catch {
          pixelDataRef.current = null;
        }
        setImgReady(true);
      }
      finish();
    };

    const onError = () => {
      finish();
    };

    img.onload = onLoad;
    img.onerror = onError;
    img.src = staticFile("assets/real-frame.png");

    if (img.complete && img.naturalWidth > 0) {
      onLoad();
    }

    return () => {
      active = false;
      img.onload = null;
      img.onerror = null;
      finish();
    };
  }, []);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;

    const dpr = Math.min(2, typeof window !== "undefined" ? window.devicePixelRatio || 1 : 1);
    const backingW = Math.max(1, Math.round(width * dpr));
    const backingH = Math.max(1, Math.round(height * dpr));

    if (canvas.width !== backingW || canvas.height !== backingH) {
      canvas.width = backingW;
      canvas.height = backingH;
    }

    ctx.save();
    ctx.scale(dpr, dpr);

    // Base obsidian canvas fill
    ctx.fillStyle = "#04090B";
    ctx.fillRect(0, 0, width, height);

    const p = clamp01(progress);
    const z = clamp01(zoomPhase);
    const easedZoom = Easing.inOut(Easing.cubic)(z);
    const zoomScale = Math.pow(16, easedZoom);

    const img = imageRef.current;
    const hasImg = Boolean(imgReady && img && img.naturalWidth > 0);
    const imgW = hasImg && img ? img.naturalWidth : SRC_W;
    const imgH = hasImg && img ? img.naturalHeight : SRC_H;
    const pixelBuf = pixelDataRef.current;

    const sampleBlockBit = (bx: number, by: number): number => {
      if (pixelBuf) {
        const sx = Math.max(0, Math.min(imgW - 1, Math.floor(bx + 2)));
        const sy = Math.max(0, Math.min(imgH - 1, Math.floor(by + 2)));
        const idx = (sy * imgW + sx) * 4;
        return pixelBuf[idx] > 127 ? 1 : 0;
      }
      return cellHash(Math.floor(bx / 4), Math.floor(by / 4)) > 0.5 ? 1 : 0;
    };

    const drawDeterministicFallbackTile = (
      dx: number,
      dy: number,
      dw: number,
      dh: number,
      col: number,
      row: number
    ) => {
      const subW = dw / 4;
      const subH = dh / 4;
      for (let sy = 0; sy < 4; sy++) {
        for (let sx = 0; sx < 4; sx++) {
          const on = cellHash(col * 4 + sx, row * 4 + sy) > 0.48;
          ctx.fillStyle = on ? "#DCE4E6" : "#070C0E";
          ctx.fillRect(dx + sx * subW, dy + sy * subH, subW + 0.5, subH + 0.5);
        }
      }
    };

    if (z <= 0.001) {
      // Phase A: Encoded 16:9 pixel canvas assembling packet-by-packet from left edge
      const dstCellW = width / GRID_COLS;
      const dstCellH = height / GRID_ROWS;

      // Faint ghost grid
      ctx.strokeStyle = "rgba(100, 211, 220, 0.08)";
      ctx.lineWidth = 1;
      for (let c = 0; c <= GRID_COLS; c += 4) {
        const gx = c * dstCellW;
        ctx.beginPath();
        ctx.moveTo(gx, 0);
        ctx.lineTo(gx, height);
        ctx.stroke();
      }
      for (let r = 0; r <= GRID_ROWS; r += 3) {
        const gy = r * dstCellH;
        ctx.beginPath();
        ctx.moveTo(0, gy);
        ctx.lineTo(width, gy);
        ctx.stroke();
      }

      ctx.imageSmoothingEnabled = false;

      for (let row = 0; row < GRID_ROWS; row++) {
        for (let col = 0; col < GRID_COLS; col++) {
          const h = cellHash(col, row);
          const threshold = (col / GRID_COLS) * 0.72 + h * 0.28;
          const dx = col * dstCellW;
          const dy = row * dstCellH;

          if (p >= threshold) {
            if (hasImg && img) {
              ctx.drawImage(
                img,
                col * CELL_PX,
                row * CELL_PX,
                CELL_PX,
                CELL_PX,
                dx,
                dy,
                dstCellW + 0.4,
                dstCellH + 0.4
              );
            } else {
              drawDeterministicFallbackTile(dx, dy, dstCellW, dstCellH, col, row);
            }

            // Freshly locked packet flash
            const age = p - threshold;
            if (age < 0.14 && p < 0.999) {
              const flashAlpha = (1 - age / 0.14) * 0.78;
              const isGold = h > 0.72;
              ctx.fillStyle = isGold
                ? `rgba(245, 183, 73, ${(flashAlpha * 0.55).toFixed(3)})`
                : `rgba(100, 211, 220, ${(flashAlpha * 0.5).toFixed(3)})`;
              ctx.fillRect(dx, dy, dstCellW, dstCellH);
              ctx.strokeStyle = isGold
                ? `rgba(255, 215, 130, ${flashAlpha.toFixed(3)})`
                : `rgba(168, 237, 241, ${flashAlpha.toFixed(3)})`;
              ctx.lineWidth = 1.2;
              ctx.strokeRect(dx + 0.5, dy + 0.5, dstCellW - 1, dstCellH - 1);
            }
          } else if (p > 0.01 && p > threshold - 0.24) {
            // Streaming deterministic byte particles arriving from left edge
            const travel = clamp01((p - (threshold - 0.24)) / 0.24);
            const streamX = travel * dx;
            const isGold = h > 0.68;
            const particleAlpha = (0.28 + 0.65 * travel).toFixed(3);
            ctx.fillStyle = isGold
              ? `rgba(245, 183, 73, ${particleAlpha})`
              : `rgba(100, 211, 220, ${particleAlpha})`;
            const pw = 6 + h * 10;
            ctx.fillRect(streamX, dy + dstCellH * 0.32, pw, Math.max(2, dstCellH * 0.36));
          }
        }
      }

      // Subtle wavefront scan beam during assembly
      if (p > 0.02 && p < 0.98) {
        const beamX = clamp01(p * 1.12) * width;
        const grad = ctx.createLinearGradient(beamX - 36, 0, beamX + 8, 0);
        grad.addColorStop(0, "rgba(100, 211, 220, 0)");
        grad.addColorStop(0.85, "rgba(100, 211, 220, 0.32)");
        grad.addColorStop(1, "rgba(234, 255, 255, 0.65)");
        ctx.fillStyle = grad;
        ctx.fillRect(beamX - 36, 0, 44, height);
      }
    } else {
      // Phase B: Smooth optical zoom into crisp 4x4 pixel blocks
      const viewW = SRC_W / zoomScale;
      const viewH = SRC_H / zoomScale;

      // Interpolate viewport center smoothly from image center toward target 4x4 block
      const centerX = SRC_W * 0.5 + (TARGET_SRC_X + 2 - SRC_W * 0.5) * easedZoom;
      const centerY = SRC_H * 0.5 + (TARGET_SRC_Y + 2 - SRC_H * 0.5) * easedZoom;
      const srcX = Math.max(0, Math.min(SRC_W - viewW, centerX - viewW * 0.5));
      const srcY = Math.max(0, Math.min(SRC_H - viewH, centerY - viewH * 0.5));

      ctx.imageSmoothingEnabled = false;
      if (hasImg && img) {
        ctx.drawImage(img, srcX, srcY, viewW, viewH, 0, 0, width, height);
      } else {
        // Fallback crisp 4x4 grid when image absent
        const startBx = Math.floor(srcX / 4) * 4;
        const startBy = Math.floor(srcY / 4) * 4;
        const pxScaleX = width / viewW;
        const pxScaleY = height / viewH;
        for (let by = startBy; by < srcY + viewH; by += 4) {
          for (let bx = startBx; bx < srcX + viewW; bx += 4) {
            const on = sampleBlockBit(bx, by) === 1;
            ctx.fillStyle = on ? "#DCE4E6" : "#070D0F";
            ctx.fillRect(
              (bx - srcX) * pxScaleX,
              (by - srcY) * pxScaleY,
              4 * pxScaleX + 0.5,
              4 * pxScaleY + 0.5
            );
          }
        }
      }

      // Subtle obsidian tint so bright white blocks integrate smoothly with neon overlays
      const tintAlpha = clamp01((z - 0.1) / 0.9) * 0.24;
      if (tintAlpha > 0) {
        ctx.fillStyle = `rgba(3, 7, 8, ${tintAlpha.toFixed(3)})`;
        ctx.fillRect(0, 0, width, height);
      }

      const pxScaleX = width / viewW;
      const pxScaleY = height / viewH;
      const blockW = 4 * pxScaleX;
      const blockH = 4 * pxScaleY;

      // Glowing 4x4 grid lines aligned exactly to 4-pixel boundaries
      const gridAlpha = clamp01((z - 0.18) / 0.45);
      if (gridAlpha > 0.01) {
        const startBx = Math.floor(srcX / 4) * 4;
        const startBy = Math.floor(srcY / 4) * 4;

        ctx.strokeStyle = `rgba(100, 211, 220, ${(0.45 * gridAlpha).toFixed(3)})`;
        ctx.lineWidth = 1;
        ctx.beginPath();
        for (let bx = startBx; bx <= srcX + viewW + 4; bx += 4) {
          const gx = (bx - srcX) * pxScaleX;
          ctx.moveTo(gx, 0);
          ctx.lineTo(gx, height);
        }
        for (let by = startBy; by <= srcY + viewH + 4; by += 4) {
          const gy = (by - srcY) * pxScaleY;
          ctx.moveTo(0, gy);
          ctx.lineTo(width, gy);
        }
        ctx.stroke();

        // Subtle binary 0 / 1 overlays inside visible 4x4 blocks
        const bitAlpha = clamp01((z - 0.48) / 0.38);
        if (bitAlpha > 0.02 && blockW >= 18) {
          const fontSize = Math.max(9, Math.min(15, Math.round(blockW * 0.42)));
          ctx.font = `700 ${fontSize}px ${FONTS.mono}`;
          ctx.textAlign = "center";
          ctx.textBaseline = "middle";

          for (let by = startBy; by < srcY + viewH; by += 4) {
            for (let bx = startBx; bx < srcX + viewW; bx += 4) {
              const bit = sampleBlockBit(bx, by);
              const cx = (bx + 2 - srcX) * pxScaleX;
              const cy = (by + 2 - srcY) * pxScaleY;
              const isLockedTarget =
                bx === LOCK_BLOCK_X && by === LOCK_BLOCK_Y;

              if (isLockedTarget && (lockBlock || z > 0.65)) {
                ctx.fillStyle = COLORS.goldBright;
              } else {
                ctx.fillStyle =
                  bit === 1
                    ? `rgba(100, 211, 220, ${(0.88 * bitAlpha).toFixed(3)})`
                    : `rgba(230, 236, 238, ${(0.62 * bitAlpha).toFixed(3)})`;
              }

              // Contrast circle behind bit digit
              ctx.save();
              ctx.fillStyle = `rgba(3, 7, 8, ${(0.74 * bitAlpha).toFixed(3)})`;
              ctx.beginPath();
              ctx.arc(cx, cy, fontSize * 0.62, 0, Math.PI * 2);
              ctx.fill();
              ctx.restore();

              ctx.fillText(String(bit), cx, cy + 0.5);
            }
          }
        }
      }

      // Relic Gold / Mint targeting reticle locked onto target 4x4 block
      const reticleAlpha = lockBlock
        ? clamp01((z - 0.28) / 0.24)
        : clamp01((z - 0.50) / 0.28);

      if (reticleAlpha > 0.02) {
        const rx = (LOCK_BLOCK_X - srcX) * pxScaleX;
        const ry = (LOCK_BLOCK_Y - srcY) * pxScaleY;
        const pulse = 0.85 + 0.15 * Math.sin(frame * 0.18);
        const pad = 4 + (1 - reticleAlpha) * 14;
        const tx = rx - pad;
        const ty = ry - pad;
        const tw = blockW + pad * 2;
        const th = blockH + pad * 2;
        const corner = Math.max(8, Math.min(18, blockW * 0.38));

        // Subtle mint/gold fill inside locked 4x4 block
        ctx.fillStyle = `rgba(245, 183, 73, ${(0.24 * reticleAlpha * pulse).toFixed(3)})`;
        ctx.fillRect(rx, ry, blockW, blockH);

        // Crosshair guidelines
        ctx.strokeStyle = `rgba(138, 215, 176, ${(0.34 * reticleAlpha).toFixed(3)})`;
        ctx.lineWidth = 1;
        ctx.setLineDash([4, 4]);
        ctx.beginPath();
        ctx.moveTo(rx + blockW * 0.5, 0);
        ctx.lineTo(rx + blockW * 0.5, ty);
        ctx.moveTo(rx + blockW * 0.5, ty + th);
        ctx.lineTo(rx + blockW * 0.5, height);
        ctx.moveTo(0, ry + blockH * 0.5);
        ctx.lineTo(tx, ry + blockH * 0.5);
        ctx.moveTo(tx + tw, ry + blockH * 0.5);
        ctx.lineTo(width, ry + blockH * 0.5);
        ctx.stroke();
        ctx.setLineDash([]);

        // Dark contrast outer halo behind brackets so reticle pops over bright white pixels
        ctx.strokeStyle = `rgba(3, 7, 8, ${(0.92 * reticleAlpha).toFixed(3)})`;
        ctx.lineWidth = 6;
        ctx.beginPath();
        ctx.moveTo(tx, ty + corner);
        ctx.lineTo(tx, ty);
        ctx.lineTo(tx + corner, ty);
        ctx.moveTo(tx + tw - corner, ty);
        ctx.lineTo(tx + tw, ty);
        ctx.lineTo(tx + tw, ty + corner);
        ctx.moveTo(tx + tw, ty + th - corner);
        ctx.lineTo(tx + tw, ty + th);
        ctx.lineTo(tx + tw - corner, ty + th);
        ctx.moveTo(tx + corner, ty + th);
        ctx.lineTo(tx, ty + th);
        ctx.lineTo(tx, ty + th - corner);
        ctx.stroke();

        // Gold corner brackets
        ctx.strokeStyle = COLORS.goldBright;
        ctx.lineWidth = 3;
        ctx.shadowColor = COLORS.gold;
        ctx.shadowBlur = 14 * reticleAlpha;
        ctx.beginPath();
        // Top-left
        ctx.moveTo(tx, ty + corner);
        ctx.lineTo(tx, ty);
        ctx.lineTo(tx + corner, ty);
        // Top-right
        ctx.moveTo(tx + tw - corner, ty);
        ctx.lineTo(tx + tw, ty);
        ctx.lineTo(tx + tw, ty + corner);
        // Bottom-right
        ctx.moveTo(tx + tw, ty + th - corner);
        ctx.lineTo(tx + tw, ty + th);
        ctx.lineTo(tx + tw - corner, ty + th);
        // Bottom-left
        ctx.moveTo(tx + corner, ty + th);
        ctx.lineTo(tx, ty + th);
        ctx.lineTo(tx, ty + th - corner);
        ctx.stroke();
        ctx.shadowBlur = 0;

        // Coordinate readout pill with solid obsidian backing for razor-sharp contrast
        const lockedBit = sampleBlockBit(LOCK_BLOCK_X, LOCK_BLOCK_Y);
        const label = `BLK [190,105] · 4×4 · BIT=${lockedBit}`;
        ctx.font = `700 13.5px ${FONTS.mono}`;
        const labelW = ctx.measureText(label).width + 22;
        const pillX = Math.min(width - labelW - 14, rx + blockW + 16);
        const pillY = Math.max(14, ry - 6);

        ctx.save();
        ctx.shadowColor = "rgba(0, 0, 0, 0.92)";
        ctx.shadowBlur = 14;
        ctx.fillStyle = `rgba(5, 10, 13, ${(0.98 * reticleAlpha).toFixed(3)})`;
        ctx.strokeStyle = `rgba(138, 215, 176, ${(0.92 * reticleAlpha).toFixed(3)})`;
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.roundRect(pillX, pillY, labelW, 28, 7);
        ctx.fill();
        ctx.stroke();
        ctx.restore();

        ctx.fillStyle = `rgba(138, 215, 176, ${reticleAlpha.toFixed(3)})`;
        ctx.textAlign = "left";
        ctx.textBaseline = "middle";
        ctx.fillText(label, pillX + 11, pillY + 14.5);
      }
    }

    // Subtle glass scanlines across canvas
    ctx.fillStyle = "rgba(100, 211, 220, 0.025)";
    for (let y = 0; y < height; y += 6) {
      ctx.fillRect(0, y, width, 1);
    }

    ctx.restore();
  }, [frame, width, height, progress, zoomPhase, lockBlock, imgReady]);

  return (
    <canvas
      ref={canvasRef}
      style={{
        width,
        height,
        display: "block",
        borderRadius: 12,
      }}
    />
  );
};
