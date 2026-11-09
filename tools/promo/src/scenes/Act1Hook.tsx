import React, { useMemo } from "react";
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
import {
  ACTS,
  COLORS,
  FONTS,
  beatPulse,
  clamp01,
  seededRandom,
} from "../theme";

interface ShatterShard {
  id: number;
  startX: number;
  startY: number;
  w: number;
  h: number;
  vx: number;
  vy: number;
  rotSpeed: number;
  delay: number;
  isGold: boolean;
}

export const Act1Hook: React.FC = () => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();
  const beat = beatPulse(frame, 6.0);

  // Phase timings (local 0..299):
  // 0-18: SignalRail ignition
  // 18-108: "DEPOLAMA DOLDU." + 99.9% FULL meter
  // 108-192: Shatter + "PEKİ YA VİDEOLAR..."
  // 192-300: "...DOSYALARINI TAŞISAYDI?" + 3D wireframe 1920x1080 frame + zoom punch 282-300

  const railIgnition = interpolate(frame, [0, 16], [0, 12], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });
  const eyebrowOpacity = interpolate(frame, [2, 16], [0, 1], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  // Phase 1: DEPOLAMA DOLDU (18-108)
  const dolduSpring = spring({
    fps,
    frame: Math.max(0, frame - 18),
    config: { damping: 16, stiffness: 185 },
  });
  const phase1Exit = interpolate(frame, [104, 118], [1, 0], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });
  const phase1Opacity = clamp01(dolduSpring) * phase1Exit;

  const meterProgress = interpolate(frame, [20, 42], [78.4, 99.9], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
    easing: Easing.out(Easing.cubic),
  });
  const warningPulse = 0.55 + 0.45 * Math.sin(Math.max(0, frame - 20) * 0.42);
  const slamShake =
    frame >= 36 && frame <= 52
      ? Math.sin(frame * 2.1) * interpolate(frame, [36, 52], [4.5, 0])
      : 0;

  // Shatter fragments starting at frame 108
  const shards = useMemo<ShatterShard[]>(() => {
    const rand = seededRandom(1081);
    const items: ShatterShard[] = [];
    for (let i = 0; i < 46; i++) {
      items.push({
        id: i,
        startX: (rand() - 0.5) * 680,
        startY: (rand() - 0.5) * 76,
        w: 10 + rand() * 20,
        h: 6 + rand() * 14,
        vx: 5.5 + rand() * 15.5,
        vy: (rand() - 0.5) * 9.5,
        rotSpeed: (rand() - 0.5) * 10,
        delay: rand() * 7,
        isGold: rand() < 0.34,
      });
    }
    return items;
  }, []);

  // Phase 2: "PEKİ YA VİDEOLAR..." (108-192)
  const phase2Spring = spring({
    fps,
    frame: Math.max(0, frame - 114),
    config: { damping: 16, stiffness: 170 },
  });
  const phase2Lift = interpolate(frame, [188, 208], [0, -56], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
    easing: Easing.inOut(Easing.cubic),
  });
  const phase2Scale = interpolate(frame, [188, 208], [1, 0.78], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  // Phase 3: "...DOSYALARINI TAŞISAYDI?" + 3D wireframe frame (192-300)
  const phase3Spring = spring({
    fps,
    frame: Math.max(0, frame - 192),
    config: { damping: 14, stiffness: 190 },
  });

  const frameWireOpacity = interpolate(frame, [190, 212], [0, 1], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });
  const frameRotY = interpolate(frame, [190, 255], [-16, -4], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
    easing: Easing.out(Easing.cubic),
  });
  const frameRotX = interpolate(frame, [190, 255], [10, 2], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
    easing: Easing.out(Easing.cubic),
  });

  // Optical zoom-in punch during 282-300
  const zoomPunch = interpolate(frame, [282, 300], [1, 1.18], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
    easing: Easing.in(Easing.cubic),
  });

  const recFrameNum = String(Math.max(0, frame - 192) % 30).padStart(2, "0");

  return (
    <AbsoluteFill
      style={{
        padding: "88px 100px",
        display: "flex",
        flexDirection: "column",
        alignItems: "center",
        justifyContent: "flex-start",
        transform: `scale(${zoomPunch.toFixed(4)})`,
        transformOrigin: "50% 54%",
      }}
    >
      {/* Top SignalRail Ignition + Eyebrow */}
      <div
        style={{
          display: "flex",
          flexDirection: "column",
          alignItems: "center",
          gap: 14,
          marginTop: 8,
        }}
      >
        <SignalRail
          width={420}
          height={10}
          activeCount={railIgnition}
          mode="mixed"
          pulse
        />
        <div
          style={{
            opacity: eyebrowOpacity,
            fontFamily: FONTS.mono,
            fontSize: 15,
            fontWeight: 600,
            letterSpacing: "0.22em",
            color: COLORS.cyan,
          }}
        >
          {ACTS.hook.label}
        </div>
      </div>

      {/* Center Stage */}
      <div
        style={{
          position: "relative",
          flex: 1,
          width: "100%",
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
        }}
      >
        {/* Phase 1: DEPOLAMA DOLDU + 99.9% FULL Storage Meter */}
        {frame < 126 && (
          <div
            style={{
              position: "absolute",
              display: "flex",
              flexDirection: "column",
              alignItems: "center",
              gap: 36,
              opacity: phase1Opacity,
              transform: `translate3d(${slamShake.toFixed(1)}px, ${((1 - dolduSpring) * 32 - (1 - phase1Exit) * 36).toFixed(1)}px, 0) scale(${(0.92 + dolduSpring * 0.08).toFixed(4)})`,
            }}
          >
            <h1
              style={{
                margin: 0,
                fontFamily: FONTS.display,
                fontSize: 96,
                fontWeight: 700,
                letterSpacing: "-0.025em",
                lineHeight: 1.05,
                color: COLORS.textPrimary,
                textShadow: "0 12px 44px rgba(0, 0, 0, 0.85)",
              }}
            >
              DEPOLAMA{" "}
              <span
                style={{
                  color: COLORS.coral,
                  textShadow: `0 0 32px rgba(240, 141, 146, 0.48)`,
                }}
              >
                DOLDU.
              </span>
            </h1>

            <GlassCard
              accent="coral"
              glow
              padding="28px 34px"
              borderRadius={22}
              style={{ width: 780 }}
            >
              <div
                style={{
                  display: "flex",
                  alignItems: "center",
                  justifyContent: "space-between",
                  marginBottom: 18,
                }}
              >
                <div
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 16,
                    fontWeight: 600,
                    letterSpacing: "0.08em",
                    color: COLORS.textSecondary,
                  }}
                >
                  YEREL DİSK · NVMe ARŞİV
                </div>

                <div
                  style={{
                    display: "flex",
                    alignItems: "center",
                    gap: 10,
                    padding: "6px 14px",
                    borderRadius: 999,
                    backgroundColor: "rgba(240, 141, 146, 0.16)",
                    border: "1px solid rgba(240, 141, 146, 0.58)",
                    boxShadow: `0 0 ${(18 * warningPulse).toFixed(1)}px rgba(240, 141, 146, 0.45)`,
                  }}
                >
                  <div
                    style={{
                      width: 9,
                      height: 9,
                      borderRadius: "50%",
                      backgroundColor: COLORS.coral,
                      opacity: warningPulse,
                    }}
                  />
                  <span
                    style={{
                      fontFamily: FONTS.mono,
                      fontSize: 15,
                      fontWeight: 700,
                      letterSpacing: "0.08em",
                      color: COLORS.coral,
                    }}
                  >
                    {meterProgress.toFixed(1)}% FULL
                  </span>
                </div>
              </div>

              {/* Storage Bar Track */}
              <div
                style={{
                  position: "relative",
                  height: 30,
                  borderRadius: 10,
                  backgroundColor: "rgba(3, 7, 8, 0.9)",
                  border: "1px solid rgba(240, 141, 146, 0.35)",
                  overflow: "hidden",
                }}
              >
                <div
                  style={{
                    width: `${meterProgress.toFixed(2)}%`,
                    height: "100%",
                    borderRadius: 8,
                    backgroundImage: `linear-gradient(90deg, #D95F67 0%, ${COLORS.coral} 68%, #FFB4B8 100%)`,
                    boxShadow: "0 0 24px rgba(240, 141, 146, 0.55)",
                    position: "relative",
                  }}
                >
                  <div
                    style={{
                      position: "absolute",
                      inset: 0,
                      opacity: 0.24,
                      backgroundImage:
                        "repeating-linear-gradient(-45deg, rgba(0,0,0,0.45) 0px, rgba(0,0,0,0.45) 10px, transparent 10px, transparent 20px)",
                    }}
                  />
                </div>
              </div>

              <div
                style={{
                  display: "flex",
                  justifyContent: "space-between",
                  marginTop: 14,
                  fontFamily: FONTS.mono,
                  fontSize: 14,
                  color: COLORS.textMuted,
                }}
              >
                <span>1.999 TB / 2.000 TB KULLANILDI</span>
                <span style={{ color: COLORS.coral, fontWeight: 600 }}>
                  KRİTİK EŞİK · BOŞ ALAN: 0.00 GB
                </span>
              </div>
            </GlassCard>
          </div>
        )}

        {/* Deterministic Pixel Shatter Burst (108-192) */}
        {frame >= 106 && frame <= 195 && (
          <div
            style={{
              position: "absolute",
              inset: 0,
              pointerEvents: "none",
              display: "flex",
              alignItems: "center",
              justifyContent: "center",
            }}
          >
            {shards.map((s) => {
              const dt = Math.max(0, frame - 108 - s.delay);
              if (dt <= 0) return null;
              const swirl = Math.sin(dt * 0.12 + s.id) * 28;
              const x = s.startX + dt * s.vx + dt * dt * 0.14;
              const y = 78 + s.startY + dt * s.vy + swirl;
              const opacity = interpolate(dt, [0, 12, 66], [0.95, 0.9, 0], {
                extrapolateLeft: "clamp",
                extrapolateRight: "clamp",
              });
              const rot = dt * s.rotSpeed;
              const bg = s.isGold ? COLORS.gold : COLORS.cyan;

              return (
                <div
                  key={s.id}
                  style={{
                    position: "absolute",
                    width: s.w,
                    height: s.h,
                    borderRadius: 3,
                    backgroundColor: bg,
                    opacity,
                    boxShadow: `0 0 14px ${bg}`,
                    transform: `translate3d(${x.toFixed(1)}px, ${y.toFixed(1)}px, 0) rotate(${rot.toFixed(1)}deg)`,
                  }}
                />
              );
            })}
          </div>
        )}

        {/* 3D Perspective Wireframe Video Frame (190-300) */}
        {frame >= 188 && (
          <div
            style={{
              position: "absolute",
              width: 1220,
              height: 686,
              opacity: frameWireOpacity,
              transform: `perspective(1500px) rotateY(${frameRotY.toFixed(2)}deg) rotateX(${frameRotX.toFixed(2)}deg)`,
              borderRadius: 20,
              border: `1.5px solid rgba(100, 211, 220, 0.45)`,
              backgroundColor: "rgba(6, 12, 14, 0.62)",
              boxShadow: `0 28px 90px rgba(0, 0, 0, 0.72), 0 0 44px rgba(100, 211, 220, ${(0.14 + beat * 0.08).toFixed(3)}), inset 0 0 40px rgba(100, 211, 220, 0.08)`,
              overflow: "hidden",
            }}
          >
            {/* Subtle real encoded noise texture from real-frame.png */}
            <Img
              src={staticFile("assets/real-frame.png")}
              style={{
                position: "absolute",
                inset: 0,
                width: "100%",
                height: "100%",
                objectFit: "cover",
                imageRendering: "pixelated",
                opacity: 0.14 + beat * 0.1,
                filter: "contrast(1.15)",
              }}
            />

            {/* Radial readability mask so center headline pops */}
            <div
              style={{
                position: "absolute",
                inset: 0,
                backgroundImage:
                  "radial-gradient(ellipse 72% 62% at 50% 52%, rgba(3, 7, 8, 0.86) 0%, rgba(3, 7, 8, 0.48) 70%, rgba(3, 7, 8, 0.72) 100%)",
              }}
            />

            {/* Glowing corner wireframe brackets */}
            {[
              { top: 18, left: 18, bt: true, bl: true },
              { top: 18, right: 18, bt: true, br: true },
              { bottom: 18, left: 18, bb: true, bl: true },
              { bottom: 18, right: 18, bb: true, br: true },
            ].map((c, idx) => (
              <div
                key={idx}
                style={{
                  position: "absolute",
                  top: c.top,
                  bottom: c.bottom,
                  left: c.left,
                  right: c.right,
                  width: 34,
                  height: 34,
                  borderTop: c.bt ? `2.5px solid ${COLORS.cyan}` : "none",
                  borderBottom: c.bb ? `2.5px solid ${COLORS.cyan}` : "none",
                  borderLeft: c.bl ? `2.5px solid ${COLORS.cyan}` : "none",
                  borderRight: c.br ? `2.5px solid ${COLORS.cyan}` : "none",
                }}
              />
            ))}

            {/* Frame HUD Header */}
            <div
              style={{
                position: "absolute",
                top: 26,
                left: 68,
                right: 68,
                display: "flex",
                justifyContent: "space-between",
                alignItems: "center",
                fontFamily: FONTS.mono,
                fontSize: 15,
                fontWeight: 600,
                letterSpacing: "0.1em",
              }}
            >
              <span style={{ color: COLORS.cyanBright }}>
                1920×1080 · 30 FPS · VİDEO TAŞIYICI
              </span>
              <span style={{ color: COLORS.goldBright }}>
                00:00:04:{recFrameNum} · PİKSEL MATRİSİ
              </span>
            </div>
          </div>
        )}

        {/* Phase 2 & 3 Combined Typography Stack (absolute anchored so phase 3 never causes reflow jump) */}
        {frame >= 112 && (
          <div
            style={{
              position: "relative",
              zIndex: 4,
              width: "100%",
              height: 280,
              display: "flex",
              alignItems: "center",
              justifyContent: "center",
              textAlign: "center",
            }}
          >
            <div
              style={{
                position: "absolute",
                opacity: clamp01(phase2Spring),
                transform: `translate3d(0, ${((1 - phase2Spring) * 34 + phase2Lift).toFixed(1)}px, 0) scale(${phase2Scale.toFixed(4)})`,
              }}
            >
              <h2
                style={{
                  margin: 0,
                  fontFamily: FONTS.display,
                  fontSize: 82,
                  fontWeight: 700,
                  letterSpacing: "-0.02em",
                  lineHeight: 1.08,
                  color: COLORS.textPrimary,
                  textShadow: "0 10px 38px rgba(0, 0, 0, 0.9)",
                  whiteSpace: "nowrap",
                }}
              >
                PEKİ YA{" "}
                <span
                  style={{
                    color: COLORS.cyan,
                    textShadow: "0 0 30px rgba(100, 211, 220, 0.45)",
                  }}
                >
                  VİDEOLAR...
                </span>
              </h2>
            </div>

            {frame >= 190 && (
              <div
                style={{
                  position: "absolute",
                  opacity: clamp01(phase3Spring),
                  transform: `translate3d(0, ${((1 - phase3Spring) * 36 + 52).toFixed(1)}px, 0) scale(${(0.92 + phase3Spring * 0.08).toFixed(4)})`,
                }}
              >
                <h2
                  style={{
                    margin: 0,
                    fontFamily: FONTS.display,
                    fontSize: 76,
                    fontWeight: 700,
                    letterSpacing: "-0.02em",
                    lineHeight: 1.1,
                    color: COLORS.textPrimary,
                    textShadow: "0 12px 44px rgba(0, 0, 0, 0.95)",
                    whiteSpace: "nowrap",
                  }}
                >
                  ...DOSYALARINI{" "}
                  <span
                    style={{
                      color: COLORS.goldBright,
                      textShadow: "0 0 34px rgba(245, 183, 73, 0.48)",
                    }}
                  >
                    TAŞISAYDI?
                  </span>
                </h2>
              </div>
            )}
          </div>
        )}
      </div>
    </AbsoluteFill>
  );
};
