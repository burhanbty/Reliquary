import React from "react";
import {
  AbsoluteFill,
  Easing,
  Img,
  interpolate,
  spring,
  staticFile,
  useCurrentFrame,
  useVideoConfig,
} from "remotion";
import { GlassCard } from "../components/GlassCard";
import { SignalRail } from "../components/SignalRail";
import { COLORS, FONTS, VERIFIED_DATA, beatPulse } from "../theme";

export const Act8Finale: React.FC = () => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();

  // Entrance animations staggered cleanly across the first 75 frames
  const emblemSpring = spring({
    frame,
    fps,
    config: { damping: 16, stiffness: 105 },
  });

  const wordmarkSpring = spring({
    frame: Math.max(0, frame - 14),
    fps,
    config: { damping: 17, stiffness: 115 },
  });

  const railSpring = spring({
    frame: Math.max(0, frame - 24),
    fps,
    config: { damping: 18, stiffness: 120 },
  });

  const taglineSpring = spring({
    frame: Math.max(0, frame - 34),
    fps,
    config: { damping: 18, stiffness: 115 },
  });

  const ctaSpring = spring({
    frame: Math.max(0, frame - 48),
    fps,
    config: { damping: 16, stiffness: 120 },
  });

  const signatureOpacity = interpolate(frame, [66, 94], [0, 1], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  // Incoming flash bridge from Act 7 convergence cut
  const entryFlashOpacity = interpolate(frame, [0, 18], [0.42, 0], {
    easing: Easing.out(Easing.quad),
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  // Deterministic orbital ring rotation & logo float
  const outerRingAngle = frame * 0.22;
  const innerRingAngle = -frame * 0.34;
  const floatY = Math.sin(frame * 0.045) * 5;
  const pulse = beatPulse(frame, 6.5);

  // Specular sweep across CTA pill
  const sweepX = interpolate(frame, [78, 198], [-120, 220], {
    easing: Easing.inOut(Easing.cubic),
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  // Smooth cinema vignette fade-out to pure #000000 over frames 235..270 (39.4s..40.0s)
  const fadeOut = interpolate(frame, [235, 269], [0, 1], {
    easing: Easing.inOut(Easing.quad),
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  const vignetteSpread = interpolate(frame, [230, 269], [68, 22], {
    easing: Easing.inOut(Easing.quad),
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  return (
    <AbsoluteFill
      style={{
        backgroundColor: COLORS.voidBlack,
        overflow: "hidden",
      }}
    >
      {/* Warm Relic Gold + Signal Cyan radial ambient glow */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          background: `radial-gradient(circle at 50% 34%, rgba(245, 183, 73, ${0.14 + pulse * 0.03}) 0%, rgba(100, 211, 220, 0.11) 28%, rgba(3, 7, 8, 0.94) 64%, #000000 100%)`,
          pointerEvents: "none",
        }}
      />

      {/* Safe margin container (>= 80px from edges) */}
      <div
        style={{
          position: "absolute",
          inset: "80px 96px",
          display: "flex",
          flexDirection: "column",
          alignItems: "center",
          justifyContent: "center",
        }}
      >
        {/* Emblem + Concentric Orbital Arc Rings */}
        <div
          style={{
            position: "relative",
            width: 288,
            height: 288,
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
            marginBottom: 24,
            opacity: interpolate(emblemSpring, [0, 0.45], [0, 1], {
              extrapolateRight: "clamp",
            }),
            transform: `translateY(${floatY}px) scale(${interpolate(emblemSpring, [0, 1], [0.82, 1])})`,
          }}
        >
          {/* Warm gold + cyan aura behind logo */}
          <div
            style={{
              position: "absolute",
              width: 240,
              height: 240,
              borderRadius: "50%",
              background:
                "radial-gradient(circle, rgba(245, 183, 73, 0.26) 0%, rgba(100, 211, 220, 0.16) 48%, rgba(0,0,0,0) 74%)",
              pointerEvents: "none",
            }}
          />

          {/* Outer Relic Gold orbital arc ring */}
          <svg
            width={288}
            height={288}
            viewBox="0 0 288 288"
            style={{
              position: "absolute",
              transform: `rotate(${outerRingAngle}deg)`,
            }}
          >
            <circle
              cx={144}
              cy={144}
              r={136}
              fill="none"
              stroke={COLORS.gold}
              strokeOpacity={0.28}
              strokeWidth={1.5}
              strokeDasharray="68 24 18 24"
            />
            <circle
              cx={144}
              cy={8}
              r={4}
              fill={COLORS.goldBright}
            />
            <circle
              cx={144}
              cy={280}
              r={3}
              fill={COLORS.gold}
              fillOpacity={0.8}
            />
          </svg>

          {/* Inner Signal Cyan orbital arc ring */}
          <svg
            width={244}
            height={244}
            viewBox="0 0 244 244"
            style={{
              position: "absolute",
              transform: `rotate(${innerRingAngle}deg)`,
            }}
          >
            <circle
              cx={122}
              cy={122}
              r={114}
              fill="none"
              stroke={COLORS.cyan}
              strokeOpacity={0.42}
              strokeWidth={1.8}
              strokeDasharray="96 34 22 34"
            />
            <circle
              cx={236}
              cy={122}
              r={3.5}
              fill={COLORS.cyanBright}
            />
          </svg>

          {/* Specular obsidian medallion ring + official logo */}
          <div
            style={{
              width: 178,
              height: 178,
              borderRadius: "50%",
              background:
                "radial-gradient(circle at 35% 30%, rgba(25, 43, 49, 0.92) 0%, rgba(3, 7, 8, 0.96) 75%)",
              border: "1.5px solid rgba(245, 183, 73, 0.36)",
              boxShadow:
                "0 18px 50px rgba(0, 0, 0, 0.72), inset 0 1px 0 rgba(234, 255, 255, 0.22)",
              display: "flex",
              alignItems: "center",
              justifyContent: "center",
              padding: 22,
            }}
          >
            <Img
              src={staticFile("assets/reliquary-logo.png")}
              style={{
                width: "100%",
                height: "100%",
                objectFit: "contain",
              }}
            />
          </div>
        </div>

        {/* Bold tracked wordmark */}
        <div
          style={{
            fontFamily: FONTS.display,
            fontSize: 88,
            fontWeight: 800,
            letterSpacing: "0.28em",
            marginRight: "-0.28em",
            lineHeight: 1.05,
            color: COLORS.textPrimary,
            textShadow:
              "0 0 36px rgba(100, 211, 220, 0.24), 0 4px 24px rgba(0, 0, 0, 0.65)",
            marginBottom: 22,
            opacity: interpolate(wordmarkSpring, [0, 1], [0, 1]),
            transform: `translateY(${interpolate(wordmarkSpring, [0, 1], [22, 0])}px)`,
          }}
        >
          RELIQUARY
        </div>

        {/* Luminous SignalRail */}
        <div
          style={{
            marginBottom: 24,
            opacity: interpolate(railSpring, [0, 1], [0, 1]),
            transform: `scaleX(${interpolate(railSpring, [0, 1], [0.65, 1])})`,
          }}
        >
          <SignalRail
            width={340}
            height={10}
            mode="mixed"
            activeCount={12}
            pulse
          />
        </div>

        {/* Tagline */}
        <div
          style={{
            fontFamily: FONTS.sans,
            fontSize: 34,
            fontWeight: 500,
            color: COLORS.textSecondary,
            letterSpacing: "0.01em",
            marginBottom: 34,
            textAlign: "center",
            opacity: interpolate(taglineSpring, [0, 1], [0, 1]),
            transform: `translateY(${interpolate(taglineSpring, [0, 1], [18, 0])}px)`,
          }}
        >
          {VERIFIED_DATA.taglineTr}
        </div>

        {/* Glowing Obsidian Glass CTA Pill */}
        <div
          style={{
            marginBottom: 38,
            opacity: interpolate(ctaSpring, [0, 1], [0, 1]),
            transform: `translateY(${interpolate(ctaSpring, [0, 1], [20, 0])}px) scale(${interpolate(ctaSpring, [0, 1], [0.95, 1])})`,
          }}
        >
          <GlassCard
            accent="cyan"
            glow
            padding="16px 40px"
            borderRadius={999}
            style={{
              position: "relative",
              overflow: "hidden",
              borderColor: "rgba(100, 211, 220, 0.58)",
              boxShadow:
                "0 0 38px rgba(100, 211, 220, 0.24), inset 0 1px 0 rgba(234, 255, 255, 0.25)",
            }}
          >
            {/* Subtle specular sweep */}
            <div
              style={{
                position: "absolute",
                top: 0,
                bottom: 0,
                left: 0,
                width: "45%",
                transform: `translateX(${sweepX}%) skewX(-18deg)`,
                background:
                  "linear-gradient(90deg, rgba(168,237,241,0) 0%, rgba(168,237,241,0.20) 50%, rgba(168,237,241,0) 100%)",
                pointerEvents: "none",
              }}
            />

            <div
              style={{
                position: "relative",
                zIndex: 1,
                display: "flex",
                alignItems: "center",
                gap: 16,
              }}
            >
              {/* Crisp GitHub mark */}
              <svg width={28} height={28} viewBox="0 0 24 24" fill="none">
                <path
                  fill={COLORS.cyanBright}
                  fillRule="evenodd"
                  clipRule="evenodd"
                  d="M12 2C6.477 2 2 6.484 2 12.017c0 4.425 2.865 8.18 6.839 9.504.5.092.682-.217.682-.483 0-.237-.008-.868-.013-1.703-2.782.605-3.369-1.343-3.369-1.343-.454-1.158-1.11-1.466-1.11-1.466-.908-.62.069-.608.069-.608 1.003.07 1.53 1.032 1.53 1.032.892 1.53 2.341 1.088 2.91.832.092-.647.35-1.088.636-1.338-2.22-.253-4.555-1.113-4.555-4.951 0-1.093.39-1.988 1.029-2.688-.103-.253-.446-1.272.098-2.65 0 0 .84-.27 2.75 1.026A9.564 9.564 0 0112 6.844c.85.004 1.705.115 2.504.337 1.909-1.296 2.747-1.027 2.747-1.027.546 1.379.202 2.398.1 2.651.64.7 1.028 1.595 1.028 2.688 0 3.848-2.339 4.695-4.566 4.943.359.309.678.92.678 1.855 0 1.338-.012 2.419-.012 2.747 0 .268.18.58.688.482A10.019 10.019 0 0022 12.017C22 6.484 17.522 2 12 2z"
                />
              </svg>
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 30,
                  fontWeight: 700,
                  color: COLORS.textPrimary,
                  letterSpacing: "0.02em",
                }}
              >
                {VERIFIED_DATA.repoUrl}
              </span>
            </div>
          </GlassCard>
        </div>

        {/* Subtle bottom signature */}
        <div
          style={{
            opacity: signatureOpacity,
            fontFamily: FONTS.mono,
            fontSize: 19,
            fontWeight: 500,
            color: COLORS.textMuted,
            letterSpacing: "0.04em",
            textAlign: "center",
          }}
        >
          {`${VERIFIED_DATA.author} · ${VERIFIED_DATA.version} · ${VERIFIED_DATA.license}`}
        </div>
      </div>

      {/* Entry cyan-white flash decay */}
      {entryFlashOpacity > 0.005 && (
        <div
          style={{
            position: "absolute",
            inset: 0,
            backgroundColor: COLORS.cyanBright,
            opacity: entryFlashOpacity,
            pointerEvents: "none",
          }}
        />
      )}

      {/* Cinema vignette + fade to pure #000000 (frames 235..270) */}
      {fadeOut > 0.002 && (
        <>
          <div
            style={{
              position: "absolute",
              inset: 0,
              background: `radial-gradient(circle at 50% 48%, rgba(0,0,0,0) ${vignetteSpread - 28}%, rgba(0,0,0,0.92) ${vignetteSpread}%, #000000 100%)`,
              opacity: Math.min(1, fadeOut * 1.4),
              pointerEvents: "none",
            }}
          />
          <div
            style={{
              position: "absolute",
              inset: 0,
              backgroundColor: COLORS.voidBlack,
              opacity: fadeOut,
              pointerEvents: "none",
            }}
          />
        </>
      )}
    </AbsoluteFill>
  );
};

export default Act8Finale;
