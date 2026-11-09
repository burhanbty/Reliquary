import React from "react";
import { Composition } from "remotion";
import { ReliquaryPromo } from "./ReliquaryPromo";
import { DURATION_FRAMES, FPS, HEIGHT, WIDTH } from "./theme";

export const RemotionRoot: React.FC = () => {
  return (
    <Composition
      id="ReliquaryPromo16x9"
      component={ReliquaryPromo}
      durationInFrames={DURATION_FRAMES}
      fps={FPS}
      width={WIDTH}
      height={HEIGHT}
    />
  );
};
