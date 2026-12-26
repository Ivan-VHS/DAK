import assert from "node:assert/strict";
import test from "node:test";
import {
  MEDIA_PROJECT_SCHEMA,
  buildExportPlan,
  createMediaProject,
  createTimelineClip,
  frameToMicroseconds,
  microsecondsToFrame,
  projectDurationUs,
  splitTimelineClip,
  validateMediaProject
} from "../mora/media-studio-core.js";

function projectWithClip() {
  const project = createMediaProject({ id: "test-project", name: "Test" });
  project.assets.push({
    id: "asset-1", name: "shot.mp4", kind: "video",
    mimeType: "video/mp4", sizeBytes: 1024, durationUs: 10_000_000
  });
  project.tracks[0].clips.push(createTimelineClip({
    id: "clip-1", assetId: "asset-1", trackId: "v1",
    startUs: 2_000_000, durationUs: 8_000_000
  }));
  return project;
}

test("new project uses the versioned media schema and bounded canonical tracks", () => {
  const project = createMediaProject();
  assert.equal(project.schema, MEDIA_PROJECT_SCHEMA);
  assert.equal(project.version, 1);
  assert.deepEqual(project.tracks.map((track) => track.kind), ["video", "audio", "overlay"]);
  assert.equal(validateMediaProject(project).ok, true);
});

test("rational frame/time conversion handles fractional frame rates", () => {
  const oneThousandFrames = frameToMicroseconds(30_000, 30_000, 1_001);
  assert.equal(oneThousandFrames, 1_001_000_000);
  assert.equal(microsecondsToFrame(oneThousandFrames, 30_000, 1_001), 30_000);
  assert.throws(() => frameToMicroseconds(-1, 30, 1));
});

test("timeline split is non-destructive and preserves source continuity", () => {
  const project = projectWithClip();
  const original = structuredClone(project.tracks[0].clips[0]);
  const parts = splitTimelineClip(original, 5_000_000, { left: "left", right: "right" });
  assert.ok(parts);
  assert.equal(parts[0].durationUs, 3_000_000);
  assert.equal(parts[1].startUs, 5_000_000);
  assert.equal(parts[1].durationUs, 5_000_000);
  assert.equal(parts[1].sourceInUs, 3_000_000);
  assert.deepEqual(original, project.tracks[0].clips[0]);
  assert.equal(splitTimelineClip(original, original.startUs, {}), null);
});

test("validator rejects orphan assets, duplicate IDs and invalid dimensions", () => {
  const project = projectWithClip();
  assert.equal(validateMediaProject(project).ok, true);
  const orphan = structuredClone(project);
  orphan.tracks[0].clips[0].assetId = "missing";
  assert.equal(validateMediaProject(orphan).ok, false);
  const duplicate = structuredClone(project);
  duplicate.tracks[1].clips.push({ ...duplicate.tracks[0].clips[0] });
  assert.equal(validateMediaProject(duplicate).ok, false);
  const invalid = structuredClone(project);
  invalid.profile.width = 0;
  assert.equal(validateMediaProject(invalid).ok, false);
});

test("project duration uses the farthest clip end across tracks", () => {
  const project = projectWithClip();
  project.tracks[1].clips.push(createTimelineClip({
    id: "clip-2", assetId: "asset-1", trackId: "a1",
    startUs: 15_000_000, durationUs: 2_000_000
  }));
  assert.equal(projectDurationUs(project), 17_000_000);
});

test("export plan is validated but explicitly requires a host encoder", () => {
  const project = projectWithClip();
  const plan = buildExportPlan(project, {
    container: "mp4", videoCodec: "h264", audioCodec: "aac",
    width: 1920, height: 1080, fpsNumerator: 30, fpsDenominator: 1,
    bitrateKbps: 12_000
  });
  assert.equal(plan.schema, "dak.media-export-plan.v1");
  assert.equal(plan.state, "host_adapter_required");
  assert.ok(plan.requiredHostCapabilities.includes("ffmpeg"));
  assert.match(plan.note, /does not encode/);
  assert.throws(() => buildExportPlan(project, {
    container: "mp4", videoCodec: "prores", audioCodec: "aac"
  }));
});


test("Mora catalog exposes the single Media Studio workspace and its runtime boundary", async () => {
  const root = new URL("../", import.meta.url);
  const apps = JSON.parse(await (await import("node:fs/promises")).readFile(new URL("mora/apps.json", root), "utf8"));
  const source = await (await import("node:fs/promises")).readFile(new URL("mora/app.js", root), "utf8");
  const html = await (await import("node:fs/promises")).readFile(new URL("mora/index.html", root), "utf8");
  const entry = apps.built_in_apps.find((app) => app.id === "media-studio");
  assert.ok(entry);
  assert.equal(entry.runtime_boundary, "timeline_and_export_plan_only; media_encoding_requires_approved_host_adapter");
  assert.match(source, /import \{ mediaStudioPanelMarkup, initMediaStudioPanel \} from "\.\/media-studio\.js"/);
  assert.match(source, /case "media-studio":\s+return mediaStudioPanelMarkup\(\)/);
  assert.match(source, /initMediaStudioPanel\(appWindow\)/);
  assert.match(html, /data-app="media-studio"/);
  assert.match(html, /media-studio\.css/);
});

test("capability catalogue keeps host-only features separate from implemented browser features", async () => {
  const { readFile } = await import("node:fs/promises");
  const catalogue = JSON.parse(await readFile(new URL("../catalogs/media-capabilities.v1.json", import.meta.url), "utf8"));
  const byId = new Map(catalogue.capabilities.map((item) => [item.id, item.status]));
  assert.equal(byId.get("timeline"), "browser_implemented");
  assert.equal(byId.get("native_project_contract"), "native_contract_implemented");
  assert.equal(byId.get("render_export"), "contract_only");
  assert.equal(byId.get("ffmpeg_encoding"), "not_implemented");
  assert.equal(byId.get("audio_workstation"), "owner_workbench");
});
