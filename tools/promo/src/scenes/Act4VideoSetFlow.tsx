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
import { ACTS, COLORS, FONTS, VERIFIED_DATA, clamp01 } from "../theme";

interface PartCardMeta {
  index: number;
  label: string;
  scrambledName: string;
  imagePath: string;
}

const PART_CARDS: readonly PartCardMeta[] = [
  {
    index: 0,
    label: "PARÇA 01/04",
    scrambledName: "video_A.mp4",
    imagePath: "assets/returned-1.png",
  },
  {
    index: 1,
    label: "PARÇA 02/04",
    scrambledName: "kopya_99.webm",
    imagePath: "assets/returned-2.png",
  },
  {
    index: 2,
    label: "PARÇA 03/04",
    scrambledName: "parca_x.mp4",
    imagePath: "assets/returned-3.png",
  },
  {
    index: 3,
    label: "PARÇA 04/04",
    scrambledName: "indirilen.mp4",
    imagePath: "assets/returned-4.png",
  },
] as const;

const SHUFFLED_SLOTS = [2, 0, 3, 1] as const;

const WORKFLOW_STEPS = [
  "1. Video Set Oluştur",
  "2. YouTube'a Yükle",
  "3. Playlist Linki Yapıştır",
  "4. SHA-256 ile Kurtar",
] as const;

const CARD_W = 380;
const CARD_GAP = 40;
const ROW_LEFT = 140; // (1920 - (4*380 + 3*40)) / 2 = 140

function slotToX(slot: number): number {
  return ROW_LEFT + slot * (CARD_W + CARD_GAP);
}

export const Act4VideoSetFlow: React.FC = () => {
  const frame = useCurrentFrame();
  const { fps } = useVideoConfig();

  const headerSpring = spring({
    fps,
    frame,
    config: { damping: 16, stiffness: 165 },
  });

  // Shuffle animation: 150..192 moves cards from [0,1,2,3] -> [2,0,3,1]
  // Snap back: 250..290 returns to [0,1,2,3]
  const shuffleForward = interpolate(frame, [150, 192], [0, 1], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
    easing: Easing.inOut(Easing.cubic),
  });
  const snapBack = spring({
    fps,
    frame: Math.max(0, frame - 250),
    config: { damping: 14, stiffness: 170 },
  });

  const isChaosPhase = frame >= 158 && frame < 256;
  const isVerifiedPhase = frame >= 260;

  // Chaos caption (154..252)
  const captionOpacity =
    interpolate(frame, [154, 170], [0, 1], {
      extrapolateLeft: "clamp",
      extrapolateRight: "clamp",
    }) *
    interpolate(frame, [242, 256], [1, 0], {
      extrapolateLeft: "clamp",
      extrapolateRight: "clamp",
    });

  // Cyan laser scan beam sweeping across all 4 cards (188..244)
  const laserActive = frame >= 186 && frame <= 246;
  const laserX = interpolate(frame, [188, 244], [90, 1830], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
    easing: Easing.inOut(Easing.quad),
  });

  // Bottom workflow bar active dot progress across 4 steps
  const stepProgress = interpolate(frame, [16, 296], [0, 3], {
    extrapolateLeft: "clamp",
    extrapolateRight: "clamp",
  });

  return (
    <AbsoluteFill
      style={{
        padding: "82px 96px",
        overflow: "hidden",
      }}
    >
      {/* Top Header */}
      <div
        style={{
          display: "flex",
          justifyContent: "space-between",
          alignItems: "flex-end",
          gap: 32,
          opacity: clamp01(headerSpring),
          transform: `translate3d(0, ${((1 - headerSpring) * 20).toFixed(1)}px, 0)`,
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
            {ACTS.videoset.label}
          </div>
          <h1
            style={{
              margin: 0,
              fontFamily: FONTS.display,
              fontSize: 68,
              fontWeight: 700,
              letterSpacing: "-0.02em",
              lineHeight: 1.05,
              color: COLORS.textPrimary,
            }}
          >
            BÖL. <span style={{ color: COLORS.cyan }}>YÜKLE.</span>{" "}
            <span
              style={{
                color: isVerifiedPhase ? COLORS.mint : COLORS.goldBright,
                textShadow: isVerifiedPhase
                  ? "0 0 26px rgba(138, 215, 176, 0.42)"
                  : "0 0 26px rgba(245, 183, 73, 0.35)",
              }}
            >
              GERİ AL.
            </span>
          </h1>
        </div>
      </div>

      {/* 4 Floating 3D Obsidian Part Cards */}
      <div
        style={{
          position: "absolute",
          left: 0,
          right: 0,
          top: 288,
          height: 410,
        }}
      >
        {PART_CARDS.map((card) => {
          const burstSpring = spring({
            fps,
            frame: Math.max(0, frame - (8 + card.index * 8)),
            config: { damping: 14, stiffness: 160 },
          });

          const origX = slotToX(card.index);
          const shufX = slotToX(SHUFFLED_SLOTS[card.index]);
          const forwardX = interpolate(shuffleForward, [0, 1], [origX, shufX]);
          const currentX =
            frame >= 250
              ? interpolate(snapBack, [0, 1], [shufX, origX])
              : forwardX;

          // Subtle crossing arc in Y so shuffling cards never collide flatly
          const arcDir = card.index % 2 === 0 ? -1 : 1;
          const forwardArc =
            frame >= 150 && frame < 250
              ? Math.sin(shuffleForward * Math.PI) * 34 * arcDir
              : 0;
          const returnArc =
            frame >= 250 && frame < 305
              ? Math.sin(clamp01(snapBack) * Math.PI) * 28 * -arcDir
              : 0;

          const floatY = Math.sin(frame * 0.05 + card.index * 1.3) * 5;
          const cardY =
            (1 - burstSpring) * 60 + forwardArc + returnArc + floatY;
          const cardCenter = currentX + CARD_W * 0.5;
          const isScanned =
            laserActive && Math.abs(laserX - cardCenter) < 165;
          const hasBeenScanned =
            frame >= 188 &&
            frame <= 258 &&
            laserX >= cardCenter - 40;

          const verifiedDelay = 262 + card.index * 7;
          const verifiedSpring = spring({
            fps,
            frame: Math.max(0, frame - verifiedDelay),
            config: { damping: 13, stiffness: 185 },
          });

          const rotY = interpolate(card.index, [0, 3], [5, -5]);

          return (
            <div
              key={card.index}
              style={{
                position: "absolute",
                left: 0,
                top: 0,
                width: CARD_W,
                opacity: clamp01(burstSpring),
                transform: `translate3d(${currentX.toFixed(1)}px, ${cardY.toFixed(1)}px, 0) perspective(1200px) rotateY(${rotY.toFixed(1)}deg) scale(${(0.86 + burstSpring * 0.14).toFixed(4)})`,
              }}
            >
              <GlassCard
                accent={
                  isVerifiedPhase
                    ? "mint"
                    : isScanned || hasBeenScanned
                      ? "cyan"
                      : isChaosPhase
                        ? "gold"
                        : "cyan"
                }
                glow={isVerifiedPhase || isScanned}
                padding={18}
                borderRadius={20}
                style={{
                  display: "flex",
                  flexDirection: "column",
                  gap: 14,
                }}
              >
                {/* Card Top Meta Row */}
                <div
                  style={{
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
                      letterSpacing: "0.06em",
                      color: isChaosPhase
                        ? COLORS.goldBright
                        : isVerifiedPhase
                          ? COLORS.mint
                          : COLORS.textPrimary,
                    }}
                  >
                    {isChaosPhase ? card.scrambledName : card.label}
                  </span>

                  <span
                    style={{
                      padding: "4px 10px",
                      borderRadius: 999,
                      backgroundColor: "rgba(100, 211, 220, 0.12)",
                      border: "1px solid rgba(100, 211, 220, 0.34)",
                      fontFamily: FONTS.mono,
                      fontSize: 12,
                      fontWeight: 600,
                      color: COLORS.cyanBright,
                    }}
                  >
                    1080p
                  </span>
                </div>

                {/* Real YouTube-returned texture preview */}
                <div
                  style={{
                    position: "relative",
                    width: "100%",
                    height: 192,
                    borderRadius: 12,
                    overflow: "hidden",
                    border: "1px solid rgba(100, 211, 220, 0.25)",
                    backgroundColor: "#050A0C",
                  }}
                >
                  <Img
                    src={staticFile(card.imagePath)}
                    style={{
                      width: "100%",
                      height: "100%",
                      objectFit: "cover",
                      imageRendering: "pixelated",
                    }}
                  />

                  {/* Subtle scan highlight inside preview when laser sweeps */}
                  {isScanned && (
                    <div
                      style={{
                        position: "absolute",
                        inset: 0,
                        backgroundColor: "rgba(100, 211, 220, 0.22)",
                        boxShadow: "inset 0 0 28px rgba(100, 211, 220, 0.7)",
                      }}
                    />
                  )}

                  {/* Verified Mint Checkmark Overlay */}
                  {frame >= verifiedDelay && (
                    <div
                      style={{
                        position: "absolute",
                        right: 10,
                        bottom: 10,
                        width: 38,
                        height: 38,
                        borderRadius: "50%",
                        backgroundColor: "rgba(8, 14, 17, 0.92)",
                        border: `2px solid ${COLORS.mint}`,
                        boxShadow: `0 0 18px ${COLORS.mintGlow}`,
                        display: "flex",
                        alignItems: "center",
                        justifyContent: "center",
                        transform: `scale(${verifiedSpring.toFixed(4)})`,
                      }}
                    >
                      <svg width={20} height={20} viewBox="0 0 20 20">
                        <path
                          d="M4.5 10.5 L8.2 14.2 L15.5 6.5"
                          fill="none"
                          stroke={COLORS.mint}
                          strokeWidth={2.6}
                          strokeLinecap="round"
                          strokeLinejoin="round"
                        />
                      </svg>
                    </div>
                  )}
                </div>

                {/* Embedded VSXSET01 Envelope Badge Row */}
                <div
                  style={{
                    display: "flex",
                    justifyContent: "space-between",
                    alignItems: "center",
                  }}
                >
                  <div
                    style={{
                      padding: "5px 11px",
                      borderRadius: 8,
                      backgroundColor:
                        isScanned || hasBeenScanned
                          ? "rgba(100, 211, 220, 0.24)"
                          : "rgba(100, 211, 220, 0.1)",
                      border: `1px solid ${
                        isScanned || hasBeenScanned
                          ? COLORS.cyanBright
                          : "rgba(100, 211, 220, 0.28)"
                      }`,
                      boxShadow: isScanned
                        ? "0 0 18px rgba(100, 211, 220, 0.72)"
                        : "none",
                      fontFamily: FONTS.mono,
                      fontSize: 13,
                      fontWeight: 700,
                      letterSpacing: "0.08em",
                      color:
                        isScanned || hasBeenScanned
                          ? COLORS.cyanBright
                          : COLORS.cyan,
                    }}
                  >
                    {VERIFIED_DATA.setEnvelopeMagic}
                  </div>

                  <span
                    style={{
                      fontFamily: FONTS.mono,
                      fontSize: 12,
                      fontWeight: 600,
                      color: isVerifiedPhase
                        ? COLORS.mint
                        : hasBeenScanned
                          ? COLORS.cyanBright
                          : COLORS.textMuted,
                    }}
                  >
                    {isVerifiedPhase
                      ? "DOĞRULANDI"
                      : hasBeenScanned
                        ? "BAŞLIK OKUNDU"
                        : `BLOK #${card.index + 1}`}
                  </span>
                </div>
              </GlassCard>
            </div>
          );
        })}

        {/* Cyan Laser Scan Beam (186..246) */}
        {laserActive && (
          <div
            style={{
              position: "absolute",
              top: -32,
              bottom: -32,
              left: laserX,
              width: 6,
              transform: "translateX(-50%)",
              pointerEvents: "none",
              backgroundImage: `linear-gradient(180deg, rgba(100, 211, 220, 0) 0%, ${COLORS.cyanBright} 18%, #FFFFFF 50%, ${COLORS.cyanBright} 82%, rgba(100, 211, 220, 0) 100%)`,
              boxShadow: `0 0 28px ${COLORS.cyan}, 0 0 64px rgba(100, 211, 220, 0.65)`,
            }}
          />
        )}
      </div>

      {/* Centered Chaos & Header-Read Caption Pill */}
      {frame >= 152 && frame <= 260 && (
        <div
          style={{
            position: "absolute",
            left: 0,
            right: 0,
            top: 726,
            display: "flex",
            justifyContent: "center",
            opacity: captionOpacity,
            transform: `scale(${(0.95 + 0.05 * captionOpacity).toFixed(4)})`,
          }}
        >
          <GlassCard
            accent="gold"
            glow
            padding="12px 26px"
            borderRadius={999}
            style={{ display: "flex", alignItems: "center", gap: 12 }}
          >
            <div
              style={{
                width: 9,
                height: 9,
                borderRadius: "50%",
                backgroundColor: COLORS.goldBright,
                boxShadow: `0 0 10px ${COLORS.gold}`,
              }}
            />
            <span
              style={{
                fontFamily: FONTS.mono,
                fontSize: 17,
                fontWeight: 700,
                letterSpacing: "0.08em",
                color: COLORS.goldBright,
              }}
            >
              DOSYA ADI DEĞİŞSE DE · SIRA KARIŞSA DA
            </span>
          </GlassCard>
        </div>
      )}

      {/* Bottom Glass Workflow Bar */}
      <div
        style={{
          position: "absolute",
          left: 140,
          right: 140,
          bottom: 84,
          display: "flex",
          flexDirection: "column",
          gap: 12,
        }}
      >
        <GlassCard
          accent={isVerifiedPhase ? "mint" : "cyan"}
          glow={isVerifiedPhase}
          padding="20px 30px"
          borderRadius={20}
        >
          {/* Progress Rail & Animated Active Dot */}
          <div
            style={{
              position: "relative",
              height: 4,
              margin: "0 92px 16px 92px",
              borderRadius: 999,
              backgroundColor: "rgba(102, 126, 136, 0.28)",
            }}
          >
            <div
              style={{
                width: `${((stepProgress / 3) * 100).toFixed(2)}%`,
                height: "100%",
                borderRadius: 999,
                backgroundImage: isVerifiedPhase
                  ? `linear-gradient(90deg, ${COLORS.cyan} 0%, ${COLORS.mint} 100%)`
                  : `linear-gradient(90deg, ${COLORS.cyan} 0%, ${COLORS.cyanBright} 100%)`,
              }}
            />
            <div
              style={{
                position: "absolute",
                top: "50%",
                left: `${((stepProgress / 3) * 100).toFixed(2)}%`,
                width: 14,
                height: 14,
                borderRadius: "50%",
                transform: "translate(-50%, -50%)",
                backgroundColor: isVerifiedPhase ? COLORS.mint : COLORS.cyanBright,
                boxShadow: `0 0 16px ${isVerifiedPhase ? COLORS.mint : COLORS.cyan}`,
              }}
            />
          </div>

          {/* 4 Step Labels */}
          <div
            style={{
              display: "grid",
              gridTemplateColumns: "repeat(4, 1fr)",
              gap: 16,
              textAlign: "center",
            }}
          >
            {WORKFLOW_STEPS.map((label, idx) => {
              const reached = stepProgress >= idx - 0.15;
              const isCurrent = Math.abs(stepProgress - idx) < 0.55;
              const color =
                isVerifiedPhase && idx === 3
                  ? COLORS.mint
                  : isCurrent
                    ? COLORS.cyanBright
                    : reached
                      ? COLORS.textPrimary
                      : COLORS.textMuted;

              return (
                <div
                  key={label}
                  style={{
                    fontFamily: FONTS.sans,
                    fontSize: 17,
                    fontWeight: isCurrent || (isVerifiedPhase && idx === 3) ? 700 : 500,
                    color,
                  }}
                >
                  {label}
                </div>
              );
            })}
          </div>
        </GlassCard>

        <div
          style={{
            display: "flex",
            justifyContent: "flex-end",
          }}
        >
          <div
            style={{
              padding: "6px 14px",
              borderRadius: 999,
              backgroundColor: "rgba(16, 25, 29, 0.72)",
              border: `1px solid ${COLORS.glassBorder}`,
              fontFamily: FONTS.mono,
              fontSize: 13,
              color: COLORS.textMuted,
            }}
          >
            OAuth / API Kurulumu Gerekmez · yt-dlp Entegre
          </div>
        </div>
      </div>
    </AbsoluteFill>
  );
};
