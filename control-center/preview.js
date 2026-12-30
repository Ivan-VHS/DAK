const root = document.getElementById("screen");
if (!root) throw new Error("Mora Control Center needs #screen");

const $ = (selector, parent = document) => parent.querySelector(selector);
const make = (tag, className, text) => {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
};

const STATUS = Object.freeze({
  primary: "ОСНОВНОЙ СЛОЙ",
  host: "HOST-ПРИЛОЖЕНИЕ",
  partial: "ЧАСТИЧНО / ПРОТОТИП",
  docs: "КОНТРАКТ / ДОКУМЕНТАЦИЯ",
  tool: "ИНСТРУМЕНТ"
});

function safePath(value) {
  if (typeof value !== "string" || !value.trim() || value.includes("\\") ||
      value.startsWith("/") || value.split("/").some((part) => !part || part === "." || part === "..")) {
    throw new Error("Каталог содержит небезопасный путь");
  }
  return value;
}

function sourceUrl(repository, path) {
  const safe = safePath(path);
  const encoded = safe.split("/").map(encodeURIComponent).join("/");
  return "https://github.com/" + repository + "/blob/main/" + encoded;
}

function link(href, label, className = "cc-link") {
  const node = make("a", className, label);
  node.href = href;
  node.target = "_blank";
  node.rel = "noopener noreferrer";
  return node;
}

function updateExternalLinks(catalog) {
  const values = [
    ["#sidebar-repo", catalog.links.repo],
    ["#top-repo", catalog.links.repo],
    ["#menu-actions", catalog.links.actions],
    ["#menu-releases", catalog.links.releases],
    ["#footer-readme", catalog.links.readme],
    ["#footer-security", catalog.links.security]
  ];
  for (const [selector, href] of values) {
    const node = $(selector);
    if (node) node.href = href;
  }
  const product = $("#brand-product");
  if (product) product.textContent = catalog.product.toUpperCase();
  const footer = $("#footer-product");
  if (footer) footer.textContent = "ARCHITECTURE SNAPSHOT · НЕ LIVE-МЕТРИКИ";
  const sidebarStatus = $("#sidebar-status");
  if (sidebarStatus) sidebarStatus.textContent = "LOCAL PREVIEW · ATLAS SNAPSHOT VERIFIED";
  const breadcrumbs = $("#breadcrumbs");
  if (breadcrumbs) breadcrumbs.textContent = "DAK / MORA / SYSTEM CONTROL CENTER";
  const context = $("#top-context");
  if (context) context.textContent = "System Atlas · архитектурный снимок реестров";
}

function buildNavigation(catalog, state, renderResults) {
  const nav = $("#side-nav");
  if (!nav) return;
  nav.replaceChildren();

  const entries = [{ id: "all", title: "Обзор" }, ...catalog.groups.map((group) => ({
    id: group.id,
    title: group.title
  }))];

  for (const entry of entries) {
    const button = make("button", "cc-nav-button", entry.title);
    button.type = "button";
    button.dataset.group = entry.id;
    button.classList.toggle("active", state.group === entry.id);
    button.setAttribute("aria-current", state.group === entry.id ? "page" : "false");
    button.addEventListener("click", () => {
      nav.querySelector("[data-atlas]")?.classList.remove("active");
      state.group = entry.id;
      for (const item of nav.querySelectorAll("[data-group]")) {
        const active = item.dataset.group === state.group;
        item.classList.toggle("active", active);
        item.setAttribute("aria-current", active ? "page" : "false");
      }
      renderResults();
    });
    nav.append(button);
  }

  const atlasButton = make("button", "cc-nav-button cc-nav-atlas", "SYSTEM ATLAS");
  atlasButton.type = "button";
  atlasButton.dataset.atlas = "true";
  atlasButton.addEventListener("click", () => {
    for (const item of nav.querySelectorAll("[data-group]")) {
      item.classList.remove("active");
      item.setAttribute("aria-current", "false");
    }
    atlasButton.classList.add("active");
    $("#system-atlas")?.scrollIntoView({ behavior: "smooth", block: "start" });
  });
  nav.append(atlasButton);
}

function renderStats(catalog) {
  const total = catalog.groups.reduce((sum, group) => sum + group.items.length, 0);
  const counts = Object.keys(STATUS).map((key) => ({
    key,
    count: catalog.groups.reduce((sum, group) =>
      sum + group.items.filter((item) => item.status === key).length, 0)
  }));
  return [
    { label: "ГРУППЫ", value: catalog.groups.length },
    { label: "ЭЛЕМЕНТЫ КАТАЛОГА", value: total },
    { label: "HOST-ПОВЕРХНОСТИ", value: counts.find((item) => item.key === "host")?.count || 0 },
    { label: "ЧАСТИЧНЫЕ СЛОИ", value: counts.find((item) => item.key === "partial")?.count || 0 }
  ];
}

function renderItem(item, repository) {
  const card = make("article", "cc-item");
  const top = make("div", "cc-item-top");
  const name = make("h3", "cc-item-name", item.name);
  const badge = make("span", "cc-status cc-status-" + item.status, STATUS[item.status] || "НЕ ПРОВЕРЕНО");
  top.append(name, badge);

  const detail = make("p", "cc-item-detail", item.detail);
  const path = make("code", "cc-item-path", item.path);
  const bottom = make("div", "cc-item-bottom");
  bottom.append(path, link(sourceUrl(repository, item.path), "ИСХОДНИК ↗", "cc-source-link"));
  card.append(top, detail, bottom);
  return card;
}

function renderGroups(container, catalog, state) {
  container.replaceChildren();
  const query = state.query.trim().toLocaleLowerCase("ru");
  const groups = state.group === "all"
    ? catalog.groups
    : catalog.groups.filter((group) => group.id === state.group);

  let visibleItems = 0;
  for (const group of groups) {
    const items = group.items.filter((item) => {
      const text = [item.name, item.detail, item.path, STATUS[item.status] || ""].join(" ").toLocaleLowerCase("ru");
      return !query || text.includes(query);
    });
    if (!items.length) continue;

    const section = make("section", "cc-group");
    const heading = make("div", "cc-group-heading");
    const title = make("h2", "", group.title);
    const count = make("span", "cc-group-count", String(items.length).padStart(2, "0"));
    heading.append(title, count);

    const grid = make("div", "cc-items");
    for (const item of items) {
      grid.append(renderItem(item, catalog.repo));
      visibleItems += 1;
    }
    section.append(heading, grid);
    container.append(section);
  }

  if (!visibleItems) {
    const empty = make("div", "cc-empty", "Ничего не найдено. Измени поисковый запрос или выбери другую группу.");
    container.append(empty);
  }
  const resultCount = $("#cc-result-count");
  if (resultCount) resultCount.textContent = visibleItems + " / " +
    groups.reduce((sum, group) => sum + group.items.length, 0) + " COMPONENTS";
}


function buildAtlasCard(title, eyebrow, description, details) {
  const card = make("article", "sa-card");
  card.append(
    make("div", "sa-card-eyebrow", eyebrow),
    make("h3", "sa-card-title", title),
    make("p", "sa-card-description", description)
  );
  if (details && details.length) {
    const list = make("ul", "sa-card-details");
    for (const entry of details) list.append(make("li", "", entry));
    card.append(list);
  }
  return card;
}

function atlasDetails(values) {
  return Array.isArray(values) ? values.filter((value) => typeof value === "string") : [];
}

function buildAtlasSection(atlas) {
  const section = make("section", "sa-atlas");
  section.id = "system-atlas";
  const heading = make("div", "sa-heading");
  heading.append(
    make("div", "cc-eyebrow", "SYSTEM ATLAS / GENERATED ARCHITECTURE SNAPSHOT"),
    make("h2", "", "Единая карта системы"),
    make("p", "sa-intro",
      "Архитектурные слои, зрелость подсистем, владение проектами и контракты интеграции — в одном представлении.")
  );
  heading.append(make("div", "sa-snapshot-note",
    "SOURCE-DERIVED SNAPSHOT · НЕ LIVE CI · НЕ ГРАФ ФАКТИЧЕСКИХ RUNTIME-СВЯЗЕЙ"));
  section.append(heading);

  const stats = make("div", "sa-stats");
  const metrics = [
    ["LAYERS", atlas.counts.layers],
    ["OS SYSTEMS", atlas.counts.systems],
    ["PROJECT OWNERS", atlas.counts.repositories],
    ["INTEGRATION CONTRACTS", atlas.counts.integration_contracts]
  ];
  for (const [label, value] of metrics) {
    const item = make("article", "sa-stat");
    item.append(make("strong", "", String(value)), make("span", "", label));
    stats.append(item);
  }
  section.append(stats);

  const addGroup = (title, eyebrow, renderCard, entries) => {
    const group = make("section", "sa-group");
    const groupHead = make("div", "sa-group-head");
    groupHead.append(
      make("div", "cc-eyebrow", eyebrow),
      make("h3", "", title),
      make("span", "sa-group-count", String(entries.length).padStart(2, "0"))
    );
    const grid = make("div", "sa-grid");
    for (const entry of entries) grid.append(renderCard(entry));
    group.append(groupHead, grid);
    section.append(group);
  };

  addGroup("Архитектурные слои", "01 / PLATFORM TOPOLOGY", (layer) => buildAtlasCard(
    layer.name,
    "LAYER · " + layer.status,
    layer.responsibility,
    [
      ...atlasDetails(layer.current_paths).map((path) => "PATH · " + path),
      ...atlasDetails(layer.allowed_dependencies).map((dep) => "ALLOWED · " + dep),
      ...atlasDetails(layer.forbidden_dependencies).map((dep) => "FORBIDDEN · " + dep)
    ]
  ), atlas.layers);

  const maturityLabels = {
    implemented: "IMPLEMENTED · EVIDENCE",
    partial: "PARTIAL",
    specification_only: "SPECIFICATION ONLY"
  };
  addGroup("Системы операционной системы", "02 / CAPABILITY MATURITY", (system) => buildAtlasCard(
    system.name,
    system.id + " · " + (maturityLabels[system.maturity] || system.maturity.toUpperCase()),
    system.responsibility,
    [
      ...atlasDetails(system.evidence_paths).map((path) => "EVIDENCE · " + path),
      "ACCEPTANCE · " + system.acceptance_gate
    ]
  ), atlas.systems);

  addGroup("Владение проектами", "03 / ONE OWNER PER CAPABILITY", (project) => buildAtlasCard(
    project.repository,
    "DOMAIN OWNER",
    project.domain,
    [
      ...atlasDetails(project.owns).map((capability) => "OWNS · " + capability),
      ...atlasDetails(project.does_not_own).map((capability) => "NOT OWNER · " + capability)
    ]
  ), atlas.portfolio);

  addGroup("Контракты интеграции", "04 / PEER CONNECTIONS", (contract) => buildAtlasCard(
    contract.peer,
    "VERSIONED PEER CONTRACT",
    contract.purpose,
    ["BOUNDARY · " + contract.boundary]
  ), atlas.integration_contracts);

  const interpretation = make("div", "sa-interpretation");
  interpretation.append(
    make("strong", "", "ИСТОЧНИК ПРАВДЫ"),
    make("p", "", "Зрелость берётся из канонического реестра. Карта не повышает статус реализации, не измеряет сборки и не утверждает, что соседние проекты уже связаны на уровне бинарников или runtime.")
  );
  section.append(interpretation);
  return section;
}

function validateAtlas(atlas, repository) {
  if (!atlas || atlas.schema !== "dak.system-atlas.v1" ||
      atlas.repository !== repository || !atlas.counts ||
      !Array.isArray(atlas.layers) || !Array.isArray(atlas.systems) ||
      !Array.isArray(atlas.portfolio) || !Array.isArray(atlas.integration_contracts)) {
    throw new Error("system-atlas.v1.json не соответствует dak.system-atlas.v1");
  }
  const expected = {
    layers: atlas.layers.length,
    systems: atlas.systems.length,
    repositories: atlas.portfolio.length,
    integration_contracts: atlas.integration_contracts.length
  };
  for (const [key, value] of Object.entries(expected)) {
    if (atlas.counts[key] !== value) throw new Error("Некорректный счётчик Atlas: " + key);
  }
  if (atlas.generation?.runtime_graph_verified !== false ||
      atlas.generation?.live_ci_status_included !== false) {
    throw new Error("Atlas не должен выдавать архитектурный снимок за live/runtime-данные");
  }
  return atlas;
}

function buildPage(catalog, atlas) {
  const state = { group: "all", query: "" };
  updateExternalLinks(catalog);

  const page = make("div", "cc-preview-ready");
  const hero = make("section", "cc-hero");
  const heroCopy = make("div", "cc-hero-copy");
  heroCopy.append(
    make("div", "cc-eyebrow", "DAK OS / MORA CONTROL CENTER"),
    make("h1", "cc-title", catalog.center),
    make("p", "cc-description", catalog.description)
  );
  const heroMark = make("div", "cc-hero-mark", "DAK");
  heroMark.setAttribute("aria-hidden", "true");
  hero.append(heroCopy, heroMark);

  const summary = make("div", "cc-summary");
  const status = make("div", "cc-summary-status");
  status.append(make("span", "cc-live-dot"), make("span", "", "LOCAL PREVIEW · НЕ KERNEL SESSION"));
  summary.append(status, link(catalog.links.actions, "GITHUB ACTIONS ↗", "cc-primary-link"));

  const stats = make("div", "cc-stats");
  for (const item of renderStats(catalog)) {
    const card = make("article", "cc-stat");
    card.append(make("strong", "", String(item.value)), make("span", "", item.label));
    stats.append(card);
  }

  const feature = make("section", "cc-feature");
  const featureCopy = make("div", "");
  featureCopy.append(
    make("div", "cc-eyebrow", "MAIN APPLICATION / " + (STATUS[catalog.mainApplication.status] || "STATUS UNKNOWN")),
    make("h2", "", catalog.mainApplication.name),
    make("p", "", catalog.mainApplication.role),
    make("code", "cc-feature-path", catalog.mainApplication.path)
  );
  feature.append(featureCopy, link(sourceUrl(catalog.repo, catalog.mainApplication.path), "ОТКРЫТЬ ИСХОДНИК ↗", "cc-feature-link"));

  const catalogue = make("section", "cc-catalogue");
  const catalogueHead = make("div", "cc-catalogue-head");
  const title = make("div", "");
  title.append(make("div", "cc-eyebrow", "SYSTEM MAP / SOURCE INDEX"), make("h2", "", "Слои и компоненты"));
  const resultCount = make("span", "cc-result-count", "");
  resultCount.id = "cc-result-count";
  catalogueHead.append(title, resultCount);

  const toolbar = make("div", "cc-toolbar");
  const searchLabel = make("label", "cc-search");
  searchLabel.append(make("span", "", "⌕"));
  const search = make("input", "");
  search.type = "search";
  search.id = "cc-search";
  search.placeholder = "Найти слой, приложение или путь…";
  search.autocomplete = "off";
  search.setAttribute("aria-label", "Поиск по каталогу DAK");
  searchLabel.append(search);
  toolbar.append(searchLabel, make("span", "cc-toolbar-note", "ДАННЫЕ ИЗ catalog.json"));

  const results = make("div", "cc-results");
  results.id = "cc-results";
  catalogue.append(catalogueHead, toolbar, results);
  page.append(hero, summary, stats, feature, buildAtlasSection(atlas), catalogue);
  root.replaceChildren(page);

  buildNavigation(catalog, state, () => renderGroups(results, catalog, state));
  renderGroups(results, catalog, state);

  search.addEventListener("input", () => {
    state.query = search.value;
    renderGroups(results, catalog, state);
  });

  const command = $('[data-action="command"]');
  command?.addEventListener("click", () => search.focus());

  const workspaceSwitch = $("#workspace-switch");
  const workspacePopover = $("#workspace-popover");
  workspaceSwitch?.addEventListener("click", () => {
    if (workspacePopover) {
      workspacePopover.hidden = !workspacePopover.hidden;
      workspaceSwitch.setAttribute("aria-expanded", String(!workspacePopover.hidden));
    }
  });
  workspacePopover?.querySelectorAll("[data-page]").forEach((button) => {
    button.addEventListener("click", () => {
      state.group = button.dataset.page === "workspace" ? "all" : "all";
      buildNavigation(catalog, state, () => renderGroups(results, catalog, state));
      if (workspacePopover) workspacePopover.hidden = true;
      renderGroups(results, catalog, state);
    });
  });

  const moreTrigger = $("#more-trigger");
  const moreMenu = $("#more-menu");
  moreTrigger?.addEventListener("click", () => {
    if (moreMenu) {
      moreMenu.hidden = !moreMenu.hidden;
      moreTrigger.setAttribute("aria-expanded", String(!moreMenu.hidden));
    }
  });

  document.querySelectorAll('[data-action="theme"]').forEach((button) => {
    button.addEventListener("click", () => {
      const next = document.documentElement.dataset.theme === "light" ? "dark" : "light";
      document.documentElement.dataset.theme = next;
    });
  });
  document.querySelector('[data-action="toggle-sidebar"]')?.addEventListener("click", () => {
    document.body.classList.toggle("cc-sidebar-collapsed");
  });
  document.addEventListener("keydown", (event) => {
    if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === "k") {
      event.preventDefault();
      search.focus();
    }
    if (event.key === "Escape" && moreMenu) moreMenu.hidden = true;
  });
}

async function start() {
  try {
    const [catalogResponse, atlasResponse] = await Promise.all([
      fetch("./catalog.json", { cache: "no-store", headers: { Accept: "application/json" } }),
      fetch("./system-atlas.v1.json", { cache: "no-store", headers: { Accept: "application/json" } })
    ]);
    if (!catalogResponse.ok) throw new Error("catalog.json HTTP " + catalogResponse.status);
    if (!atlasResponse.ok) throw new Error("system-atlas.v1.json HTTP " + atlasResponse.status);
    const [catalog, atlasDocument] = await Promise.all([
      catalogResponse.json(), atlasResponse.json()
    ]);
    if (!catalog || catalog.schema !== "ivhs.control-center.v1" ||
        typeof catalog.repo !== "string" || !Array.isArray(catalog.groups) ||
        !catalog.mainApplication || !catalog.links) {
      throw new Error("catalog.json не соответствует ivhs.control-center.v1");
    }
    for (const group of catalog.groups) {
      if (!group || typeof group.id !== "string" || !Array.isArray(group.items)) {
        throw new Error("Некорректная группа каталога");
      }
      for (const item of group.items) {
        if (!item || typeof item.name !== "string" || typeof item.detail !== "string" ||
            typeof item.path !== "string" || !STATUS[item.status]) {
          throw new Error("Некорректная запись каталога");
        }
        safePath(item.path);
      }
    }
    safePath(catalog.mainApplication.path);
    const atlas = validateAtlas(atlasDocument, catalog.repo);
    buildPage(catalog, atlas);
  } catch (error) {
    root.replaceChildren();
    const panel = make("section", "cc-error");
    panel.append(
      make("div", "cc-eyebrow", "DAK / MORA CONTROL CENTER"),
      make("h1", "", "Превью не собрано"),
      make("p", "", "Проверь каталог и сгенерированный control-center/system-atlas.v1.json: " + error.message)
    );
    root.append(panel);
    throw error;
  }
}

start();
