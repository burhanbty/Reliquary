import React, { useMemo } from "react";
import { AbsoluteFill, useCurrentFrame } from "remotion";
import {
  COLORS,
  HEIGHT,
  WIDTH,
  beatPulse,
  seededRandom,
} from "../theme";

interface DustMote {
  id: number;
  x0: number;
  y0: number;
  vx: number;
  vy: number;
  size: number;
  alpha: number;
  phase: number;
  isGold: boolean;
}

export interface ObsidianBackdropProps {
  glowIntensity?: number;
  gridOpacity?: number;
}

export const ObsidianBackdrop: React.FC<ObsidianBackdropProps> = ({
  glowIntensity = 1,
  gridOpacity = 1,
}) => {
  const frame = useCurrentFrame();

  const motes = useMemo<DustMote[]>(() => {
    const rand = seededRandom(4207);
    const items: DustMote[] = [];
    for (let i = 0; i < 32; i++) {
      items.push({
        id: i,
        x0: rand() * WIDTH,
        y0: rand() * HEIGHT,
        vx: (rand() - 0.35) * 0.28,
        vy: -0.14 - rand() * 0.24,
        size: 1.5 + rand() * 2.2,
        alpha: 0.14 + rand() * 0.34,
        phase: rand() * Math.PI * 2,
        isGold: rand() < 0.28,
      });
    }
    return items;
  }, []);

  const breathCyan = 0.85 + 0.15 * Math.sin(frame * 0.022);
  const breathGold = 0.85 + 0.15 * Math.cos(frame * 0.017);
  const beat = beatPulse(frame, 6.0);
  const cyanAlpha = (0.14 * breathCyan + beat * 0.025) * glowIntensity;
  const cyanSecondaryAlpha = 0.09 * breathCyan * glowIntensity;
  const goldAlpha = (0.09 * breathGold + beat * 0.015) * glowIntensity;

  const gridShiftX = ((frame * 0.18) % 48).toFixed(2);
  const gridShiftY = ((frame * 0.1) % 48).toFixed(2);

  return (
    <AbsoluteFill
      style={{
        backgroundColor: COLORS.voidBlack,
        backgroundImage: `radial-gradient(ellipse 120% 100% at 50% 42%, ${COLORS.obsidianBase} 0%, ${COLORS.voidBlack} 100%)`,
        overflow: "hidden",
        pointerEvents: "none",
      }}
    >
      {/* Signal Cyan primary volumetric glow (bottom-right & upper-right) */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          backgroundImage: [
            `radial-gradient(circle 920px at 84% 86%, rgba(100, 211, 220, ${cyanAlpha.toFixed(4)}) 0%, rgba(100, 211, 220, 0) 70%)`,
            `radial-gradient(circle 680px at 88% 12%, rgba(100, 211, 220, ${cyanSecondaryAlpha.toFixed(4)}) 0%, rgba(100, 211, 220, 0) 68%)`,
          ].join(", "),
        }}
      />

      {/* Relic Gold subtle volumetric glow (top-left) */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          backgroundImage: `radial-gradient(circle 820px at 14% 16%, rgba(245, 183, 73, ${goldAlpha.toFixed(4)}) 0%, rgba(245, 183, 73, 0) 72%)`,
        }}
      />

      {/* Architectural micro-grid */}
      <div
        style={{
          position: "absolute",
          inset: -64,
          opacity: gridOpacity,
          transform: `translate3d(${gridShiftX}px, ${gridShiftY}px, 0)`,
          backgroundImage: [
            "linear-gradient(to right, rgba(100, 211, 220, 0.035) 1px, transparent 1px)",
            "linear-gradient(to bottom, rgba(100, 211, 220, 0.035) 1px, transparent 1px)",
            "linear-gradient(to right, rgba(100, 211, 220, 0.055) 1px, transparent 1px)",
            "linear-gradient(to bottom, rgba(100, 211, 220, 0.055) 1px, transparent 1px)",
          ].join(", "),
          backgroundSize: "48px 48px, 48px 48px, 240px 240px, 240px 240px",
        }}
      />

      {/* Deterministic floating obsidian dust motes */}
      {motes.map((mote) => {
        const rawX = mote.x0 + frame * mote.vx + Math.sin(frame * 0.02 + mote.phase) * 10;
        const rawY = mote.y0 + frame * mote.vy;
        const x = ((rawX % WIDTH) + WIDTH) % WIDTH;
        const y = ((rawY % HEIGHT) + HEIGHT) % HEIGHT;
        const twinkle = 0.65 + 0.35 * Math.sin(frame * 0.05 + mote.phase);
        const alpha = (mote.alpha * twinkle).toFixed(3);
        const color = mote.isGold
          ? `rgba(245, 183, 73, ${alpha})`
          : `rgba(168, 237, 241, ${alpha})`;

        return (
          <div
            key={mote.id}
            style={{
              position: "absolute",
              left: 0,
              top: 0,
              width: mote.size,
              height: mote.size,
              borderRadius: "50%",
              backgroundColor: color,
              transform: `translate3d(${x.toFixed(1)}px, ${y.toFixed(1)}px, 0)`,
            }}
          />
        );
      })}

      {/* Soft cinema vignette */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          backgroundImage:
            "radial-gradient(ellipse 84% 80% at 50% 50%, rgba(0, 0, 0, 0) 48%, rgba(0, 0, 0, 0.72) 100%)",
        }}
      />
    </AbsoluteFill>
  );
};
