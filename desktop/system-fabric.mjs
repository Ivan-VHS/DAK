const PORTFOLIO_SCHEMA = "dak.source-portfolio.v4";
const CAPABILITY_SCHEMA = "ivan-vhs.system-capabilities.v1";
const APPS_SCHEMA = "dak.mora.system-apps.v1";
const ALLOWED_STATUSES = new Set(["implemented", "partial", "planned", "not_applicable", "not_assessed"]);
const ID_PATTERN = /^[a-z][a-z0-9-]{0,63}$/;
const SHA_LENGTH = { sha1: 40, sha256: 64 };

const STATUS_LABELS = {
  implemented: "Подтверждено",
  partial: "Частично",
  planned: "В плане",
  not_applicable: "Не применяется",
  not_assessed: "Не оценено"
};
const DOMAIN_LABELS = {
  "processor-systems": "Процессорные системы",
  "language-and-toolchain": "Язык и toolchain",
  "device-and-driver-evidence": "Устройства и драйверы",
  "audio-and-dsp": "Audio / DSP",
  "mathematical-research": "Математические исследования",
  "safe-github-automation": "Автоматизация поставки",
  "fighting-game": "Игровой продукт",
  "ai-film-and-animation-production": "AI film / animation"
};
const CONTROL_LABELS = {
  "security-trust": "Безопасность и доверие",
  "network-interoperability": "Сеть и совместимость",
  "deployment-servicing": "Развёртывание и обслуживание",
  "user-experience-storage": "Интерфейс и хранение",
  "compatibility-lifecycle": "Совместимость и жизненный цикл"
};

const isRecord = (value) => value !== null && typeof value === "object" && !Array.isArray(value);
const nonEmpty = (value) => typeof value === "string" && value.trim().length > 0;
const safePath = (value) => nonEmpty(value)
  && !value.startsWith("/")
  && !value.includes("\\")
  && value.split("/").every((part) => part && part !== "." && part !== "..");
const uniqueIds = (rows, label) => {
  const ids = new Set();
  for (const row of rows) {
    if (!isRecord(row) || !ID_PATTERN.test(row.id || "") || ids.has(row.id)) {
      throw new TypeError(label + ": пустой, неверный или повторяющийся ID.");
    }
    ids.add(row.id);
  }
};

export function validateSystemFabricSources(sources) {
  if (!isRecord(sources)) throw new TypeError("System Fabric: источники должны быть объектом.");
  const { portfolio, capabilities, apps } = sources;

  if (!isRecord(portfolio) || portfolio.schema !== PORTFOLIO_SCHEMA || portfolio.version !== 4
      || !Array.isArray(portfolio.repositories) || portfolio.repositories.length < 1
      || portfolio.repositories.length > 64) {
    throw new TypeError("System Fabric: неверный реестр федеративных репозиториев.");
  }

  uniqueIds(portfolio.repositories, "Реестр репозиториев");
  for (const repo of portfolio.repositories) {
    if (!/^Ivan-VHS\/[A-Za-z0-9._-]+$/.test(repo.repository || "")
        || repo.url !== "https://github.com/" + repo.repository + ".git"
        || !nonEmpty(repo.default_branch)
        || !SHA_LENGTH[repo.object_format]
        || typeof repo.pinned_commit !== "string"
        || repo.pinned_commit.length !== SHA_LENGTH[repo.object_format]
        || !/^[0-9a-f]+$/i.test(repo.pinned_commit)
        || !safePath(repo.path)
        || !repo.path.startsWith("source-portfolio/")
        || !nonEmpty(repo.license)
        || !nonEmpty(repo.domain)
        || !nonEmpty(repo.responsibility)
        || !nonEmpty(repo.runtime_boundary)
        || !nonEmpty(repo.build_system)
        || repo.auto_build !== false
        || repo.auto_execute !== false
        || !isRecord(repo.inventory)) {
      throw new TypeError("System Fabric: некорректный или небезопасный источник " + repo.id + ".");
    }
    for (const field of ["tree_entries", "tracked_files", "tracked_bytes", "hidden_files"]) {
      if (!Number.isSafeInteger(repo.inventory[field]) || repo.inventory[field] < 0) {
        throw new TypeError("System Fabric: неверный inventory." + field + " у " + repo.id + ".");
      }
    }
    if (repo.inventory.tracked_files > repo.inventory.tree_entries
        || repo.inventory.hidden_files > repo.inventory.tracked_files) {
      throw new TypeError("System Fabric: противоречивый inventory у " + repo.id + ".");
    }
  }

  if (!isRecord(capabilities) || capabilities.schema !== CAPABILITY_SCHEMA || capabilities.version !== 1
      || !isRecord(capabilities.adoption_rules)
      || !Array.isArray(capabilities.adoption_rules.allowed_statuses)
      || !Array.isArray(capabilities.source_groups) || !Array.isArray(capabilities.controls)
      || capabilities.controls.length < 1 || capabilities.controls.length > 128) {
    throw new TypeError("System Fabric: неверный реестр готовности системы.");
  }
  const declaredStatuses = new Set(capabilities.adoption_rules.allowed_statuses);
  if ([...ALLOWED_STATUSES].some((status) => !declaredStatuses.has(status))) {
    throw new TypeError("System Fabric: реестр готовности не объявляет полный набор статусов.");
  }
  uniqueIds(capabilities.source_groups, "Группы готовности");
  uniqueIds(capabilities.controls, "Контрольные области");
  const groupIds = new Set(capabilities.source_groups.map((group) => group.id));
  for (const control of capabilities.controls) {
    if (!groupIds.has(control.source_group)
        || !ALLOWED_STATUSES.has(control.status)
        || !nonEmpty(control.assessment)
        || !Array.isArray(control.evidence)
        || !Array.isArray(control.verification)
        || !Array.isArray(control.limitations)
        || ![...control.evidence, ...control.verification, ...control.limitations].every(nonEmpty)
        || ![...control.evidence, ...control.verification].every(safePath)) {
      throw new TypeError("System Fabric: некорректная область готовности " + control.id + ".");
    }
  }

  if (!isRecord(apps) || apps.schema !== APPS_SCHEMA || apps.version !== 1
      || apps.runtime !== "browser-desktop-panel"
      || apps.native_process_launch !== "not-implemented"
      || !Array.isArray(apps.apps) || apps.apps.length < 1 || apps.apps.length > 128) {
    throw new TypeError("System Fabric: неверный каталог приложений Mora.");
  }
  uniqueIds(apps.apps, "Каталог Mora");
  for (const app of apps.apps) {
    const panelPath = typeof app.panel === "string" ? app.panel.split("#", 1)[0] : "";
    if (!nonEmpty(app.name) || !nonEmpty(app.category) || !nonEmpty(app.description)
        || !nonEmpty(app.maturity) || !safePath(panelPath)
        || (app.canonical_id !== undefined && !ID_PATTERN.test(app.canonical_id))) {
      throw new TypeError("System Fabric: некорректная запись приложения " + app.id + ".");
    }
  }

  const trackedFiles = portfolio.repositories.reduce((total, repo) => total + repo.inventory.tracked_files, 0);
  const trackedBytes = portfolio.repositories.reduce((total, repo) => total + repo.inventory.tracked_bytes, 0);
  return Object.freeze({
    portfolio,
    capabilities,
    apps,
    summary: Object.freeze({
      repositories: portfolio.repositories.length,
      trackedFiles,
      trackedBytes,
      controls: capabilities.controls.length,
      applications: apps.apps.length
    })
  });
}

export async function loadSystemFabric(fetchImpl = globalThis.fetch) {
  if (typeof fetchImpl !== "function") throw new TypeError("System Fabric: fetch недоступен.");
  const sources = [
    ["portfolio", new URL("../federation/repositories.v4.json", import.meta.url)],
    ["capabilities", new URL("../.architecture/system-capabilities.v1.json", import.meta.url)],
    ["apps", new URL("./system-apps.json", import.meta.url)]
  ];
  const entries = await Promise.all(sources.map(async ([key, url]) => {
    const response = await fetchImpl(url, {
      method: "GET",
      cache: "no-store",
      credentials: "same-origin",
      headers: { Accept: "application/json" }
    });
    if (!response?.ok) throw new Error(key + ": HTTP " + (response?.status ?? "недоступен") + ".");
    return [key, await response.json()];
  }));
  return validateSystemFabricSources(Object.fromEntries(entries));
}

const esc = (value) => String(value ?? "").replace(/[&<>"']/g, (char) => ({
  "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;"
}[char]));

function sourceCard(repo) {
  const website = repo.url.slice(0, -4);
  const inventory = repo.inventory;
  const domain = DOMAIN_LABELS[repo.domain] || repo.domain;
  return `<article class="sf-card sf-source-card" data-fabric-card>
    <div class="sf-card-head"><span class="sf-tag">PINNED SOURCE</span><span class="sf-license">${esc(repo.license)}</span></div>
    <h4>${esc(repo.repository.split("/")[1])}</h4>
    <p class="sf-domain">${esc(domain)}</p>
    <p class="sf-description">${esc(repo.responsibility)}</p>
    <div class="sf-facts"><span>${inventory.tracked_files.toLocaleString("ru-RU")} files</span><span>${esc(repo.build_system)}</span></div>
    <p class="sf-boundary">${esc(repo.runtime_boundary)}</p>
    <div class="sf-card-foot"><code>${esc(repo.pinned_commit.slice(0, 12))}</code><a href="${esc(website)}/commit/${esc(repo.pinned_commit)}" target="_blank" rel="noopener noreferrer">Исходный commit ↗</a></div>
  </article>`;
}

function evidenceLinks(paths) {
  if (!paths.length) return '<span class="sf-no-evidence">Нет зарегистрированных ссылок</span>';
  return paths.slice(0, 4).map((path) =>
    `<a href="https://github.com/Ivan-VHS/DAK/blob/main/${esc(path)}" target="_blank" rel="noopener noreferrer">${esc(path)}</a>`
  ).join("");
}

function controlCard(control) {
  const status = STATUS_LABELS[control.status] || control.status;
  const title = CONTROL_LABELS[control.id] || control.id;
  const group = control.source_group.replace(/-/g, " ");
  const limitation = control.limitations[0] || "Ограничения не перечислены.";
  return `<article class="sf-card sf-control-card" data-fabric-card>
    <div class="sf-card-head"><span class="sf-tag">${esc(group)}</span><span class="sf-status ${esc(control.status)}">${esc(status)}</span></div>
    <h4>${esc(title)}</h4>
    <p class="sf-description">${esc(control.assessment)}</p>
    <p class="sf-boundary">${esc(limitation)}</p>
    <details class="sf-evidence"><summary>Evidence и проверки · ${control.evidence.length + control.verification.length}</summary>
      <div><strong>Evidence</strong>${evidenceLinks(control.evidence)}</div>
      <div><strong>Verification</strong>${evidenceLinks(control.verification)}</div>
    </details>
  </article>`;
}

function appCard(app) {
  return `<article class="sf-card sf-app-card" data-fabric-card>
    <div class="sf-card-head"><span class="sf-tag">${esc(app.category)}</span><span class="sf-maturity">${esc(app.maturity)}</span></div>
    <h4>${esc(app.name)}</h4>
    <p class="sf-description">${esc(app.description)}</p>
    <div class="sf-card-foot"><code>${esc(app.id)}</code><span>${esc(app.panel)}</span></div>
  </article>`;
}

function loadingState() {
  return `<section class="sf-panel"><div class="sf-loading"><span class="sf-pulse"></span><strong>Собираем System Fabric</strong><p>Читаем три авторитетных реестра DAK. Сборка и запуск импортированного кода не выполняются.</p></div></section>`;
}

export function renderSystemFabric(data, state = {}) {
  if (!data && state.loading) return loadingState();
  if (!data) {
    return `<section class="sf-panel"><div class="sf-empty"><span class="sf-kicker">SYSTEM FABRIC / CATALOGUE</span><h3>Единая карта пока не загружена</h3><p>${esc(state.error || "Проверьте доступность каталогов DAK.")}</p><button class="mt-button secondary" data-action="refresh-fabric">↻ Повторить</button></div></section>`;
  }

  const { summary, portfolio, capabilities, apps } = data;
  const loadedAt = state.loadedAt ? new Date(state.loadedAt).toLocaleString("ru-RU", { dateStyle: "medium", timeStyle: "short" }) : "Загружено";
  const repositories = portfolio.repositories.map(sourceCard).join("");
  const controls = capabilities.controls.map(controlCard).join("");
  const appCards = apps.apps.map(appCard).join("");
  const trackedFiles = summary.trackedFiles.toLocaleString("ru-RU");
  const trackedMb = (summary.trackedBytes / (1024 * 1024)).toFixed(1);

  return `<section class="sf-panel" aria-label="DAK System Fabric">
    <header class="sf-hero">
      <div class="sf-hero-copy">
        <span class="sf-kicker">MORA / DAK / SYSTEM FABRIC</span>
        <h2>Разрозненные части.<br><em>Одна система.</em></h2>
        <p>Единая обозримая карта источников, приложений и доказанной готовности. У каждого модуля есть владелец, граница исполнения и проверяемая точка входа.</p>
        <div class="sf-source-stamp"><span class="sf-pulse"></span>Реестры загружены · ${esc(loadedAt)}</div>
      </div>
      <div class="sf-emblem"><span>ONE SYSTEM</span><strong>DAK</strong><small>COMPOSED · TRACEABLE · BOUNDED</small></div>
    </header>

    <div class="sf-metrics">
      <article><span>Федеративные проекты</span><strong>${summary.repositories}</strong><small>закреплённые исходники</small></article>
      <article><span>Tracked files</span><strong>${trackedFiles}</strong><small>${trackedMb} MiB в инвентаре</small></article>
      <article><span>Области готовности</span><strong>${summary.controls}</strong><small>со статусом и evidence</small></article>
      <article><span>Приложения Mora</span><strong>${summary.applications}</strong><small>зарегистрированные панели</small></article>
    </div>

    <div class="sf-root">
      <span class="sf-kicker">COMPOSITION ROOT</span>
      <div><strong>DAK</strong><span>Единая точка композиции</span></div>
      <p>Владеет ядром, ABI, политиками, системными службами, адаптерами и сессией Mora. Специализированные продукты сохраняют свои исходники, лицензии и границы.</p>
    </div>
    <div class="sf-connect"><span>VERSIONED CONTRACTS · EXPLICIT OWNERSHIP · NO IMPLICIT EXECUTION</span></div>

    <div class="sf-toolbar">
      <div><span class="sf-kicker">SYSTEM MAP</span><h3>Слои одной системы</h3></div>
      <div class="sf-toolbar-actions"><label class="sf-search-label"><span>Поиск</span><input type="search" data-fabric-search placeholder="Модуль, приложение, capability…" autocomplete="off"></label><button class="mt-button secondary" data-action="refresh-fabric">↻ Обновить реестры</button></div>
    </div>

    <section class="sf-layer">
      <div class="sf-layer-title"><h3>01 / Source portfolio</h3><span>${summary.repositories} проектов</span></div>
      <p class="sf-layer-note">Закреплённые исходные деревья. Наличие кода в портфеле не означает, что он собран, установлен или включён в ядро.</p>
      <div class="sf-grid sf-repository-grid">${repositories}</div>
    </section>

    <section class="sf-layer">
      <div class="sf-layer-title"><h3>02 / Mora experience</h3><span>${summary.applications} приложений</span></div>
      <p class="sf-layer-note">Каталог панелей текущей браузерной оболочки. Нативный запуск процессов отдельно отмечен как ещё не реализованный.</p>
      <div class="sf-grid sf-app-grid">${appCards}</div>
    </section>

    <section class="sf-layer">
      <div class="sf-layer-title"><h3>03 / Readiness ledger</h3><span>${summary.controls} областей</span></div>
      <p class="sf-layer-note">Статусы берутся из архитектурного реестра, а не выводятся из факта наличия файлов.</p>
      <div class="sf-grid sf-control-grid">${controls}</div>
    </section>

    <footer class="sf-footnote"><strong>Чёткая граница:</strong> System Fabric — read-only проекция трёх авторитетных каталогов. Она не собирает проекты, не запускает приложения, не меняет firmware, драйверы, диски или системные настройки. Реальная телеметрия и операции остаются в MoonTreach Host с его отдельными capability-проверками.</footer>
  </section>`;
}
