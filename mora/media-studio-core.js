export const MEDIA_PROJECT_SCHEMA = "dak.media-project.v1";
export const MAX_ASSETS = 1000;
export const MAX_TRACKS = 32;
export const MAX_CLIPS = 10000;
export const MAX_PROJECT_DURATION_US = 24 * 60 * 60 * 1_000_000;

const MEDIA_KINDS = new Set(["video", "audio", "image"]);
const TRACK_KINDS = new Set(["video", "audio", "overlay"]);
const CONTAINERS = {
  mp4: { video: new Set(["h264", "hevc", "av1"]), audio: new Set(["aac", "opus"]) },
  webm: { video: new Set(["vp9", "av1"]), audio: new Set(["opus", "vorbis"]) },
  mkv: { video: new Set(["h264", "hevc", "av1", "ffv1"]), audio: new Set(["aac", "opus", "flac", "pcm_s24le"]) },
  mov: { video: new Set(["prores", "h264", "hevc"]), audio: new Set(["aac", "pcm_s24le"]) }
};

function finite(value) {
  return typeof value === "number" && Number.isFinite(value);
}

function positiveInteger(value) {
  return Number.isInteger(value) && value > 0;
}

function clone(value) {
  return JSON.parse(JSON.stringify(value));
}

export function createMediaProject(options = {}) {
  const now = new Date().toISOString();
  return {
    schema: MEDIA_PROJECT_SCHEMA,
    version: 1,
    id: options.id || "media-project",
    name: options.name || "Новый медиапроект",
    createdAt: now,
    updatedAt: now,
    profile: {
      width: options.width || 1920,
      height: options.height || 1080,
      fpsNumerator: options.fpsNumerator || 30,
      fpsDenominator: options.fpsDenominator || 1,
      aspectRatio: options.aspectRatio || "16:9",
      colorSpace: options.colorSpace || "sRGB"
    },
    assets: [],
    tracks: [
      { id: "v1", name: "Видео 1", kind: "video", muted: false, locked: false, clips: [] },
      { id: "a1", name: "Аудио 1", kind: "audio", muted: false, locked: false, clips: [] },
      { id: "o1", name: "Наложение 1", kind: "overlay", muted: false, locked: false, clips: [] }
    ],
    markers: [],
    notes: []
  };
}

export function frameToMicroseconds(frame, fpsNumerator, fpsDenominator = 1) {
  if (!Number.isInteger(frame) || frame < 0 ||
      !positiveInteger(fpsNumerator) || !positiveInteger(fpsDenominator)) {
    throw new TypeError("Invalid frame or frame-rate rational.");
  }
  return Math.round(frame * 1_000_000 * fpsDenominator / fpsNumerator);
}

export function microsecondsToFrame(timeUs, fpsNumerator, fpsDenominator = 1) {
  if (!finite(timeUs) || timeUs < 0 ||
      !positiveInteger(fpsNumerator) || !positiveInteger(fpsDenominator)) {
    throw new TypeError("Invalid time or frame-rate rational.");
  }
  return Math.round(timeUs * fpsNumerator / (1_000_000 * fpsDenominator));
}

export function projectDurationUs(project) {
  return project.tracks.reduce((end, track) => {
    const trackEnd = track.clips.reduce((max, clip) => Math.max(max, clip.startUs + clip.durationUs), 0);
    return Math.max(end, trackEnd);
  }, 0);
}

export function createTimelineClip(options) {
  if (!options || !options.id || !options.assetId || !options.trackId) {
    throw new TypeError("Clip id, assetId and trackId are required.");
  }
  return {
    id: options.id,
    assetId: options.assetId,
    trackId: options.trackId,
    startUs: options.startUs ?? 0,
    durationUs: options.durationUs,
    sourceInUs: options.sourceInUs ?? 0,
    speed: options.speed ?? 1,
    reverse: options.reverse ?? false,
    freezeFrameUs: options.freezeFrameUs ?? null,
    transform: {
      scale: options.transform?.scale ?? 1,
      rotation: options.transform?.rotation ?? 0,
      opacity: options.transform?.opacity ?? 1,
      crop: options.transform?.crop ?? { left: 0, top: 0, right: 0, bottom: 0 }
    },
    transitionIn: options.transitionIn ?? "cut",
    effects: Array.isArray(options.effects) ? clone(options.effects) : []
  };
}

export function splitTimelineClip(clip, splitAtUs, ids = {}) {
  if (!clip || !finite(splitAtUs)) throw new TypeError("Clip and split position are required.");
  const offsetUs = splitAtUs - clip.startUs;
  if (offsetUs <= 0 || offsetUs >= clip.durationUs) return null;
  const sourceOffsetUs = Math.round(offsetUs * clip.speed);
  const left = clone(clip);
  const right = clone(clip);
  left.id = ids.left || clip.id + "-a";
  right.id = ids.right || clip.id + "-b";
  left.durationUs = offsetUs;
  right.startUs = splitAtUs;
  right.durationUs = clip.durationUs - offsetUs;
  right.sourceInUs = clip.sourceInUs + sourceOffsetUs;
  right.transitionIn = "cut";
  return [left, right];
}

export function validateMediaProject(project) {
  const errors = [];
  if (!project || project.schema !== MEDIA_PROJECT_SCHEMA || project.version !== 1) {
    return { ok: false, errors: ["Unsupported media project schema."] };
  }
  if (typeof project.id !== "string" || !project.id.trim()) errors.push("Project id is required.");
  if (typeof project.name !== "string" || project.name.length > 160) errors.push("Project name is invalid.");
  const profile = project.profile || {};
  if (!positiveInteger(profile.width) || !positiveInteger(profile.height) ||
      profile.width > 16384 || profile.height > 16384) errors.push("Project dimensions are outside 1..16384.");
  if (!positiveInteger(profile.fpsNumerator) || !positiveInteger(profile.fpsDenominator) ||
      profile.fpsNumerator > 240000 || profile.fpsDenominator > 10000) errors.push("Project frame rate is invalid.");
  if (!Array.isArray(project.assets) || project.assets.length > MAX_ASSETS) errors.push("Asset count is invalid.");
  if (!Array.isArray(project.tracks) || project.tracks.length < 1 || project.tracks.length > MAX_TRACKS) errors.push("Track count is invalid.");
  if (!Array.isArray(project.markers) || project.markers.length > 10000) errors.push("Marker list is invalid.");

  const assetIds = new Set();
  for (const asset of project.assets || []) {
    if (!asset || typeof asset.id !== "string" || !asset.id.trim() || assetIds.has(asset.id)) {
      errors.push("Asset identifiers must be unique and non-empty.");
      continue;
    }
    assetIds.add(asset.id);
    if (!MEDIA_KINDS.has(asset.kind)) errors.push("Asset kind is unsupported: " + asset.id);
    if (typeof asset.name !== "string" || asset.name.length > 512) errors.push("Asset name is invalid: " + asset.id);
    if (!finite(asset.sizeBytes) || asset.sizeBytes < 0) errors.push("Asset size is invalid: " + asset.id);
  }

  const trackIds = new Set();
  const clipIds = new Set();
  let clipCount = 0;
  for (const track of project.tracks || []) {
    if (!track || typeof track.id !== "string" || !track.id.trim() || trackIds.has(track.id)) {
      errors.push("Track identifiers must be unique and non-empty.");
      continue;
    }
    trackIds.add(track.id);
    if (!TRACK_KINDS.has(track.kind)) errors.push("Track kind is invalid: " + track.id);
    if (!Array.isArray(track.clips)) {
      errors.push("Track clips must be an array: " + track.id);
      continue;
    }
    for (const clip of track.clips) {
      clipCount += 1;
      if (!clip || typeof clip.id !== "string" || !clip.id.trim() || clipIds.has(clip.id)) {
        errors.push("Clip identifiers must be unique and non-empty.");
        continue;
      }
      clipIds.add(clip.id);
      if (!assetIds.has(clip.assetId)) errors.push("Clip references a missing asset: " + clip.id);
      if (clip.trackId !== track.id) errors.push("Clip trackId does not match its parent track: " + clip.id);
      if (!finite(clip.startUs) || clip.startUs < 0 ||
          !finite(clip.durationUs) || clip.durationUs <= 0 ||
          !finite(clip.sourceInUs) || clip.sourceInUs < 0) errors.push("Clip timing is invalid: " + clip.id);
      if (!finite(clip.speed) || clip.speed < 0.05 || clip.speed > 16) errors.push("Clip speed is outside 0.05..16: " + clip.id);
      if (!clip.transform || !finite(clip.transform.scale) || clip.transform.scale < 0.01 ||
          clip.transform.scale > 16 || !finite(clip.transform.rotation) ||
          !finite(clip.transform.opacity) || clip.transform.opacity < 0 || clip.transform.opacity > 1) {
        errors.push("Clip transform is invalid: " + clip.id);
      }
      if (clip.transitionIn && !["cut", "fade", "dissolve", "wipe"].includes(clip.transitionIn)) {
        errors.push("Clip transition is unsupported: " + clip.id);
      }
      if (clip.startUs + clip.durationUs > MAX_PROJECT_DURATION_US) errors.push("Clip exceeds the 24-hour project limit: " + clip.id);
    }
  }
  if (clipCount > MAX_CLIPS) errors.push("Clip count exceeds the project limit.");
  for (const marker of project.markers || []) {
    if (!marker || typeof marker.id !== "string" || !finite(marker.timeUs) ||
        marker.timeUs < 0 || marker.timeUs > MAX_PROJECT_DURATION_US) errors.push("Marker is invalid.");
  }
  return { ok: errors.length === 0, errors };
}

export function buildExportPlan(project, settings = {}) {
  const validation = validateMediaProject(project);
  if (!validation.ok) throw new TypeError("Project validation failed: " + validation.errors.join(" "));
  const container = settings.container || "mp4";
  const videoCodec = settings.videoCodec || "h264";
  const audioCodec = settings.audioCodec || "aac";
  const profile = CONTAINERS[container];
  if (!profile || !profile.video.has(videoCodec) || !profile.audio.has(audioCodec)) {
    throw new TypeError("The selected codec combination is not in the declared export profile.");
  }
  const width = settings.width || project.profile.width;
  const height = settings.height || project.profile.height;
  const fpsNumerator = settings.fpsNumerator || project.profile.fpsNumerator;
  const fpsDenominator = settings.fpsDenominator || project.profile.fpsDenominator;
  const bitrateKbps = settings.bitrateKbps || 12000;
  if (!positiveInteger(width) || !positiveInteger(height) || width > 16384 || height > 16384 ||
      !positiveInteger(fpsNumerator) || !positiveInteger(fpsDenominator) ||
      !positiveInteger(bitrateKbps) || bitrateKbps > 200000) {
    throw new TypeError("Export dimensions, frame rate or bitrate are outside the supported bounds.");
  }
  if (["h264", "hevc", "av1"].includes(videoCodec) && (width % 2 || height % 2)) {
    throw new TypeError("The selected video profile requires even width and height.");
  }
  return {
    schema: "dak.media-export-plan.v1",
    version: 1,
    projectId: project.id,
    projectName: project.name,
    output: {
      container, videoCodec, audioCodec, width, height,
      fpsNumerator, fpsDenominator, bitrateKbps,
      durationUs: projectDurationUs(project),
      pixelFormat: settings.pixelFormat || "yuv420p"
    },
    graph: {
      trackCount: project.tracks.length,
      clipCount: project.tracks.reduce((sum, track) => sum + track.clips.length, 0),
      assetCount: project.assets.length,
      markerCount: project.markers.length
    },
    state: "host_adapter_required",
    requiredHostCapabilities: ["ffmpeg", "ffprobe", "encoder-capability-probe", "filesystem-write-approval"],
    note: "This is a validated export plan. It does not encode or create a media master."
  };
}
