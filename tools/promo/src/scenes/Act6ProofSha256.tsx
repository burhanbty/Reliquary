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
import { COLORS, FONTS, VERIFIED_DATA, beatPulse, seededRandom } from "../theme";

const HEX_ALPHABET = "0123456789ABCDEF";
const LOCK_FRAME = 180; // Local frame 180 == Global frame 1800 (30.0s mint drop)

function buildScrambledLine(
  target: string,
  lineOffset: number,
  frame: number
): Array<{ char: string; locked: boolean }> {
  if (frame >= LOCK_FRAME) {
    return target.split("").map((ch) => ({ char: ch, locked: true }));
  }

  const lockedCount =
    frame < 150
      ? 0
      : Math.floor(
          interpolate(frame, [150, LOCK_FRAME], [0, 64], {
            extrapolateLeft: "clamp",
            extrapolateRight: "clamp",
          })
        );

  const tick = Math.floor(frame / 2);
  const rng = seededRandom(tick * 7919 + lineOffset * 3571 + 42);

  return target.split("").map((targetChar, i) => {
    const globalIdx = lineOffset + i;
    const isLocked = globalIdx < lockedCount;
    const randomChar =
      HEX_ALPHABET[Math.floor(rng() * HEX_ALPHABET.length)] ?? "0";
    return {
      char: isLocked ? targetChar : randomChar,
      locked: isLocked,
    };
  });
}

export const Act6ProofSha256: React.FC = () => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();

  const isLocked = frame >= LOCK_FRAME;
  const postLockFrame = Math.max(0, frame - LOCK_FRAME);

  const headerEnter = spring({
    frame,
    fps,
    config: { damping: 18, stiffness: 120 },
  });

  const comparisonEnter = spring({
    frame: Math.max(0, frame - 8),
    fps,
    config: { damping: 16, stiffness: 115 },
  });

  const heroEnter = spring({
    frame: Math.max(0, frame - 16),
    fps,
    config: { damping: 16, stiffness: 110 },
  });

  // Trust tint shift on lock (180..196)
  const mintBlend = interpolate(frame, [LOCK_FRAME, LOCK_FRAME + 16], [0, 1], {
    easing: Easing.out(Easing.cubic),
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  // Expanding Verified Mint shockwave ring on frame 180
  const ringProgress = interpolate(
    frame,
    [LOCK_FRAME, LOCK_FRAME + 46],
    [0, 1],
    {
      easing: Easing.out(Easing.cubic),
      extrapolateLeft: "clamp",
      extrapolateRight: "clamp",
    }
  );
  const ringSize = interpolate(ringProgress, [0, 1], [120, 1750]);
  const ringOpacity = interpolate(ringProgress, [0, 0.15, 1], [0, 0.9, 0]);

  const innerRingProgress = interpolate(
    frame,
    [LOCK_FRAME + 5, LOCK_FRAME + 40],
    [0, 1],
    {
      easing: Easing.out(Easing.cubic),
      extrapolateLeft: "clamp",
      extrapolateRight: "clamp",
    }
  );
  const innerRingSize = interpolate(innerRingProgress, [0, 1], [80, 1280]);
  const innerRingOpacity = interpolate(
    innerRingProgress,
    [0, 0.15, 1],
    [0, 0.65, 0]
  );

  // Brief euphoria flash right on frame 180
  const lockFlashOpacity = interpolate(
    frame,
    [LOCK_FRAME, LOCK_FRAME + 3, LOCK_FRAME + 18],
    [0, 0.18, 0],
    { extrapolateLeft: "clamp", extrapolateRight: "clamp" }
  );

  // Hero punch spring right at lock
  const lockPunch = spring({
    frame: postLockFrame,
    fps,
    config: { damping: 12, stiffness: 220 },
  });
  const heroScale = isLocked
    ? interpolate(lockPunch, [0, 1], [1.035, 1])
    : 1;

  const pillSpring = spring({
    frame: postLockFrame,
    fps,
    config: { damping: 14, stiffness: 170 },
  });

  const scrambleProgress = Math.round(
    interpolate(frame, [10, LOCK_FRAME], [4, 99], {
      extrapolateLeft: "clamp",
      extrapolateRight: "clamp",
    })
  );

  const line1 = buildScrambledLine(VERIFIED_DATA.sha256Part1, 0, frame);
  const line2 = buildScrambledLine(VERIFIED_DATA.sha256Part2, 32, frame);

  const pulse = beatPulse(frame, 6);

  const kpis = [
    {
      value: "6/6",
      label: "Tek Video Stres Testi (YouTube 1080p)",
      accent: "mint" as const,
      color: COLORS.mint,
      appearFrame: 210, // 30.5s
    },
    {
      value: "4/4",
      label: "32 MiB Video Set Gidiş-Dönüş",
      accent: "cyan" as const,
      color: COLORS.cyan,
      appearFrame: 240, // 31.0s
    },
    {
      value: "500/500",
      label: "Otomatik Test Geçti",
      accent: "gold" as const,
      color: COLORS.gold,
      appearFrame: 270, // 31.5s
    },
  ];

  const disclaimerOpacity = interpolate(frame, [195, 225], [0, 1], {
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
      {/* Pre-lock energetic cyan/gold radial backdrop */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          opacity: 1 - mintBlend * 0.75,
          background: `radial-gradient(circle at 50% 48%, rgba(100, 211, 220, ${0.12 + pulse * 0.05}) 0%, rgba(245, 183, 73, 0.05) 38%, rgba(0, 0, 0, 0) 68%)`,
          pointerEvents: "none",
        }}
      />

      {/* Post-lock Verified Mint trust tint (#0C191C radial field) */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          opacity: mintBlend,
          background: `radial-gradient(circle at 50% 48%, rgba(138, 215, 176, 0.16) 0%, ${COLORS.surfaceTrust} 45%, rgba(0, 0, 0, 0.96) 82%)`,
          pointerEvents: "none",
        }}
      />

      {/* Expanding Verified Mint Shockwave Rings at frame 180 */}
      {isLocked && ringOpacity > 0.005 && (
        <div
          style={{
            position: "absolute",
            left: "50%",
            top: "48%",
            width: ringSize,
            height: ringSize,
            transform: "translate(-50%, -50%)",
            borderRadius: "50%",
            border: `3px solid ${COLORS.mint}`,
            boxShadow: `0 0 42px ${COLORS.mintGlow}, inset 0 0 32px ${COLORS.mintGlow}`,
            opacity: ringOpacity,
            pointerEvents: "none",
          }}
        />
      )}
      {isLocked && innerRingOpacity > 0.005 && (
        <div
          style={{
            position: "absolute",
            left: "50%",
            top: "48%",
            width: innerRingSize,
            height: innerRingSize,
            transform: "translate(-50%, -50%)",
            borderRadius: "50%",
            border: `2px solid ${COLORS.cyanBright}`,
            opacity: innerRingOpacity,
            pointerEvents: "none",
          }}
        />
      )}

      {/* Brief lock impact flash */}
      {lockFlashOpacity > 0.005 && (
        <div
          style={{
            position: "absolute",
            inset: 0,
            backgroundColor: COLORS.mint,
            opacity: lockFlashOpacity,
            pointerEvents: "none",
          }}
        />
      )}

      {/* Safe margin frame (>= 80px from edges) */}
      <div
        style={{
          position: "absolute",
          inset: "80px 96px",
          display: "flex",
          flexDirection: "column",
          alignItems: "center",
          justifyContent: "space-between",
        }}
      >
        {/* Top Header */}
        <div
          style={{
            width: "100%",
            maxWidth: 1480,
            display: "flex",
            justifyContent: "space-between",
            alignItems: "flex-end",
            opacity: interpolate(headerEnter, [0, 1], [0, 1]),
            transform: `translateY(${interpolate(headerEnter, [0, 1], [16, 0])}px)`,
          }}
        >
          <div>
            <div
              style={{
                fontFamily: FONTS.mono,
                fontSize: 18,
                fontWeight: 700,
                letterSpacing: "0.18em",
                color: isLocked ? COLORS.mint : COLORS.cyan,
                marginBottom: 6,
              }}
            >
              06 // GERÇEK YOUTUBE KANITI
            </div>
            <div
              style={{
                fontFamily: FONTS.display,
                fontSize: 60,
                fontWeight: 700,
                letterSpacing: "-0.02em",
                lineHeight: 1.05,
                color: COLORS.textPrimary,
              }}
            >
              TEK GERÇEK KRİTER.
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
                fontWeight: 700,
                letterSpacing: "0.12em",
                color: isLocked ? COLORS.mint : COLORS.gold,
              }}
            >
              {isLocked
                ? "TAM DOSYA SHA-256 KİLİTLENDİ"
                : "GERÇEK GİDİŞ-DÖNÜŞ DOĞRULANMAKTADIR"}
            </span>
            <SignalRail
              width={210}
              height={8}
              mode={isLocked ? "mint" : "gold"}
              activeCount={isLocked ? 12 : 9}
              pulse
            />
          </div>
        </div>

        {/* Top Comparison Row */}
        <div
          style={{
            width: "100%",
            maxWidth: 1480,
            display: "grid",
            gridTemplateColumns: "1fr 72px 1fr",
            alignItems: "center",
            gap: 16,
            opacity: interpolate(comparisonEnter, [0, 1], [0, 1]),
            transform: `translateY(${interpolate(comparisonEnter, [0, 1], [18, 0])}px)`,
          }}
        >
          <GlassCard
            accent="cyan"
            glow
            padding="20px 28px"
            borderRadius={18}
          >
            <div
              style={{
                display: "flex",
                justifyContent: "space-between",
                alignItems: "center",
                marginBottom: 8,
              }}
            >
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 14,
                  fontWeight: 700,
                  letterSpacing: "0.14em",
                  color: COLORS.cyan,
                }}
              >
                ORİJİNAL DOSYA
              </span>
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 12.5,
                  fontWeight: 700,
                  color: COLORS.cyanBright,
                  backgroundColor: "rgba(100, 211, 220, 0.14)",
                  border: "1px solid rgba(100, 211, 220, 0.35)",
                  borderRadius: 999,
                  padding: "4px 12px",
                }}
              >
                {VERIFIED_DATA.setEnvelopeMagic}
              </span>
            </div>
            <div
              style={{
                fontFamily: FONTS.display,
                fontSize: 28,
                fontWeight: 700,
                color: COLORS.textPrimary,
                marginBottom: 4,
              }}
            >
              32 MiB (33.554.432 bayt)
            </div>
            <div
              style={{
                fontFamily: FONTS.sans,
                fontSize: 18,
                color: COLORS.textSecondary,
              }}
            >
              4 Parça Video Set
            </div>
          </GlassCard>

          {/* Center equality / comparison node */}
          <div
            style={{
              display: "flex",
              alignItems: "center",
              justifyContent: "center",
            }}
          >
            <div
              style={{
                width: 56,
                height: 56,
                borderRadius: "50%",
                backgroundColor: isLocked
                  ? "rgba(138, 215, 176, 0.20)"
                  : "rgba(245, 183, 73, 0.14)",
                border: `2px solid ${isLocked ? COLORS.mint : COLORS.gold}`,
                boxShadow: isLocked
                  ? "0 0 24px rgba(138, 215, 176, 0.4)"
                  : "0 0 18px rgba(245, 183, 73, 0.25)",
                display: "flex",
                alignItems: "center",
                justifyContent: "center",
                fontFamily: FONTS.mono,
                fontSize: 26,
                fontWeight: 800,
                color: isLocked ? COLORS.mint : COLORS.gold,
              }}
            >
              {isLocked ? "=" : "⇄"}
            </div>
          </div>

          <GlassCard
            accent={isLocked ? "mint" : "gold"}
            glow
            padding="20px 28px"
            borderRadius={18}
          >
            <div
              style={{
                display: "flex",
                justifyContent: "space-between",
                alignItems: "center",
                marginBottom: 8,
              }}
            >
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 14,
                  fontWeight: 700,
                  letterSpacing: "0.14em",
                  color: isLocked ? COLORS.mint : COLORS.gold,
                }}
              >
                YOUTUBE'DAN KURTARILAN
              </span>
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 13,
                  fontWeight: 800,
                  color: isLocked ? COLORS.onCyan : COLORS.gold,
                  backgroundColor: isLocked
                    ? COLORS.mint
                    : "rgba(245, 183, 73, 0.15)",
                  border: `1px solid ${
                    isLocked ? COLORS.mint : "rgba(245, 183, 73, 0.45)"
                  }`,
                  borderRadius: 999,
                  padding: "4px 13px",
                  boxShadow: isLocked
                    ? "0 0 18px rgba(138, 215, 176, 0.45)"
                    : "none",
                }}
              >
                {isLocked ? "✓ BİREBİR KURTARILDI" : "DOĞRULANIYOR..."}
              </span>
            </div>
            <div
              style={{
                fontFamily: FONTS.display,
                fontSize: 28,
                fontWeight: 700,
                color: COLORS.textPrimary,
                marginBottom: 4,
              }}
            >
              4/4 Parça 1080p Geri İndirildi
            </div>
            <div
              style={{
                fontFamily: FONTS.sans,
                fontSize: 18,
                color: isLocked ? COLORS.mint : COLORS.textSecondary,
              }}
            >
              {isLocked
                ? "Birebir bayt bütünlüğü onaylandı"
                : "Blok bütünlüğü ve SHA-256 karşılaştırılıyor"}
            </div>
          </GlassCard>
        </div>

        {/* Centerpiece Hero Panel (~1480px) */}
        <div
          style={{
            width: "100%",
            maxWidth: 1480,
            opacity: interpolate(heroEnter, [0, 1], [0, 1]),
            transform: `scale(${heroScale})`,
          }}
        >
          <GlassCard
            accent={isLocked ? "mint" : "cyan"}
            glow
            padding="32px 48px"
            borderRadius={24}
            style={{
              display: "flex",
              flexDirection: "column",
              alignItems: "center",
              justifyContent: "center",
              gap: 20,
              background: isLocked
                ? "linear-gradient(155deg, rgba(12, 25, 28, 0.94) 0%, rgba(10, 32, 27, 0.90) 100%)"
                : undefined,
            }}
          >
            <div
              style={{
                width: "100%",
                display: "flex",
                justifyContent: "space-between",
                alignItems: "center",
              }}
            >
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 15,
                  fontWeight: 700,
                  letterSpacing: "0.18em",
                  color: isLocked ? COLORS.mint : COLORS.cyan,
                }}
              >
                SHA-256 KRİPTOGRAFİK ÖZET KARŞILAŞTIRMASI
              </span>
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 15,
                  fontWeight: 700,
                  color: isLocked ? COLORS.mint : COLORS.gold,
                }}
              >
                {isLocked ? "256-BIT EŞLEŞME" : `%${scrambleProgress}`}
              </span>
            </div>

            {/* Two-line razor-sharp SHA-256 monospace block */}
            <div
              style={{
                display: "flex",
                flexDirection: "column",
                alignItems: "center",
                gap: 10,
                padding: "18px 34px",
                borderRadius: 16,
                backgroundColor: "rgba(3, 7, 8, 0.84)",
                border: `1.5px solid ${
                  isLocked
                    ? "rgba(138, 215, 176, 0.55)"
                    : "rgba(100, 211, 220, 0.30)"
                }`,
                boxShadow: isLocked
                  ? "0 0 36px rgba(138, 215, 176, 0.22)"
                  : "0 0 24px rgba(100, 211, 220, 0.10)",
              }}
            >
              {[line1, line2].map((chars, lineIdx) => (
                <div
                  key={lineIdx}
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 38,
                    fontWeight: 700,
                    letterSpacing: "0.12em",
                    lineHeight: 1.2,
                    whiteSpace: "nowrap",
                  }}
                >
                  {chars.map((item, charIdx) => {
                    const color = isLocked
                      ? COLORS.mint
                      : item.locked
                        ? COLORS.cyanBright
                        : (charIdx + Math.floor(frame / 2)) % 5 === 0
                          ? COLORS.gold
                          : COLORS.cyan;
                    return (
                      <span
                        key={charIdx}
                        style={{
                          display: "inline-block",
                          width: "1.15ch",
                          textAlign: "center",
                          color,
                          textShadow: isLocked
                            ? "0 0 18px rgba(138, 215, 176, 0.45)"
                            : item.locked
                              ? "0 0 12px rgba(168, 237, 241, 0.5)"
                              : "none",
                        }}
                      >
                        {item.char}
                      </span>
                    );
                  })}
                </div>
              ))}
            </div>

            {/* Bottom Hero Status: Progress bar pre-lock -> Glowing Mint Pill at lock */}
            {!isLocked ? (
              <div
                style={{
                  width: "100%",
                  maxWidth: 760,
                  display: "flex",
                  flexDirection: "column",
                  alignItems: "center",
                  gap: 10,
                }}
              >
                <div
                  style={{
                    width: "100%",
                    height: 8,
                    borderRadius: 999,
                    backgroundColor: COLORS.glassBorder,
                    overflow: "hidden",
                  }}
                >
                  <div
                    style={{
                      width: `${scrambleProgress}%`,
                      height: "100%",
                      borderRadius: 999,
                      background: `linear-gradient(90deg, ${COLORS.cyan}, ${COLORS.gold})`,
                    }}
                  />
                </div>
                <span
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 15,
                    color: COLORS.textSecondary,
                    letterSpacing: "0.06em",
                  }}
                >
                  Orijinal 256-bit özet ile kurtarılan çıktı karşılaştırılıyor...
                </span>
              </div>
            ) : (
              <div
                style={{
                  transform: `scale(${interpolate(pillSpring, [0, 1], [0.85, 1])})`,
                  opacity: interpolate(pillSpring, [0, 0.4], [0, 1], {
                    extrapolateRight: "clamp",
                  }),
                  padding: "13px 34px",
                  borderRadius: 999,
                  backgroundColor: COLORS.mint,
                  color: COLORS.onCyan,
                  fontFamily: FONTS.display,
                  fontSize: 23,
                  fontWeight: 800,
                  letterSpacing: "0.04em",
                  boxShadow:
                    "0 0 42px rgba(138, 215, 176, 0.55), 0 8px 24px rgba(0, 0, 0, 0.4)",
                }}
              >
                ✓ SHA-256 BİREBİR EŞLEŞTİ — %100 KAYIPSIZ
              </div>
            )}
          </GlassCard>
        </div>

        {/* KPI Trio Row (pop in at 210, 240, 270) */}
        <div
          style={{
            width: "100%",
            maxWidth: 1480,
            display: "grid",
            gridTemplateColumns: "repeat(3, 1fr)",
            gap: 24,
            minHeight: 154,
          }}
        >
          {kpis.map((kpi) => {
            const visible = frame >= kpi.appearFrame;
            const kpiSpring = spring({
              frame: Math.max(0, frame - kpi.appearFrame),
              fps,
              config: { damping: 14, stiffness: 150 },
            });
            return (
              <div
                key={kpi.label}
                style={{
                  opacity: visible
                    ? interpolate(kpiSpring, [0, 0.4], [0, 1], {
                        extrapolateRight: "clamp",
                      })
                    : 0,
                  transform: visible
                    ? `translateY(${interpolate(kpiSpring, [0, 1], [28, 0])}px) scale(${interpolate(kpiSpring, [0, 1], [0.92, 1])})`
                    : "translateY(28px) scale(0.92)",
                }}
              >
                <GlassCard
                  accent={kpi.accent}
                  glow
                  padding="22px 28px"
                  borderRadius={18}
                  style={{
                    height: "100%",
                    display: "flex",
                    flexDirection: "column",
                    justifyContent: "center",
                    gap: 8,
                  }}
                >
                  <div
                    style={{
                      fontFamily: FONTS.display,
                      fontSize: 48,
                      fontWeight: 800,
                      lineHeight: 1,
                      color: kpi.color,
                    }}
                  >
                    {kpi.value}
                  </div>
                  <div
                    style={{
                      fontFamily: FONTS.sans,
                      fontSize: 19,
                      fontWeight: 600,
                      color: COLORS.textPrimary,
                      lineHeight: 1.3,
                    }}
                  >
                    {kpi.label}
                  </div>
                </GlassCard>
              </div>
            );
          })}
        </div>

        {/* Bottom Disclaimer */}
        <div
          style={{
            opacity: disclaimerOpacity,
            fontFamily: FONTS.sans,
            fontSize: 18,
            color: COLORS.textMuted,
            textAlign: "center",
            letterSpacing: "0.01em",
          }}
        >
          Deneysel açık kaynak proje · Sayılar gerçek YouTube gidiş-dönüş
          gözlem sonuçlarıdır
        </div>
      </div>
    </AbsoluteFill>
  );
};

export default Act6ProofSha256;
