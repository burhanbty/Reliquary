import React from "react";
import { AbsoluteFill, interpolate, useCurrentFrame } from "remotion";
import { COLORS } from "../theme";

export const TransitionFlash: React.FC<{
  cutFrames: readonly number[];
}> = ({ cutFrames }) => {
  const frame = useCurrentFrame();

  let activeCut: number | null = null;
  let minDist = Infinity;

  for (const cut of cutFrames) {
    const delta = frame - cut;
    if (delta >= -1 && delta <= 6) {
      const dist = Math.abs(delta);
      if (dist < minDist) {
        minDist = dist;
        activeCut = cut;
      }
    }
  }

  if (activeCut === null) {
    return null;
  }

  const delta = frame - activeCut; // -1..6 (8 frames total, peak at 0)
  const intensity = interpolate(
    delta,
    [-1, 0, 2, 6],
    [0.36, 1.0, 0.48, 0],
    {
      extrapolateLeft: "clamp",
      extrapolateRight: "clamp",
    }
  );

  const sweepPct = interpolate(delta, [-1, 6], [-24, 124], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  const flashOpacity = (0.22 * intensity).toFixed(3);
  const goldEdgeOpacity = (0.14 * intensity).toFixed(3);

  return (
    <AbsoluteFill
      style={{
        pointerEvents: "none",
        mixBlendMode: "screen",
        overflow: "hidden",
      }}
    >
      {/* Soft optical cyan/gold glow flash */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          backgroundImage: [
            `radial-gradient(ellipse 75% 65% at 50% 50%, rgba(168, 237, 241, ${flashOpacity}) 0%, rgba(100, 211, 220, ${(0.08 * intensity).toFixed(3)}) 45%, rgba(0, 0, 0, 0) 80%)`,
            `linear-gradient(90deg, rgba(245, 183, 73, ${goldEdgeOpacity}) 0%, rgba(0, 0, 0, 0) 18%, rgba(0, 0, 0, 0) 82%, rgba(100, 211, 220, ${goldEdgeOpacity}) 100%)`,
          ].join(", "),
        }}
      />

      {/* Razor-sharp diagonal additive sweep bar */}
      <div
        style={{
          position: "absolute",
          top: "-25%",
          bottom: "-25%",
          left: `${sweepPct.toFixed(2)}%`,
          width: 240,
          transform: "translateX(-50%) skewX(-18deg)",
          backgroundImage: `linear-gradient(90deg, rgba(100, 211, 220, 0) 0%, rgba(100, 211, 220, ${(0.18 * intensity).toFixed(3)}) 34%, rgba(234, 255, 255, ${(0.24 * intensity).toFixed(3)}) 50%, rgba(245, 183, 73, ${(0.16 * intensity).toFixed(3)}) 68%, rgba(245, 183, 73, 0) 100%)`,
          boxShadow: `0 0 42px ${COLORS.cyan}`,
        }}
      />
    </AbsoluteFill>
  );
};
