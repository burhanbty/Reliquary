import React from "react";
import {
  AbsoluteFill,
  Easing,
  interpolate,
  spring,
  useCurrentFrame,
  useVideoConfig,
} from "remotion";
import { GlassCard } from "../components/GlassCard";
import { SignalRail } from "../components/SignalRail";
import { COLORS, FONTS, beatPulse } from "../theme";

interface BeatSpec {
  index: string;
  title: string;
  subtitle: string;
  accentHex: string;
  rimHex: string;
  cardAccent: "cyan" | "gold" | "mint" | "neutral";
  railMode: "cyan" | "gold" | "mint" | "mixed";
  iconKind: "lock" | "shield" | "check" | "opensource";
}

const BEATS: ReadonlyArray<BeatSpec> = [
  {
    index: "01",
    title: "ŞİFRELİ",
    subtitle: "XChaCha20-Poly1305 · Argon2id",
    accentHex: COLORS.cyan,
    rimHex: COLORS.cyan,
    cardAccent: "cyan",
    railMode: "cyan",
    iconKind: "lock",
  },
  {
    index: "02",
    title: "DAYANIKLI",
    subtitle: "Wirehair FEC · %5 Onarım Verisi",
    accentHex: COLORS.gold,
    rimHex: COLORS.gold,
    cardAccent: "gold",
    railMode: "gold",
    iconKind: "shield",
  },
  {
    index: "03",
    title: "DOĞRULANMIŞ",
    subtitle: "Atomik Yazım · Tam Dosya SHA-256",
    accentHex: COLORS.mint,
    rimHex: COLORS.mint,
    cardAccent: "mint",
    railMode: "mint",
    iconKind: "check",
  },
  {
    index: "04",
    title: "AÇIK KAYNAK",
    subtitle: "GPL-3.0 · Windows x64 Kurulum & Portable",
    accentHex: COLORS.cyanBright,
    rimHex: COLORS.textPrimary,
    cardAccent: "cyan",
    railMode: "mixed",
    iconKind: "opensource",
  },
];

const BeatVectorIcon: React.FC<{
  kind: BeatSpec["iconKind"];
  color: string;
}> = ({ kind, color }) => {
  return (
    <div
      style={{
        width: 76,
        height: 76,
        borderRadius: 18,
        backgroundColor: "rgba(3, 7, 8, 0.72)",
        border: `1.5px solid ${color}66`,
        boxShadow: `0 0 28px ${color}33`,
        display: "flex",
        alignItems: "center",
        justifyContent: "center",
      }}
    >
      {kind === "lock" && (
        <svg width={40} height={40} viewBox="0 0 40 40" fill="none">
          <rect
            x={8}
            y={17}
            width={24}
            height={17}
            rx={4}
            stroke={color}
            strokeWidth={2.5}
          />
          <path
            d="M13 17V12.5C13 8.6 16.1 5.5 20 5.5C23.9 5.5 27 8.6 27 12.5V17"
            stroke={color}
            strokeWidth={2.5}
            strokeLinecap="round"
          />
          <circle cx={20} cy={24.5} r={2.4} fill={color} />
          <path
            d="M20 26.8V30"
            stroke={color}
            strokeWidth={2.4}
            strokeLinecap="round"
          />
        </svg>
      )}

      {kind === "shield" && (
        <svg width={40} height={40} viewBox="0 0 40 40" fill="none">
          <path
            d="M20 4.5L33 9.8V19.6C33 28.4 27.4 34.8 20 37C12.6 34.8 7 28.4 7 19.6V9.8L20 4.5Z"
            stroke={color}
            strokeWidth={2.5}
            strokeLinejoin="round"
          />
          <rect x={14.5} y={14.5} width={4.8} height={4.8} rx={1} fill={color} />
          <rect
            x={20.7}
            y={14.5}
            width={4.8}
            height={4.8}
            rx={1}
            fill={color}
            fillOpacity={0.5}
          />
          <rect
            x={14.5}
            y={20.7}
            width={4.8}
            height={4.8}
            rx={1}
            fill={color}
            fillOpacity={0.5}
          />
          <rect x={20.7} y={20.7} width={4.8} height={4.8} rx={1} fill={color} />
        </svg>
      )}

      {kind === "check" && (
        <svg width={40} height={40} viewBox="0 0 40 40" fill="none">
          <circle
            cx={20}
            cy={20}
            r={14.5}
            stroke={color}
            strokeWidth={2.5}
          />
          <path
            d="M13 20.4L17.8 25.2L27.5 14.8"
            stroke={color}
            strokeWidth={3}
            strokeLinecap="round"
            strokeLinejoin="round"
          />
        </svg>
      )}

      {kind === "opensource" && (
        <svg width={40} height={40} viewBox="0 0 40 40" fill="none">
          <path
            d="M14.5 13L7.5 20L14.5 27"
            stroke={color}
            strokeWidth={2.6}
            strokeLinecap="round"
            strokeLinejoin="round"
          />
          <path
            d="M25.5 13L32.5 20L25.5 27"
            stroke={color}
            strokeWidth={2.6}
            strokeLinecap="round"
            strokeLinejoin="round"
          />
          <path
            d="M22.2 10.5L17.8 29.5"
            stroke={COLORS.gold}
            strokeWidth={2.4}
            strokeLinecap="round"
          />
        </svg>
      )}
    </div>
  );
};

export const Act7ClimaxMontage: React.FC = () => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();

  const beatIdx = frame < 30 ? 0 : frame < 60 ? 1 : frame < 90 ? 2 : 3;
  const beatStart = beatIdx * 30;
  const beatFrame = frame - beatStart;
  const beat = BEATS[beatIdx];

  const slam = spring({
    frame: beatFrame,
    fps,
    config: { damping: 13, stiffness: 280, mass: 0.65 },
  });

  // Kinetic scale slam (1.09 -> 1.0) with instant punch visibility at beat start
  const slamScale = interpolate(slam, [0, 1], [1.09, 1.0]);
  const impactY = interpolate(slam, [0, 1], [10, 0]);
  const beatOpacity = interpolate(beatFrame, [0, 2], [0.92, 1], {
    extrapolateRight: "clamp",
  });

  const pulse = beatPulse(beatFrame, 5.5, 30);

  const watermarkScale = interpolate(beatFrame, [0, beatIdx === 3 ? 60 : 30], [1.08, 0.98], {
    extrapolateRight: "clamp",
  });

  // Beat 4 (90..150) converging radial light acceleration into frame 150 cut
  const convergeProgress =
    beatIdx === 3
      ? interpolate(frame, [104, 150], [0, 1], {
          easing: Easing.in(Easing.cubic),
          extrapolateLeft: "clamp",
          extrapolateRight: "clamp",
        })
      : 0;

  const convergeZoom = interpolate(convergeProgress, [0, 1], [1, 1.08]);
  const cutFlashOpacity =
    beatIdx === 3
      ? interpolate(frame, [138, 150], [0, 0.52], {
          easing: Easing.in(Easing.quad),
          extrapolateLeft: "clamp",
          extrapolateRight: "clamp",
        })
      : 0;

  return (
    <AbsoluteFill
      style={{
        backgroundColor: COLORS.voidBlack,
        overflow: "hidden",
      }}
    >
      {/* Beat rim & atmospheric radial glow */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          background: `radial-gradient(circle at 50% 50%, ${beat.accentHex}1A 0%, rgba(0,0,0,0) 54%)`,
          boxShadow: `inset 0 0 ${110 + pulse * 45}px ${beat.rimHex}38`,
          pointerEvents: "none",
        }}
      />

      {/* Crisp kinetic rim border */}
      <div
        style={{
          position: "absolute",
          inset: 28,
          borderRadius: 24,
          border: `1.5px solid ${beat.rimHex}`,
          opacity: 0.16 + pulse * 0.34,
          pointerEvents: "none",
        }}
      />

      {/* Giant Background Beat Watermark (01..04) */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
          pointerEvents: "none",
          transform: `scale(${watermarkScale})`,
        }}
      >
        <span
          style={{
            fontFamily: FONTS.display,
            fontSize: 460,
            fontWeight: 800,
            letterSpacing: "-0.04em",
            color: beat.accentHex,
            opacity: 0.065 + pulse * 0.03,
            lineHeight: 1,
            userSelect: "none",
          }}
        >
          {beat.index}
        </span>
      </div>

      {/* Beat 4 converging radial light beams */}
      {beatIdx === 3 && convergeProgress > 0.01 && (
        <div
          style={{
            position: "absolute",
            inset: 0,
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
            pointerEvents: "none",
          }}
        >
          {Array.from({ length: 16 }).map((_, rayIdx) => {
            const angle = (rayIdx * 360) / 16;
            const travelDist = interpolate(convergeProgress, [0, 1], [680, 70]);
            const rayLen = interpolate(convergeProgress, [0, 1], [90, 320]);
            return (
              <div
                key={rayIdx}
                style={{
                  position: "absolute",
                  width: rayLen,
                  height: 3,
                  borderRadius: 99,
                  background: `linear-gradient(90deg, rgba(168, 237, 241, 0) 0%, ${
                    rayIdx % 2 === 0 ? COLORS.cyanBright : "#FFFFFF"
                  } 100%)`,
                  opacity: interpolate(convergeProgress, [0, 0.2, 1], [0, 0.55, 0.95]),
                  transform: `rotate(${angle}deg) translateX(${travelDist}px)`,
                }}
              />
            );
          })}
          {/* Central convergence bloom */}
          <div
            style={{
              width: interpolate(convergeProgress, [0, 1], [120, 760]),
              height: interpolate(convergeProgress, [0, 1], [120, 760]),
              borderRadius: "50%",
              background:
                "radial-gradient(circle, rgba(230, 250, 255, 0.42) 0%, rgba(100, 211, 220, 0.14) 45%, rgba(0, 0, 0, 0) 72%)",
              opacity: convergeProgress,
            }}
          />
        </div>
      )}

      {/* Main Kinetic Card inside >= 80px safe margin */}
      <div
        style={{
          position: "absolute",
          inset: "80px 96px",
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
          opacity: beatOpacity,
          transform: `translateY(${impactY}px) scale(${slamScale * convergeZoom})`,
        }}
      >
        <GlassCard
          accent={beat.cardAccent}
          glow
          padding="56px 86px"
          borderRadius={30}
          style={{
            minWidth: 1120,
            maxWidth: 1580,
            display: "flex",
            flexDirection: "column",
            alignItems: "center",
            gap: 28,
            boxShadow: `0 28px 90px rgba(0, 0, 0, 0.78), 0 0 ${48 + pulse * 24}px ${beat.accentHex}2A`,
          }}
        >
          {/* Top badge bar: Beat counter + SVG Vector Icon + SignalRail */}
          <div
            style={{
              width: "100%",
              display: "flex",
              alignItems: "center",
              justifyContent: "space-between",
              gap: 32,
            }}
          >
            <div
              style={{
                display: "flex",
                alignItems: "center",
                gap: 14,
                padding: "8px 18px",
                borderRadius: 999,
                backgroundColor: "rgba(3, 7, 8, 0.72)",
                border: `1px solid ${beat.accentHex}55`,
              }}
            >
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 18,
                  fontWeight: 800,
                  color: beat.accentHex,
                  letterSpacing: "0.14em",
                }}
              >
                {beat.index} / 04
              </span>
            </div>

            <BeatVectorIcon kind={beat.iconKind} color={beat.accentHex} />

            <SignalRail
              width={160}
              height={8}
              mode={beat.railMode}
              activeCount={12}
              pulse
            />
          </div>

          {/* Giant Kinetic Headline */}
          <div
            style={{
              fontFamily: FONTS.display,
              fontSize: 130,
              fontWeight: 800,
              letterSpacing: "-0.025em",
              lineHeight: 1.0,
              color:
                beatIdx === 3 ? "#FFFFFF" : COLORS.textPrimary,
              textAlign: "center",
              whiteSpace: "nowrap",
              textShadow: `0 0 42px ${beat.accentHex}44`,
            }}
          >
            {beat.title}
          </div>

          {/* Sublabel Pill */}
          <div
            style={{
              padding: "14px 32px",
              borderRadius: 999,
              backgroundColor: "rgba(3, 7, 8, 0.78)",
              border: `1.5px solid ${beat.accentHex}66`,
              fontFamily: FONTS.mono,
              fontSize: 27,
              fontWeight: 700,
              color: beat.accentHex,
              letterSpacing: "0.04em",
              whiteSpace: "nowrap",
            }}
          >
            {beat.subtitle}
          </div>
        </GlassCard>
      </div>

      {/* Convergence cut flash into Act 8 */}
      {cutFlashOpacity > 0.005 && (
        <div
          style={{
            position: "absolute",
            inset: 0,
            backgroundColor: COLORS.cyanBright,
            opacity: cutFlashOpacity,
            pointerEvents: "none",
          }}
        />
      )}
    </AbsoluteFill>
  );
};

export default Act7ClimaxMontage;
