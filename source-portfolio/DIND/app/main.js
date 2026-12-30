(function () {
  "use strict";

  const $ = function (id) { return document.getElementById(id); };
  const PX_PER_FRAME = 2;
  const DEFAULT_DURATION = 240;
  const runtimeAssets = new Map();
  let selectedMediaId = null;
  let selectedClipId = null;
  let selectedTrackId = null;
  let currentFrame = 0;
  let playing = false;
  let playStart = 0;
  let playStartFrame = 0;
  let rafId = 0;
  let lastSaved = true;
  let undoStack = [];

  function uid(prefix) {
    return (prefix || "id") + "-" + Math.random().toString(16).slice(2, 10);
  }

  function defaultProject() {
    const tracks = [
      { id: uid("track"), name: "V1 · Picture", kind: "video", enabled: true, clips: [] },
      { id: uid("track"), name: "A1 · Sound", kind: "audio", enabled: true, clips: [] },
      { id: uid("track"), name: "AN · Motion", kind: "animation", enabled: true, clips: [] }
    ];
    return {
      schema: "dind.project.v1",
      version: "1.0.0",
      project: {
        id: uid("project"),
        name: "Untitled film",
        width: 1920,
        height: 1080,
        fps: { numerator: 24, denominator: 1 },
        colour_pipeline: "srgb-preview",
        duration_frames: DEFAULT_DURATION
      },
      assets: [],
      tracks: tracks
    };
  }

  let project = defaultProject();

  function fps() {
    return project.project.fps.numerator / project.project.fps.denominator;
  }

  function frameTime(frame) {
    const rate = fps();
    const safe = Math.max(0, frame);
    const totalSeconds = safe / rate;
    const whole = Math.floor(totalSeconds);
    const framePart = Math.floor((totalSeconds - whole) * rate + 0.0001);
    const hours = Math.floor(whole / 3600);
    const minutes = Math.floor((whole % 3600) / 60);
    const seconds = whole % 60;
    return [hours, minutes, seconds, framePart].map(function (v) { return String(v).padStart(2, "0"); }).join(":");
  }

  function markDirty() {
    lastSaved = false;
    $("save-state").textContent = "UNSAVED";
  }

  function setStatus(message) {
    $("status-message").textContent = message;
  }

  function pushUndo() {
    undoStack.push(JSON.stringify(project));
    if (undoStack.length > 40) undoStack.shift();
    $("btn-undo").disabled = undoStack.length === 0;
  }

  function undo() {
    if (!undoStack.length) return;
    project = JSON.parse(undoStack.pop());
    selectedClipId = null;
    selectedMediaId = null;
    selectedTrackId = null;
    $("btn-undo").disabled = undoStack.length === 0;
    markDirty();
    renderAll();
    setStatus("Last timeline/project change was undone.");
  }

  function maxFrame() {
    let end = project.project.duration_frames || DEFAULT_DURATION;
    project.tracks.forEach(function (track) {
      track.clips.forEach(function (clip) { end = Math.max(end, clip.start_frame + clip.duration_frames); });
    });
    return Math.max(DEFAULT_DURATION, end);
  }

  function ensureTrack(kind) {
    let track = project.tracks.find(function (item) { return item.id === selectedTrackId && item.kind === kind; });
    if (!track) track = project.tracks.find(function (item) { return item.kind === kind; });
    if (!track) {
      addTrack(kind, false);
      track = project.tracks[project.tracks.length - 1];
    }
    return track;
  }

  function addTrack(kind, dirty) {
    if (dirty !== false) pushUndo();
    const count = project.tracks.filter(function (t) { return t.kind === kind; }).length + 1;
    const label = kind === "video" ? "V" : kind === "audio" ? "A" : kind === "animation" ? "AN" : "FX";
    const track = { id: uid("track"), name: label + count + " · " + kind, kind: kind, enabled: true, clips: [] };
    project.tracks.push(track);
    selectedTrackId = track.id;
    markDirty();
    renderAll();
  }

  function assetKind(file) {
    if (file.type.indexOf("video/") === 0) return "video";
    if (file.type.indexOf("audio/") === 0) return "audio";
    if (file.type.indexOf("image/") === 0) return "image";
    return null;
  }

  function ingestFiles(fileList) {
    const files = Array.from(fileList || []);
    let count = 0;
    files.forEach(function (file) {
      const kind = assetKind(file);
      if (!kind) return;
      const id = uid("asset");
      const url = URL.createObjectURL(file);
      const record = {
        id: id,
        name: file.name,
        kind: kind,
        mime_type: file.type || "application/octet-stream",
        size_bytes: file.size,
        uri: "media://" + id,
        duration_frames: DEFAULT_DURATION,
        online: true
      };
      project.assets.push(record);
      let element;
      if (kind === "image") {
        element = new Image();
        element.onload = renderPreview;
        element.src = url;
      } else {
        element = document.createElement(kind === "video" ? "video" : "audio");
        element.preload = "metadata";
        element.src = url;
        if (kind === "video") element.muted = true;
        element.addEventListener("loadedmetadata", function () {
          if (Number.isFinite(element.duration)) {
            record.duration_frames = Math.max(1, Math.round(element.duration * fps()));
            markDirty();
            renderAll();
          }
        });
      }
      runtimeAssets.set(id, { url: url, element: element, file: file });
      selectedMediaId = id;
      count += 1;
    });
    if (count) {
      markDirty();
      setStatus(count + " media asset(s) imported locally.");
      renderAll();
    } else if (files.length) {
      setStatus("No supported video, image or audio file was selected.");
    }
  }

  function addSelectedMedia() {
    const asset = project.assets.find(function (item) { return item.id === selectedMediaId; });
    if (!asset) { setStatus("Select a media asset first."); return; }
    const kind = asset.kind === "audio" ? "audio" : "video";
    const track = ensureTrack(kind);
    pushUndo();
    const clip = {
      id: uid("clip"),
      media_id: asset.id,
      name: asset.name,
      kind: kind,
      start_frame: currentFrame,
      duration_frames: Math.max(1, asset.duration_frames || DEFAULT_DURATION),
      source_in_frame: 0,
      keyframes: []
    };
    track.clips.push(clip);
    selectedClipId = clip.id;
    selectedTrackId = track.id;
    project.project.duration_frames = Math.max(project.project.duration_frames, clip.start_frame + clip.duration_frames);
    markDirty();
    renderAll();
    setStatus("Added " + asset.name + " to " + track.name + ".");
  }

  function selectedClip() {
    for (const track of project.tracks) {
      const found = track.clips.find(function (clip) { return clip.id === selectedClipId; });
      if (found) return { track: track, clip: found };
    }
    return null;
  }

  function renderMedia() {
    const list = $("media-list");
    list.innerHTML = "";
    $("media-count").textContent = project.assets.length + (project.assets.length === 1 ? " asset" : " assets");
    project.assets.forEach(function (asset) {
      const item = document.createElement("div");
      item.className = "media-item" + (asset.id === selectedMediaId ? " selected" : "");
      item.tabIndex = 0;
      const thumb = document.createElement("div");
      thumb.className = "media-thumb";
      thumb.textContent = asset.kind === "video" ? "MOV" : asset.kind === "audio" ? "WAV" : "IMG";
      const runtime = runtimeAssets.get(asset.id);
      if (runtime && asset.kind === "image") {
        const image = document.createElement("img");
        image.src = runtime.url;
        image.alt = "";
        thumb.textContent = "";
        thumb.appendChild(image);
      }
      const detail = document.createElement("div");
      detail.className = "media-details";
      const name = document.createElement("strong");
      name.textContent = asset.name;
      const meta = document.createElement("span");
      meta.textContent = asset.kind.toUpperCase() + " · " + formatBytes(asset.size_bytes || 0);
      detail.append(name, meta);
      item.append(thumb, detail);
      item.addEventListener("click", function () { selectedMediaId = asset.id; renderMedia(); });
      item.addEventListener("dblclick", addSelectedMedia);
      item.addEventListener("keydown", function (event) { if (event.key === "Enter") addSelectedMedia(); });
      list.appendChild(item);
    });
  }

  function formatBytes(bytes) {
    if (!bytes) return "file";
    if (bytes < 1024) return bytes + " B";
    if (bytes < 1048576) return (bytes / 1024).toFixed(1) + " KB";
    return (bytes / 1048576).toFixed(1) + " MB";
  }

  function renderTimeline() {
    const ruler = $("timeline-ruler");
    const list = $("track-list");
    const width = Math.max(1600, maxFrame() * PX_PER_FRAME + 80);
    ruler.style.width = width + "px";
    ruler.innerHTML = "";
    list.innerHTML = "";
    const framesPerSecond = Math.max(1, Math.round(fps()));
    for (let frame = 0; frame <= maxFrame(); frame += framesPerSecond * 2) {
      const tick = document.createElement("span");
      tick.className = "ruler-tick";
      tick.style.left = (frame * PX_PER_FRAME) + "px";
      tick.textContent = frameTime(frame).slice(3, 8);
      ruler.appendChild(tick);
    }
    const head = document.createElement("div");
    head.className = "playhead";
    head.id = "timeline-playhead";
    head.style.left = (currentFrame * PX_PER_FRAME) + "px";
    ruler.appendChild(head);
    ruler.onclick = function (event) {
      const rect = ruler.getBoundingClientRect();
      currentFrame = Math.max(0, Math.round((event.clientX - rect.left + $("timeline-scroll").scrollLeft - 118) / PX_PER_FRAME));
      stopPlayback();
      renderAll();
    };

    project.tracks.forEach(function (track) {
      const row = document.createElement("div");
      row.className = "track-row";
      const label = document.createElement("div");
      label.className = "track-head" + (track.id === selectedTrackId ? " selected" : "");
      const icon = document.createElement("span");
      icon.className = "track-icon";
      icon.textContent = track.kind === "video" ? "V" : track.kind === "audio" ? "A" : "AN";
      const name = document.createElement("span");
      name.className = "track-name";
      name.textContent = track.name;
      label.append(icon, name);
      label.addEventListener("click", function () { selectedTrackId = track.id; renderTimeline(); });
      const content = document.createElement("div");
      content.className = "track-content";
      content.style.width = width + "px";
      track.clips.forEach(function (clip) {
        const block = document.createElement("div");
        block.className = "clip-block " + clip.kind + (clip.id === selectedClipId ? " selected" : "");
        block.style.left = (clip.start_frame * PX_PER_FRAME) + "px";
        block.style.width = Math.max(12, clip.duration_frames * PX_PER_FRAME) + "px";
        const handle = document.createElement("span");
        handle.className = "clip-handle";
        const title = document.createElement("span");
        title.textContent = clip.name || clip.kind;
        block.append(handle, title);
        block.addEventListener("click", function (event) { event.stopPropagation(); selectedClipId = clip.id; selectedTrackId = track.id; renderAll(); });
        block.addEventListener("pointerdown", function (event) {
          if (event.button !== 0) return;
          pushUndo();
          const startX = event.clientX;
          const origin = clip.start_frame;
          block.setPointerCapture(event.pointerId);
          block.style.cursor = "grabbing";
          function move(ev) {
            let next = Math.max(0, origin + Math.round((ev.clientX - startX) / PX_PER_FRAME));
            if ($("snap-toggle").checked) next = Math.round(next / Math.max(1, Math.round(fps()) / 4)) * Math.max(1, Math.round(fps()) / 4);
            clip.start_frame = next;
            block.style.left = (next * PX_PER_FRAME) + "px";
            markDirty();
          }
          function up() {
            block.style.cursor = "grab";
            block.removeEventListener("pointermove", move);
            block.removeEventListener("pointerup", up);
            project.project.duration_frames = Math.max(project.project.duration_frames, clip.start_frame + clip.duration_frames);
            renderAll();
          }
          block.addEventListener("pointermove", move);
          block.addEventListener("pointerup", up);
        });
        content.appendChild(block);
      });
      row.append(label, content);
      list.appendChild(row);
    });
    $("playhead-label").textContent = "PLAYHEAD · FRAME " + String(currentFrame).padStart(4, "0");
  }

  function renderInspector() {
    const selection = selectedClip();
    $("empty-inspector").hidden = !!selection;
    $("clip-inspector").hidden = !selection;
    $("inspector-state").textContent = selection ? selection.clip.kind.toUpperCase() : "PROJECT";
    if (!selection) return;
    const clip = selection.clip;
    $("selected-clip-name").textContent = clip.name || clip.id;
    $("clip-start").value = clip.start_frame;
    $("clip-length").value = clip.duration_frames;
    const transform = clip.keyframes.length ? clip.keyframes[clip.keyframes.length - 1] : {};
    $("transform-x").value = transform.x || 0;
    $("transform-y").value = transform.y || 0;
    $("transform-scale").value = transform.scale_x || 1;
    $("transform-opacity").value = transform.opacity === undefined ? 1 : transform.opacity;
    $("keyframe-summary").textContent = clip.keyframes.length + (clip.keyframes.length === 1 ? " keyframe" : " keyframes");
  }

  function updateSettings() {
    const size = $("sequence-size").value.split("x").map(Number);
    project.project.width = size[0];
    project.project.height = size[1];
    const rate = $("sequence-fps").value.split("/").map(Number);
    project.project.fps = { numerator: rate[0], denominator: rate[1] };
    project.project.duration_frames = Math.max(project.project.duration_frames, DEFAULT_DURATION);
    $("resolution-label").textContent = size[0] + " × " + size[1];
    $("fps-label").textContent = (rate[0] / rate[1]).toFixed(rate[1] === 1 ? 0 : 3) + " FPS";
    markDirty();
    renderAll();
  }

  function renderPreview() {
    const canvas = $("preview-canvas");
    const ctx = canvas.getContext("2d");
    ctx.fillStyle = "#0b0b0b";
    ctx.fillRect(0, 0, canvas.width, canvas.height);
    const active = [];
    project.tracks.forEach(function (track) {
      if (!track.enabled) return;
      track.clips.forEach(function (clip) {
        if (clip.kind !== "audio" && currentFrame >= clip.start_frame && currentFrame < clip.start_frame + clip.duration_frames) {
          active.push({ clip: clip, track: track });
        }
      });
    });
    active.sort(function (a, b) { return project.tracks.indexOf(a.track) - project.tracks.indexOf(b.track); });
    let drew = false;
    active.forEach(function (entry) {
      const clip = entry.clip;
      const asset = runtimeAssets.get(clip.media_id);
      if (!asset || !asset.element) return;
      const el = asset.element;
      if (clip.kind === "video" && el.readyState >= 2) {
        const localTime = (clip.source_in_frame + currentFrame - clip.start_frame) / fps();
        if (Math.abs(el.currentTime - localTime) > 0.12 && Number.isFinite(el.duration) && localTime < el.duration) {
          try { el.currentTime = localTime; } catch (ignore) {}
        }
      }
      if (el.tagName === "IMG" && !el.complete) return;
      if (el.tagName === "VIDEO" && el.readyState < 2) return;
      const w = el.videoWidth || el.naturalWidth || canvas.width;
      const h = el.videoHeight || el.naturalHeight || canvas.height;
      if (!w || !h) return;
      const scale = Math.min(canvas.width / w, canvas.height / h);
      const transform = clip.keyframes.length ? clip.keyframes[clip.keyframes.length - 1] : {};
      const size = scale * (transform.scale_x || 1);
      const dw = w * size;
      const dh = h * size;
      const dx = (canvas.width - dw) / 2 + (transform.x || 0);
      const dy = (canvas.height - dh) / 2 + (transform.y || 0);
      ctx.save();
      ctx.globalAlpha = transform.opacity === undefined ? 1 : Math.max(0, Math.min(1, transform.opacity));
      ctx.translate(dx + dw / 2, dy + dh / 2);
      ctx.rotate(((transform.rotation_deg || 0) * Math.PI) / 180);
      try { ctx.drawImage(el, -dw / 2, -dh / 2, dw, dh); drew = true; } catch (ignore) {}
      ctx.restore();
    });
    if (!drew) {
      ctx.fillStyle = "#777770";
      ctx.textAlign = "center";
      ctx.font = "600 15px Segoe UI, Arial, sans-serif";
      ctx.fillText(active.length ? "MEDIA OFFLINE OR NOT READY" : "DROP MEDIA TO START YOUR SEQUENCE", canvas.width / 2, canvas.height / 2 - 8);
      ctx.fillStyle = "#777770";
      ctx.font = "11px Segoe UI, Arial, sans-serif";
      ctx.fillText("Frame " + currentFrame + " · " + (fps().toFixed(3)) + " fps", canvas.width / 2, canvas.height / 2 + 18);
    }
    $("timecode").textContent = frameTime(currentFrame);
    $("current-time").textContent = frameTime(currentFrame);
    $("duration-time").textContent = frameTime(maxFrame());
  }

  function renderAll() {
    renderMedia();
    renderTimeline();
    renderInspector();
    renderPreview();
  }

  function setFrame(frame) {
    currentFrame = Math.max(0, Math.min(maxFrame(), Math.floor(frame)));
    renderPreview();
    const playhead = $("timeline-playhead");
    if (playhead) playhead.style.left = (currentFrame * PX_PER_FRAME) + "px";
    $("playhead-label").textContent = "PLAYHEAD · FRAME " + String(currentFrame).padStart(4, "0");
  }

  function togglePlayback() {
    if (playing) { stopPlayback(); return; }
    playing = true;
    playStart = performance.now();
    playStartFrame = currentFrame;
    $("btn-play").textContent = "Ⅱ";
    function tick(now) {
      if (!playing) return;
      const elapsed = (now - playStart) / 1000;
      const next = playStartFrame + Math.floor(elapsed * fps());
      if (next >= maxFrame()) { setFrame(0); stopPlayback(); return; }
      setFrame(next);
      rafId = requestAnimationFrame(tick);
    }
    rafId = requestAnimationFrame(tick);
  }

  function stopPlayback() {
    playing = false;
    if (rafId) cancelAnimationFrame(rafId);
    $("btn-play").textContent = "▶";
  }

  function addKeyframe() {
    const selection = selectedClip();
    if (!selection) return;
    pushUndo();
    const clip = selection.clip;
    clip.keyframes.push({
      frame: currentFrame,
      x: Number($("transform-x").value) || 0,
      y: Number($("transform-y").value) || 0,
      scale_x: Math.max(0.01, Number($("transform-scale").value) || 1),
      scale_y: Math.max(0.01, Number($("transform-scale").value) || 1),
      rotation_deg: 0,
      opacity: Math.max(0, Math.min(1, Number($("transform-opacity").value))),
      interpolation: "linear"
    });
    clip.keyframes.sort(function (a, b) { return a.frame - b.frame; });
    markDirty();
    renderAll();
    setStatus("Keyframe added at frame " + currentFrame + ".");
  }

  function updateClipField(field, value) {
    const selection = selectedClip();
    if (!selection) return;
    pushUndo();
    selection.clip[field] = Math.max(field === "duration_frames" ? 1 : 0, Math.floor(Number(value) || 0));
    markDirty();
    renderAll();
  }

  function updateTransformField() {
    const selection = selectedClip();
    if (!selection) return;
    pushUndo();
    const clip = selection.clip;
    let frame = clip.keyframes.find(function (k) { return k.frame === currentFrame; });
    if (!frame) {
      frame = { frame: currentFrame, interpolation: "linear", rotation_deg: 0 };
      clip.keyframes.push(frame);
    }
    frame.x = Number($("transform-x").value) || 0;
    frame.y = Number($("transform-y").value) || 0;
    frame.scale_x = Math.max(0.01, Number($("transform-scale").value) || 1);
    frame.scale_y = frame.scale_x;
    frame.opacity = Math.max(0, Math.min(1, Number($("transform-opacity").value)));
    clip.keyframes.sort(function (a, b) { return a.frame - b.frame; });
    markDirty();
    renderPreview();
  }

  function removeSelectedClip() {
    const selection = selectedClip();
    if (!selection) return;
    pushUndo();
    selection.track.clips = selection.track.clips.filter(function (clip) { return clip.id !== selectedClipId; });
    selectedClipId = null;
    markDirty();
    renderAll();
  }

  function download(name, blob) {
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = name;
    document.body.appendChild(a);
    a.click();
    a.remove();
    setTimeout(function () { URL.revokeObjectURL(url); }, 1500);
  }

  function saveProject() {
    project.project.name = $("project-name").value || "Untitled film";
    const blob = new Blob([JSON.stringify(project, null, 2)], { type: "application/json" });
    download(project.project.name.replace(/[^a-z0-9-_]+/gi, "-") + ".dind.json", blob);
    lastSaved = true;
    $("save-state").textContent = "SAVED";
    setStatus("Project manifest saved. Relink source media after opening on another device.");
  }

  function openProject(file) {
    const reader = new FileReader();
    reader.onload = function () {
      try {
        const value = JSON.parse(String(reader.result));
        if (value.schema !== "dind.project.v1" || !value.project || !Array.isArray(value.tracks) || !Array.isArray(value.assets)) {
          throw new Error("Unsupported DIND project manifest.");
        }
        stopPlayback();
        runtimeAssets.forEach(function (asset) { URL.revokeObjectURL(asset.url); });
        runtimeAssets.clear();
        project = value;
        project.assets.forEach(function (asset) { asset.online = false; });
        selectedClipId = null;
        selectedMediaId = null;
        currentFrame = 0;
        $("project-name").value = project.project.name || "Untitled film";
        $("sequence-size").value = String(project.project.width) + "x" + String(project.project.height);
        $("sequence-fps").value = String(project.project.fps.numerator) + "/" + String(project.project.fps.denominator);
        updateSettings();
        lastSaved = true;
        $("save-state").textContent = "OPENED";
        setStatus("Project opened. Imported source media must be relinked locally.");
        renderAll();
      } catch (error) { setStatus(error.message || "Could not open project."); }
    };
    reader.readAsText(file);
  }

  function exportPreview() {
    if (!("MediaRecorder" in window) || !$("preview-canvas").captureStream) {
      setStatus("This browser does not support canvas WebM preview export.");
      return;
    }
    stopPlayback();
    const rate = Math.max(1, Math.min(60, Math.round(fps())));
    const stream = $("preview-canvas").captureStream(rate);
    let recorder;
    try { recorder = new MediaRecorder(stream, { mimeType: "video/webm" }); }
    catch (error) { setStatus("WebM recording is unavailable in this browser."); stream.getTracks().forEach(function (t) { t.stop(); }); return; }
    const chunks = [];
    recorder.ondataavailable = function (event) { if (event.data && event.data.size) chunks.push(event.data); };
    recorder.onstop = function () {
      stream.getTracks().forEach(function (t) { t.stop(); });
      if (!chunks.length) { setStatus("Preview export produced no frames."); return; }
      download("dind-preview.webm", new Blob(chunks, { type: "video/webm" }));
      setStatus("Video-only browser preview exported. This is not a final master render.");
      setFrame(0);
    };
    recorder.start();
    const started = performance.now();
    const endFrame = maxFrame();
    function draw(now) {
      const frame = Math.floor(((now - started) / 1000) * fps());
      setFrame(Math.min(endFrame, frame));
      if (frame >= endFrame) recorder.stop();
      else requestAnimationFrame(draw);
    }
    requestAnimationFrame(draw);
    setStatus("Recording real-time canvas preview (video only, no audio).");
  }

  function resetProject() {
    if (!lastSaved && !window.confirm("Discard unsaved changes and start a new project?")) return;
    stopPlayback();
    runtimeAssets.forEach(function (asset) { URL.revokeObjectURL(asset.url); });
    runtimeAssets.clear();
    project = defaultProject();
    selectedMediaId = null;
    selectedClipId = null;
    selectedTrackId = null;
    currentFrame = 0;
    undoStack = [];
    $("btn-undo").disabled = true;
    $("project-name").value = project.project.name;
    $("sequence-size").value = "1920x1080";
    $("sequence-fps").value = "24/1";
    updateSettings();
    lastSaved = true;
    $("save-state").textContent = "NEW";
    setStatus("New local project created.");
    renderAll();
  }

  $("btn-undo").addEventListener("click", undo);
  $("btn-import").addEventListener("click", function () { $("media-input").click(); });
  $("btn-import-small").addEventListener("click", function () { $("media-input").click(); });
  $("btn-browse").addEventListener("click", function () { $("media-input").click(); });
  $("media-input").addEventListener("change", function (event) { ingestFiles(event.target.files); event.target.value = ""; });
  $("btn-new").addEventListener("click", resetProject);
  $("btn-save").addEventListener("click", saveProject);
  $("btn-open").addEventListener("click", function () { $("project-input").click(); });
  $("project-input").addEventListener("change", function (event) { if (event.target.files[0]) openProject(event.target.files[0]); event.target.value = ""; });
  $("btn-render").addEventListener("click", exportPreview);
  $("btn-play").addEventListener("click", togglePlayback);
  $("btn-stop").addEventListener("click", function () { stopPlayback(); renderPreview(); });
  $("btn-start").addEventListener("click", function () { stopPlayback(); setFrame(0); });
  $("btn-next").addEventListener("click", function () { stopPlayback(); setFrame(currentFrame + 1); });
  $("btn-add-video").addEventListener("click", function () { addTrack("video"); });
  $("btn-add-audio").addEventListener("click", function () { addTrack("audio"); });
  $("btn-add-animation").addEventListener("click", function () { addTrack("animation"); });
  $("btn-keyframe").addEventListener("click", addKeyframe);
  $("btn-remove-clip").addEventListener("click", removeSelectedClip);
  $("clip-start").addEventListener("change", function () { updateClipField("start_frame", $("clip-start").value); });
  $("clip-length").addEventListener("change", function () { updateClipField("duration_frames", $("clip-length").value); });
  ["transform-x", "transform-y", "transform-scale", "transform-opacity"].forEach(function (id) {
    $(id).addEventListener("change", updateTransformField);
  });
  $("sequence-size").addEventListener("change", updateSettings);
  $("sequence-fps").addEventListener("change", updateSettings);
  $("project-name").addEventListener("change", markDirty);
  $("dropzone").addEventListener("dragover", function (event) { event.preventDefault(); $("dropzone").classList.add("drag-over"); });
  $("dropzone").addEventListener("dragleave", function () { $("dropzone").classList.remove("drag-over"); });
  $("dropzone").addEventListener("drop", function (event) {
    event.preventDefault();
    $("dropzone").classList.remove("drag-over");
    ingestFiles(event.dataTransfer.files);
  });
  $("dropzone").addEventListener("dblclick", function () { $("media-input").click(); });
  document.addEventListener("keydown", function (event) {
    const tag = event.target && event.target.tagName;
    if (event.code === "Space" && tag !== "INPUT" && tag !== "TEXTAREA" && tag !== "SELECT") {
      event.preventDefault();
      togglePlayback();
    }
    if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === "s") {
      event.preventDefault();
      saveProject();
    }
  });

  $("sequence-size").value = "1920x1080";
  $("sequence-fps").value = "24/1";
  $("project-name").value = project.project.name;
  updateSettings();
  lastSaved = true;
  $("save-state").textContent = "READY";
  setStatus("Ready. Import footage, images or audio to begin.");
  renderAll();
})();