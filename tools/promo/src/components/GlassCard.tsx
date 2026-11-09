import React from "react";
import { COLORS } from "../theme";

export interface GlassCardProps {
  children: React.ReactNode;
  style?: React.CSSProperties;
  accent?: "cyan" | "gold" | "mint" | "coral" | "neutral";
  glow?: boolean;
  padding?: number | string;
  borderRadius?: number;
}

const ACCENT_MAP = {
  cyan: {
    border: COLORS.glassBorderCyan,
    glow: "rgba(100, 211, 220, 0.24)",
    specular: "rgba(168, 237, 241, 0.42)",
    tint: "rgba(100, 211, 220, 0.06)",
  },
  gold: {
    border: "rgba(245, 183, 73, 0.40)",
    glow: "rgba(245, 183, 73, 0.22)",
    specular: "rgba(255, 215, 130, 0.42)",
    tint: "rgba(245, 183, 73, 0.06)",
  },
  mint: {
    border: "rgba(138, 215, 176, 0.40)",
    glow: COLORS.mintGlow,
    specular: "rgba(138, 215, 176, 0.42)",
    tint: "rgba(138, 215, 176, 0.06)",
  },
  coral: {
    border: "rgba(240, 141, 146, 0.44)",
    glow: COLORS.coralGlow,
    specular: "rgba(240, 141, 146, 0.44)",
    tint: "rgba(240, 141, 146, 0.07)",
  },
  neutral: {
    border: COLORS.glassBorder,
    glow: "rgba(102, 126, 136, 0.16)",
    specular: COLORS.glassSpecularTop,
    tint: "rgba(225, 250, 255, 0.03)",
  },
} as const;

export const GlassCard: React.FC<GlassCardProps> = ({
  children,
  style,
  accent = "neutral",
  glow = false,
  padding = 24,
  borderRadius = 20,
}) => {
  const tokens = ACCENT_MAP[accent];

  return (
    <div
      style={{
        position: "relative",
        isolation: "isolate",
        overflow: "hidden",
        boxSizing: "border-box",
        padding,
        borderRadius,
        backgroundImage: `linear-gradient(155deg, rgba(16, 25, 29, 0.84) 0%, rgba(8, 14, 17, 0.88) 100%)`,
        backdropFilter: "blur(14px)",
        WebkitBackdropFilter: "blur(14px)",
        border: `1px solid ${tokens.border}`,
        boxShadow: glow
          ? `0 22px 58px rgba(0, 0, 0, 0.62), 0 0 34px ${tokens.glow}, inset 0 1px 0 rgba(234, 255, 255, 0.14), inset 0 -14px 28px rgba(0, 0, 0, 0.36)`
          : `0 20px 50px rgba(0, 0, 0, 0.54), inset 0 1px 0 rgba(234, 255, 255, 0.12), inset 0 -12px 24px rgba(0, 0, 0, 0.32)`,
        ...style,
      }}
    >
      {/* Diagonal obsidian glass sheen overlay */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          zIndex: -1,
          pointerEvents: "none",
          backgroundImage: `linear-gradient(128deg, ${COLORS.glassSheenStart} 0%, ${tokens.tint} 34%, rgba(0, 0, 0, 0) 64%)`,
        }}
      />

      {/* Specular top edge highlight */}
      <div
        style={{
          position: "absolute",
          top: 0,
          left: 14,
          right: 14,
          height: 1,
          zIndex: 2,
          pointerEvents: "none",
          backgroundImage: `linear-gradient(90deg, rgba(234, 255, 255, 0) 0%, ${tokens.specular} 28%, ${COLORS.glassSpecularTop} 50%, ${tokens.specular} 72%, rgba(234, 255, 255, 0) 100%)`,
        }}
      />

      {children}
    </div>
  );
};
