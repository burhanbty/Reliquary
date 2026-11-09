export const WIDTH = 1920;
export const HEIGHT = 1080;
export const FPS = 60;
export const DURATION_SECONDS = 40;
export const DURATION_FRAMES = FPS * DURATION_SECONDS; // 2400

export const BPM = 120;
export const FRAMES_PER_BEAT = (FPS * 60) / BPM; // 30 frames = 0.5s

export const COLORS = {
  // Void Obsidian Canvas (from src/ui_theme.cpp)
  voidBlack: "#000000",
  obsidianBase: "#030708",
  obsidianDeep: "#080E11",
  surfaceRaised: "#10191D",
  surfaceHover: "#192B31",
  surfaceSelected: "#17333A",
  surfaceTrust: "#0C191C",

  // Frosted Glass & Borders
  glassFill: "rgba(16, 25, 29, 0.80)",
  glassFillDeep: "rgba(8, 14, 17, 0.88)",
  glassBorder: "#293B43",
  glassBorderCyan: "rgba(100, 211, 220, 0.38)",
  glassBorderStrong: "#667E88",
  glassSpecularTop: "rgba(234, 255, 255, 0.24)",
  glassSheenStart: "rgba(225, 250, 255, 0.08)",

  // Signal Cyan Accent
  cyan: "#64D3DC",
  cyanBright: "#A8EDF1",
  cyanPressed: "#49B7C1",
  onCyan: "#062027",

  // Relic Gold Accent (from assets/windows/reliquary-source.png)
  gold: "#F5B749",
  goldSoft: "#E8BC75",
  goldBright: "#FFD782",
  goldDeep: "#9A671A",

  // Semantic States
  mint: "#8AD7B0",
  mintGlow: "rgba(138, 215, 176, 0.28)",
  coral: "#F08D92",
  coralGlow: "rgba(240, 141, 146, 0.28)",

  // Typography Hierarchy
  textPrimary: "#E6ECEE",
  textSecondary: "#BDCBD0",
  textMuted: "#9BAEB5",
  textDim: "#667E88",
} as const;

export const FONTS = {
  display: '"Space Grotesk", "Segoe UI", system-ui, sans-serif',
  sans: '"Inter", "Segoe UI", system-ui, sans-serif',
  mono: '"JetBrains Mono", Consolas, "Cascadia Mono", monospace',
} as const;

export interface ActSpan {
  readonly id: string;
  readonly from: number;
  readonly durationInFrames: number;
  readonly label: string;
}

export const ACTS = {
  hook: {
    id: "act1-hook",
    from: 0,
    durationInFrames: 300, // 0.0s - 5.0s
    label: "01 // PROBLEM",
  },
  brand: {
    id: "act2-brand",
    from: 300,
    durationInFrames: 240, // 5.0s - 9.0s
    label: "02 // RELIQUARY",
  },
  engine: {
    id: "act3-engine",
    from: 540,
    durationInFrames: 360, // 9.0s - 15.0s
    label: "03 // KODLAMA MOTORU",
  },
  videoset: {
    id: "act4-videoset",
    from: 900,
    durationInFrames: 360, // 15.0s - 21.0s
    label: "04 // VİDEO SET AKIŞI",
  },
  obsidianUi: {
    id: "act5-ui",
    from: 1260,
    durationInFrames: 360, // 21.0s - 27.0s
    label: "05 // OBSİDİYEN ARAYÜZ",
  },
  proof: {
    id: "act6-proof",
    from: 1620,
    durationInFrames: 360, // 27.0s - 33.0s
    label: "06 // KANIT & SHA-256",
  },
  climax: {
    id: "act7-climax",
    from: 1980,
    durationInFrames: 150, // 33.0s - 35.5s
    label: "07 // GÜVENLİK & GÜÇ",
  },
  finale: {
    id: "act8-finale",
    from: 2130,
    durationInFrames: 270, // 35.5s - 40.0s
    label: "08 // AÇIK KAYNAK",
  },
} as const;

export const ACT_CUT_FRAMES = [300, 540, 900, 1260, 1620, 1980, 2130] as const;

export const VERIFIED_DATA = {
  productName: "Reliquary",
  version: "v1.5.0",
  definitionTr: "Değerli bir şeyi korumak için kullanılan muhafaza.",
  taglineTr: "Dosyadan videoya. Videodan gerçeğe.",
  repoUrl: "github.com/burhanbty/Reliquary",
  author: "Burhan Talha Yazıcı (BTY)",
  license: "GPL-3.0",
  configId: "538F2B009FAB",
  sha256Part1: "C3EEFBBCB32EE6D0A93DCB1309838598",
  sha256Part2: "5783400C2B64C6E6923523A1FE1F8277",
  sha256Full:
    "C3EEFBBCB32EE6D0A93DCB13098385985783400C2B64C6E6923523A1FE1F8277",
  setEnvelopeMagic: "VSXSET01",
  fastLocalMagic: "VSXFAST1",
  stackPills: ["C++23", "Qt 6", "FFmpeg", "libsodium", "Açık Kaynak"],
  profiles: {
    highCapacity: {
      name: "High Capacity",
      badge: "VARSAYILAN",
      specs: "1920×1080 · 30 FPS · 4×4 blok · 1-bit · %5 onarım",
      highlight: "~4× veri yoğunluğu · Config 538F2B009FAB",
    },
    resilient: {
      name: "Resilient",
      badge: "MAKSİMUM KORUMA",
      specs: "8×8 blok · Wirehair FEC · Uyumluluk varsayılanı",
      highlight: "Maksimum dayanıklılık · Platform yeniden kodlamaya dirençli",
    },
    fastLocal: {
      name: "Fast Local",
      badge: "4K KAYIPSIZ",
      specs: "3840×2160 FFV1 GRAY8 · ~1 bayt/piksel · .mkv",
      highlight: "Yerel yüksek hızlı arşiv · XChaCha20-Poly1305",
    },
  },
} as const;

/**
 * Deterministic PRNG (Mulberry32) so every Remotion frame renders identically
 * across parallel workers and re-renders.
 */
export function seededRandom(seed: number): () => number {
  let state = seed >>> 0;
  return () => {
    state = (state + 0x6d2b79f5) >>> 0;
    let t = Math.imul(state ^ (state >>> 15), 1 | state);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

/**
 * Exponential beat pulse synchronized to 120 BPM (30 frames per beat).
 * Returns a value in [0, 1] peaking sharply on each beat boundary.
 */
export function beatPulse(
  frame: number,
  decay = 6.5,
  beatFrames = FRAMES_PER_BEAT
): number {
  const mod = ((frame % beatFrames) + beatFrames) % beatFrames;
  const phase = mod / beatFrames;
  return Math.exp(-phase * decay);
}

/**
 * Smooth clamp utility in [0, 1].
 */
export function clamp01(value: number): number {
  return Math.max(0, Math.min(1, value));
}
