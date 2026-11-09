import React, { useMemo } from "react";
import {
  AbsoluteFill,
  Easing,
  interpolate,
  spring,
  useCurrentFrame,
  useVideoConfig,
} from "remotion";
import { GlassCard } from "../components/GlassCard";
import { PixelMatrixCanvas } from "../components/PixelMatrixCanvas";
import {
  COLORS,
  FONTS,
  VERIFIED_DATA,
  beatPulse,
  clamp01,
  seededRandom,
} from "../theme";

interface StreamParticle {
  id: number;
  offset: number;
  yAmp: number;
  speed: number;
  size: number;
  isGold: boolean;
}

const TELEMETRY_BADGES = [
  {
    title: "4×4 PİKSEL = 1 BİT",
    subtitle: `High Capacity · Config ${VERIFIED_DATA.configId}`,
    accent: "cyan" as const,
    color: COLORS.cyanBright,
  },
  {
    title: "WIREHAIR FEC · %5 ONARIM",
    subtitle: "Platform sıkıştırmasına karşı ileri hata düzeltme",
    accent: "gold" as const,
    color: COLORS.goldBright,
  },
  {
    title: "XCHACHA20-POLY1305",
    subtitle: "Kimlik doğrulamalı uçtan uca şifreleme",
    accent: "mint" as const,
    color: COLORS.mint,
  },
] as const;

export const Act3PixelEngine: React.FC = () => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();
  const beat = beatPulse(frame, 6.0);

  // Phase 1: 0..180 -> Encoding pipeline (Source File -> Prism -> 3D Canvas)
  // Phase 2: 180..360 -> Microscope zoom into 4x4 grid + "HER PİKSEL BİR VERİ."

  const headerSpring = spring({
    fps,
    frame,
    config: { damping: 18, stiffness: 150 },
  });

  const assemblyProgress = interpolate(frame, [14, 166], [0, 1], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
    easing: Easing.inOut(Easing.cubic),
  });

  const cameraShift = spring({
    fps,
    frame: Math.max(0, frame - 180),
    config: { damping: 18, stiffness: 115 },
  });

  const zoomPhase = interpolate(frame, [192, 308], [0, 1], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  const phase1Opacity = interpolate(frame, [176, 206], [1, 0], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });
  const phase1SlideX = interpolate(frame, [176, 206], [0, -80], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  const phase2Headline = spring({
    fps,
    frame: Math.max(0, frame - 190),
    config: { damping: 16, stiffness: 155 },
  });

  // Fixed high-res PixelMatrixCanvas wrapper smoothly transformed between Phase 1 and Phase 2
  const canvasScale = interpolate(cameraShift, [0, 1], [0.83, 1.0]);
  const canvasRotY = interpolate(cameraShift, [0, 1], [-12, -1.5]);
  const canvasRotX = interpolate(cameraShift, [0, 1], [3.5, 0.5]);
  const canvasTop = interpolate(cameraShift, [0, 1], [295, 246]);
  const canvasRight = interpolate(cameraShift, [0, 1], [86, 92]);

  const particles = useMemo<StreamParticle[]>(() => {
    const rand = seededRandom(3030);
    const items: StreamParticle[] = [];
    for (let i = 0; i < 28; i++) {
      items.push({
        id: i,
        offset: rand(),
        yAmp: (rand() - 0.5) * 90,
        speed: 0.018 + rand() * 0.012,
        size: 5 + rand() * 5,
        isGold: rand() < 0.45,
      });
    }
    return items;
  }, []);

  const prismRot = frame * 0.65;

  return (
    <AbsoluteFill
      style={{
        padding: "80px 96px",
        overflow: "hidden",
      }}
    >
      {/* Top Eyebrow + Config Header */}
      <div
        style={{
          display: "flex",
          justifyContent: "space-between",
          alignItems: "center",
          opacity: clamp01(headerSpring),
        }}
      >
        <div style={{ display: "flex", flexDirection: "column", gap: 8 }}>
          <div
            style={{
              fontFamily: FONTS.mono,
              fontSize: 15,
              fontWeight: 600,
              letterSpacing: "0.22em",
              color: COLORS.cyan,
            }}
          >
            03 // PİKSEL MATRİS MOTORU
          </div>
          <div
            style={{
              fontFamily: FONTS.display,
              fontSize: 32,
              fontWeight: 700,
              color: COLORS.textPrimary,
            }}
          >
            {frame < 185
              ? "Baytlardan Luminesans Bloklara Kodlama"
              : "4×4 Piksel Matrisi · Mikroskobik Çözünürlük"}
          </div>
        </div>

        <GlassCard
          accent="cyan"
          padding="10px 18px"
          borderRadius={999}
          style={{ display: "flex", alignItems: "center", gap: 10 }}
        >
          <div
            style={{
              width: 8,
              height: 8,
              borderRadius: "50%",
              backgroundColor: COLORS.cyanBright,
              boxShadow: `0 0 10px ${COLORS.cyan}`,
            }}
          />
          <span
            style={{
              fontFamily: FONTS.mono,
              fontSize: 14,
              fontWeight: 600,
              color: COLORS.textSecondary,
            }}
          >
            HIGH CAPACITY · CONFIG {VERIFIED_DATA.configId}
          </span>
        </GlassCard>
      </div>

      {/* Phase 1 Left & Center Pipeline (Source Card -> Particle Stream -> Prism) */}
      {frame < 214 && (
        <div
          style={{
            position: "absolute",
            inset: 0,
            opacity: phase1Opacity,
            transform: `translate3d(${phase1SlideX.toFixed(1)}px, 0, 0)`,
            pointerEvents: "none",
          }}
        >
          {/* Particle Stream Bridge */}
          {particles.map((pt) => {
            const t = (pt.offset + frame * pt.speed) % 1;
            const x = interpolate(t, [0, 1], [420, 1020]);
            const arch = Math.sin(t * Math.PI) * pt.yAmp;
            const y = 550 + arch;
            const alpha = Math.sin(t * Math.PI) * 0.92;
            const color = pt.isGold ? COLORS.goldBright : COLORS.cyanBright;

            return (
              <div
                key={pt.id}
                style={{
                  position: "absolute",
                  left: 0,
                  top: 0,
                  width: pt.size * 1.9,
                  height: pt.size * 0.72,
                  borderRadius: 3,
                  backgroundColor: color,
                  opacity: alpha,
                  boxShadow: `0 0 12px ${color}`,
                  transform: `translate3d(${x.toFixed(1)}px, ${y.toFixed(1)}px, 0)`,
                }}
              />
            );
          })}

          {/* 3D Angled Source File Card */}
          <div
            style={{
              position: "absolute",
              left: 96,
              top: 392,
              transform: `perspective(1200px) rotateY(14deg) rotateX(3deg) scale(${(0.92 + headerSpring * 0.08).toFixed(4)})`,
            }}
          >
            <GlassCard
              accent="gold"
              glow
              padding="28px 30px"
              borderRadius={22}
              style={{ width: 340 }}
            >
              <div
                style={{
                  display: "flex",
                  justifyContent: "space-between",
                  alignItems: "center",
                  marginBottom: 18,
                }}
              >
                <span
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 12,
                    fontWeight: 700,
                    letterSpacing: "0.14em",
                    color: COLORS.goldBright,
                  }}
                >
                  KAYNAK DOSYA
                </span>
                <span
                  style={{
                    padding: "3px 10px",
                    borderRadius: 999,
                    backgroundColor: "rgba(245, 183, 73, 0.14)",
                    border: "1px solid rgba(245, 183, 73, 0.35)",
                    fontFamily: FONTS.mono,
                    fontSize: 12,
                    color: COLORS.goldSoft,
                  }}
                >
                  SHA-256
                </span>
              </div>

              <div
                style={{
                  fontFamily: FONTS.display,
                  fontSize: 34,
                  fontWeight: 700,
                  color: COLORS.textPrimary,
                  marginBottom: 6,
                }}
              >
                arsiv.zip
              </div>
              <div
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 16,
                  fontWeight: 600,
                  color: COLORS.goldBright,
                  marginBottom: 20,
                }}
              >
                32.0 MiB · İKİLİ AKIŞ
              </div>

              {/* Read stream meter */}
              <div
                style={{
                  height: 8,
                  borderRadius: 999,
                  backgroundColor: "rgba(3, 7, 8, 0.85)",
                  overflow: "hidden",
                  marginBottom: 12,
                }}
              >
                <div
                  style={{
                    width: `${(assemblyProgress * 100).toFixed(1)}%`,
                    height: "100%",
                    backgroundImage: `linear-gradient(90deg, ${COLORS.gold} 0%, ${COLORS.cyanBright} 100%)`,
                  }}
                />
              </div>

              <div
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 12,
                  color: COLORS.textMuted,
                  letterSpacing: "0.04em",
                }}
              >
                C3EEFBBCB32E...FE1F8277
              </div>
            </GlassCard>
          </div>

          {/* Center Glowing DCT · FEC · XChaCha20 Prism Node */}
          <div
            style={{
              position: "absolute",
              left: 562,
              top: 416,
              width: 270,
              height: 270,
              display: "flex",
              alignItems: "center",
              justifyContent: "center",
            }}
          >
            <svg
              width={270}
              height={270}
              viewBox="0 0 270 270"
              style={{
                position: "absolute",
                transform: `rotate(${prismRot.toFixed(1)}deg)`,
              }}
            >
              <polygon
                points="135,14 240,74 240,196 135,256 30,196 30,74"
                fill="rgba(16, 25, 29, 0.55)"
                stroke="rgba(100, 211, 220, 0.48)"
                strokeWidth={1.8}
                strokeDasharray="14 8"
              />
            </svg>
            <GlassCard
              accent="cyan"
              glow
              padding="22px 24px"
              borderRadius={20}
              style={{
                width: 224,
                textAlign: "center",
                boxShadow: `0 0 ${(28 + beat * 20).toFixed(1)}px rgba(100, 211, 220, 0.32)`,
              }}
            >
              <div
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 12,
                  fontWeight: 700,
                  letterSpacing: "0.14em",
                  color: COLORS.goldBright,
                  marginBottom: 8,
                }}
              >
                KODLAMA PRİZMASI
              </div>
              <div
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 16,
                  fontWeight: 700,
                  lineHeight: 1.45,
                  color: COLORS.cyanBright,
                }}
              >
                DCT · FEC
                <br />
                XChaCha20
              </div>
            </GlassCard>
          </div>
        </div>
      )}

      {/* Phase 2 Left Column: Headline + 3 Telemetry Badges */}
      {frame >= 184 && (
        <div
          style={{
            position: "absolute",
            left: 96,
            top: 242,
            width: 680,
            display: "flex",
            flexDirection: "column",
            gap: 24,
          }}
        >
          <div
            style={{
              opacity: clamp01(phase2Headline),
              transform: `translate3d(${((1 - phase2Headline) * -32).toFixed(1)}px, 0, 0)`,
            }}
          >
            <h2
              style={{
                margin: 0,
                fontFamily: FONTS.display,
                fontSize: 64,
                fontWeight: 700,
                lineHeight: 1.06,
                letterSpacing: "-0.02em",
                color: COLORS.textPrimary,
              }}
            >
              HER PİKSEL{" "}
              <span
                style={{
                  color: COLORS.cyan,
                  textShadow: "0 0 26px rgba(100, 211, 220, 0.42)",
                }}
              >
                BİR VERİ.
              </span>
            </h2>
          </div>

          <div style={{ display: "flex", flexDirection: "column", gap: 16 }}>
            {TELEMETRY_BADGES.map((badge, idx) => {
              const bSpring = spring({
                fps,
                frame: Math.max(0, frame - (204 + idx * 18)),
                config: { damping: 16, stiffness: 165 },
              });
              return (
                <div
                  key={badge.title}
                  style={{
                    opacity: clamp01(bSpring),
                    transform: `translate3d(${((1 - bSpring) * -28).toFixed(1)}px, 0, 0)`,
                  }}
                >
                  <GlassCard
                    accent={badge.accent}
                    glow={idx === 0}
                    padding="18px 22px"
                    borderRadius={16}
                    style={{
                      display: "flex",
                      alignItems: "center",
                      justifyContent: "space-between",
                      gap: 16,
                    }}
                  >
                    <div style={{ display: "flex", flexDirection: "column", gap: 4 }}>
                      <div
                        style={{
                          fontFamily: FONTS.mono,
                          fontSize: 20,
                          fontWeight: 700,
                          letterSpacing: "0.04em",
                          color: badge.color,
                        }}
                      >
                        {badge.title}
                      </div>
                      <div
                        style={{
                          fontFamily: FONTS.sans,
                          fontSize: 15,
                          color: COLORS.textSecondary,
                        }}
                      >
                        {badge.subtitle}
                      </div>
                    </div>
                    <div
                      style={{
                        width: 10,
                        height: 10,
                        borderRadius: "50%",
                        flexShrink: 0,
                        backgroundColor: badge.color,
                        boxShadow: `0 0 12px ${badge.color}`,
                      }}
                    />
                  </GlassCard>
                </div>
              );
            })}
          </div>
        </div>
      )}

      {/* Right / Center-Right PixelMatrixCanvas Frame */}
      <div
        style={{
          position: "absolute",
          right: canvasRight,
          top: canvasTop,
          transformOrigin: "right top",
          transform: `perspective(1500px) rotateY(${canvasRotY.toFixed(2)}deg) rotateX(${canvasRotX.toFixed(2)}deg) scale(${canvasScale.toFixed(4)})`,
        }}
      >
        <GlassCard
          accent="cyan"
          glow
          padding={14}
          borderRadius={20}
          style={{
            display: "flex",
            flexDirection: "column",
            gap: 10,
          }}
        >
          <div
            style={{
              display: "flex",
              justifyContent: "space-between",
              alignItems: "center",
              padding: "0 4px",
              fontFamily: FONTS.mono,
              fontSize: 13,
              color: COLORS.textMuted,
            }}
          >
            <span style={{ color: COLORS.cyanBright, fontWeight: 600 }}>
              {zoomPhase < 0.05
                ? "GERÇEK RELIQUARY KARESİ · 1920×1080"
                : `MİKROSKOP YAKINLAŞTIRMA · ${(1 + zoomPhase * 15).toFixed(1)}×`}
            </span>
            <span>
              {frame >= 248 ? (
                <span style={{ color: COLORS.mint, fontWeight: 700 }}>
                  ● BLOK KİLİTLENDİ
                </span>
              ) : (
                `${Math.round(assemblyProgress * 100)}% KODLANDI`
              )}
            </span>
          </div>

          <PixelMatrixCanvas
            width={920}
            height={518}
            progress={assemblyProgress}
            zoomPhase={zoomPhase}
            lockBlock={frame >= 248}
          />
        </GlassCard>
      </div>
    </AbsoluteFill>
  );
};
