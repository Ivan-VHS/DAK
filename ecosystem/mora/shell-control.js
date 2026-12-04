const SCHEMA = "mora.shell-control.v1";
export const SHELL_CONTROL_STORAGE_KEY = "dakos.mora.shell-control.v1";

export const SHELL_CONTROL_FIELDS = Object.freeze([
  "theme", "layout", "density", "navigation", "windowing", "material", "motion",
  "wallpaper", "icons", "typography", "windowChrome", "dockPosition", "dockSize", "inputMode"
]);

const ENUMS = Object.freeze({
  mode: ["auto", "hybrid", "manual"],
  profile: ["classic", "tactical", "explorer", "sovereign"],
  theme: ["auto", "light", "dark"],
  layout: ["auto", "mobile", "tablet", "desktop"],
  density: ["auto", "compact", "comfortable", "relaxed"],
  navigation: ["auto", "classic", "rail", "bottom"],
  windowing: ["auto", "single", "tiled", "floating"],
  material: ["auto", "glass", "matte", "solid"],
  motion: ["system", "full", "reduced"],
  wallpaper: ["auto", "xp", "graphite", "field", "minimal"],
  icons: ["auto", "classic", "outline", "solid", "minimal"],
  typography: ["auto", "compact", "standard", "large"],
  windowChrome: ["auto", "classic", "minimal", "compact"],
  dockPosition: ["auto", "bottom", "left", "right", "top"],
  dockSize: ["auto", "compact", "standard", "large"],
  inputMode: ["auto", "touch", "pointer", "hybrid"]
});

const DEFAULT_SELECTIONS = Object.freeze({
  theme: "auto",
  layout: "auto",
  density: "auto",
  navigation: "auto",
  windowing: "auto",
  material: "auto",
  motion: "system",
  wallpaper: "auto",
  icons: "auto",
  typography: "auto",
  windowChrome: "auto",
  dockPosition: "auto",
  dockSize: "auto",
  inputMode: "auto"
});

function isRecord(value) {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

function enumValue(value, allowed, fallback) {
  return allowed.includes(value) ? value : fallback;
}

function getStorage(storage) {
  if (storage) return storage;
  try {
    return globalThis.localStorage || null;
  } catch {
    return null;
  }
}

export function createDefaultShellControlConfig() {
  return {
    schema: SCHEMA,
    version: 1,
    mode: "auto",
    profile: "classic",
    selections: { ...DEFAULT_SELECTIONS },
    locks: [],
    updatedAt: null
  };
}

export function normalizeShellControlConfig(value) {
  const defaults = createDefaultShellControlConfig();
  const source = isRecord(value) ? value : {};
  const selections = isRecord(source.selections) ? source.selections : {};
  const locks = Array.isArray(source.locks) ? source.locks : [];

  return {
    schema: SCHEMA,
    version: 1,
    mode: enumValue(source.mode, ENUMS.mode, defaults.mode),
    profile: enumValue(source.profile, ENUMS.profile, defaults.profile),
    selections: Object.fromEntries(SHELL_CONTROL_FIELDS.map((field) => [
      field,
      enumValue(selections[field], ENUMS[field], DEFAULT_SELECTIONS[field])
    ])),
    locks: [...new Set(locks.filter((field) => SHELL_CONTROL_FIELDS.includes(field)))],
    updatedAt: typeof source.updatedAt === "string" && source.updatedAt.length <= 40
      ? source.updatedAt
      : null
  };
}

export function updateShellControlConfig(current, patch, now = () => new Date().toISOString()) {
  const base = normalizeShellControlConfig(current);
  if (!isRecord(patch)) return base;

  const next = {
    ...base,
    ...patch,
    selections: {
      ...base.selections,
      ...(isRecord(patch.selections) ? patch.selections : {})
    },
    locks: Array.isArray(patch.locks) ? patch.locks : base.locks,
    updatedAt: now()
  };
  return normalizeShellControlConfig(next);
}

export function loadShellControlConfig(storage) {
  const target = getStorage(storage);
  if (!target) return createDefaultShellControlConfig();
  try {
    const raw = target.getItem(SHELL_CONTROL_STORAGE_KEY);
    return raw ? normalizeShellControlConfig(JSON.parse(raw)) : createDefaultShellControlConfig();
  } catch {
    return createDefaultShellControlConfig();
  }
}

export function saveShellControlConfig(value, storage) {
  const target = getStorage(storage);
  if (!target) return false;
  try {
    const normalized = normalizeShellControlConfig(value);
    normalized.updatedAt = normalized.updatedAt || new Date().toISOString();
    target.setItem(SHELL_CONTROL_STORAGE_KEY, JSON.stringify(normalized));
    return true;
  } catch {
    return false;
  }
}

function mediaMatches(view, query) {
  try {
    return typeof view?.matchMedia === "function" && view.matchMedia(query).matches === true;
  } catch {
    return false;
  }
}

export function detectShellEnvironment(view = globalThis.window) {
  const width = Number.isFinite(view?.innerWidth) ? view.innerWidth : 1024;
  const height = Number.isFinite(view?.innerHeight) ? view.innerHeight : 768;
  const reducedMotion = mediaMatches(view, "(prefers-reduced-motion: reduce)");
  const reducedTransparency = mediaMatches(view, "(prefers-reduced-transparency: reduce)");
  const colorScheme = mediaMatches(view, "(prefers-color-scheme: light)") ? "light" : "dark";
  let maxTouchPoints = 0;
  try {
    maxTouchPoints = Number(globalThis.navigator?.maxTouchPoints) || 0;
  } catch {
    maxTouchPoints = 0;
  }

  return {
    width,
    height,
    coarsePointer: mediaMatches(view, "(pointer: coarse)") || maxTouchPoints > 0,
    finePointer: mediaMatches(view, "(pointer: fine)"),
    hover: mediaMatches(view, "(hover: hover)"),
    keyboard: mediaMatches(view, "(any-hover: hover)") || mediaMatches(view, "(pointer: fine)"),
    stylus: false,
    reducedMotion,
    reducedTransparency,
    colorScheme,
    powerSave: false
  };
}

function normalizeEnvironment(environment = {}) {
  const source = isRecord(environment) ? environment : {};
  const width = Number.isFinite(source.width) ? Math.max(240, Math.min(10000, source.width)) : 1024;
  const height = Number.isFinite(source.height) ? Math.max(240, Math.min(10000, source.height)) : 768;
  return {
    width,
    height,
    coarsePointer: source.coarsePointer === true,
    finePointer: source.finePointer === true,
    hover: source.hover === true,
    keyboard: source.keyboard === true,
    stylus: source.stylus === true,
    reducedMotion: source.reducedMotion === true,
    reducedTransparency: source.reducedTransparency === true,
    colorScheme: source.colorScheme === "light" ? "light" : "dark",
    powerSave: source.powerSave === true
  };
}

function autoValue(field, environment, profile) {
  switch (field) {
    case "theme":
      return environment.colorScheme;
    case "layout":
      if (environment.width < 600) return "mobile";
      if (environment.width < 840) return "tablet";
      return "desktop";
    case "density":
      if (environment.width < 600 || environment.powerSave) return "compact";
      if (environment.width >= 1600 && environment.height >= 900) return "relaxed";
      return "comfortable";
    case "navigation":
      if (environment.width < 600 || environment.coarsePointer && environment.width < 840) return "bottom";
      if (environment.width < 1200) return "rail";
      return "classic";
    case "windowing":
      if (environment.width < 600) return "single";
      if (environment.width < 1200) return "tiled";
      return "floating";
    case "material":
      if (environment.reducedTransparency || environment.powerSave) return "solid";
      if (environment.coarsePointer && environment.width < 840) return "matte";
      return "glass";
    case "motion":
      return environment.reducedMotion ? "reduced" : "full";
    case "wallpaper":
      return ({ classic: "xp", tactical: "graphite", explorer: "field", sovereign: "minimal" })[profile] || "xp";
    case "icons":
      return environment.coarsePointer ? "solid" : "classic";
    case "typography":
      return "standard";
    case "windowChrome":
      return profile === "classic" ? "classic" : profile === "tactical" ? "compact" : "minimal";
    case "dockPosition":
      if (environment.width >= 600 && environment.width < 1200 && !environment.coarsePointer) return "left";
      return "bottom";
    case "dockSize":
      return environment.coarsePointer ? "large" : "standard";
    case "inputMode":
      if (environment.coarsePointer && environment.finePointer) return "hybrid";
      return environment.coarsePointer ? "touch" : "pointer";
    default:
      return DEFAULT_SELECTIONS[field] || "auto";
  }
}

export function resolveShellControlConfig(value, environment = {}) {
  const config = normalizeShellControlConfig(value);
  const env = normalizeEnvironment(environment);
  const effective = {};
  const sourceByField = {};

  for (const field of SHELL_CONTROL_FIELDS) {
    const selection = config.selections[field];
    const locked = config.mode === "manual" ||
      (config.mode === "hybrid" && config.locks.includes(field));
    const useAutomatic = !locked || selection === "auto" || selection === "system";
    effective[field] = useAutomatic
      ? autoValue(field, env, config.profile)
      : selection;
    sourceByField[field] = useAutomatic ? "automatic" : "manual";
  }

  // Accessibility and legibility safeguards are never disabled by a shell preset.
  if (env.reducedMotion) effective.motion = "reduced";
  if (env.reducedTransparency) effective.material = "solid";
  if (effective.layout === "mobile" && effective.windowing === "floating") {
    effective.windowing = "single";
  }

  return {
    schema: SCHEMA,
    version: 1,
    mode: config.mode,
    profile: config.profile,
    ...effective,
    locks: config.mode === "hybrid" ? [...config.locks] : [],
    sourceByField,
    environment: env
  };
}

export function applyResolvedShellConfig(root, resolved) {
  if (!root?.dataset || !isRecord(resolved)) return false;
  const attributes = {
    moraMode: resolved.mode,
    moraProfile: resolved.profile,
    moraTheme: resolved.theme,
    moraLayout: resolved.layout,
    moraDensity: resolved.density,
    moraNavigation: resolved.navigation,
    moraWindowing: resolved.windowing,
    moraMaterial: resolved.material,
    moraMotion: resolved.motion,
    moraWallpaper: resolved.wallpaper,
    moraIcons: resolved.icons,
    moraTypography: resolved.typography,
    moraWindowChrome: resolved.windowChrome,
    moraDockPosition: resolved.dockPosition,
    moraDockSize: resolved.dockSize,
    moraInputMode: resolved.inputMode
  };

  for (const [key, value] of Object.entries(attributes)) {
    root.dataset[key] = String(value);
  }
  root.style?.setProperty("--mora-viewport-width", resolved.environment?.width + "px");
  return true;
}

export function exportShellControlConfig(value) {
  return JSON.stringify(normalizeShellControlConfig(value), null, 2) + "\n";
}
