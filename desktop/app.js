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
  let localFiles = [];
  let selectedLocalFile = null;
  let fileSort = 'name';
  let fileView = 'list';

  const appDetails = {
    'Обзор': 'Сводка рабочего пространства DAK.',
    'Новости': 'Вечерний курьер — актуальные новости из открытых RSS/Atom-источников с автообновлением, поиском и избранным.',
    'Файлы': 'Локальные пространства, документы и недавние файлы.',
    'Приложения': 'Каталог приложений федерации Ivan-VHS.',
    'Система': 'Системные метрики, диагностика и пользовательские инструменты DAK.',
    'Настройки': 'Внешний вид, доступность и поведение оболочки.',
    'Pytyliki': 'Процессорная рабочая станция: CPU, память и ограниченные измерения.',
    'Reaper': 'Язык программирования, reference runtime и локальная Studio.',
    'OPlague': 'Read-only инвентаризация устройств и проверка метаданных драйверов.',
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
    Duck: 'mora',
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

  function openApp(name, description) {
    if (name === 'Обзор') {
      showToast('Вы уже на главном экране DAK.');
      return;
    }

    const details = description || appDetails[name] || 'Локальное приложение DAK.';
    const productTheme = productThemes[name] || 'mora';
    appDialog.dataset.productTheme = productTheme;
    const isNewsroom = name === 'Новости';
    const isFileManager = name === 'Файлы';
    const genericBody = document.querySelector('#appDialog .dialog-body');
    const newsroomFrame = document.getElementById('newsroomFrame');
    genericBody.hidden = isNewsroom || isFileManager;
    newsroomFrame.hidden = !isNewsroom;
    fileWorkbench.hidden = !isFileManager;
    appDialog.classList.toggle('newsroom-open', isNewsroom);
    appDialog.classList.toggle('file-workbench-open', isFileManager);

    document.getElementById('dialogTitle').textContent = isNewsroom
      ? 'Вечерний курьер'
      : isFileManager ? 'DAK Files' : name;
    document.getElementById('dialogSubtitle').textContent = isNewsroom
      ? 'DAK Newsroom · live RSS/Atom'
      : isFileManager
        ? 'Файловый менеджер · локальный просмотр'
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
      files.forEach((file) => {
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
        fileList.append(row);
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
    shell.dataset.theme = theme;
    const darkEnabled = theme === 'dark';
    document.querySelectorAll('[data-toggle="dark"]').forEach((button) => {
      button.classList.toggle('selected', darkEnabled);
      button.setAttribute('aria-pressed', String(darkEnabled));
      const note = button.querySelector('small');
      if (note) note.textContent = darkEnabled ? 'Midnight blue' : 'Светлая тема';
    });
  }

  document.getElementById('themeToggle').addEventListener('click', () => {
    setTheme(shell.dataset.theme === 'dark' ? 'light' : 'dark');
    showToast(shell.dataset.theme === 'dark' ? 'Тёмная тема включена.' : 'Светлая тема включена.');
  });

  document.querySelectorAll('[data-toggle]').forEach((button) => {
    button.addEventListener('click', () => {
      const setting = button.dataset.toggle;
      const enabled = button.getAttribute('aria-pressed') !== 'true';

      if (setting === 'dark') {
        setTheme(enabled ? 'dark' : 'light');
      } else if (setting === 'motion') {
        shell.dataset.reducedMotion = String(enabled);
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
      }
    });
  });

  document.getElementById('brightness').addEventListener('input', (event) => {
    document.getElementById('brightnessValue').textContent = event.target.value + '%';
  });

  document.getElementById('dialogClose').addEventListener('click', () => appDialog.close());
  document.getElementById('dialogOk').addEventListener('click', () => appDialog.close());
  appDialog.addEventListener('close', () => {
    appDialog.classList.remove('newsroom-open', 'file-workbench-open');
    document.getElementById('newsroomFrame').hidden = true;
    fileWorkbench.hidden = true;
    document.querySelector('#appDialog .dialog-body').hidden = false;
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

  document.getElementById('clearNotifications').addEventListener('click', () => {
    const list = document.querySelector('.notification-list');
    list.innerHTML = '<div class="empty-notices"><span>✓</span><strong>Всё просмотрено</strong><small>Новых уведомлений нет</small></div>';
    showToast('Уведомления очищены в этой сессии.');
  });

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
})();
