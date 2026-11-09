import React from "react";
import "@fontsource/space-grotesk/500.css";
import "@fontsource/space-grotesk/600.css";
import "@fontsource/space-grotesk/700.css";
import "@fontsource/inter/400.css";
import "@fontsource/inter/500.css";
import "@fontsource/inter/600.css";
import "@fontsource/inter/700.css";
import "@fontsource/jetbrains-mono/400.css";
import "@fontsource/jetbrains-mono/500.css";
import "@fontsource/jetbrains-mono/700.css";

import {
  AbsoluteFill,
  Audio,
  Sequence,
  interpolate,
  staticFile,
  useCurrentFrame,
} from "remotion";
import {
  ACTS,
  ACT_CUT_FRAMES,
  COLORS,
  DURATION_FRAMES,
  FONTS,
} from "./theme";
import { ObsidianBackdrop } from "./components/ObsidianBackdrop";
import { TransitionFlash } from "./components/TransitionFlash";
import { Act1Hook } from "./scenes/Act1Hook";
import { Act2BrandReveal } from "./scenes/Act2BrandReveal";
import { Act3PixelEngine } from "./scenes/Act3PixelEngine";
import { Act4VideoSetFlow } from "./scenes/Act4VideoSetFlow";
import { Act5ObsidianUI } from "./scenes/Act5ObsidianUI";
import { Act6ProofSha256 } from "./scenes/Act6ProofSha256";
import { Act7ClimaxMontage } from "./scenes/Act7ClimaxMontage";
import { Act8Finale } from "./scenes/Act8Finale";

const ACT_LIST = [
  ACTS.hook,
  ACTS.brand,
  ACTS.engine,
  ACTS.videoset,
  ACTS.obsidianUi,
  ACTS.proof,
  ACTS.climax,
  ACTS.finale,
] as const;

export const ReliquaryPromo: React.FC = () => {
  const frame = useCurrentFrame();

  const currentIndex = ACT_LIST.findIndex(
    (act) => frame >= act.from && frame < act.from + act.durationInFrames
  );
  const actBadge = `ACT ${String((currentIndex >= 0 ? currentIndex : ACT_LIST.length - 1) + 1).padStart(2, "0")} / 08`;

  const chromeOpacity = interpolate(
    frame,
    [0, 18, DURATION_FRAMES - 45, DURATION_FRAMES - 10],
    [0, 0.55, 0.55, 0],
    { extrapolateLeft: "clamp", extrapolateRight: "clamp" }
  );

  return (
    <AbsoluteFill
      style={{
        backgroundColor: COLORS.voidBlack,
        color: COLORS.textPrimary,
        fontFamily: FONTS.sans,
        overflow: "hidden",
      }}
    >
      <Audio src={staticFile("assets/soundtrack.wav")} />

      <ObsidianBackdrop />

      <Sequence from={ACTS.hook.from} durationInFrames={ACTS.hook.durationInFrames}>
        <Act1Hook />
      </Sequence>

      <Sequence from={ACTS.brand.from} durationInFrames={ACTS.brand.durationInFrames}>
        <Act2BrandReveal />
      </Sequence>

      <Sequence from={ACTS.engine.from} durationInFrames={ACTS.engine.durationInFrames}>
        <Act3PixelEngine />
      </Sequence>

      <Sequence from={ACTS.videoset.from} durationInFrames={ACTS.videoset.durationInFrames}>
        <Act4VideoSetFlow />
      </Sequence>

      <Sequence from={ACTS.obsidianUi.from} durationInFrames={ACTS.obsidianUi.durationInFrames}>
        <Act5ObsidianUI />
      </Sequence>

      <Sequence from={ACTS.proof.from} durationInFrames={ACTS.proof.durationInFrames}>
        <Act6ProofSha256 />
      </Sequence>

      <Sequence from={ACTS.climax.from} durationInFrames={ACTS.climax.durationInFrames}>
        <Act7ClimaxMontage />
      </Sequence>

      <Sequence from={ACTS.finale.from} durationInFrames={ACTS.finale.durationInFrames}>
        <Act8Finale />
      </Sequence>

      {/* Subtle cinema telemetry edge frame */}
      <AbsoluteFill
        style={{
          pointerEvents: "none",
          opacity: chromeOpacity,
          padding: "24px 36px",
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
            fontFamily: FONTS.mono,
            fontSize: 12,
            letterSpacing: "0.14em",
            color: COLORS.textMuted,
          }}
        >
          <span>{actBadge}</span>
          <span>1920×1080 · 60 FPS</span>
        </div>
        <div
          style={{
            display: "flex",
            justifyContent: "space-between",
            alignItems: "center",
            fontFamily: FONTS.mono,
            fontSize: 11,
            letterSpacing: "0.14em",
            color: COLORS.textDim,
          }}
        >
          <span>OBSIDIAN GLASS ARCHIVE</span>
          <span>RELIQUARY · v1.5.0</span>
        </div>
      </AbsoluteFill>

      <TransitionFlash cutFrames={ACT_CUT_FRAMES} />
    </AbsoluteFill>
  );
};
