import React from "react";
import { Easing, interpolate, spring, useVideoConfig } from "remotion";
import { COLORS, FONTS, clamp01 } from "../theme";
import { SignalRail } from "./SignalRail";

type PartStatus = "pending" | "active" | "verified";

const PART_TIMINGS: ReadonlyArray<{ activeAt: number; verifiedAt: number }> = [
  { activeAt: 20, verifiedAt: 48 },
  { activeAt: 48, verifiedAt: 76 },
  { activeAt: 76, verifiedAt: 104 },
  { activeAt: 104, verifiedAt: 130 },
];

function getPartStatus(partIndex: number, localFrame: number): PartStatus {
  const timing = PART_TIMINGS[partIndex];
  if (!timing) return "pending";
  if (localFrame >= timing.verifiedAt) return "verified";
  if (localFrame >= timing.activeAt) return "active";
  return "pending";
}

const NavIcon: React.FC<{
  kind: "home" | "create" | "recover" | "recent" | "advanced";
  color: string;
}> = ({ kind, color }) => {
  return (
    <svg width={15} height={15} viewBox="0 0 20 20" fill="none">
      {kind === "home" && (
        <>
          <path
            d="M3 9L10 3L17 9M5 8.5V17H15V8.5"
            stroke={color}
            strokeWidth={1.6}
            strokeLinecap="round"
            strokeLinejoin="round"
          />
          <rect
            x={8.5}
            y={12}
            width={3}
            height={5}
            stroke={color}
            strokeWidth={1.4}
          />
        </>
      )}
      {kind === "create" && (
        <>
          <rect
            x={4}
            y={3}
            width={12}
            height={14}
            rx={2}
            stroke={color}
            strokeWidth={1.6}
          />
          <path
            d="M10 7V13M7 10H13"
            stroke={color}
            strokeWidth={1.6}
            strokeLinecap="round"
          />
        </>
      )}
      {kind === "recover" && (
        <path
          d="M15.8 7.5A6 6 0 1 0 15.8 12.5M4.5 3.5V8H9"
          stroke={color}
          strokeWidth={1.6}
          strokeLinecap="round"
          strokeLinejoin="round"
        />
      )}
      {kind === "recent" && (
        <>
          <rect
            x={3}
            y={4}
            width={14}
            height={12}
            rx={2}
            stroke={color}
            strokeWidth={1.6}
          />
          <path
            d="M6 7.5H14M6 10H14M6 12.5H14"
            stroke={color}
            strokeWidth={1.4}
            strokeLinecap="round"
          />
        </>
      )}
      {kind === "advanced" && (
        <>
          <circle cx={10} cy={10} r={4.5} stroke={color} strokeWidth={1.5} />
          <circle cx={10} cy={10} r={1.5} fill={color} />
          <path
            d="M10 3V5M10 15V17M3 10H5M15 10H17M5.1 5.1L6.5 6.5M13.5 13.5L14.9 14.9M14.9 5.1L13.5 6.5M6.5 13.5L5.1 14.9"
            stroke={color}
            strokeWidth={1.4}
            strokeLinecap="round"
          />
        </>
      )}
    </svg>
  );
};

const ArchiveRelicGraphic: React.FC<{
  localFrame: number;
  allVerified: boolean;
}> = ({ localFrame, allVerified }) => {
  // Deterministic 9x9 glyph grid matching src/visual_components.cpp VidStoreXArchiveRelic
  const seedMod = 41;
  const cells: React.ReactNode[] = [];
  for (let row = 0; row < 9; row++) {
    for (let col = 0; col < 9; col++) {
      const bit = (row * 29 + col * 17 + seedMod) % 23;
      const isLit = bit < 13;
      const scanWave = Math.sin(localFrame * 0.14 - row * 0.45 - col * 0.3);
      const cellOpacity = isLit
        ? allVerified
          ? 0.88
          : 0.62 + 0.28 * Math.max(0, scanWave)
        : 0.1;
      const cellColor = allVerified && isLit ? COLORS.mint : COLORS.cyan;
      cells.push(
        <div
          key={`${row}-${col}`}
          style={{
            width: 8,
            height: 8,
            borderRadius: 1.5,
            backgroundColor: cellColor,
            opacity: cellOpacity,
            boxShadow:
              isLit && (allVerified || scanWave > 0.6)
                ? `0 0 6px ${allVerified ? COLORS.mintGlow : "rgba(100,211,220,0.45)"}`
                : "none",
          }}
        />
      );
    }
  }

  const floatY = Math.sin(localFrame * 0.05) * 3;
  const highlightX = interpolate(
    (localFrame % 120) / 120,
    [0, 1],
    [25, 85]
  );

  return (
    <div
      style={{
        position: "relative",
        width: 280,
        height: 214,
        display: "flex",
        alignItems: "center",
        justifyContent: "center",
      }}
    >
      {/* Elliptical ground cyan glow */}
      <div
        style={{
          position: "absolute",
          bottom: 10,
          left: "50%",
          width: 220,
          height: 52,
          transform: "translateX(-50%)",
          background: allVerified
            ? "radial-gradient(ellipse at center, rgba(138, 215, 176, 0.34) 0%, rgba(138, 215, 176, 0) 72%)"
            : "radial-gradient(ellipse at center, rgba(100, 211, 220, 0.28) 0%, rgba(100, 211, 220, 0) 72%)",
          pointerEvents: "none",
        }}
      />

      {/* 3 stacked 3D perspective glass panes (layer 2 -> 1 -> 0) */}
      {[2, 1, 0].map((layer) => {
        const isFront = layer === 0;
        const offsetX = 22 - layer * 22;
        const offsetY = -4 - layer * 7 + (isFront ? floatY : floatY * 0.5);
        const scale = 1 - layer * 0.045;
        const borderColor = isFront
          ? allVerified
            ? "rgba(138, 215, 176, 0.8)"
            : "rgba(100, 211, 220, 0.78)"
          : "rgba(100, 211, 220, 0.34)";

        return (
          <div
            key={layer}
            style={{
              position: "absolute",
              width: 144,
              height: 176,
              borderRadius: 12,
              background: isFront
                ? "linear-gradient(145deg, #28434C 0%, #0B181E 45%, #15313A 100%)"
                : "linear-gradient(145deg, rgba(40,67,76,0.68) 0%, rgba(11,24,30,0.75) 55%, rgba(21,49,58,0.68) 100%)",
              border: `1.5px solid ${borderColor}`,
              boxShadow: isFront
                ? allVerified
                  ? "0 18px 40px rgba(0,0,0,0.65), 0 0 24px rgba(138, 215, 176, 0.22)"
                  : "0 18px 40px rgba(0,0,0,0.65), 0 0 24px rgba(100, 211, 220, 0.16)"
                : "0 10px 24px rgba(0,0,0,0.45)",
              transform: `translate(${offsetX}px, ${offsetY}px) perspective(680px) rotateY(-21deg) rotateX(8deg) rotateZ(-3.5deg) scale(${scale})`,
              padding: "14px 14px 12px 14px",
              display: "flex",
              flexDirection: "column",
              justifyContent: "space-between",
              overflow: "hidden",
            }}
          >
            {isFront && (
              <>
                {/* Specular light highlight */}
                <div
                  style={{
                    position: "absolute",
                    inset: 0,
                    background: `radial-gradient(circle at ${highlightX}% 22%, rgba(225, 255, 255, 0.20) 0%, rgba(225, 255, 255, 0) 68%)`,
                    pointerEvents: "none",
                  }}
                />
                {/* 9x9 matrix */}
                <div
                  style={{
                    display: "grid",
                    gridTemplateColumns: "repeat(9, 8px)",
                    gap: 4.5,
                    justifyContent: "center",
                    position: "relative",
                    zIndex: 1,
                  }}
                >
                  {cells}
                </div>
                {/* Divider & RQ / 04 footer */}
                <div style={{ position: "relative", zIndex: 1 }}>
                  <div
                    style={{
                      height: 1,
                      backgroundColor: COLORS.textDim,
                      opacity: 0.65,
                      marginBottom: 7,
                    }}
                  />
                  <div
                    style={{
                      display: "flex",
                      justifyContent: "space-between",
                      alignItems: "center",
                      fontFamily: FONTS.mono,
                      fontSize: 11,
                      fontWeight: 700,
                      letterSpacing: "0.08em",
                      color: allVerified ? COLORS.mint : COLORS.textSecondary,
                    }}
                  >
                    <span>RQ / 04</span>
                    <span style={{ opacity: 0.75 }}>SET</span>
                  </div>
                </div>
              </>
            )}
          </div>
        );
      })}
    </div>
  );
};

export const DesktopAppMockup: React.FC<{ localFrame: number }> = ({
  localFrame,
}) => {
  const { fps } = useVideoConfig();
  const progressRatio = clamp01(
    interpolate(localFrame, [20, 130], [0, 1], {
      easing: Easing.inOut(Easing.cubic),
      extrapolateLeft: "clamp",
      extrapolateRight: "clamp",
    })
  );
  const percent = Math.round(progressRatio * 100);
  const completedBlocks = Math.round(progressRatio * 1024);
  const allVerified = localFrame >= 130;

  const badgeSpring = spring({
    frame: Math.max(0, localFrame - 130),
    fps,
    config: { damping: 14, stiffness: 180 },
  });

  const navItems: Array<{
    label: string;
    kind: "home" | "create" | "recover" | "recent" | "advanced";
    selected?: boolean;
  }> = [
    { label: "Ana Sayfa", kind: "home" },
    { label: "Oluştur", kind: "create" },
    { label: "Kurtar", kind: "recover", selected: true },
    { label: "Son Kullanılanlar", kind: "recent" },
    { label: "Gelişmiş", kind: "advanced" },
  ];

  // Deterministic traveling pulse along flow arrows
  const packetPhase = ((localFrame % 36) / 36) * 100;

  return (
    <div
      style={{
        width: 1420,
        height: 700,
        backgroundColor: COLORS.obsidianBase,
        border: `1px solid ${COLORS.glassBorder}`,
        borderRadius: 18,
        position: "relative",
        overflow: "hidden",
        display: "flex",
        flexDirection: "column",
        boxShadow:
          "0 40px 100px rgba(0, 0, 0, 0.85), 0 0 60px rgba(100, 211, 220, 0.12)",
      }}
    >
      {/* VidStoreXAmbientCanvas bottom-right & top-right ambient radial glows */}
      <div
        style={{
          position: "absolute",
          inset: 0,
          background:
            "radial-gradient(circle at 78% 114%, rgba(100, 211, 220, 0.16) 0%, rgba(100, 211, 220, 0) 56%), radial-gradient(circle at 100% 16%, rgba(100, 211, 220, 0.09) 0%, rgba(100, 211, 220, 0) 40%)",
          pointerEvents: "none",
        }}
      />

      {/* Inner top specular 1px line (VidStoreXGlassFrame fidelity) */}
      <div
        style={{
          position: "absolute",
          top: 0,
          left: 24,
          right: 24,
          height: 1,
          background:
            "linear-gradient(90deg, rgba(234,255,255,0) 0%, rgba(234,255,255,0.28) 50%, rgba(234,255,255,0) 100%)",
          pointerEvents: "none",
        }}
      />

      {/* Window Top Bar (applicationHeader) */}
      <div
        style={{
          height: 70,
          padding: "0 28px",
          borderBottom: `1px solid ${COLORS.glassBorder}`,
          background:
            "linear-gradient(180deg, rgba(16, 25, 29, 0.88) 0%, rgba(8, 14, 17, 0.72) 100%)",
          display: "flex",
          alignItems: "center",
          justifyContent: "space-between",
          position: "relative",
          zIndex: 2,
        }}
      >
        {/* Left: Brand + version + SignalRail */}
        <div style={{ display: "flex", alignItems: "center", gap: 14 }}>
          <div
            style={{
              width: 10,
              height: 10,
              borderRadius: "50%",
              backgroundColor: allVerified ? COLORS.mint : COLORS.cyan,
              boxShadow: `0 0 10px ${allVerified ? COLORS.mint : COLORS.cyan}`,
            }}
          />
          <span
            style={{
              fontFamily: FONTS.display,
              fontSize: 21,
              fontWeight: 700,
              letterSpacing: "0.08em",
              color: COLORS.textPrimary,
            }}
          >
            RELIQUARY
          </span>
          <span
            style={{
              fontFamily: FONTS.mono,
              fontSize: 12,
              fontWeight: 700,
              color: COLORS.cyan,
              backgroundColor: COLORS.surfaceSelected,
              border: "1px solid rgba(100, 211, 220, 0.32)",
              borderRadius: 7,
              padding: "3px 8px",
            }}
          >
            v1.5.0
          </span>
          <div style={{ marginLeft: 4 }}>
            <SignalRail
              width={86}
              height={8}
              mode={allVerified ? "mint" : "mixed"}
              activeCount={allVerified ? 12 : 9}
              pulse
            />
          </div>
        </div>

        {/* Center: Qt 6 Nav Tabs */}
        <div style={{ display: "flex", alignItems: "center", gap: 6 }}>
          {navItems.map((item) => {
            const selected = Boolean(item.selected);
            return (
              <div
                key={item.label}
                style={{
                  display: "flex",
                  alignItems: "center",
                  gap: 8,
                  padding: "8px 14px",
                  borderRadius: 8,
                  backgroundColor: selected
                    ? COLORS.surfaceSelected
                    : "transparent",
                  borderBottom: selected
                    ? `2px solid ${COLORS.cyan}`
                    : "2px solid transparent",
                  color: selected ? COLORS.textPrimary : COLORS.textSecondary,
                  fontFamily: FONTS.sans,
                  fontSize: 13.5,
                  fontWeight: 600,
                }}
              >
                <NavIcon
                  kind={item.kind}
                  color={selected ? COLORS.cyan : COLORS.textSecondary}
                />
                <span>{item.label}</span>
              </div>
            );
          })}
        </div>

        {/* Right: TR | EN language pill */}
        <div
          style={{
            display: "flex",
            alignItems: "center",
            backgroundColor: COLORS.obsidianDeep,
            border: `1px solid ${COLORS.glassBorder}`,
            borderRadius: 9,
            padding: 3,
            gap: 2,
          }}
        >
          <span
            style={{
              fontFamily: FONTS.mono,
              fontSize: 12,
              fontWeight: 700,
              padding: "4px 10px",
              borderRadius: 6,
              backgroundColor: COLORS.surfaceSelected,
              color: COLORS.cyanBright,
            }}
          >
            TR
          </span>
          <span
            style={{
              fontFamily: FONTS.mono,
              fontSize: 12,
              fontWeight: 600,
              padding: "4px 10px",
              borderRadius: 6,
              color: COLORS.textMuted,
            }}
          >
            EN
          </span>
        </div>
      </div>

      {/* Main 2-column content */}
      <div
        style={{
          flex: 1,
          padding: "26px 32px",
          display: "grid",
          gridTemplateColumns: "460px 1fr",
          gap: 26,
          position: "relative",
          zIndex: 2,
        }}
      >
        {/* Left Column: Live Video Set Recovery card */}
        <div
          style={{
            borderRadius: 16,
            background:
              "linear-gradient(155deg, rgba(16, 25, 29, 0.90) 0%, rgba(8, 14, 17, 0.92) 100%)",
            border: `1px solid ${
              allVerified ? "rgba(138, 215, 176, 0.42)" : COLORS.glassBorder
            }`,
            boxShadow:
              "inset 0 1px 0 rgba(234, 255, 255, 0.12), 0 12px 32px rgba(0, 0, 0, 0.4)",
            padding: "24px 26px",
            display: "flex",
            flexDirection: "column",
            justifyContent: "space-between",
          }}
        >
          <div>
            <div
              style={{
                fontFamily: FONTS.mono,
                fontSize: 11.5,
                fontWeight: 700,
                letterSpacing: "0.14em",
                color: COLORS.cyan,
                marginBottom: 8,
              }}
            >
              CANLI VİDEO SETİ KURTARMA
            </div>
            <div
              style={{
                fontFamily: FONTS.display,
                fontSize: 24,
                fontWeight: 700,
                color: COLORS.textPrimary,
                marginBottom: 4,
              }}
            >
              reliquary-backup-32mib.bin
            </div>
            <div
              style={{
                fontFamily: FONTS.mono,
                fontSize: 12.5,
                color: COLORS.textMuted,
              }}
            >
              VSXSET01 · 4 Parça · High Capacity · 32 MiB
            </div>
          </div>

          {/* VidStoreXArchiveRelic */}
          <div
            style={{
              display: "flex",
              justifyContent: "center",
              alignItems: "center",
              margin: "6px 0",
            }}
          >
            <ArchiveRelicGraphic
              localFrame={localFrame}
              allVerified={allVerified}
            />
          </div>

          {/* Bottom verification badge + trust metadata */}
          <div style={{ display: "flex", flexDirection: "column", gap: 12 }}>
            <div
              style={{
                display: "flex",
                alignItems: "center",
                justifyContent: "space-between",
                padding: "11px 14px",
                borderRadius: 11,
                backgroundColor: allVerified
                  ? "rgba(138, 215, 176, 0.14)"
                  : "rgba(100, 211, 220, 0.10)",
                border: `1px solid ${
                  allVerified
                    ? "rgba(138, 215, 176, 0.55)"
                    : "rgba(100, 211, 220, 0.35)"
                }`,
                transform: allVerified
                  ? `scale(${interpolate(badgeSpring, [0, 1], [0.96, 1])})`
                  : "scale(1)",
              }}
            >
              <div style={{ display: "flex", alignItems: "center", gap: 9 }}>
                {allVerified ? (
                  <svg width={18} height={18} viewBox="0 0 20 20" fill="none">
                    <circle
                      cx={10}
                      cy={10}
                      r={8.5}
                      fill={COLORS.mint}
                      fillOpacity={0.22}
                      stroke={COLORS.mint}
                      strokeWidth={1.6}
                    />
                    <path
                      d="M6.2 10.3L8.8 12.9L13.9 7.5"
                      stroke={COLORS.mint}
                      strokeWidth={2}
                      strokeLinecap="round"
                      strokeLinejoin="round"
                    />
                  </svg>
                ) : (
                  <div
                    style={{
                      width: 10,
                      height: 10,
                      borderRadius: "50%",
                      backgroundColor: COLORS.cyan,
                      opacity: 0.65 + 0.35 * Math.sin(localFrame * 0.25),
                    }}
                  />
                )}
                <span
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 13.5,
                    fontWeight: 700,
                    letterSpacing: "0.06em",
                    color: allVerified ? COLORS.mint : COLORS.cyanBright,
                  }}
                >
                  {allVerified
                    ? "SHA-256 DOĞRULANDI"
                    : "PARÇALAR İŞLENİYOR..."}
                </span>
              </div>
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 12,
                  fontWeight: 700,
                  color: allVerified ? COLORS.mint : COLORS.textMuted,
                }}
              >
                {allVerified ? "%100" : `${percent}%`}
              </span>
            </div>

            <div
              style={{
                display: "flex",
                justifyContent: "space-between",
                fontFamily: FONTS.mono,
                fontSize: 11.5,
                color: COLORS.textMuted,
              }}
            >
              <span>Config: 538F2B009FAB</span>
              <span>XChaCha20 · Wirehair FEC</span>
            </div>
          </div>
        </div>

        {/* Right Column: Live Processing Panel */}
        <div
          style={{
            display: "flex",
            flexDirection: "column",
            gap: 20,
          }}
        >
          {/* Top card: VidStoreXPartGrid + VidStoreXBlockProgress */}
          <div
            style={{
              borderRadius: 16,
              background:
                "linear-gradient(155deg, rgba(16, 25, 29, 0.90) 0%, rgba(8, 14, 17, 0.92) 100%)",
              border: `1px solid ${COLORS.glassBorder}`,
              boxShadow: "inset 0 1px 0 rgba(234, 255, 255, 0.12)",
              padding: "22px 26px",
              display: "flex",
              flexDirection: "column",
              gap: 20,
            }}
          >
            {/* Header */}
            <div
              style={{
                display: "flex",
                justifyContent: "space-between",
                alignItems: "center",
              }}
            >
              <div>
                <div
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 11.5,
                    fontWeight: 700,
                    letterSpacing: "0.14em",
                    color: COLORS.cyan,
                    marginBottom: 4,
                  }}
                >
                  CANLI İŞLEM PANELİ · VIDSTOREX PART GRID
                </div>
                <div
                  style={{
                    fontFamily: FONTS.display,
                    fontSize: 19,
                    fontWeight: 700,
                    color: COLORS.textPrimary,
                  }}
                >
                  Video Seti Parça & Blok Doğrulama
                </div>
              </div>
              <div
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 28,
                  fontWeight: 700,
                  color: allVerified ? COLORS.mint : COLORS.cyanBright,
                }}
              >
                %{percent}
              </div>
            </div>

            {/* VidStoreXPartGrid (4 rounded numbered part squares 1..4) */}
            <div
              style={{
                display: "grid",
                gridTemplateColumns: "repeat(4, 1fr)",
                gap: 16,
              }}
            >
              {[0, 1, 2, 3].map((idx) => {
                const status = getPartStatus(idx, localFrame);
                const activePulse =
                  status === "active"
                    ? 0.68 + 0.32 * Math.sin(localFrame * 0.35 + idx)
                    : 1;
                const borderColor =
                  status === "verified"
                    ? COLORS.mint
                    : status === "active"
                      ? COLORS.cyan
                      : COLORS.glassBorder;
                const bg =
                  status === "verified"
                    ? "rgba(138, 215, 176, 0.18)"
                    : status === "active"
                      ? `rgba(100, 211, 220, ${0.22 * activePulse})`
                      : COLORS.surfaceRaised;

                return (
                  <div
                    key={idx}
                    style={{
                      height: 88,
                      borderRadius: 12,
                      backgroundColor: bg,
                      border: `${status === "active" ? 2 : 1.5}px solid ${borderColor}`,
                      boxShadow:
                        status === "verified"
                          ? "0 0 20px rgba(138, 215, 176, 0.22)"
                          : status === "active"
                            ? "0 0 22px rgba(100, 211, 220, 0.28)"
                            : "none",
                      padding: "10px 12px",
                      display: "flex",
                      flexDirection: "column",
                      justifyContent: "space-between",
                      position: "relative",
                    }}
                  >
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
                          fontSize: 16,
                          fontWeight: 800,
                          color:
                            status === "verified"
                              ? COLORS.mint
                              : status === "active"
                                ? COLORS.cyanBright
                                : COLORS.textMuted,
                        }}
                      >
                        {idx + 1}
                      </span>

                      {status === "verified" && (
                        <svg
                          width={20}
                          height={20}
                          viewBox="0 0 20 20"
                          fill="none"
                        >
                          <path
                            d="M4.5 10.2L8.4 14.1L15.8 6.4"
                            stroke={COLORS.mint}
                            strokeWidth={2.5}
                            strokeLinecap="round"
                            strokeLinejoin="round"
                          />
                        </svg>
                      )}
                      {status === "active" && (
                        <div
                          style={{
                            width: 10,
                            height: 10,
                            borderRadius: "50%",
                            backgroundColor: COLORS.cyanBright,
                            boxShadow: `0 0 10px ${COLORS.cyan}`,
                          }}
                        />
                      )}
                    </div>

                    <div
                      style={{
                        fontFamily: FONTS.mono,
                        fontSize: 11,
                        fontWeight: 600,
                        color:
                          status === "verified"
                            ? COLORS.mint
                            : status === "active"
                              ? COLORS.cyan
                              : COLORS.textDim,
                      }}
                    >
                      {status === "verified"
                        ? "DOĞRULANDI"
                        : status === "active"
                          ? "OKUNUYOR"
                          : "BEKLİYOR"}
                    </div>
                  </div>
                );
              })}
            </div>

            {/* VidStoreXBlockProgress */}
            <div style={{ display: "flex", flexDirection: "column", gap: 9 }}>
              <div
                style={{
                  display: "flex",
                  justifyContent: "space-between",
                  fontFamily: FONTS.mono,
                  fontSize: 12.5,
                  color: COLORS.textSecondary,
                }}
              >
                <span>VidStoreXBlockProgress · FEC & Blok Çözümleme</span>
                <span style={{ color: allVerified ? COLORS.mint : COLORS.cyan }}>
                  {completedBlocks} / 1024 blok
                </span>
              </div>

              <div
                style={{
                  height: 12,
                  borderRadius: 6,
                  backgroundColor: COLORS.glassBorder,
                  overflow: "hidden",
                  position: "relative",
                }}
              >
                <div
                  style={{
                    width: `${percent}%`,
                    height: "100%",
                    borderRadius: 6,
                    background: allVerified
                      ? `linear-gradient(90deg, ${COLORS.cyan} 0%, ${COLORS.mint} 100%)`
                      : `linear-gradient(90deg, ${COLORS.cyanPressed} 0%, ${COLORS.cyan} 70%, ${COLORS.mint} 100%)`,
                    boxShadow: allVerified
                      ? "0 0 16px rgba(138, 215, 176, 0.55)"
                      : "0 0 14px rgba(100, 211, 220, 0.45)",
                  }}
                />
              </div>
            </div>
          </div>

          {/* Bottom card: VidStoreXProcessingFlow (3-node data flow indicator) */}
          <div
            style={{
              flex: 1,
              borderRadius: 16,
              background:
                "linear-gradient(155deg, rgba(16, 25, 29, 0.90) 0%, rgba(8, 14, 17, 0.92) 100%)",
              border: `1px solid ${COLORS.glassBorder}`,
              boxShadow: "inset 0 1px 0 rgba(234, 255, 255, 0.12)",
              padding: "20px 26px",
              display: "flex",
              flexDirection: "column",
              justifyContent: "space-between",
            }}
          >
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
                  fontSize: 11.5,
                  fontWeight: 700,
                  letterSpacing: "0.14em",
                  color: COLORS.textMuted,
                }}
              >
                VERİ AKIŞ HATTI
              </span>
              <span
                style={{
                  fontFamily: FONTS.mono,
                  fontSize: 11.5,
                  color: allVerified ? COLORS.mint : COLORS.cyan,
                }}
              >
                VİDEOLAR → DOĞRULANMIŞ PARÇALAR → ORİJİNAL DOSYA
              </span>
            </div>

            {/* 3-Node Visual Pipeline */}
            <div
              style={{
                display: "flex",
                alignItems: "center",
                justifyContent: "space-between",
                gap: 14,
                margin: "6px 0",
              }}
            >
              {/* Node 1: VİDEOLAR */}
              <div
                style={{
                  flex: 1,
                  height: 114,
                  borderRadius: 10,
                  backgroundColor: COLORS.obsidianDeep,
                  border: `1.5px solid ${COLORS.glassBorderStrong}`,
                  padding: "12px 14px",
                  display: "flex",
                  flexDirection: "column",
                  justifyContent: "space-between",
                  alignItems: "center",
                }}
              >
                <span
                  style={{
                    fontFamily: FONTS.sans,
                    fontSize: 12.5,
                    fontWeight: 700,
                    letterSpacing: "0.06em",
                    color: COLORS.textPrimary,
                  }}
                >
                  VİDEOLAR
                </span>
                <div style={{ display: "flex", gap: 6 }}>
                  {[0, 1, 2, 3].map((i) => (
                    <div
                      key={i}
                      style={{
                        width: 26,
                        height: 36,
                        borderRadius: 4,
                        backgroundColor: COLORS.surfaceSelected,
                        border: `1px solid ${COLORS.cyan}`,
                        display: "flex",
                        alignItems: "center",
                        justifyContent: "center",
                        fontFamily: FONTS.mono,
                        fontSize: 10,
                        color: COLORS.cyanBright,
                      }}
                    >
                      P{i + 1}
                    </div>
                  ))}
                </div>
                <span
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 10.5,
                    color: COLORS.textMuted,
                  }}
                >
                  4 × 1080p MP4
                </span>
              </div>

              {/* Arrow 1 */}
              <div
                style={{
                  width: 48,
                  height: 16,
                  position: "relative",
                  display: "flex",
                  alignItems: "center",
                }}
              >
                <div
                  style={{
                    width: "100%",
                    height: 2.5,
                    backgroundColor: COLORS.cyan,
                    borderRadius: 2,
                  }}
                />
                {!allVerified && (
                  <div
                    style={{
                      position: "absolute",
                      left: `${packetPhase * 0.72}%`,
                      width: 8,
                      height: 8,
                      borderRadius: "50%",
                      backgroundColor: COLORS.cyanBright,
                      boxShadow: `0 0 10px ${COLORS.cyan}`,
                    }}
                  />
                )}
                <svg
                  width={12}
                  height={14}
                  viewBox="0 0 12 14"
                  style={{ position: "absolute", right: -2 }}
                >
                  <path
                    d="M2 2L10 7L2 12"
                    fill="none"
                    stroke={COLORS.cyan}
                    strokeWidth={2.5}
                    strokeLinecap="round"
                    strokeLinejoin="round"
                  />
                </svg>
              </div>

              {/* Node 2: DOĞRULANMIŞ PARÇALAR */}
              <div
                style={{
                  flex: 1.15,
                  height: 114,
                  borderRadius: 10,
                  backgroundColor: COLORS.obsidianDeep,
                  border: `1.5px solid ${
                    allVerified ? COLORS.mint : COLORS.cyan
                  }`,
                  padding: "12px 14px",
                  display: "flex",
                  flexDirection: "column",
                  justifyContent: "space-between",
                  alignItems: "center",
                }}
              >
                <span
                  style={{
                    fontFamily: FONTS.sans,
                    fontSize: 12,
                    fontWeight: 700,
                    letterSpacing: "0.05em",
                    color: COLORS.textPrimary,
                    textAlign: "center",
                  }}
                >
                  DOĞRULANMIŞ PARÇALAR
                </span>
                <div style={{ display: "flex", gap: 8 }}>
                  {[0, 1, 2, 3].map((idx) => {
                    const status = getPartStatus(idx, localFrame);
                    const c =
                      status === "verified"
                        ? COLORS.mint
                        : status === "active"
                          ? COLORS.cyan
                          : COLORS.glassBorderStrong;
                    return (
                      <div
                        key={idx}
                        style={{
                          width: 24,
                          height: 24,
                          borderRadius: 5,
                          backgroundColor:
                            status === "pending" ? COLORS.surfaceRaised : c,
                          border: `1.5px solid ${c}`,
                          display: "flex",
                          alignItems: "center",
                          justifyContent: "center",
                        }}
                      >
                        {status === "verified" && (
                          <svg
                            width={14}
                            height={14}
                            viewBox="0 0 16 16"
                            fill="none"
                          >
                            <path
                              d="M3.5 8.2L6.6 11.3L12.5 4.8"
                              stroke={COLORS.onCyan}
                              strokeWidth={2.2}
                              strokeLinecap="round"
                              strokeLinejoin="round"
                            />
                          </svg>
                        )}
                      </div>
                    );
                  })}
                </div>
                <span
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 10.5,
                    color: allVerified ? COLORS.mint : COLORS.textMuted,
                  }}
                >
                  {allVerified ? "4/4 Bütünlük Onaylı" : "Bloklar Birleştiriliyor"}
                </span>
              </div>

              {/* Arrow 2 */}
              <div
                style={{
                  width: 48,
                  height: 16,
                  position: "relative",
                  display: "flex",
                  alignItems: "center",
                }}
              >
                <div
                  style={{
                    width: "100%",
                    height: 2.5,
                    backgroundColor: allVerified ? COLORS.mint : COLORS.cyan,
                    borderRadius: 2,
                  }}
                />
                {!allVerified && (
                  <div
                    style={{
                      position: "absolute",
                      left: `${((packetPhase + 50) % 100) * 0.72}%`,
                      width: 8,
                      height: 8,
                      borderRadius: "50%",
                      backgroundColor: COLORS.mint,
                      boxShadow: `0 0 10px ${COLORS.mint}`,
                    }}
                  />
                )}
                <svg
                  width={12}
                  height={14}
                  viewBox="0 0 12 14"
                  style={{ position: "absolute", right: -2 }}
                >
                  <path
                    d="M2 2L10 7L2 12"
                    fill="none"
                    stroke={allVerified ? COLORS.mint : COLORS.cyan}
                    strokeWidth={2.5}
                    strokeLinecap="round"
                    strokeLinejoin="round"
                  />
                </svg>
              </div>

              {/* Node 3: ORİJİNAL DOSYA (vertical fill progress) */}
              <div
                style={{
                  flex: 1,
                  height: 114,
                  borderRadius: 10,
                  backgroundColor: COLORS.obsidianDeep,
                  border: `1.5px solid ${
                    allVerified ? COLORS.mint : COLORS.glassBorderStrong
                  }`,
                  padding: "12px 14px",
                  display: "flex",
                  flexDirection: "column",
                  justifyContent: "space-between",
                  alignItems: "center",
                  position: "relative",
                  overflow: "hidden",
                }}
              >
                {/* Bottom-up fill progress */}
                <div
                  style={{
                    position: "absolute",
                    left: 0,
                    right: 0,
                    bottom: 0,
                    height: `${percent}%`,
                    background: allVerified
                      ? "rgba(138, 215, 176, 0.16)"
                      : "rgba(100, 211, 220, 0.14)",
                    pointerEvents: "none",
                  }}
                />
                <span
                  style={{
                    fontFamily: FONTS.sans,
                    fontSize: 12.5,
                    fontWeight: 700,
                    letterSpacing: "0.05em",
                    color: COLORS.textPrimary,
                    position: "relative",
                    zIndex: 1,
                  }}
                >
                  ORİJİNAL DOSYA
                </span>
                <div
                  style={{
                    position: "relative",
                    zIndex: 1,
                    display: "flex",
                    alignItems: "center",
                    gap: 6,
                  }}
                >
                  <svg width={26} height={30} viewBox="0 0 26 30" fill="none">
                    <path
                      d="M3 2H17L23 8V28H3V2Z"
                      fill={COLORS.surfaceRaised}
                      stroke={allVerified ? COLORS.mint : COLORS.cyan}
                      strokeWidth={1.8}
                    />
                    <path
                      d="M17 2V8H23"
                      stroke={allVerified ? COLORS.mint : COLORS.cyan}
                      strokeWidth={1.6}
                    />
                    {allVerified && (
                      <path
                        d="M7.5 18L11.2 21.5L18.5 13.5"
                        stroke={COLORS.mint}
                        strokeWidth={2.2}
                        strokeLinecap="round"
                        strokeLinejoin="round"
                      />
                    )}
                  </svg>
                </div>
                <span
                  style={{
                    fontFamily: FONTS.mono,
                    fontSize: 10.5,
                    color: allVerified ? COLORS.mint : COLORS.textMuted,
                    position: "relative",
                    zIndex: 1,
                  }}
                >
                  {allVerified ? "Tam SHA-256 Eşleşti" : "Atomik Yazım"}
                </span>
              </div>
            </div>

            {/* Footer trust strip */}
            <div
              style={{
                display: "flex",
                justifyContent: "space-between",
                alignItems: "center",
                borderTop: `1px solid ${COLORS.glassBorder}`,
                paddingTop: 10,
                fontFamily: FONTS.mono,
                fontSize: 11.5,
                color: COLORS.textMuted,
              }}
            >
              <span>Tam dosya SHA-256 eşleşene kadar çıktı gizli kalır</span>
              <span style={{ color: COLORS.cyan }}>Atomik Güvenlik Kapısı</span>
            </div>
          </div>
        </div>
      </div>
    </div>
  );
};

export default DesktopAppMockup;
