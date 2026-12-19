/* Pure preference contract for the DAK / MORA host shell.
 * It stores presentation preferences only; it does not imply kernel services.
 */
(() => {
  "use strict";

  const defaults = Object.freeze({
    version: 2,
    theme: "dark",
    dayStart: "07:00",
    nightStart: "19:00",
    reducedMotion: false,
    highContrast: false,
    dockAutoHide: false,
    zoom: 1,
    focusUntil: 0,
    profile: "general",
    pinned: [],
    layout: "bento",
    density: "comfortable"
  });

  const profiles = Object.freeze({
    general: Object.freeze({ layout: "bento", density: "comfortable" }),
    code: Object.freeze({ layout: "table", density: "compact", theme: "dark", reducedMotion: true }),
    media: Object.freeze({ layout: "kanban", density: "comfortable", theme: "dark" }),
    reading: Object.freeze({ layout: "feed", density: "comfortable", theme: "light", reducedMotion: true }),
    presentation: Object.freeze({ layout: "bento", density: "presentation", highContrast: true, dockAutoHide: false })
  });

  const isClock = value => typeof value === "string" && /^(?:[01]\\d|2[0-3]):[0-5]\\d$/.test(value);
  const asBool = (value, fallback) => typeof value === "boolean" ? value : fallback;

  function normalizePreferences(input) {
    const source = input && typeof input === "object" && !Array.isArray(input) ? input : {};
    const next = { ...defaults };
    if (["dark", "light", "auto"].includes(source.theme)) next.theme = source.theme;
    if (isClock(source.dayStart)) next.dayStart = source.dayStart;
    if (isClock(source.nightStart)) next.nightStart = source.nightStart;
    next.reducedMotion = asBool(source.reducedMotion, defaults.reducedMotion);
    next.highContrast = asBool(source.highContrast, defaults.highContrast);
    next.dockAutoHide = asBool(source.dockAutoHide, defaults.dockAutoHide);
    if (Number.isFinite(source.zoom)) next.zoom = Math.min(1.4, Math.max(0.8, source.zoom));
    if (Number.isFinite(source.focusUntil) && source.focusUntil > 0) next.focusUntil = Math.floor(source.focusUntil);
    if (["general", "code", "media", "reading", "presentation"].includes(source.profile)) next.profile = source.profile;
    if (["bento", "feed", "kanban", "table"].includes(source.layout)) next.layout = source.layout;
    if (["comfortable", "compact", "presentation"].includes(source.density)) next.density = source.density;
    if (Array.isArray(source.pinned)) {
      next.pinned = [...new Set(source.pinned.filter(item => typeof item === "string" && item.trim() && item.length <= 80))].slice(0, 24);
    }
    return next;
  }

  function themeFor(preferences, date = new Date()) {
    const state = normalizePreferences(preferences);
    if (state.theme === "light" || state.theme === "dark") return state.theme;
    const minutes = date.getHours() * 60 + date.getMinutes();
    const start = Number(state.dayStart.slice(0, 2)) * 60 + Number(state.dayStart.slice(3));
    const end = Number(state.nightStart.slice(0, 2)) * 60 + Number(state.nightStart.slice(3));
    const isDay = start <= end
      ? minutes >= start && minutes < end
      : minutes >= start || minutes < end;
    return isDay ? "light" : "dark";
  }

  function profilePreset(name) {
    return profiles[name] ? { ...profiles[name] } : { ...profiles.general };
  }

  const api = Object.freeze({ defaults, normalizePreferences, themeFor, profilePreset });
  if (typeof window !== "undefined") window.DAKExperienceContract = api;
  if (typeof globalThis !== "undefined") globalThis.DAKExperienceContract = api;
})();