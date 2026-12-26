import {
  buildExportPlan,
  createMediaProject,
  createTimelineClip,
  projectDurationUs,
  splitTimelineClip,
  validateMediaProject
} from "./media-studio-core.js";

const PROJECT_KEY = "dak.mora.media-studio.project.v1";
const FORMAT_ACCEPT = "video/*,audio/*,image/*,.raw,.dng,.heic,.heif,.tif,.tiff,.psd";
const IMAGE_DEFAULT_US = 5_000_000;
const MAX_IMPORT_COUNT = 500;

const escapeHtml = (value) => String(value ?? "").replace(/[&<>"']/g, (char) => ({
  "&": "&amp;", "<": "&lt;", ">": "&gt;", "\"": "&quot;", "'": "&#39;"
})[char]);

const makeId = (prefix) => {
  const suffix = globalThis.crypto?.randomUUID?.() || (
    Date.now().toString(36) + "-" + Math.random().toString(36).slice(2, 10)
  );
  return prefix + "-" + suffix;
};

const formatTime = (microseconds) => {
  const total = Math.max(0, Math.floor(microseconds / 1_000_000));
  const hours = Math.floor(total / 3600);
  const minutes = Math.floor((total % 3600) / 60);
  const seconds = total % 60;
  return hours > 0
    ? [hours, minutes, seconds].map((part) => String(part).padStart(2, "0")).join(":")
    : [minutes, seconds].map((part) => String(part).padStart(2, "0")).join(":");
};

const formatSize = (bytes) => {
  if (!Number.isFinite(bytes) || bytes < 0) return "Размер неизвестен";
  if (bytes < 1024) return bytes + " Б";
  const units = ["КБ", "МБ", "ГБ", "ТБ"];
  let value = bytes / 1024;
  let unit = 0;
  while (value >= 1024 && unit < units.length - 1) {
    value /= 1024;
    unit += 1;
  }
  return value.toFixed(value >= 100 ? 0 : 1) + " " + units[unit];
};

function kindFromFile(file) {
  const type = String(file.type || "").toLowerCase();
  const extension = file.name.split(".").pop().toLowerCase();
  if (type.startsWith("video/") || ["mp4", "m4v", "mov", "mkv", "webm", "avi", "mxf"].includes(extension)) return "video";
  if (type.startsWith("audio/") || ["mp3", "wav", "flac", "ogg", "opus", "m4a", "aiff", "aif"].includes(extension)) return "audio";
  if (type.startsWith("image/") || ["jpg", "jpeg", "png", "webp", "gif", "bmp", "tif", "tiff", "heic", "heif", "dng", "raw", "psd"].includes(extension)) return "image";
  return null;
}

function readSavedProject() {
  try {
    const saved = localStorage.getItem(PROJECT_KEY);
    if (!saved) return null;
    const parsed = JSON.parse(saved);
    return validateMediaProject(parsed).ok ? parsed : null;
  } catch {
    return null;
  }
}

export function mediaStudioPanelMarkup() {
  return `
    <div class="media-studio" data-media-studio>
      <header class="media-studio-toolbar">
        <div class="media-studio-brand">
          <span class="media-studio-kicker">DAK CREATIVE WORKSPACE</span>
          <h2>Media Studio</h2>
          <p>Видео · музыка · фотографии · одна монтажная среда</p>
        </div>
        <div class="media-studio-actions">
          <label class="media-studio-button media-studio-import">
            Импорт медиа
            <input type="file" data-media-import multiple accept="${FORMAT_ACCEPT}">
          </label>
          <label class="media-studio-button media-studio-project-import">
            Открыть проект
            <input type="file" data-media-project-import accept="application/json,.json">
          </label>
          <button type="button" class="media-studio-button" data-action="save-project">Сохранить</button>
          <button type="button" class="media-studio-button media-studio-button-primary" data-action="download-project">Экспорт проекта</button>
        </div>
      </header>

      <div class="media-studio-main">
        <aside class="media-studio-library">
          <div class="media-studio-section-head">
            <div><span class="media-studio-kicker">БРАУЗЕР МЕДИА</span><h3>Библиотека</h3></div>
            <span class="media-studio-count" data-media-asset-count>0</span>
          </div>
          <div class="media-studio-search">
            <input type="search" data-media-search placeholder="Найти видео, звук или фото…" aria-label="Поиск в медиатеке" maxlength="120">
          </div>
          <div class="media-studio-asset-list" data-media-assets>
            <p class="media-studio-empty">Импортируйте локальные файлы. Они не загружаются в сеть.</p>
          </div>
          <div class="media-studio-library-foot">
            <span>LOCAL ONLY</span><span data-media-library-state>Медиатека пуста</span>
          </div>
        </aside>

        <section class="media-studio-preview">
          <div class="media-studio-section-head">
            <div><span class="media-studio-kicker">SOURCE / PROGRAM</span><h3>Предпросмотр</h3></div>
            <span class="media-studio-timecode" data-media-playhead>00:00</span>
          </div>
          <div class="media-studio-viewer">
            <div class="media-studio-viewer-empty" data-media-preview-empty>
              <span class="media-studio-viewer-mark">DAK</span>
              <strong>Выберите медиафайл</strong>
              <span>Видео, аудио и изображения открываются локально в браузере.</span>
            </div>
            <img class="media-studio-image-preview" data-media-image-preview alt="Предпросмотр изображения" hidden>
            <video class="media-studio-video-preview" data-media-video-preview controls playsinline preload="metadata" hidden></video>
            <audio class="media-studio-audio-preview" data-media-audio-preview controls preload="metadata" hidden></audio>
          </div>
          <div class="media-studio-preview-meta" data-media-preview-meta>Источник не выбран</div>
          <div class="media-studio-preview-controls">
            <button type="button" data-action="play-preview">Воспроизвести</button>
            <button type="button" data-action="pause-preview">Пауза</button>
            <button type="button" data-action="add-to-timeline" class="media-studio-button-primary">На таймлайн</button>
          </div>
        </section>

        <aside class="media-studio-inspector">
          <div class="media-studio-section-head">
            <div><span class="media-studio-kicker">PROJECT / CLIP</span><h3>Инспектор</h3></div>
          </div>
          <label class="media-studio-field">Название проекта
            <input type="text" data-media-project-name maxlength="160" value="Новый медиапроект">
          </label>
          <div class="media-studio-field-grid">
            <label class="media-studio-field">Разрешение
              <select data-media-resolution>
                <option value="1920x1080">1920 × 1080</option>
                <option value="3840x2160">3840 × 2160</option>
                <option value="1080x1920">1080 × 1920</option>
                <option value="1080x1080">1080 × 1080</option>
                <option value="1280x720">1280 × 720</option>
              </select>
            </label>
            <label class="media-studio-field">FPS
              <select data-media-fps>
                <option value="24">24</option><option value="25">25</option>
                <option value="30" selected>30</option><option value="50">50</option><option value="60">60</option>
              </select>
            </label>
          </div>
          <div class="media-studio-divider"></div>
          <div data-media-clip-inspector>
            <p class="media-studio-empty">Выберите клип на таймлайне для параметров трансформации.</p>
          </div>
          <div class="media-studio-export">
            <span class="media-studio-kicker">DELIVERY PROFILE</span>
            <label class="media-studio-field">Контейнер
              <select data-media-container><option value="mp4">MP4</option><option value="mov">MOV</option><option value="mkv">MKV</option><option value="webm">WebM</option></select>
            </label>
            <div class="media-studio-field-grid">
              <label class="media-studio-field">Видео
                <select data-media-video-codec><option value="h264">H.264</option><option value="hevc">HEVC</option><option value="av1">AV1</option><option value="vp9">VP9</option><option value="ffv1">FFV1</option><option value="prores">ProRes</option></select>
              </label>
              <label class="media-studio-field">Аудио
                <select data-media-audio-codec><option value="aac">AAC</option><option value="opus">Opus</option><option value="flac">FLAC</option><option value="pcm_s24le">PCM 24-bit</option></select>
              </label>
            </div>
            <label class="media-studio-field">Битрейт видео, кбит/с
              <input type="number" data-media-bitrate min="500" max="200000" step="500" value="12000">
            </label>
            <button type="button" class="media-studio-button media-studio-button-primary media-studio-export-button" data-action="export-plan">Подготовить экспорт</button>
            <p class="media-studio-status" data-media-status role="status" aria-live="polite">Готово. Экспорт пока формирует проверочный план, а не видеомастер.</p>
          </div>
        </aside>
      </div>

      <section class="media-studio-timeline">
        <div class="media-studio-timeline-head">
          <div><span class="media-studio-kicker">NON-DESTRUCTIVE EDITING</span><h3>Таймлайн</h3></div>
          <div class="media-studio-edit-tools">
            <button type="button" data-action="undo" title="Отменить">↶</button>
            <button type="button" data-action="redo" title="Повторить">↷</button>
            <button type="button" data-action="split">Разрезать</button>
            <button type="button" data-action="delete-clip">Удалить клип</button>
            <button type="button" data-action="add-marker">Маркер +</button>
            <label>Масштаб <input type="range" min="0.5" max="3" step="0.25" value="1" data-media-zoom></label>
          </div>
        </div>
        <div class="media-studio-timeline-scroll">
          <div class="media-studio-timeline-ruler" data-media-ruler>
            <span>00:00</span><span>Временная шкала · нажмите для установки курсора</span>
          </div>
          <div class="media-studio-track-list" data-media-tracks></div>
        </div>
        <div class="media-studio-timeline-foot">
          <span data-media-timeline-duration>Длительность: 00:00</span>
          <span data-media-snap-state>Привязка: включена</span>
          <span data-media-project-state>Проект не сохранён</span>
        </div>
      </section>

      <footer class="media-studio-integrations">
        <div><strong>Аудио и музыка</strong><span>VentuSample — единственный владелец DSP, семплера, микшера и музыкального рендера.</span><a href="https://github.com/Ivan-VHS/VentuSample" target="_blank" rel="noopener noreferrer">Открыть VentuSample ↗</a></div>
        <div><strong>Видео и композиция</strong><span>DIND готовит shot/timeline планы; фактический рендер требует настроенного host adapter и FFmpeg.</span><a href="https://github.com/Ivan-VHS/DIND" target="_blank" rel="noopener noreferrer">Открыть DIND ↗</a></div>
        <div><strong>Сценарии и профили</strong><span>Reaper автоматизирует рабочие процессы; Pytyliki/OPlague дают ограниченные host/device evidence.</span><a href="https://github.com/Ivan-VHS/Reaper" target="_blank" rel="noopener noreferrer">Открыть Reaper ↗</a></div>
      </footer>
    </div>`;
}

export function initMediaStudioPanel(appWindow) {
  const root = appWindow.querySelector("[data-media-studio]");
  if (!root) return;

  let project = readSavedProject() || createMediaProject({ id: makeId("project") });
  let selectedAssetId = null;
  let selectedClipId = null;
  let selectedTrackId = "v1";
  let playheadUs = 0;
  let zoom = 1;
  let dirty = false;
  let snapEnabled = true;
  const files = new Map();
  const urls = new Map();
  const undoStack = [];
  const redoStack = [];
  let exportSettings = {
    container: "mp4", videoCodec: "h264", audioCodec: "aac", bitrateKbps: 12000
  };

  const $ = (selector) => root.querySelector(selector);
  const status = (message, tone = "info") => {
    const node = $("[data-media-status]");
    if (node) {
      node.textContent = message;
      node.dataset.tone = tone;
    }
  };
  const snapshot = () => JSON.parse(JSON.stringify(project));
  const pushHistory = () => {
    undoStack.push(snapshot());
    if (undoStack.length > 60) undoStack.shift();
    redoStack.length = 0;
  };
  const changed = () => {
    project.updatedAt = new Date().toISOString();
    dirty = true;
    renderAll();
  };
  const persist = () => {
    try {
      localStorage.setItem(PROJECT_KEY, JSON.stringify(project));
      dirty = false;
      $("[data-media-project-state]").textContent = "Сохранено локально";
      return true;
    } catch {
      status("Не удалось сохранить метаданные проекта: локальное хранилище недоступно или заполнено.", "warning");
      return false;
    }
  };
  const setProjectFromDisk = (candidate) => {
    const validation = validateMediaProject(candidate);
    if (!validation.ok) {
      status("Проект отклонён: " + validation.errors.join(" "), "error");
      return false;
    }
    project = candidate;
    selectedAssetId = null;
    selectedClipId = null;
    playheadUs = 0;
    dirty = true;
    renderAll();
    status("Проект открыт. Исходные файлы нужно выбрать повторно — содержимое медиафайлов не копируется в проект.", "warning");
    return true;
  };
  const getAsset = (id) => project.assets.find((asset) => asset.id === id) || null;
  const getClip = (id) => {
    for (const track of project.tracks) {
      const clip = track.clips.find((item) => item.id === id);
      if (clip) return { track, clip };
    }
    return null;
  };
  const getDuration = (asset) => {
    if (asset.kind === "image") return IMAGE_DEFAULT_US;
    return Number.isFinite(asset.durationUs) && asset.durationUs > 0 ? asset.durationUs : 0;
  };
  const setPreviewVisibility = (kind) => {
    $("[data-media-preview-empty]").hidden = kind !== "empty";
    $("[data-media-image-preview]").hidden = kind !== "image";
    $("[data-media-video-preview]").hidden = kind !== "video";
    $("[data-media-audio-preview]").hidden = kind !== "audio";
  };
  const clearPlaybackSources = () => {
    const video = $("[data-media-video-preview]");
    const audio = $("[data-media-audio-preview]");
    video.pause();
    audio.pause();
    video.removeAttribute("src");
    audio.removeAttribute("src");
    video.load();
    audio.load();
  };
  const selectAsset = (assetId) => {
    const asset = getAsset(assetId);
    if (!asset) return;
    selectedAssetId = asset.id;
    selectedClipId = null;
    const url = urls.get(asset.id);
    clearPlaybackSources();
    if (!url) {
      setPreviewVisibility("empty");
      $("[data-media-preview-meta]").textContent = "Файл нужно выбрать повторно для предпросмотра.";
      renderAll();
      return;
    }
    if (asset.kind === "image") {
      const image = $("[data-media-image-preview]");
      image.src = url;
      image.alt = asset.name;
      setPreviewVisibility("image");
    } else if (asset.kind === "video") {
      const video = $("[data-media-video-preview]");
      video.src = url;
      video.load();
      setPreviewVisibility("video");
    } else {
      const audio = $("[data-media-audio-preview]");
      audio.src = url;
      audio.load();
      setPreviewVisibility("audio");
    }
    $("[data-media-preview-meta]").textContent =
      asset.name + " · " + asset.kind.toUpperCase() + " · " + formatSize(asset.sizeBytes);
    renderAll();
  };
  const setAssetMetadata = (assetId, media) => {
    const asset = getAsset(assetId);
    if (!asset) return;
    const duration = Number(media.duration);
    if (Number.isFinite(duration) && duration > 0) asset.durationUs = Math.round(duration * 1_000_000);
    if (Number.isInteger(media.videoWidth) && media.videoWidth > 0) asset.width = media.videoWidth;
    if (Number.isInteger(media.videoHeight) && media.videoHeight > 0) asset.height = media.videoHeight;
    if (Number.isInteger(media.width) && media.width > 0) asset.width = media.width;
    if (Number.isInteger(media.height) && media.height > 0) asset.height = media.height;
    project.updatedAt = new Date().toISOString();
    dirty = true;
    renderAll();
  };
  const inspectImage = (asset, url) => {
    const image = new Image();
    image.onload = () => setAssetMetadata(asset.id, { width: image.naturalWidth, height: image.naturalHeight });
    image.src = url;
  };
  const inspectMediaDuration = (asset, url) => {
    const media = document.createElement(asset.kind);
    media.preload = "metadata";
    media.onloadedmetadata = () => setAssetMetadata(asset.id, media);
    media.onerror = () => status("Браузер не смог прочитать метаданные этого файла. Попробуйте поддерживаемый контейнер/кодек или прокси.", "warning");
    media.src = url;
  };
  const renderAssets = () => {
    const list = $("[data-media-assets]");
    const query = ($("[data-media-search]").value || "").toLowerCase();
    const filtered = project.assets.filter((asset) => (asset.name + " " + asset.kind).toLowerCase().includes(query));
    $("[data-media-asset-count]").textContent = String(project.assets.length);
    $("[data-media-library-state]").textContent = project.assets.length + " источников";
    if (!filtered.length) {
      list.innerHTML = '<p class="media-studio-empty">Нет подходящих файлов. Импортируйте медиа с диска.</p>';
      return;
    }
    list.innerHTML = filtered.map((asset) => {
      const selected = asset.id === selectedAssetId ? " is-selected" : "";
      const icon = asset.kind === "video" ? "▶" : asset.kind === "audio" ? "♫" : "▧";
      const dimensions = asset.width && asset.height ? asset.width + " × " + asset.height : "Размер кадра — не определён";
      const duration = asset.durationUs ? formatTime(asset.durationUs) : (asset.kind === "image" ? "Фото" : "Метаданные загружаются");
      return '<article class="media-studio-asset' + selected + '">' +
        '<button type="button" class="media-studio-asset-main" data-media-select-asset="' + escapeHtml(asset.id) + '">' +
        '<span class="media-studio-asset-icon">' + icon + '</span><span class="media-studio-asset-copy"><strong>' +
        escapeHtml(asset.name) + '</strong><small>' + escapeHtml(asset.kind.toUpperCase()) + ' · ' +
        escapeHtml(formatSize(asset.sizeBytes)) + '</small><small>' + escapeHtml(duration) + ' · ' + escapeHtml(dimensions) + '</small></span></button>' +
        '<button type="button" class="media-studio-asset-add" data-media-add-asset="' + escapeHtml(asset.id) + '" aria-label="Добавить в таймлайн">+</button>' +
        '</article>';
    }).join("");
  };
  const renderTracks = () => {
    const holder = $("[data-media-tracks]");
    const duration = Math.max(30_000_000, projectDurationUs(project));
    const pixelsPerSecond = 38 * zoom;
    const width = Math.min(16000, Math.max(900, (duration / 1_000_000) * pixelsPerSecond));
    holder.style.width = width + "px";
    const clipHtml = (clip) => {
      const asset = getAsset(clip.assetId);
      const left = (clip.startUs / 1_000_000) * pixelsPerSecond;
      const clipWidth = Math.max(58, (clip.durationUs / 1_000_000) * pixelsPerSecond);
      const selected = selectedClipId === clip.id ? " is-selected" : "";
      const title = asset?.name || "Отсутствующий источник";
      return '<button type="button" class="media-studio-clip' + selected + '" data-media-select-clip="' + escapeHtml(clip.id) +
        '" style="left:' + left.toFixed(1) + 'px;width:' + clipWidth.toFixed(1) + 'px" title="' + escapeHtml(title) + '">' +
        '<strong>' + escapeHtml(title) + '</strong><small>' + formatTime(clip.durationUs) + '</small></button>';
    };
    holder.innerHTML = project.tracks.map((track) => {
      const clips = [...track.clips].sort((a, b) => a.startUs - b.startUs).map(clipHtml).join("");
      return '<div class="media-studio-track-row"><div class="media-studio-track-label"><strong>' +
        escapeHtml(track.name) + '</strong><small>' + escapeHtml(track.kind.toUpperCase()) +
        '</small></div><div class="media-studio-track-lane" data-media-track-lane="' + escapeHtml(track.id) + '">' +
        clips + '</div></div>';
    }).join("");
    const playheadLeft = (playheadUs / 1_000_000) * pixelsPerSecond;
    holder.style.setProperty("--playhead-left", playheadLeft + "px");
    $("[data-media-timeline-duration]").textContent = "Длительность: " + formatTime(projectDurationUs(project));
    $("[data-media-playhead]").textContent = formatTime(playheadUs);
    $("[data-media-snap-state]").textContent = "Привязка: " + (snapEnabled ? "включена" : "выключена");
    const ruler = $("[data-media-ruler]");
    ruler.style.width = width + "px";
    const ticks = [];
    for (let seconds = 0; seconds <= duration / 1_000_000; seconds += 10) {
      ticks.push('<span class="media-studio-ruler-tick" style="left:' + (seconds * pixelsPerSecond) + 'px">' + formatTime(seconds * 1_000_000) + '</span>');
    }
    ruler.innerHTML = '<span>00:00</span><span class="media-studio-ruler-help">Нажмите на шкалу, чтобы переместить курсор</span>' + ticks.join("");
  };
  const renderClipInspector = () => {
    const holder = $("[data-media-clip-inspector]");
    const selected = selectedClipId ? getClip(selectedClipId) : null;
    if (!selected) {
      holder.innerHTML = '<p class="media-studio-empty">Выберите клип на таймлайне для параметров трансформации.</p>';
      return;
    }
    const { clip } = selected;
    holder.innerHTML = '<div class="media-studio-selected-clip"><span class="media-studio-kicker">SELECTED CLIP</span><strong>' +
      escapeHtml(getAsset(clip.assetId)?.name || clip.id) + '</strong><small>' + formatTime(clip.startUs) + ' → ' +
      formatTime(clip.startUs + clip.durationUs) + '</small></div>' +
      '<label class="media-studio-field">Масштаб <input type="range" min="0.1" max="4" step="0.05" data-media-clip-field="scale" value="' + clip.transform.scale + '"></label>' +
      '<label class="media-studio-field">Поворот <input type="range" min="-180" max="180" step="1" data-media-clip-field="rotation" value="' + clip.transform.rotation + '"></label>' +
      '<label class="media-studio-field">Прозрачность <input type="range" min="0" max="1" step="0.01" data-media-clip-field="opacity" value="' + clip.transform.opacity + '"></label>' +
      '<label class="media-studio-field">Скорость <input type="range" min="0.25" max="4" step="0.05" data-media-clip-field="speed" value="' + clip.speed + '"></label>' +
      '<label class="media-studio-field">Переход на входе <select data-media-clip-field="transitionIn">' +
      ["cut", "fade", "dissolve", "wipe"].map((value) => '<option value="' + value + '"' + (clip.transitionIn === value ? " selected" : "") + '>' +
        ({ cut: "Склейка", fade: "Фейд", dissolve: "Растворение", wipe: "Шторка" }[value]) + '</option>').join("") +
      '</select></label>' +
      '<p class="media-studio-hint">Параметры записываются в проект как недеструктивные инструкции. Применение эффектов при экспорте требует host compositor.</p>';
  };
  const applyPreviewTransform = () => {
    const selected = selectedClipId ? getClip(selectedClipId)?.clip : null;
    const target = $("[data-media-image-preview]:not([hidden])") || $("[data-media-video-preview]:not([hidden])");
    if (!target || !selected) return;
    target.style.transform = "rotate(" + selected.transform.rotation + "deg) scale(" + selected.transform.scale + ")";
    target.style.opacity = String(selected.transform.opacity);
  };
  const renderAll = () => {
    renderAssets();
    renderTracks();
    renderClipInspector();
    $("[data-media-project-name]").value = project.name;
    $("[data-media-resolution]").value = project.profile.width + "x" + project.profile.height;
    $("[data-media-fps]").value = String(project.profile.fpsNumerator / project.profile.fpsDenominator);
    $("[data-media-project-state]").textContent = dirty ? "Есть несохранённые изменения" : "Сохранено локально";
    applyPreviewTransform();
  };
  const defaultTrackFor = (asset) => {
    if (asset.kind === "audio") return project.tracks.find((track) => track.kind === "audio");
    if (asset.kind === "image") return project.tracks.find((track) => track.kind === "overlay") || project.tracks.find((track) => track.kind === "video");
    return project.tracks.find((track) => track.kind === "video");
  };
  const addAssetToTimeline = (assetId) => {
    const asset = getAsset(assetId);
    if (!asset) return;
    const durationUs = getDuration(asset);
    if (!durationUs) {
      status("Длительность источника ещё не определена. Дождитесь чтения метаданных и повторите.", "warning");
      return;
    }
    const track = defaultTrackFor(asset);
    if (!track || track.locked) {
      status("Подходящая дорожка отсутствует или заблокирована.", "error");
      return;
    }
    pushHistory();
    const trackEnd = track.clips.reduce((end, clip) => Math.max(end, clip.startUs + clip.durationUs), 0);
    const clip = createTimelineClip({
      id: makeId("clip"), assetId: asset.id, trackId: track.id,
      startUs: trackEnd, durationUs
    });
    track.clips.push(clip);
    selectedClipId = clip.id;
    selectedAssetId = asset.id;
    selectedTrackId = track.id;
    changed();
    status("Клип добавлен на дорожку " + track.name + ".", "success");
  };
  const importFiles = (fileList) => {
    const incoming = Array.from(fileList || []).slice(0, MAX_IMPORT_COUNT);
    if (!incoming.length) return;
    let imported = 0;
    pushHistory();
    for (const file of incoming) {
      const kind = kindFromFile(file);
      if (!kind) continue;
      const id = makeId("asset");
      const asset = {
        id, name: file.name.slice(0, 512), kind,
        mimeType: String(file.type || "application/octet-stream").slice(0, 128),
        sizeBytes: file.size, modifiedAt: new Date(file.lastModified || Date.now()).toISOString(),
        durationUs: kind === "image" ? IMAGE_DEFAULT_US : null,
        width: null, height: null, sourcePolicy: "user_selected_local_file"
      };
      project.assets.push(asset);
      files.set(id, file);
      try {
        const url = URL.createObjectURL(file);
        urls.set(id, url);
        if (kind === "image") inspectImage(asset, url);
        else inspectMediaDuration(asset, url);
      } catch {
        status("Браузер не создал локальный preview URL для одного из файлов.", "warning");
      }
      imported += 1;
    }
    changed();
    status(imported + " файлов добавлено в локальную медиатеку. Оригиналы не изменены и не отправлены в сеть.", "success");
    if (imported && project.assets.length) selectAsset(project.assets[project.assets.length - 1].id);
  };
  const downloadJson = (payload, filename) => {
    const blob = new Blob([JSON.stringify(payload, null, 2)], { type: "application/json" });
    const url = URL.createObjectURL(blob);
    const anchor = document.createElement("a");
    anchor.href = url;
    anchor.download = filename;
    anchor.click();
    URL.revokeObjectURL(url);
  };
  const seekPreview = (timeUs) => {
    playheadUs = Math.max(0, Math.min(timeUs, Math.max(projectDurationUs(project), 0)));
    const selected = selectedClipId ? getClip(selectedClipId)?.clip : null;
    const asset = selected ? getAsset(selected.assetId) : getAsset(selectedAssetId);
    if (asset && selected) {
      const media = asset.kind === "audio" ? $("[data-media-audio-preview]") :
        asset.kind === "video" ? $("[data-media-video-preview]") : null;
      if (media && Number.isFinite(media.duration)) {
        media.currentTime = Math.min(media.duration, (selected.sourceInUs + Math.max(0, playheadUs - selected.startUs) * selected.speed) / 1_000_000);
      }
    }
    renderTracks();
  };
  const undo = () => {
    if (!undoStack.length) return;
    redoStack.push(snapshot());
    project = undoStack.pop();
    selectedClipId = null;
    dirty = true;
    renderAll();
    status("Последнее изменение отменено.", "success");
  };
  const redo = () => {
    if (!redoStack.length) return;
    undoStack.push(snapshot());
    project = redoStack.pop();
    selectedClipId = null;
    dirty = true;
    renderAll();
    status("Изменение повторено.", "success");
  };
  const handleClick = (event) => {
    const button = event.target.closest("[data-action], [data-media-select-asset], [data-media-add-asset], [data-media-select-clip]");
    if (!button || !root.contains(button)) return;
    if (button.dataset.mediaSelectAsset) {
      selectAsset(button.dataset.mediaSelectAsset);
      return;
    }
    if (button.dataset.mediaAddAsset) {
      addAssetToTimeline(button.dataset.mediaAddAsset);
      return;
    }
    if (button.dataset.mediaSelectClip) {
      const selected = getClip(button.dataset.mediaSelectClip);
      if (!selected) return;
      selectedClipId = selected.clip.id;
      selectedAssetId = selected.clip.assetId;
      selectedTrackId = selected.track.id;
      const asset = getAsset(selectedAssetId);
      if (asset && urls.has(asset.id)) {
        selectAsset(asset.id);
        selectedClipId = selected.clip.id;
        renderAll();
      } else renderAll();
      seekPreview(selected.clip.startUs);
      return;
    }
    switch (button.dataset.action) {
      case "save-project":
        project.name = $("[data-media-project-name]").value.trim() || "Медиапроект";
        if (persist()) status("Проект и его монтажные метаданные сохранены локально.", "success");
        break;
      case "download-project":
        project.name = $("[data-media-project-name]").value.trim() || project.name;
        downloadJson(project, (project.id || "media-project") + ".dakmedia.json");
        status("JSON проекта экспортирован. Для восстановления локальные исходники нужно выбрать повторно.", "success");
        break;
      case "export-plan":
        try {
          const [width, height] = $("[data-media-resolution]").value.split("x").map(Number);
          const fps = Number($("[data-media-fps]").value);
          exportSettings = {
            container: $("[data-media-container]").value,
            videoCodec: $("[data-media-video-codec]").value,
            audioCodec: $("[data-media-audio-codec]").value,
            bitrateKbps: Number($("[data-media-bitrate]").value),
            width, height, fpsNumerator: fps, fpsDenominator: 1
          };
          const plan = buildExportPlan(project, exportSettings);
          downloadJson(plan, project.id + ".export-plan.json");
          status("План проверен и сохранён. Реальный рендер не запускался: нужен разрешённый FFmpeg/ffprobe host adapter.", "warning");
        } catch (error) {
          status(error instanceof Error ? error.message : "План экспорта не прошёл проверку.", "error");
        }
        break;
      case "add-to-timeline":
        if (selectedAssetId) addAssetToTimeline(selectedAssetId);
        else status("Сначала выберите источник в медиатеке.", "warning");
        break;
      case "play-preview": {
        const video = $("[data-media-video-preview]");
        const audio = $("[data-media-audio-preview]");
        const player = !video.hidden ? video : !audio.hidden ? audio : null;
        if (player) player.play().catch(() => status("Браузер не смог начать воспроизведение этого кодека.", "warning"));
        else status("Для этого источника доступен только просмотр кадра.", "info");
        break;
      }
      case "pause-preview":
        $("[data-media-video-preview]").pause();
        $("[data-media-audio-preview]").pause();
        break;
      case "split": {
        const selected = selectedClipId ? getClip(selectedClipId) : null;
        if (!selected) { status("Выберите клип перед разрезанием.", "warning"); break; }
        const split = splitTimelineClip(selected.clip, playheadUs, {
          left: makeId("clip"), right: makeId("clip")
        });
        if (!split) { status("Курсор должен находиться внутри выбранного клипа.", "warning"); break; }
        pushHistory();
        const index = selected.track.clips.findIndex((clip) => clip.id === selected.clip.id);
        selected.track.clips.splice(index, 1, ...split);
        selectedClipId = split[1].id;
        changed();
        status("Клип разделён на две недеструктивные части.", "success");
        break;
      }
      case "delete-clip": {
        const selected = selectedClipId ? getClip(selectedClipId) : null;
        if (!selected) { status("Сначала выделите клип.", "warning"); break; }
        pushHistory();
        selected.track.clips = selected.track.clips.filter((clip) => clip.id !== selectedClipId);
        selectedClipId = null;
        changed();
        status("Клип удалён из проекта. Файл-источник не затронут.", "success");
        break;
      }
      case "add-marker":
        pushHistory();
        project.markers.push({ id: makeId("marker"), timeUs: playheadUs, label: "Маркер " + (project.markers.length + 1) });
        changed();
        status("Маркер добавлен.", "success");
        break;
      case "undo": undo(); break;
      case "redo": redo(); break;
    }
  };
  const handleChange = async (event) => {
    const target = event.target;
    if (target.matches("[data-media-import]")) {
      importFiles(target.files);
      target.value = "";
      return;
    }
    if (target.matches("[data-media-project-import]")) {
      const file = target.files?.[0];
      target.value = "";
      if (!file) return;
      try {
        const candidate = JSON.parse(await file.text());
        setProjectFromDisk(candidate);
      } catch {
        status("Файл проекта не является корректным JSON.", "error");
      }
      return;
    }
    if (target.matches("[data-media-project-name]")) {
      project.name = target.value.trim() || "Медиапроект";
      changed();
      return;
    }
    if (target.matches("[data-media-resolution]")) {
      const [width, height] = target.value.split("x").map(Number);
      project.profile.width = width;
      project.profile.height = height;
      project.profile.aspectRatio = width + ":" + height;
      changed();
      return;
    }
    if (target.matches("[data-media-fps]")) {
      project.profile.fpsNumerator = Number(target.value);
      project.profile.fpsDenominator = 1;
      changed();
      return;
    }
    if (target.matches("[data-media-clip-field]") && selectedClipId) {
      const selected = getClip(selectedClipId);
      if (!selected) return;
      pushHistory();
      const field = target.dataset.mediaClipField;
      if (field === "transitionIn") selected.clip.transitionIn = target.value;
      else if (field === "speed") selected.clip.speed = Number(target.value);
      else selected.clip.transform[field] = Number(target.value);
      changed();
      return;
    }
  };
  const handleInput = (event) => {
    const target = event.target;
    if (target.matches("[data-media-search]")) renderAssets();
    if (target.matches("[data-media-zoom]")) {
      zoom = Number(target.value) || 1;
      renderTracks();
    }
    if (target.matches("[data-media-clip-field]") && target.type === "range") {
      const selected = selectedClipId ? getClip(selectedClipId) : null;
      if (!selected) return;
      const field = target.dataset.mediaClipField;
      if (field === "speed") selected.clip.speed = Number(target.value);
      else if (field !== "transitionIn") selected.clip.transform[field] = Number(target.value);
      applyPreviewTransform();
    }
  };
  const handleRulerClick = (event) => {
    if (!event.target.closest("[data-media-ruler]")) return;
    const ruler = $("[data-media-ruler]");
    const bounds = ruler.getBoundingClientRect();
    if (bounds.width <= 0) return;
    const duration = Math.max(30_000_000, projectDurationUs(project));
    const fraction = Math.max(0, Math.min(1, (event.clientX - bounds.left) / bounds.width));
    seekPreview(Math.round(duration * fraction));
  };

  root.addEventListener("click", handleClick);
  root.addEventListener("change", handleChange);
  root.addEventListener("input", handleInput);
  $("[data-media-ruler]").addEventListener("click", handleRulerClick);

  const videoPreview = $("[data-media-video-preview]");
  const audioPreview = $("[data-media-audio-preview]");
  videoPreview.addEventListener("timeupdate", () => {
    const selected = selectedClipId ? getClip(selectedClipId) : null;
    if (selected) playheadUs = selected.clip.startUs + Math.max(0, videoPreview.currentTime * 1_000_000 - selected.clip.sourceInUs) / selected.clip.speed;
    else playheadUs = Math.round(videoPreview.currentTime * 1_000_000);
    $("[data-media-playhead]").textContent = formatTime(playheadUs);
  });
  audioPreview.addEventListener("timeupdate", () => {
    const selected = selectedClipId ? getClip(selectedClipId) : null;
    if (selected) playheadUs = selected.clip.startUs + Math.max(0, audioPreview.currentTime * 1_000_000 - selected.clip.sourceInUs) / selected.clip.speed;
    else playheadUs = Math.round(audioPreview.currentTime * 1_000_000);
    $("[data-media-playhead]").textContent = formatTime(playheadUs);
  });

  const resolution = $("[data-media-resolution]");
  resolution.value = project.profile.width + "x" + project.profile.height;
  renderAll();
  if (project.assets.length) {
    status("Проект восстановлен из локальной копии. Повторно выберите источники для воспроизведения и монтажа.", "warning");
  }
}
