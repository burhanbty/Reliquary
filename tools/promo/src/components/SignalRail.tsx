import React from "react";
import { useCurrentFrame } from "remotion";
import { COLORS, beatPulse, clamp01 } from "../theme";

export interface SignalRailProps {
  width?: number;
  height?: number;
  activeCount?: number; // 0..12
  mode?: "cyan" | "mint" | "gold" | "mixed";
  pulse?: boolean;
  style?: React.CSSProperties;
}

// Authentic Reliquary VidStoreXSignalRail block width pattern (sum = 27)
const SIGNAL_PATTERN = [3, 1, 2, 4, 1, 3, 2, 1, 4, 2, 3, 1] as const;
const TOTAL_UNITS = 27;

export const SignalRail: React.FC<SignalRailProps> = ({
  width = 240,
  height = 10,
  activeCount = 12,
  mode = "mixed",
  pulse = true,
  style,
}) => {
  const frame = useCurrentFrame();
  const clampedActive = Math.max(0, Math.min(12, activeCount));
  const gap = Math.max(3, Math.round(width * 0.015));
  const usableWidth = Math.max(12, width - gap * (SIGNAL_PATTERN.length - 1));
  const beat = pulse ? beatPulse(frame, 6.0) : 0;

  const resolveBlockStyle = (
    index: number,
    isActive: boolean,
    fillFraction: number
  ): { bg: string; glow: string; opacity: number } => {
    if (!isActive) {
      return {
        bg: "rgba(102, 126, 136, 0.24)",
        glow: "none",
        opacity: 0.55,
      };
    }

    const shimmer = pulse
      ? 0.84 + 0.16 * (0.5 + 0.5 * Math.sin(frame * 0.14 - index * 0.55)) + beat * 0.18
      : 1;
    const opacity = clamp01(shimmer * fillFraction);

    if (mode === "mint") {
      return {
        bg: COLORS.mint,
        glow: `0 0 12px rgba(138, 215, 176, ${(0.55 * opacity).toFixed(2)})`,
        opacity,
      };
    }

    if (mode === "gold") {
      const peak = index % 4 === 0 || index === 3;
      return {
        bg: peak ? COLORS.goldBright : COLORS.gold,
        glow: `0 0 12px rgba(245, 183, 73, ${(0.55 * opacity).toFixed(2)})`,
        opacity,
      };
    }

    if (mode === "cyan") {
      const bright = index % 4 === 0 || index === 7;
      return {
        bg: bright ? COLORS.cyanBright : COLORS.cyan,
        glow: `0 0 12px rgba(100, 211, 220, ${(0.58 * opacity).toFixed(2)})`,
        opacity,
      };
    }

    // Authentic "mixed" VidStoreXSignalRail palette
    if (index === 3 || index === 10) {
      return {
        bg: COLORS.mint,
        glow: `0 0 12px rgba(138, 215, 176, ${(0.58 * opacity).toFixed(2)})`,
        opacity,
      };
    }
    if (index % 4 === 0 || index === 7) {
      return {
        bg: COLORS.cyan,
        glow: `0 0 14px rgba(100, 211, 220, ${(0.62 * opacity).toFixed(2)})`,
        opacity,
      };
    }
    return {
      bg: index === 1 || index === 9 ? COLORS.goldSoft : COLORS.glassBorderStrong,
      glow:
        index === 1 || index === 9
          ? `0 0 10px rgba(245, 183, 73, ${(0.32 * opacity).toFixed(2)})`
          : `0 0 8px rgba(100, 211, 220, ${(0.22 * opacity).toFixed(2)})`,
      opacity,
    };
  };

  return (
    <div
      style={{
        display: "flex",
        alignItems: "center",
        width,
        height,
        gap,
        ...style,
      }}
    >
      {SIGNAL_PATTERN.map((units, index) => {
        const blockWidth = (units / TOTAL_UNITS) * usableWidth;
        const fillFraction = clamp01(clampedActive - index);
        const isActive = fillFraction > 0.01;
        const { bg, glow, opacity } = resolveBlockStyle(
          index,
          isActive,
          fillFraction
        );

        return (
          <div
            key={index}
            style={{
              width: blockWidth,
              height: Math.max(3, height - 2),
              borderRadius: Math.max(2, Math.round(height * 0.28)),
              backgroundColor: bg,
              opacity,
              boxShadow: glow,
            }}
          />
        );
      })}
    </div>
  );
};
