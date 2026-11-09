import React from "react";
import {
  AbsoluteFill,
  Easing,
  interpolate,
  spring,
  useCurrentFrame,
  useVideoConfig,
} from "remotion";
import { DesktopAppMockup } from "../components/DesktopAppMockup";
import { GlassCard } from "../components/GlassCard";
import { SignalRail } from "../components/SignalRail";
import { COLORS, FONTS, beatPulse } from "../theme";

interface ProfileCardSpec {
  id: string;
  accent: "cyan" | "gold" | "mint";
  accentHex: string;
  badge: string;
  title: string;
  specs: string;
  highlight: string;
  railMode: "cyan" | "gold" | "mint";
  railCount: number;
  tiltDeg: number;
  liftY: number;
  delayFrame: number;
}

const PROFILE_CARDS: ReadonlyArray<ProfileCardSpec> = [
  {
    id: "high-capacity",
    accent: "cyan",
    accentHex: COLORS.cyan,
    badge: "VARSAYILAN",
    title: "High Capacity",
    specs: "1920×1080 · 30 FPS · 4×4 blok · 1-bit · %5 onarım",
    highlight: "~4× veri yoğunluğu · Config 538F2B009FAB",
    railMode: "cyan",
    railCount: 11,
    tiltDeg: 4,
    liftY: 12,
    delayFrame: 176,
  },
  {
    id: "resilient",
    accent: "gold",
    accentHex: COLORS.gold,
    badge: "MAKSİMUM KORUMA",
    title: "Resilient",
    specs: "8×8 blok · Wirehair FEC · Uyumluluk varsayılanı",
    highlight: "Platform yeniden kodlamasına maksimum direnç",
    railMode: "gold",
    railCount: 9,
    tiltDeg: 0,
    liftY: -12,
    delayFrame: 188,
  },
  {
    id: "fast-local",
    accent: "mint",
    accentHex: COLORS.mint,
    badge: "4K KAYIPSIZ",
    title: "Fast Local",
    specs: "3840×2160 FFV1 GRAY8 · ~1 bayt/piksel · .mkv",
    highlight: "XChaCha20-Poly1305 ile yüksek hızlı yerel arşiv",
    railMode: "mint",
    railCount: 12,
    tiltDeg: -4,
    liftY: 12,
    delayFrame: 200,
  },
];

const ProfileVisualGlyph: React.FC<{
  id: string;
  color: string;
  frame: number;
}> = ({ id, color, frame }) => {
  if (id === "high-capacity") {
    // 4x4 dense block lattice
    return (
      <div
        style={{
          display: "grid",
          gridTemplateColumns: "repeat(4, 14px)",
          gap: 5,
          padding: 12,
          borderRadius: 12,
          backgroundColor: "rgba(100, 211, 220, 0.08)",
          border: "1px solid rgba(100, 211, 220, 0.25)",
        }}
      >
        {Array.from({ length: 16 }).map((_, i) => {
          const lit = (i * 5 + 3) % 7 < 5;
          const pulse = 0.65 + 0.35 * Math.sin(frame * 0.12 + i * 0.5);
          return (
            <div
              key={i}
              style={{
                width: 14,
                height: 14,
                borderRadius: 2.5,
                backgroundColor: color,
                opacity: lit ? pulse : 0.18,
              }}
            />
          );
        })}
      </div>
    );
  }

  if (id === "resilient") {
    // 8x8 macro resilience shield grid
    return (
      <div
        style={{
          width: 96,
          height: 96,
          borderRadius: 14,
          backgroundColor: "rgba(245, 183, 73, 0.09)",
          border: "1px solid rgba(245, 183, 73, 0.30)",
          display: "flex",
          alignItems: "center",
          justifyContent: "center",
        }}
      >
        <svg width={56} height={56} viewBox="0 0 56 56" fill="none">
          <path
            d="M28 6L46 13.5V27.5C46 39.2 38.2 48.2 28 51C17.8 48.2 10 39.2 10 27.5V13.5L28 6Z"
            fill="rgba(245, 183, 73, 0.14)"
            stroke={color}
            strokeWidth={2.2}
          />
          <rect x={20} y={20} width={7} height={7} rx={1.5} fill={color} />
          <rect
            x={29}
            y={20}
            width={7}
            height={7}
            rx={1.5}
            fill={color}
            fillOpacity={0.55}
          />
          <rect
            x={20}
            y={29}
            width={7}
            height={7}
            rx={1.5}
            fill={color}
            fillOpacity={0.55}
          />
          <rect x={29} y={29} width={7} height={7} rx={1.5} fill={color} />
        </svg>
      </div>
    );
  }

  // fast-local: 4K lossless stream icon
  return (
    <div
      style={{
        width: 96,
        height: 96,
        borderRadius: 14,
        backgroundColor: "rgba(138, 215, 176, 0.09)",
        border: "1px solid rgba(138, 215, 176, 0.30)",
        display: "flex",
        flexDirection: "column",
        alignItems: "center",
        justifyContent: "center",
        gap: 8,
      }}
    >
      <span
        style={{
          fontFamily: FONTS.mono,
          fontSize: 20,
          fontWeight: 800,
          color,
          letterSpacing: "0.06em",
        }}
      >
        4K
      </span>
      <div style={{ display: "flex", gap: 4, alignItems: "flex-end" }}>
        {[12, 22, 16, 26, 18].map((h, idx) => (
          <div
            key={idx}
            style={{
              width: 6,
              height: h * (0.85 + 0.15 * Math.sin(frame * 0.15 + idx)),
              borderRadius: 2,
              backgroundColor: color,
              opacity: 0.85,
            }}
          />
        ))}
      </div>
    </div>
  );
};

export const Act5ObsidianUI: React.FC = () => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();

  const headerEnter = spring({
    frame,
    fps,
    config: { damping: 18, stiffness: 120 },
  });

  // Phase 1: DesktopAppMockup entrance & 3D drift (0..180)
  const mockupEnter = spring({
    frame,
    fps,
    config: { damping: 16, stiffness: 100 },
  });

  // Phase 2: Horizontal cross-glide (165..220)
  const glideProgress = interpolate(frame, [165, 220], [0, 1], {
    easing: Easing.bezier(0.22, 1, 0.36, 1),
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  const mockupOpacity = interpolate(frame, [168, 214], [1, 0], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  const mockupScaleBase = interpolate(mockupEnter, [0, 1], [0.92, 0.96]);
  const mockupScaleGlide = interpolate(glideProgress, [0, 1], [1, 0.72]);
  const mockupScale = mockupScaleBase * mockupScaleGlide;

  const mockupX = interpolate(glideProgress, [0, 1], [0, -760]);
  const mockupFloatY = Math.sin(frame * 0.045) * 4;

  // Drift from dramatic 3D angle smoothly toward nearly front-facing by frame 155
  const rotY =
    interpolate(frame, [0, 155], [-10.5, -1.5], {
      easing: Easing.out(Easing.cubic),
      extrapolateLeft: "clamp",
      extrapolateRight: "clamp",
    }) +
    interpolate(glideProgress, [0, 1], [0, 16]);

  const rotX = interpolate(frame, [0, 155], [5.5, 1.2], {
    easing: Easing.out(Easing.cubic),
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  // Specular glint sweep across DesktopAppMockup border
  const glintPos = interpolate(frame, [20, 145], [-25, 125], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  // Bottom tool pill strip (240..360 => 25.0s..27.0s)
  const stripSpring = spring({
    frame: Math.max(0, frame - 240),
    fps,
    config: { damping: 16, stiffness: 130 },
  });

  const pulse = beatPulse(frame, 6);

  const labPills = [
    { label: "YouTube Test Lab", dot: COLORS.cyan },
    { label: "Capacity Lab", dot: COLORS.gold },
    { label: "CLI & C API", dot: COLORS.mint },
  ];

  return (
    <AbsoluteFill
      style={{
        backgroundColor: COLORS.voidBlack,
        overflow: "hidden",
      }}
    >
      {/* Ambient background radial fields */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          background: `radial-gradient(circle at 22% 24%, rgba(100, 211, 220, ${0.11 + pulse * 0.03}) 0%, rgba(0, 0, 0, 0) 48%), radial-gradient(circle at 80% 78%, rgba(245, 183, 73, 0.09) 0%, rgba(0, 0, 0, 0) 46%)`,
          pointerEvents: "none",
        }}
      />

      {/* Safe margin container (>= 80px all sides) */}
      <div
        style={{
          position: "absolute",
          inset: "80px 96px",
          display: "flex",
          flexDirection: "column",
          justifyContent: "space-between",
        }}
      >
        {/* Top Header */}
        <div
          style={{
            display: "flex",
            justifyContent: "space-between",
            alignItems: "flex-end",
            opacity: interpolate(headerEnter, [0, 1], [0, 1]),
            transform: `translateY(${interpolate(headerEnter, [0, 1], [18, 0])}px)`,
          }}
        >
          <div>
            <div
              style={{
                fontFamily: FONTS.mono,
                fontSize: 18,
                fontWeight: 700,
                letterSpacing: "0.18em",
                color: COLORS.cyan,
                marginBottom: 8,
              }}
            >
              05 // OBSİDİYEN GLASS ARAYÜZ
            </div>
            <div
              style={{
                fontFamily: FONTS.display,
                fontSize: 64,
                fontWeight: 700,
                letterSpacing: "-0.02em",
                lineHeight: 1.05,
                color: COLORS.textPrimary,
              }}
            >
              KONTROL SENDE.
            </div>
          </div>

          <div
            style={{
              display: "flex",
              flexDirection: "column",
              alignItems: "flex-end",
              gap: 10,
              paddingBottom: 6,
            }}
          >
            <span
              style={{
                fontFamily: FONTS.mono,
                fontSize: 14,
                letterSpacing: "0.14em",
                color: COLORS.textMuted,
              }}
            >
              {frame < 175
                ? "QT 6 MASAÜSTÜ UYGULAMASI"
                : "ÖN TANIMLI ARŞİV PROFİLLERİ"}
            </span>
            <SignalRail
              width={200}
              height={8}
              mode={frame < 175 ? "cyan" : "mixed"}
              activeCount={frame < 175 ? 9 : 12}
              pulse
            />
          </div>
        </div>

        {/* Center Stage */}
        <div
          style={{
            position: "relative",
            flex: 1,
            display: "flex",
            alignItems: "center",
            justifyContent: "center",
          }}
        >
          {/* Phase 1: DesktopAppMockup */}
          {mockupOpacity > 0.01 && (
            <div
              style={{
                position: "absolute",
                opacity:
                  mockupOpacity *
                  interpolate(mockupEnter, [0, 1], [0, 1]),
                transform: `translateX(${mockupX}px) translateY(${mockupFloatY}px) perspective(1400px) rotateY(${rotY}deg) rotateX(${rotX}deg) scale(${mockupScale})`,
                transformOrigin: "center center",
              }}
            >
              <div style={{ position: "relative" }}>
                <DesktopAppMockup localFrame={frame} />
                {/* Crisp specular border glint */}
                <div
                  style={{
                    position: "absolute",
                    inset: 0,
                    borderRadius: 18,
                    background: `linear-gradient(115deg, rgba(255,255,255,0) ${glintPos - 14}%, rgba(210,250,255,0.16) ${glintPos}%, rgba(255,255,255,0) ${glintPos + 14}%)`,
                    pointerEvents: "none",
                  }}
                />
              </div>
            </div>
          )}

          {/* Phase 2: 3 Fanned Obsidian Glass Profile Cards */}
          {frame >= 170 && (
            <div
              style={{
                display: "flex",
                alignItems: "center",
                justifyContent: "center",
                gap: 32,
                width: "100%",
                paddingBottom: 56,
              }}
            >
              {PROFILE_CARDS.map((card) => {
                const cardSpring = spring({
                  frame: Math.max(0, frame - card.delayFrame),
                  fps,
                  config: { damping: 15, stiffness: 125 },
                });
                const translateX = interpolate(cardSpring, [0, 1], [160, 0]);
                const cardOpacity = interpolate(
                  cardSpring,
                  [0, 0.35],
                  [0, 1],
                  { extrapolateRight: "clamp" }
                );
                const cardScale = interpolate(cardSpring, [0, 1], [0.92, 1]);

                return (
                  <div
                    key={card.id}
                    style={{
                      flex: 1,
                      maxWidth: 530,
                      opacity: cardOpacity,
                      transform: `translateX(${translateX}px) translateY(${card.liftY}px) perspective(1100px) rotateY(${card.tiltDeg}deg) scale(${cardScale})`,
                    }}
                  >
                    <GlassCard
                      accent={card.accent}
                      glow
                      padding="34px 32px"
                      borderRadius={22}
                      style={{
                        minHeight: 430,
                        display: "flex",
                        flexDirection: "column",
                        justifyContent: "space-between",
                      }}
                    >
                      {/* Top badge + visual */}
                      <div
                        style={{
                          display: "flex",
                          justifyContent: "space-between",
                          alignItems: "flex-start",
                        }}
                      >
                        <span
                          style={{
                            fontFamily: FONTS.mono,
                            fontSize: 13,
                            fontWeight: 700,
                            letterSpacing: "0.12em",
                            color: card.accentHex,
                            backgroundColor:
                              card.accent === "cyan"
                                ? "rgba(100, 211, 220, 0.14)"
                                : card.accent === "gold"
                                  ? "rgba(245, 183, 73, 0.14)"
                                  : "rgba(138, 215, 176, 0.14)",
                            border: `1px solid ${card.accentHex}55`,
                            borderRadius: 999,
                            padding: "6px 14px",
                          }}
                        >
                          {card.badge}
                        </span>
                        <ProfileVisualGlyph
                          id={card.id}
                          color={card.accentHex}
                          frame={frame}
                        />
                      </div>

                      {/* Middle title & technical specs */}
                      <div style={{ marginTop: 22, marginBottom: "auto" }}>
                        <div
                          style={{
                            fontFamily: FONTS.display,
                            fontSize: 40,
                            fontWeight: 700,
                            color: COLORS.textPrimary,
                            letterSpacing: "-0.015em",
                            marginBottom: 14,
                          }}
                        >
                          {card.title}
                        </div>
                        <div
                          style={{
                            fontFamily: FONTS.mono,
                            fontSize: 17.5,
                            lineHeight: 1.5,
                            color: COLORS.textSecondary,
                            marginBottom: 16,
                          }}
                        >
                          {card.specs}
                        </div>
                      </div>

                      {/* Bottom highlight & rail */}
                      <div
                        style={{
                          borderTop: `1px solid ${COLORS.glassBorder}`,
                          paddingTop: 18,
                          marginTop: 18,
                          display: "flex",
                          flexDirection: "column",
                          gap: 14,
                        }}
                      >
                        <div
                          style={{
                            fontFamily: FONTS.sans,
                            fontSize: 18,
                            fontWeight: 600,
                            color: card.accentHex,
                            lineHeight: 1.35,
                          }}
                        >
                          {card.highlight}
                        </div>
                        <SignalRail
                          width={220}
                          height={6}
                          mode={card.railMode}
                          activeCount={card.railCount}
                          pulse
                        />
                      </div>
                    </GlassCard>
                  </div>
                );
              })}
            </div>
          )}
        </div>

        {/* Bottom Glass Pill Strip (25.0s–27.0s = local frames 240..360) */}
        <div
          style={{
            height: 60,
            display: "flex",
            justifyContent: "center",
            alignItems: "center",
          }}
        >
          {frame >= 240 && (
            <div
              style={{
                display: "flex",
                alignItems: "center",
                gap: 18,
                opacity: interpolate(stripSpring, [0, 1], [0, 1]),
                transform: `translateY(${interpolate(stripSpring, [0, 1], [24, 0])}px)`,
              }}
            >
              {labPills.map((pill) => (
                <div
                  key={pill.label}
                  style={{
                    display: "flex",
                    alignItems: "center",
                    gap: 11,
                    padding: "12px 24px",
                    borderRadius: 999,
                    backgroundColor: "rgba(16, 25, 29, 0.88)",
                    border: "1px solid rgba(100, 211, 220, 0.34)",
                    boxShadow:
                      "inset 0 1px 0 rgba(234, 255, 255, 0.14), 0 8px 24px rgba(0, 0, 0, 0.45)",
                  }}
                >
                  <div
                    style={{
                      width: 9,
                      height: 9,
                      borderRadius: "50%",
                      backgroundColor: pill.dot,
                      boxShadow: `0 0 10px ${pill.dot}`,
                    }}
                  />
                  <span
                    style={{
                      fontFamily: FONTS.mono,
                      fontSize: 18,
                      fontWeight: 600,
                      color: COLORS.textPrimary,
                      letterSpacing: "0.02em",
                    }}
                  >
                    {pill.label}
                  </span>
                </div>
              ))}
            </div>
          )}
        </div>
      </div>
    </AbsoluteFill>
  );
};

export default Act5ObsidianUI;
