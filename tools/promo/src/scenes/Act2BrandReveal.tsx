import React from "react";
import {
  AbsoluteFill,
  Img,
  interpolate,
  spring,
  staticFile,
  useCurrentFrame,
  useVideoConfig,
} from "remotion";
import { GlassCard } from "../components/GlassCard";
import { SignalRail } from "../components/SignalRail";
import {
  ACTS,
  COLORS,
  FONTS,
  VERIFIED_DATA,
  beatPulse,
  clamp01,
} from "../theme";

export const Act2BrandReveal: React.FC = () => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();
  const beat = beatPulse(frame, 5.5);

  const logoReveal = spring({
    fps,
    frame,
    config: { damping: 14, stiffness: 145 },
  });

  const wordmarkReveal = spring({
    fps,
    frame: Math.max(0, frame - 14),
    config: { damping: 16, stiffness: 135 },
  });

  const railActive = interpolate(frame, [20, 48], [0, 12], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  const defReveal = spring({
    fps,
    frame: Math.max(0, frame - 34),
    config: { damping: 18, stiffness: 120 },
  });

  // Two deterministic diagonal sheen passes across the glass medallion
  const sheen1X = interpolate(frame, [18, 76], [-180, 340], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });
  const sheen2X = interpolate(frame, [138, 196], [-180, 340], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  const outerRot = frame * 0.36;
  const innerRot = -frame * 0.52;
  const subtleFloat = Math.sin(frame * 0.045) * 4;

  return (
    <AbsoluteFill
      style={{
        padding: "82px 100px",
        display: "flex",
        flexDirection: "column",
        alignItems: "center",
        justifyContent: "space-between",
      }}
    >
      {/* Dual radial volumetric aura (Relic Gold + Signal Cyan) */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          pointerEvents: "none",
          backgroundImage: [
            `radial-gradient(circle 540px at 50% 37%, rgba(245, 183, 73, ${(0.17 + beat * 0.04).toFixed(3)}) 0%, rgba(245, 183, 73, 0) 70%)`,
            `radial-gradient(circle 680px at 50% 62%, rgba(100, 211, 220, ${(0.12 + beat * 0.03).toFixed(3)}) 0%, rgba(100, 211, 220, 0) 72%)`,
          ].join(", "),
        }}
      />

      {/* Top Eyebrow + Version Badge */}
      <div
        style={{
          width: "100%",
          display: "flex",
          justifyContent: "space-between",
          alignItems: "center",
          opacity: clamp01(logoReveal),
        }}
      >
        <div
          style={{
            fontFamily: FONTS.mono,
            fontSize: 15,
            fontWeight: 600,
            letterSpacing: "0.22em",
            color: COLORS.cyan,
          }}
        >
          {ACTS.brand.label}
        </div>
        <div
          style={{
            padding: "6px 14px",
            borderRadius: 999,
            border: "1px solid rgba(245, 183, 73, 0.42)",
            backgroundColor: "rgba(245, 183, 73, 0.08)",
            fontFamily: FONTS.mono,
            fontSize: 14,
            fontWeight: 600,
            letterSpacing: "0.1em",
            color: COLORS.goldBright,
          }}
        >
          {VERIFIED_DATA.version}
        </div>
      </div>

      {/* Main Brand Centerpiece */}
      <div
        style={{
          display: "flex",
          flexDirection: "column",
          alignItems: "center",
          gap: 28,
        }}
      >
        {/* Medallion + Concentric Orbital HUD Rings */}
        <div
          style={{
            position: "relative",
            width: 340,
            height: 340,
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
            opacity: clamp01(logoReveal),
            transform: `translate3d(0, ${subtleFloat.toFixed(1)}px, 0) scale(${(0.76 + logoReveal * 0.24).toFixed(4)})`,
          }}
        >
          {/* Outer Rotating HUD Ring */}
          <svg
            width={340}
            height={340}
            viewBox="0 0 340 340"
            style={{
              position: "absolute",
              inset: 0,
              transform: `rotate(${outerRot.toFixed(2)}deg)`,
            }}
          >
            <circle
              cx={170}
              cy={170}
              r={160}
              fill="none"
              stroke="rgba(100, 211, 220, 0.28)"
              strokeWidth={1.5}
              strokeDasharray="18 10 4 10"
            />
            <circle cx={170} cy={10} r={4.5} fill={COLORS.cyanBright} />
            <circle cx={170} cy={330} r={3.5} fill={COLORS.gold} />
          </svg>

          {/* Inner Counter-Rotating HUD Ring */}
          <svg
            width={292}
            height={292}
            viewBox="0 0 292 292"
            style={{
              position: "absolute",
              transform: `rotate(${innerRot.toFixed(2)}deg)`,
            }}
          >
            <circle
              cx={146}
              cy={146}
              r={138}
              fill="none"
              stroke="rgba(245, 183, 73, 0.34)"
              strokeWidth={1.25}
              strokeDasharray="42 16 12 16"
            />
            <circle cx={284} cy={146} r={3.5} fill={COLORS.goldBright} />
          </svg>

          {/* Rounded Obsidian Glass Medallion */}
          <div
            style={{
              position: "relative",
              width: 224,
              height: 224,
              borderRadius: 46,
              overflow: "hidden",
              backgroundColor: "#131416",
              border: "1.5px solid rgba(245, 183, 73, 0.48)",
              boxShadow: `0 26px 70px rgba(0, 0, 0, 0.78), 0 0 ${(44 + beat * 16).toFixed(1)}px rgba(245, 183, 73, 0.26), inset 0 1px 0 rgba(255, 215, 130, 0.36)`,
            }}
          >
            <Img
              src={staticFile("assets/reliquary-logo.png")}
              style={{
                width: "100%",
                height: "100%",
                objectFit: "cover",
                transform: "scale(1.04)",
              }}
            />

            {/* Soft edge vignette so logo seamlessly fuses into obsidian frame */}
            <div
              style={{
                position: "absolute",
                inset: 0,
                pointerEvents: "none",
                boxShadow: "inset 0 0 24px rgba(3, 7, 8, 0.78)",
              }}
            />

            {/* Specular Light Sheen Sweeps */}
            {[sheen1X, sheen2X].map((sx, idx) => (
              <div
                key={idx}
                style={{
                  position: "absolute",
                  top: "-30%",
                  bottom: "-30%",
                  left: sx,
                  width: 96,
                  transform: "skewX(-24deg)",
                  pointerEvents: "none",
                  backgroundImage:
                    "linear-gradient(90deg, rgba(255,255,255,0) 0%, rgba(234,255,255,0.28) 50%, rgba(255,255,255,0) 100%)",
                }}
              />
            ))}
          </div>
        </div>

        {/* Tracked Wordmark */}
        <div
          style={{
            display: "flex",
            flexDirection: "column",
            alignItems: "center",
            gap: 18,
            opacity: clamp01(wordmarkReveal),
            transform: `translate3d(0, ${((1 - wordmarkReveal) * 24).toFixed(1)}px, 0)`,
          }}
        >
          <h1
            style={{
              margin: 0,
              fontFamily: FONTS.display,
              fontSize: 72,
              fontWeight: 700,
              letterSpacing: "0.28em",
              paddingLeft: "0.28em",
              lineHeight: 1.05,
              color: COLORS.textPrimary,
              textShadow:
                "0 0 28px rgba(100, 211, 220, 0.25), 0 0 42px rgba(245, 183, 73, 0.16), 0 8px 30px rgba(0, 0, 0, 0.9)",
            }}
          >
            RELIQUARY
          </h1>

          <SignalRail
            width={340}
            height={10}
            activeCount={railActive}
            mode="mixed"
            pulse
          />
        </div>

        {/* Turkish Definition */}
        <p
          style={{
            margin: 0,
            marginTop: 6,
            fontFamily: FONTS.sans,
            fontSize: 28,
            fontWeight: 400,
            letterSpacing: "0.01em",
            color: COLORS.textSecondary,
            textAlign: "center",
            opacity: clamp01(defReveal),
            transform: `translate3d(0, ${((1 - defReveal) * 18).toFixed(1)}px, 0)`,
          }}
        >
          <span style={{ color: COLORS.goldBright }}>“</span>
          {VERIFIED_DATA.definitionTr}
          <span style={{ color: COLORS.goldBright }}>”</span>
        </p>
      </div>

      {/* 5 Staggered Obsidian Glass Feature Pills */}
      <div
        style={{
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
          gap: 18,
          marginBottom: 8,
        }}
      >
        {VERIFIED_DATA.stackPills.map((pill, idx) => {
          const pillSpring = spring({
            fps,
            frame: Math.max(0, frame - (54 + idx * 11)),
            config: { damping: 15, stiffness: 180 },
          });
          const isGold = idx % 2 === 1;
          return (
            <div
              key={pill}
              style={{
                opacity: clamp01(pillSpring),
                transform: `translate3d(0, ${((1 - pillSpring) * 20).toFixed(1)}px, 0)`,
              }}
            >
              <GlassCard
                accent={isGold ? "gold" : "cyan"}
                padding="12px 22px"
                borderRadius={999}
                style={{
                  display: "flex",
                  alignItems: "center",
                  gap: 10,
                }}
              >
                <div
                  style={{
                    width: 8,
                    height: 8,
                    borderRadius: "50%",
                    backgroundColor: isGold ? COLORS.goldBright : COLORS.cyanBright,
                    boxShadow: `0 0 10px ${isGold ? COLORS.gold : COLORS.cyan}`,
                  }}
                />
                <span
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 16,
                    fontWeight: 600,
                    letterSpacing: "0.04em",
                    color: COLORS.textPrimary,
                  }}
                >
                  {pill}
                </span>
              </GlassCard>
            </div>
          );
        })}
      </div>
    </AbsoluteFill>
  );
};
