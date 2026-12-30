import * as ExperienceShell from "./experience-shell.js";
import * as AgentTrustCenter from "./agent-trust-center.mjs";

(() => {
  const shell = document.getElementById('shell');
  const appDialog = document.getElementById('appDialog');
  const commandDialog = document.getElementById('commandDialog');
  const toast = document.getElementById('toast');
  const commandInput = document.getElementById('commandInput');
  const commandResults = document.getElementById('commandResults');
  const fileWorkbench = document.getElementById('fileWorkbench');
  const fileFolderInput = document.getElementById('fileFolderInput');
  const fileList = document.getElementById('fileList');
  const fileInspector = document.getElementById('fileInspector');
  const fileSearch = document.getElementById('fileSearch');
  const fileCurrentPath = document.getElementById('fileCurrentPath');
  const fileStatus = document.getElementById('fileStatus');
  let toastTimer;
  const journal = new ExperienceShell.UndoJournal();
  const snapshotStorageKey = "dak.semantic-workspace.snapshot.v1";
  const ownerStorageKey = "dak.local-owner.v1";
  let stateRevision = 0;
  let activeApp = "Обзор";
  let agentTrustCenterDispose = null;
  let activeIntentPlan = null;
  let brightnessStart = null;

  function localOwnerId() {
    try {
      let id = window.localStorage.getItem(ownerStorageKey);
      if (!id) {
        id = window.crypto?.randomUUID?.() || `local-${Date.now()}-${Math.random().toString(16).slice(2)}`;
        window.localStorage.setItem(ownerStorageKey, id);
      }
      return id;
    } catch {
      return "ephemeral-local-session";
    }
  }

  const ownerId = localOwnerId();

  function readUiState() {
    return ExperienceShell.normalizeUiState({
      theme: shell.dataset.theme,
      reducedMotion: shell.dataset.reducedMotion === "true",
      ecoMode: shell.dataset.ecoMode === "true",
      brightness: Number(document.getElementById("brightness")?.value ?? 100),
      activeApp,
    });
  }

  function captureView() {
    const notices = document.querySelector(".notification-list");
    return {
      state: readUiState(),
      noticeNodes: notices ? Array.from(notices.children, (node) => node.cloneNode(true)) : [],
    };
  }

  function applyUiState(state) {
    const safe = ExperienceShell.normalizeUiState(state);
    setTheme(safe.theme);
    shell.dataset.reducedMotion = String(safe.reducedMotion);
    shell.dataset.ecoMode = String(safe.ecoMode);
    const brightness = document.getElementById("brightness");
    const brightnessValue = document.getElementById("brightnessValue");
    if (brightness) brightness.value = String(safe.brightness);
    if (brightnessValue) brightnessValue.textContent = safe.brightness + "%";
    activeApp = safe.activeApp;
    document.querySelectorAll(".nav-item").forEach((item) => {
      item.classList.toggle("active", item.dataset.app === activeApp);
    });
    document.querySelectorAll(".dock-app").forEach((item) => {
      item.classList.toggle("selected", item.dataset.app === activeApp);
    });
  }

  function applyView(view) {
    applyUiState(view.state);
    const notices = document.querySelector(".notification-list");
    if (notices) notices.replaceChildren(...view.noticeNodes.map((node) => node.cloneNode(true)));
    stateRevision += 1;
    refreshJournalControls();
  }

  function refreshJournalControls() {
    const status = journal.status();
    const undo = document.getElementById("undoAction");
    const redo = document.getElementById("redoAction");
    const restoreSnapshot = document.getElementById("restoreSnapshotTrigger");
    if (restoreSnapshot) restoreSnapshot.disabled = !hasSavedSemanticSnapshot();
    if (undo) {
      undo.disabled = !status.canUndo;
      undo.setAttribute("aria-label", status.canUndo ? "Отменить: " + journalLabel("undo") : "Нет действий для отмены");
    }
    if (redo) {
      redo.disabled = !status.canRedo;
      redo.setAttribute("aria-label", status.canRedo ? "Повторить последнее действие" : "Нет действий для повтора");
    }
  }

  function journalLabel(direction) {
    return direction === "undo" ? "последнее изменение" : "изменение";
  }

  function recordViewChange(label, mutation) {
    const before = captureView();
    mutation();
    const after = captureView();
    journal.record({
      label,
      undo: () => applyView(before),
      redo: () => applyView(after),
    });
    stateRevision += 1;
    refreshJournalControls();
    return after;
  }

  function renderEphemeralActions(appName) {
    const surface = document.getElementById("contextSurface");
    if (!surface) return;
    const context = appName === "Настройки" ? "settings"
      : appName === "Файлы" ? "files"
      : appName === "Система" ? "system" : "default";
    const actions = ExperienceShell.ephemeralActionsFor(context);
    surface.replaceChildren();
    const heading = document.createElement("strong");
    heading.textContent = "ДЕЙСТВИЯ ДЛЯ ТЕКУЩЕГО КОНТЕКСТА";
    surface.appendChild(heading);
    for (const action of actions) {
      const button = document.createElement("button");
      button.type = "button";
      button.dataset.action = action.id;
      button.textContent = action.label;
      button.addEventListener("click", () => {
        if (action.id === "snapshot") saveSemanticSnapshot();
        else if (action.id === "privacy") openPrivacyPreview();
        else if (action.id === "eco") recordViewChange("Экономичный режим", () => { shell.dataset.ecoMode = "true"; });
        else if (action.id === "motion") recordViewChange("Уменьшение движения", () => { shell.dataset.reducedMotion = "true"; });
        else openIntentPreview();
      });
      surface.appendChild(button);
    }
    surface.hidden = false;
  }

  function hasSavedSemanticSnapshot() {
    try {
      const snapshot = JSON.parse(window.localStorage.getItem(snapshotStorageKey) || "null");
      return ExperienceShell.validateSemanticSnapshot(snapshot, ownerId);
    } catch {
      return false;
    }
  }

  function saveSemanticSnapshot() {
    try {
      const snapshot = ExperienceShell.createSemanticSnapshot({
        state: readUiState(),
        ownerId,
        workspaceId: "main",
      });
      const serialized = JSON.stringify(snapshot);
      const previous = window.localStorage.getItem(snapshotStorageKey);
      window.localStorage.setItem(snapshotStorageKey, serialized);
      journal.record({
        label: "Создать снимок состояния",
        undo: () => previous === null
          ? window.localStorage.removeItem(snapshotStorageKey)
          : window.localStorage.setItem(snapshotStorageKey, previous),
        redo: () => window.localStorage.setItem(snapshotStorageKey, serialized),
      });
      stateRevision += 1;
      refreshJournalControls();
      showToast("Локальный снимок сохранён. Файлы и учётные данные не включены.");
    } catch {
      showToast("Не удалось сохранить локальный снимок: хранилище недоступно.");
    }
  }

  function restoreSemanticSnapshot() {
    let snapshot;
    try {
      snapshot = JSON.parse(window.localStorage.getItem(snapshotStorageKey) || "null");
    } catch {
      showToast("Снимок повреждён или недоступен.");
      return;
    }
    if (!ExperienceShell.validateSemanticSnapshot(snapshot, ownerId)) {
      showToast("Нет действительного снимка для этой локальной учётной записи.");
      return;
    }
    if (!window.confirm("Восстановить только параметры оболочки и активный раздел?")) return;
    recordViewChange("Восстановить снимок оболочки", () => applyUiState(snapshot.state));
    showToast("Снимок оболочки восстановлен.");
  }

  function openIntentPreview() {
    const dialog = document.getElementById("intentDialog");
    if (!dialog) return;
    activeIntentPlan = null;
    document.getElementById("intentInput").value = "";
    renderIntentPlan();
    if (!dialog.open) dialog.showModal();
    document.getElementById("intentInput").focus();
  }

  function renderIntentPlan() {
    const input = document.getElementById("intentInput");
    const preview = document.getElementById("intentPreview");
    const approve = document.getElementById("intentApprove");
    if (!input || !preview || !approve) return;
    activeIntentPlan = ExperienceShell.buildIntentPlan(input.value, readUiState(), stateRevision);
    preview.replaceChildren();
    const title = document.createElement("strong");
    const description = document.createElement("p");
    const boundary = document.createElement("small");
    if (activeIntentPlan.valid) {
      title.textContent = activeIntentPlan.title;
      description.textContent = activeIntentPlan.description;
      boundary.textContent = "LOCAL · 1 шаг · предварительный просмотр · требуется подтверждение";
    } else {
      title.textContent = "Ничего не выполняется";
      description.textContent = activeIntentPlan.explanation || "Поддерживается ограниченный набор локальных действий.";
      boundary.textContent = activeIntentPlan.reason === "unsupported-intent"
        ? "Нет безопасного обработчика для этой команды."
        : "Введите команду длиной до 160 символов.";
    }
    preview.append(title, description, boundary);
    approve.disabled = !activeIntentPlan.valid;
  }

  function executeIntentPlan() {
    if (!activeIntentPlan) return;
    const decision = ExperienceShell.intentExecutionDecision(activeIntentPlan, {
      approved: true,
      currentRevision: stateRevision,
      sameLocalSession: true,
    });
    if (decision !== "dispatch-approved-local-action") {
      showToast("План устарел или не прошёл проверку. Сформируйте его заново.");
      renderIntentPlan();
      return;
    }
    const action = activeIntentPlan.steps[0].action;
    if (action.type === "snapshot.create") {
      document.getElementById("intentDialog").close();
      saveSemanticSnapshot();
      return;
    }
    recordViewChange(activeIntentPlan.title, () => {
      if (action.type === "preference.ecoMode") shell.dataset.ecoMode = String(action.value);
      else if (action.type === "preference.reducedMotion") shell.dataset.reducedMotion = "true";
      else if (action.type === "preference.theme.toggle") setTheme(shell.dataset.theme === "dark" ? "light" : "dark");
      else if (action.type === "navigation.open") {
        activeApp = action.target;
        document.querySelectorAll(".nav-item").forEach((item) => item.classList.toggle("active", item.dataset.app === activeApp));
        document.querySelectorAll(".dock-app").forEach((item) => item.classList.toggle("selected", item.dataset.app === activeApp));
      }
    });
    document.getElementById("intentDialog").close();
    showToast("Подтверждённое локальное действие выполнено.");
  }

  function openPrivacyPreview() {
    const dialog = document.getElementById("privacyDialog");
    if (dialog && !dialog.open) dialog.showModal();
  }

  const appDetails = {
    'DAK Everyday': 'Десять локальных приложений для расходов, чеков, поездок, смен, осмотров, еды, подписок, заметок, питомцев и событий.',
    'Обзор': 'Сводка рабочего пространства DAK.',
    'Примерочная': 'Moi — локальная виртуальная примерочная, каталог одежды и кодекс вертикальной сборки.',
    'Moi': 'AI-примерочная DAK: ручной резервный режим и дополнительный локальный AI-контур.',
    'Новости': 'Вечерний курьер — актуальные новости из открытых RSS/Atom-источников с автообновлением, поиском и избранным.',
    'Файлы': 'Локальные пространства, документы и недавние файлы.',
    'Приложения': 'Каталог приложений федерации Ivan-VHS.',
    'Система': 'Системные метрики, диагностика и пользовательские инструменты DAK.',
    'System Intelligence Center': 'MoonTreach — карта DAK, диагностика рисков, очередь улучшений и управление проверенными обновлениями.',
    'Control Center': 'Совместимый маршрут к MoonTreach System Intelligence Center.',
    'Настройки': 'Внешний вид, доступность и поведение оболочки.',
    'Pytyliki': 'Процессорная рабочая станция: CPU, память и ограниченные измерения.',
    'Reaper': 'Язык программирования, reference runtime и локальная Studio.',
    'OPlague': 'Инвентаризация устройств, проверка пакетов и подготовка контролируемых планов изменений.',
    'VentuSample': 'Генерация сэмплов и офлайн-обработка аудио.',
    'Kaskad': 'Точная математическая среда K3: вычисления, конечные эксперименты и воспроизводимые результаты.',
    'Ynifed': 'Локальная система решений и доказательств: альтернативы, источники и пересмотр решений.',
    'MEMENTO': 'Локальная рабочая станция задач, заметок, напоминаний и восстановления.',
    'SAM': 'Gatehouse: проверка политик pull request, планирование очередей и подтверждённые действия.',
    'Kungen': 'Цифровой учебник Kungen: kihon, kata, bunkai, kumite и аттестация.',
    'Kavun': 'Фотогалерея и библиотека воспоминаний: альбомы, визуальный поиск и недеструктивная обработка.',
    'Ka-bon': 'Локальный учёт доходов и расходов, категории, квитанции и планирование бюджета; финансовые действия не выполняются.',
    'Gloverty': 'Автоматизация и жесты: правила if/then, триггеры, макросы и явные границы разрешений.',
    'Po': 'Браузер и рабочее пространство веб-навигации: вертикальные вкладки, чтение и контроль разрешений сайтов.',
    'Illidia': 'Игровая библиотека и DuckBridge: запуск совместимых игр зависит от установленных провайдеров и слоёв совместимости.',
    'Unify': 'Связь устройств: аутентифицированное сопряжение, передача файлов и выборочная синхронизация.',
    'Профиль': 'Локальная учётная запись и настройки пользовательской сессии.',
    'Проект DAK': 'Архитектура и пользовательская оболочка DAK.'
  };

  const projectRepositories = {
    Pytyliki: 'https://github.com/Ivan-VHS/Pytyliki',
    Reaper: 'https://github.com/Ivan-VHS/Reaper',
    OPlague: 'https://github.com/Ivan-VHS/OPlague',
    VentuSample: 'https://github.com/Ivan-VHS/VentuSample',
    Kaskad: 'https://github.com/Ivan-VHS/Kaskad',
    Ynifed: 'https://github.com/Ivan-VHS/Ynifed',
    MEMENTO: 'https://github.com/Ivan-VHS/MEMENTO',
    SAM: 'https://github.com/Ivan-VHS/SAM',
    Kungen: 'https://github.com/Ivan-VHS/Kungen'
  };

  const coreServiceApps = new Set(['Kavun', 'Ka-bon', 'Gloverty', 'Po', 'Illidia', 'Unify']);
  const productThemes = {
    DAK: 'mora',
    Reaper: 'reaper',
    Pytyliki: 'pytyliki',
    OPlague: 'security',
    VentuSample: 'ventusample',
    Kaskad: 'kaskad',
    Ynifed: 'ledger',
    MEMENTO: 'memento',
    SAM: 'sam',
    Kungen: 'kungen',
    Potreby: 'potreby',
    Kavun: 'kavun',
    'Ka-bon': 'finance',
    Gloverty: 'automation',
    Po: 'browser',
    Illidia: 'gaming',
    Unify: 'connectivity',
    Sestem: 'mora',
    SetupUP: 'mora',
    ORGze: 'finance',
    Abriganza: 'ledger',
    Olaab: 'ventusample',
    'Seu-Beu': 'security',
    'Love-IL': 'kungen',
    Poi: 'browser',
    'Poi-2': 'kungen',
    'Po-2': 'browser',
    GameCharager: 'gaming',
    EXEdotEXE: 'security',
    'Red Sparrow / 赤雀': 'ventusample',
    'Mora AI': 'automation',
    Sentinel: 'security',
    Restore: 'security',
    Bridge: 'connectivity',
    Control: 'mora',
    Proof: 'ledger',
    Continuity: 'security',
    'Mora Boost': 'gaming',
    'DAK Desktop': 'mora',
    'Mora Commons': 'mora',
    Jora: 'reaper',
    'Beelzebub AV': 'security',
    Klipot: 'security',
    Cockos: 'ventusample',
    CineForge: 'ventusample',
    SAMBU: 'reaper',
    ToolNG: 'mora',
    ReaperCripple: 'reaper',
    Kloz: 'mora',
    CO: 'mora',
    SaintSI: 'reaper',
    NUN: 'mora',
    NUNLauncher: 'mora',
    'Fragile-Baby': 'kungen',
    Luci: 'automation',
    Hellduck: 'gaming',
    BlopScore: 'gaming',
    '9circ': 'mora',
    'Jungelist-Massive': 'ventusample',
    Weelzevul: 'security',
    Potreby: 'potreby'
  };


  function showToast(message) {
    toast.textContent = message;
    toast.classList.add('visible');
    window.clearTimeout(toastTimer);
    toastTimer = window.setTimeout(() => toast.classList.remove('visible'), 2600);
  }

  function unmountSystemIntelligence() {
    try {
      if (typeof window.DAKMoonTreachDispose === "function") window.DAKMoonTreachDispose();
    } catch (error) {
      console.warn("MoonTreach panel cleanup failed:", error);
    }
    delete window.DAKMoonTreachDispose;
    document.getElementById("moontreachMount")?.remove();
    appDialog.classList.remove("moontreach-open");
  }

  function mountSystemIntelligence() {
    const body = document.querySelector("#appDialog .dialog-body");
    if (!body) return;
    let mount = document.getElementById("moontreachMount");
    if (!mount) {
      mount = document.createElement("div");
      mount.id = "moontreachMount";
      mount.className = "moontreach-mount";
      body.appendChild(mount);
    }
    if (!window.DAKMoonTreach || typeof window.DAKMoonTreach.mount !== "function") {
      mount.textContent = "MoonTreach System Intelligence не загрузился. Проверьте локальный модуль Mora.";
      return;
    }
    window.DAKMoonTreachDispose = window.DAKMoonTreach.mount(mount, { notify: showToast });
  }

  function unmountAgentTrustCenter() {
    try {
      if (typeof agentTrustCenterDispose === "function") agentTrustCenterDispose();
    } catch (error) {
      console.warn("Agent Trust Center cleanup failed:", error);
    }
    agentTrustCenterDispose = null;
    document.getElementById("agentTrustCenterMount")?.remove();
    appDialog.classList.remove("agent-trust-center-open");
  }

  function mountAgentTrustCenter() {
    const body = document.querySelector("#appDialog .dialog-body");
    if (!body) return;
    let mount = document.getElementById("agentTrustCenterMount");
    if (!mount) {
      mount = document.createElement("div");
      mount.id = "agentTrustCenterMount";
      mount.className = "agent-trust-center-mount";
      body.appendChild(mount);
    }
    if (typeof AgentTrustCenter.mount !== "function") {
      mount.textContent = "Agent Trust Center не загрузился. Проверьте локальный модуль Mora.";
      return;
    }
    agentTrustCenterDispose = AgentTrustCenter.mount(mount, { notify: showToast });
  }

  function openApp(name, description) {
    activeApp = name === "Обзор" ? "Обзор" : name;
    stateRevision += 1;
    unmountSystemIntelligence();
    unmountAgentTrustCenter();
    if (name === 'Обзор') {
      showToast('Вы уже на главном экране DAK.');
      return;
    }

    const details = description || appDetails[name] || 'Локальное приложение DAK.';
    const isWardrobe = name === 'Примерочная' || name === 'Moi';
    const wardrobeFrame = document.getElementById('wardrobeFrame');
    const isNewsroom = name === 'Новости';
    const isFileManager = name === 'Файлы';
    const isDuckEveryday = name === 'DAK Everyday';
    const isSystemIntelligence = name === "System Intelligence Center" || name === "Control Center";
    const isAgentTrustCenter = name === "Agent Trust Center";
    const genericBody = document.querySelector('#appDialog .dialog-body');
    const newsroomFrame = document.getElementById('newsroomFrame');
    genericBody.hidden = isNewsroom || isFileManager || isWardrobe;
    if (wardrobeFrame) wardrobeFrame.hidden = !isWardrobe;
    newsroomFrame.hidden = !isNewsroom;
    duckEverydayFrame.hidden = !isDuckEveryday;
    fileWorkbench.hidden = !isFileManager;
    appDialog.classList.toggle('wardrobe-open', isWardrobe);
    appDialog.classList.toggle('newsroom-open', isNewsroom);
    appDialog.classList.toggle('file-workbench-open', isFileManager);
    appDialog.classList.toggle('duck-everyday-open', isDuckEveryday);
    appDialog.classList.toggle('moontreach-open', isSystemIntelligence);
    appDialog.classList.toggle('agent-trust-center-open', isAgentTrustCenter);
    if (isDuckEveryday && duckEverydayFrame.dataset.loaded !== 'true') {
      duckEverydayFrame.src = duckEverydayFrame.dataset.src;
      duckEverydayFrame.dataset.loaded = 'true';
    } else if (!isDuckEveryday && duckEverydayFrame.dataset.loaded === 'true') {
      duckEverydayFrame.src = 'about:blank';
      duckEverydayFrame.dataset.loaded = 'false';
    }
    document.getElementById('dialogTitle').textContent = isNewsroom
      ? 'Вечерний курьер'
      : isWardrobe ? 'Moi'
      : isFileManager ? 'DAK Files'
      : isSystemIntelligence ? 'System Intelligence Center'
      : isAgentTrustCenter ? 'Mora Agent Trust Center' : name;
    document.getElementById('dialogSubtitle').textContent = isNewsroom
      ? 'DAK Newsroom · live RSS/Atom'
      : isWardrobe
        ? 'Moi · ручная 2D-примерка и optional local AI'
        : isFileManager
        ? 'Файловый менеджер · локальный просмотр'
        : isDuckEveryday
          ? '10 локальных приложений · пользовательский PWA'
          : isSystemIntelligence
            ? 'MoonTreach · System Intelligence Center'
            : isAgentTrustCenter
              ? 'Mora · локальная политика и подтверждения'
              : (coreServiceApps.has(name)
              ? 'DAK Core Services · пользовательский прототип'
              : 'Приложение DAK');
    document.getElementById('dialogHeading').textContent = name;
    document.getElementById('dialogDescription').textContent = details;
    const projectRepoLink = document.getElementById('projectRepoLink');
    const projectUrl = projectRepositories[name];
    if (projectRepoLink) {
      projectRepoLink.hidden = !projectUrl;
      if (projectUrl) projectRepoLink.href = projectUrl;
      else projectRepoLink.removeAttribute('href');
    }
    if (isFileManager) renderLocalFiles();
    if (typeof appDialog.showModal === 'function' && !appDialog.open) appDialog.showModal();
    renderEphemeralActions(name);
    if (isSystemIntelligence) mountSystemIntelligence();
    if (isAgentTrustCenter) mountAgentTrustCenter();

    document.querySelectorAll('.nav-item').forEach((item) => {
      item.classList.toggle('active', item.dataset.app === name);
    });
    document.querySelectorAll('.dock-app').forEach((item) => {
      item.classList.toggle('selected', item.dataset.app === name);
    });
  }

  function relativeFilePath(file) {
    return file.webkitRelativePath || file.name;
  }

  function formatFileSize(bytes) {
    if (bytes < 1024) return bytes + ' Б';
    const units = ['КиБ', 'МиБ', 'ГиБ'];
    let value = bytes / 1024;
    let unit = units[0];
    for (let index = 1; value >= 1024 && index < units.length; index += 1) {
      value /= 1024;
      unit = units[index];
    }
    return value.toFixed(value >= 10 ? 1 : 2) + ' ' + unit;
  }

  function renderFileInspector(file) {
    fileInspector.replaceChildren();
    if (!file) {
      const icon = document.createElement('span');
      icon.className = 'fm-inspector-icon';
      icon.textContent = '◈';
      const title = document.createElement('strong');
      title.textContent = 'Сведения о файле';
      const note = document.createElement('p');
      note.textContent = 'Выберите элемент списка, чтобы увидеть его тип, размер и время изменения.';
      fileInspector.append(icon, title, note);
      return;
    }
    const icon = document.createElement('span');
    icon.className = 'fm-inspector-icon';
    icon.textContent = '▤';
    const title = document.createElement('strong');
    title.textContent = file.name;
    const rows = [
      ['Путь', relativeFilePath(file)],
      ['Тип', file.type || 'Не определён'],
      ['Размер', formatFileSize(file.size)],
      ['Изменён', new Date(file.lastModified).toLocaleString('ru-RU')],
    ];
    fileInspector.append(icon, title);
    rows.forEach(([label, value]) => {
      const item = document.createElement('div');
      item.className = 'fm-detail-row';
      const key = document.createElement('small');
      key.textContent = label;
      const valueNode = document.createElement('span');
      valueNode.textContent = value;
      item.append(key, valueNode);
      fileInspector.append(item);
    });
    if (file.sha256) {
      const digest = document.createElement('div');
      digest.className = 'fm-hash';
      digest.textContent = 'SHA-256 · ' + file.sha256;
      fileInspector.append(digest);
    }
  }

  function renderLocalFiles() {
    if (!fileList) return;
    const query = (fileSearch?.value || '').trim().toLocaleLowerCase();
    const files = localFiles.filter((file) => relativeFilePath(file).toLocaleLowerCase().includes(query));
    files.sort((left, right) => {
      if (fileSort === 'size') return right.size - left.size || left.name.localeCompare(right.name, 'ru');
      if (fileSort === 'modified') return right.lastModified - left.lastModified;
      return relativeFilePath(left).localeCompare(relativeFilePath(right), 'ru');
    });
    fileList.replaceChildren();
    fileList.classList.toggle('grid', fileView === 'grid');

    if (!files.length) {
      const empty = document.createElement('div');
      empty.className = 'fm-empty';
      const icon = document.createElement('span');
      icon.textContent = localFiles.length ? '⌕' : '▤';
      const title = document.createElement('strong');
      title.textContent = localFiles.length ? 'Ничего не найдено' : 'Папка не выбрана';
      const note = document.createElement('small');
      note.textContent = localFiles.length
        ? 'Измените поисковый запрос.'
        : 'Откройте локальную папку. Доступ ограничен выбранными вами файлами.';
      const button = document.createElement('button');
      button.type = 'button';
      button.dataset.fmAction = 'choose-folder';
      button.textContent = 'Выбрать папку';
      empty.append(icon, title, note, button);
      fileList.append(empty);
    } else {
      const folders = new Map();
      files.forEach((file) => {
        const relativePath = relativeFilePath(file);
        const separator = relativePath.indexOf('/');
        const folderName = separator >= 0 ? relativePath.slice(0, separator) : 'Основная папка';
        if (!folders.has(folderName)) folders.set(folderName, []);
        folders.get(folderName).push(file);
      });

      folders.forEach((folderFiles, folderName) => {
        const folder = document.createElement('details');
        folder.className = 'cv-accordion cv-fold fm-folder-accordion';
        folder.open = true;

        const summary = document.createElement('summary');
        const folderTitle = document.createElement('span');
        folderTitle.textContent = folderName;
        const folderCount = document.createElement('small');
        folderCount.className = 'fm-folder-count';
        folderCount.textContent = folderFiles.length + ' элементов';
        summary.append(folderTitle, folderCount);

        const contents = document.createElement('div');
        contents.className = 'cv-accordion__body fm-folder-contents';

        folderFiles.forEach((file) => {
          const row = document.createElement('button');
          row.type = 'button';
          row.className = 'fm-file-row';
          row.setAttribute('role', 'option');
          row.setAttribute('aria-selected', String(file === selectedLocalFile));
          row.classList.toggle('selected', file === selectedLocalFile);
          const name = document.createElement('span');
          name.className = 'fm-file-name';
          name.textContent = relativeFilePath(file);
          const type = document.createElement('span');
          type.textContent = file.type || (file.name.includes('.') ? file.name.split('.').pop().toUpperCase() : 'Файл');
          const size = document.createElement('span');
          size.textContent = formatFileSize(file.size);
          const modified = document.createElement('span');
          modified.textContent = new Date(file.lastModified).toLocaleDateString('ru-RU');
          row.append(name, type, size, modified);
          row.addEventListener('click', () => {
            selectedLocalFile = file;
            renderLocalFiles();
            renderFileInspector(file);
          });
          contents.append(row);
        });

        folder.append(summary, contents);
        fileList.append(folder);
      });
    }

    const count = localFiles.length;
    const visible = files.length;
    fileStatus.textContent = count
      ? visible + ' из ' + count + ' файлов · только чтение'
      : 'Откройте папку для просмотра её содержимого';
    renderFileInspector(selectedLocalFile);
  }

  async function hashSelectedLocalFile() {
    if (!selectedLocalFile) {
      showToast('Сначала выберите файл.');
      return;
    }
    if (selectedLocalFile.size > 64 * 1024 * 1024) {
      showToast('Для preview SHA-256 ограничен файлами до 64 МиБ.');
      return;
    }
    if (!window.crypto?.subtle) {
      showToast('SHA-256 недоступен в текущем контексте браузера.');
      return;
    }
    try {
      showToast('Вычисляется SHA-256…');
      const bytes = await selectedLocalFile.arrayBuffer();
      const digest = await window.crypto.subtle.digest('SHA-256', bytes);
      selectedLocalFile.sha256 = Array.from(new Uint8Array(digest))
        .map((byte) => byte.toString(16).padStart(2, '0'))
        .join('');
      renderFileInspector(selectedLocalFile);
      showToast('SHA-256 рассчитан.');
    } catch (error) {
      showToast('Не удалось вычислить SHA-256: ' + error.message);
    }
  }

  function copyLocalFileValue(value) {
    if (!value) {
      showToast('Сначала выберите файл.');
      return;
    }
    if (!navigator.clipboard?.writeText) {
      showToast('Буфер обмена недоступен: используйте HTTPS или локальный контекст.');
      return;
    }
    navigator.clipboard.writeText(value)
      .then(() => showToast('Скопировано в буфер обмена.'))
      .catch(() => showToast('Браузер запретил доступ к буферу обмена.'));
  }

  function installFileWorkbench() {
    if (!fileWorkbench) return;
    fileFolderInput?.addEventListener('change', () => {
      localFiles = Array.from(fileFolderInput.files || []);
      selectedLocalFile = null;
      const folderName = localFiles[0]?.webkitRelativePath?.split('/')[0];
      fileCurrentPath.textContent = folderName || (localFiles.length ? 'Выбранные файлы' : 'Локальная папка не выбрана');
      renderLocalFiles();
      showToast(localFiles.length
        ? 'Загружен список файлов. Исходные файлы не изменяются.'
        : 'В выбранной папке файлов не найдено.');
    });
    fileSearch?.addEventListener('input', renderLocalFiles);
    fileWorkbench.addEventListener('click', (event) => {
      const action = event.target.closest('[data-fm-action]')?.dataset.fmAction;
      if (!action) return;
      fileWorkbench.querySelectorAll('.fm-menu[open]').forEach((menu) => menu.removeAttribute('open'));
      if (action === 'choose-folder') fileFolderInput?.click();
      else if (action === 'refresh') renderLocalFiles();
      else if (action === 'close') appDialog.close();
      else if (action === 'copy-name') copyLocalFileValue(selectedLocalFile?.name);
      else if (action === 'copy-path') copyLocalFileValue(selectedLocalFile ? relativeFilePath(selectedLocalFile) : '');
      else if (action === 'clear-selection') {
        selectedLocalFile = null;
        renderLocalFiles();
      } else if (action === 'view-list') {
        fileView = 'list';
        renderLocalFiles();
      } else if (action === 'view-grid') {
        fileView = 'grid';
        renderLocalFiles();
      } else if (action === 'sort-name') {
        fileSort = 'name';
        renderLocalFiles();
      } else if (action === 'sort-size') {
        fileSort = 'size';
        renderLocalFiles();
      } else if (action === 'details') {
        if (!selectedLocalFile) showToast('Сначала выберите файл.');
        else renderFileInspector(selectedLocalFile);
      } else if (action === 'hash') hashSelectedLocalFile();
      else if (action === 'about') {
        showToast('DAK Files · локальный просмотр выбранной папки, без записи и запуска файлов.');
      }
    });
    renderLocalFiles();
  }

  function openSearch() {
    if (typeof commandDialog.showModal === 'function' && !commandDialog.open) {
      commandDialog.showModal();
      commandInput.value = '';
      filterCommands('');
      window.setTimeout(() => commandInput.focus(), 40);
    }
  }

  function filterCommands(query) {
    const term = query.trim().toLocaleLowerCase();
    commandResults.querySelectorAll('button').forEach((button) => {
      const haystack = (button.dataset.app || '') + ' ' +
        (button.dataset.description || '') + ' ' + button.textContent;
      button.hidden = !haystack.toLocaleLowerCase().includes(term);
    });
  }

  document.addEventListener('click', (event) => {
    const appButton = event.target.closest('[data-app]');
    if (!appButton || appButton.closest('#commandResults')) return;
    event.preventDefault();
    openApp(appButton.dataset.app, appButton.dataset.description);
    if (commandDialog.open) commandDialog.close();
  });

  document.getElementById('searchTrigger').addEventListener('click', openSearch);
  document.getElementById('dockSearch').addEventListener('click', openSearch);
  commandInput.addEventListener('input', () => filterCommands(commandInput.value));

  commandResults.addEventListener('click', (event) => {
    const button = event.target.closest('button[data-app]');
    if (!button) return;
    openApp(button.dataset.app, button.dataset.description);
    if (commandDialog.open) commandDialog.close();
  });

  document.addEventListener('keydown', (event) => {
    if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === "z") {
      event.preventDefault();
      const result = event.shiftKey ? journal.redo() : journal.undo();
      if (result.applied) {
        stateRevision += 1;
        refreshJournalControls();
        showToast((event.shiftKey ? "Повторено: " : "Отменено: ") + result.label);
      }
      return;
    }
    if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'k') {
      event.preventDefault();
      if (window.DAKShellUX && typeof window.DAKShellUX.openPalette === 'function') {
        window.DAKShellUX.openPalette();
      } else {
        openSearch();
      }
    }
  });

  function setTheme(theme) {
    if (window.DAKShellUX && typeof window.DAKShellUX.setTheme === 'function') {
      window.DAKShellUX.setTheme(theme);
    } else {
      shell.dataset.theme = theme;
    }
    const darkEnabled = theme === 'dark';
    document.querySelectorAll('[data-toggle="dark"]').forEach((button) => {
      button.classList.toggle('selected', darkEnabled);
      button.setAttribute('aria-pressed', String(darkEnabled));
      const note = button.querySelector('small');
      if (note) note.textContent = darkEnabled ? 'Midnight blue' : 'Светлая тема';
    });
    // Keep the persisted shell-UX preference in sync with this legacy toggle.
    shell.dispatchEvent(new CustomEvent('dak:themechange', { detail: { theme } }));
  }

  document.getElementById("undoAction").addEventListener("click", () => {
    const result = journal.undo();
    if (result.applied) {
      stateRevision += 1;
      refreshJournalControls();
      showToast("Отменено: " + result.label);
    }
  });
  document.getElementById("redoAction").addEventListener("click", () => {
    const result = journal.redo();
    if (result.applied) {
      stateRevision += 1;
      refreshJournalControls();
      showToast("Повторено: " + result.label);
    }
  });

  document.getElementById("intentTrigger").addEventListener("click", openIntentPreview);
  document.getElementById("intentClose").addEventListener("click", () => document.getElementById("intentDialog").close());
  document.getElementById("intentCancel").addEventListener("click", () => document.getElementById("intentDialog").close());
  document.getElementById("intentInput").addEventListener("input", renderIntentPlan);
  document.getElementById("intentInput").addEventListener("keydown", (event) => {
    if (event.key === "Enter") {
      event.preventDefault();
      renderIntentPlan();
    }
  });
  document.getElementById("intentApprove").addEventListener("click", executeIntentPlan);
  document.getElementById("snapshotTrigger").addEventListener("click", saveSemanticSnapshot);
  document.getElementById("restoreSnapshotTrigger").addEventListener("click", restoreSemanticSnapshot);
  document.getElementById("privacyTrigger").addEventListener("click", openPrivacyPreview);
  document.getElementById("privacyClose").addEventListener("click", () => document.getElementById("privacyDialog").close());
  document.getElementById("privacyCloseButton").addEventListener("click", () => document.getElementById("privacyDialog").close());

  document.getElementById('themeToggle').addEventListener('click', () => {
    recordViewChange("Изменение темы", () => setTheme(shell.dataset.theme === "dark" ? "light" : "dark"));
    showToast(shell.dataset.theme === 'dark' ? 'Тёмная тема включена.' : 'Светлая тема включена.');
  });

  document.querySelectorAll('[data-toggle]').forEach((button) => {
    button.addEventListener('click', () => {
      const setting = button.dataset.toggle;
      const enabled = button.getAttribute('aria-pressed') !== 'true';

      if (setting === 'dark') {
        setTheme(enabled ? 'dark' : 'light');
      } else if (setting === 'motion') {
        if (window.DAKShellUX && typeof window.DAKShellUX.setReducedMotion === 'function') {
          window.DAKShellUX.setReducedMotion(enabled);
        } else {
          shell.dataset.reducedMotion = String(enabled);
        }
        button.classList.toggle('selected', enabled);
        button.setAttribute('aria-pressed', String(enabled));
        showToast(enabled ? 'Уменьшение анимации включено.' : 'Обычная анимация включена.');
      } else {
        button.classList.toggle('selected', enabled);
        button.setAttribute('aria-pressed', String(enabled));
        const note = button.querySelector('small');
        if (note) {
          const label = setting === 'wifi' ? 'Wi-Fi' : 'Bluetooth';
          note.textContent = enabled ? 'Включён' : 'Выключен';
          showToast(label + ': ' + (enabled ? 'включён' : 'выключен') + ' в демонстрации.');
        }
      });
      if (setting === "motion") {
        showToast(enabled ? "Уменьшение анимации включено." : "Обычная анимация включена.");
      } else if (setting === "wifi" || setting === "bluetooth") {
        const label = setting === "wifi" ? "Wi-Fi" : "Bluetooth";
        showToast(label + ": " + (enabled ? "включён" : "выключен") + " в демонстрации.");
      }
    });
  });

  const brightnessControl = document.getElementById("brightness");
  brightnessControl.addEventListener("pointerdown", () => { brightnessStart = captureView(); });
  brightnessControl.addEventListener("keydown", () => { if (!brightnessStart) brightnessStart = captureView(); });
  brightnessControl.addEventListener("input", (event) => {
    document.getElementById("brightnessValue").textContent = event.target.value + "%";
  });
  brightnessControl.addEventListener("change", () => {
    const before = brightnessStart || captureView();
    brightnessStart = null;
    const after = captureView();
    journal.record({
      label: "Яркость интерфейса",
      undo: () => applyView(before),
      redo: () => applyView(after),
    });
    stateRevision += 1;
    refreshJournalControls();
  });

  document.getElementById('dialogClose').addEventListener('click', () => appDialog.close());
  appDialog.addEventListener('close', unmountSystemIntelligence);
  appDialog.addEventListener('close', unmountAgentTrustCenter);
  appDialog.addEventListener('close', () => {
    const frame = document.getElementById('duckEverydayFrame');
    if (frame.dataset.loaded === 'true') {
      frame.src = 'about:blank';
      frame.dataset.loaded = 'false';
    }
  });
  document.getElementById('dialogOk').addEventListener('click', () => appDialog.close());
  appDialog.addEventListener('close', () => {
    appDialog.classList.remove('newsroom-open', 'file-workbench-open', 'wardrobe-open');
    const wardrobeFrame = document.getElementById('wardrobeFrame');
    if (wardrobeFrame) wardrobeFrame.hidden = true;
    document.getElementById('newsroomFrame').hidden = true;
    document.getElementById('pomniFrame').hidden = true;
    document.querySelector('#appDialog .dialog-body').hidden = false;
    const surface = document.getElementById("contextSurface");
    if (surface) {
      surface.replaceChildren();
      surface.hidden = true;
    }
  });
  appDialog.addEventListener('click', (event) => {
    if (event.target === appDialog) appDialog.close();
  });

  document.getElementById('notificationsTrigger').addEventListener('click', () => {
    const panel = document.getElementById('notificationsPanel');
    panel.scrollIntoView({ behavior: shell.dataset.reducedMotion === 'true' ? 'auto' : 'smooth', block: 'center' });
    panel.classList.add('notification-focus');
    window.setTimeout(() => panel.classList.remove('notification-focus'), 850);
  });

  document.getElementById("clearNotifications").addEventListener("click", () => {
    recordViewChange("Очистить уведомления", () => {
      const list = document.querySelector(".notification-list");
      list.replaceChildren();
      const empty = document.createElement("div");
      empty.className = "empty-notices";
      const icon = document.createElement("span");
      icon.textContent = "✓";
      const title = document.createElement("strong");
      title.textContent = "Всё просмотрено";
      const note = document.createElement("small");
      note.textContent = "Новых уведомлений нет";
      empty.append(icon, title, note);
      list.appendChild(empty);
    });
    showToast("Уведомления очищены. Действие можно отменить.");
  });

  const pulseMount = document.getElementById("moraSystemPulse");
  if (pulseMount && typeof window.DAKMoonTreach?.mountSystemPulse === "function") {
    window.DAKMoonTreach.mountSystemPulse(pulseMount);
  }

  function updateClock() {
    const now = new Date();
    document.getElementById('clock').textContent = new Intl.DateTimeFormat('ru-RU', {
      hour: '2-digit',
      minute: '2-digit'
    }).format(now);
  }

  updateClock();
  window.setInterval(updateClock, 15000);
  filterCommands('');
  installFileWorkbench();

  // Local-only wallpaper preference. The accepted IDs come from this shell's catalogue.
  const wallpaperPicker=document.getElementById('wallpaperSelect');
  if(wallpaperPicker&&shell){
    const wallpaperKey='dak.mora.wallpaper.v1';
    const allowedWallpapers=new Set(Array.from(wallpaperPicker.options,option=>option.value));
    const applyWallpaper=(value,persist)=>{
      if(!allowedWallpapers.has(value))return;
      shell.dataset.wallpaper=value;wallpaperPicker.value=value;
      if(persist){try{localStorage.setItem(wallpaperKey,value)}catch(_){showToast('Обои применены только на эту сессию.')}}
    };
    let savedWallpaper='quiet-orbit';
    try{const stored=localStorage.getItem(wallpaperKey);if(stored&&allowedWallpapers.has(stored))savedWallpaper=stored}catch(_){}
    applyWallpaper(savedWallpaper,false);
    wallpaperPicker.addEventListener('change',()=>applyWallpaper(wallpaperPicker.value,true));
  }

})();
