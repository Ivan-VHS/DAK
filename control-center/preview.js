import { mountSystemGraph } from "./system-graph.js";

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
  if (footer) footer.textContent = "CATALOGUE + ROADMAP SNAPSHOT · НЕ LIVE-МЕТРИКИ";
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

  const entries = [{ id: "system-map", title: "Карта системы" }, { id: "all", title: "Обзор" }, ...catalog.groups.map((group) => ({
    id: group.id,
    title: group.title
  }))];

  for (const entry of entries) {
    const button = make("button", "cc-nav-button", entry.title);
    button.type = "button";
    button.dataset.group = entry.id;
    button.classList.toggle("active", state.activeNav === entry.id);
    button.setAttribute("aria-current", state.activeNav === entry.id ? "page" : "false");
    button.addEventListener("click", () => {
      state.activeNav = entry.id;
      if (entry.id !== "system-map") state.group = entry.id;
      for (const item of nav.querySelectorAll("[data-group]")) {
        const active = item.dataset.group === state.activeNav;
        item.classList.toggle("active", active);
        item.setAttribute("aria-current", active ? "page" : "false");
      }
      if (entry.id === "system-map") {
        document.getElementById("cc-system-atlas")?.scrollIntoView({ behavior: "smooth", block: "start" });
        return;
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

function buildPage(catalog) {
  const state = { group: "all", query: "", activeNav: "system-map" };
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

  const systemAtlas = make("section", "cc-system-atlas");
  systemAtlas.id = "cc-system-atlas";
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
  page.append(hero, summary, stats, feature, systemAtlas, catalogue);
  root.replaceChildren(page);

  buildNavigation(catalog, state, () => renderGroups(results, catalog, state));
  void mountSystemGraph(systemAtlas, catalog.repo);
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
