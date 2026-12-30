export const SYSTEM_SPINE = Object.freeze([
  { id: "boot", name: "Boot / Platform", detail: "Handoff, architecture setup, discovery and early memory ownership." },
  { id: "kernel", name: "Kernel", detail: "CPU, memory, interrupts, processes, VFS and syscall enforcement." },
  { id: "contracts", name: "DABI64 / Contracts", detail: "Stable application ABI, runtime, device, service and capability interfaces." },
  { id: "services", name: "User Services", detail: "IPC, files, settings, network, packages, notifications and lifecycle." },
  { id: "mora", name: "Mora Shell", detail: "Desktop session, navigation, windowing, system overview and app presentation." },
  { id: "apps", name: "Apps / Workbenches", detail: "First-party apps and separately owned projects behind manifests and adapters." }
]);

const EXPECTED_SCHEMAS = Object.freeze({
  sourcePortfolio: "dak.source-portfolio.v4",
  integrationGraph: "DAK.ecosystem-integration-graph.v1",
  moraWorkbenches: "dakos.mora-workbenches.v1",
  externalWorkbenches: "mora.external-workbenches.v1"
});

const MATURITY = Object.freeze({
  implemented_interop: "INTEROP РЕАЛИЗОВАН",
  policy_adapter_only: "ТОЛЬКО POLICY-АДАПТЕР",
  specified_only: "КОНТРАКТ ОПИСАН",
  external_reference_only: "ВНЕШНЯЯ ССЫЛКА"
});

function asArray(value, label) {
  if (!Array.isArray(value)) throw new Error(label + " must be an array");
  return value;
}

function normalizeId(value) {
  return String(value || "").trim().toLowerCase();
}

function repoLabel(repository) {
  return String(repository || "").split("/").pop() || String(repository || "UNKNOWN");
}

export function buildAtlasModel(sources) {
  if (!sources || typeof sources !== "object") throw new Error("Atlas sources are missing");
  for (const [key, schema] of Object.entries(EXPECTED_SCHEMAS)) {
    if (!sources[key] || sources[key].schema !== schema) {
      throw new Error(key + " has an unsupported schema; expected " + schema);
    }
  }

  const portfolio = asArray(sources.sourcePortfolio.repositories, "sourcePortfolio.repositories");
  const graphProjects = asArray(sources.integrationGraph.projects, "integrationGraph.projects");
  const interfaces = asArray(sources.integrationGraph.interfaces, "integrationGraph.interfaces");
  const localWorkbenches = asArray(sources.moraWorkbenches.workbenches, "moraWorkbenches.workbenches");
  const externalWorkbenches = asArray(sources.externalWorkbenches.workbenches, "externalWorkbenches.workbenches");

  const graphById = new Map(graphProjects.map((item) => [normalizeId(item.id), item]));
  const localById = new Map(localWorkbenches.map((item) => [normalizeId(item.project || item.id), item]));
  const externalByRepository = new Map(externalWorkbenches.map((item) => [
    String(item.project || item.repository || "").toLowerCase(), item
  ]));

  const projects = portfolio.map((item) => {
    const id = normalizeId(item.id);
    const graphProject = graphById.get(id);
    const local = localById.get(id);
    const external = externalByRepository.get(String(item.repository || "").toLowerCase());
    const graphPin = graphProject && graphProject.pinned_commit ? graphProject.pinned_commit : null;
    const portfolioPin = item.pinned_commit;
    let pinState = "not_in_interface_graph";
    if (graphPin) pinState = graphPin === portfolioPin ? "aligned" : "drift";
    return {
      ...item,
      id,
      label: repoLabel(item.repository),
      graphPin,
      pinState,
      localWorkbench: local || null,
      externalWorkbench: external || null
    };
  });

  const projectNames = new Map(projects.map((item) => [item.id, item.label]));
  projectNames.set("dak", "DAK");
  const normalizedInterfaces = interfaces.map((item) => ({
    ...item,
    producerId: normalizeId(item.producer),
    consumerId: normalizeId(item.consumer),
    producerName: projectNames.get(normalizeId(item.producer)) || String(item.producer),
    consumerName: projectNames.get(normalizeId(item.consumer)) || String(item.consumer),
    maturityLabel: MATURITY[item.status] || String(item.status || "UNKNOWN").toUpperCase()
  }));

  const portfolioRepos = new Set(projects.map((item) => String(item.repository).toLowerCase()));
  const extraExternal = externalWorkbenches.filter((item) =>
    !portfolioRepos.has(String(item.project || item.repository || "").toLowerCase())
  );
  const missingExternal = projects.filter((item) => !item.externalWorkbench);
  const pinDrift = projects.filter((item) => item.pinState === "drift");
  const unlinked = projects.filter((item) => item.pinState === "not_in_interface_graph");
  const aligned = projects.filter((item) => item.pinState === "aligned");

  return {
    projects,
    interfaces: normalizedInterfaces,
    extraExternal,
    missingExternal,
    pinDrift,
    unlinked,
    aligned,
    localWorkbenches,
    externalWorkbenches,
    stats: {
      projectCount: projects.length,
      interfaceCount: normalizedInterfaces.length,
      pinDriftCount: pinDrift.length,
      alignedCount: aligned.length,
      unlinkedCount: unlinked.length,
      moraWorkbenchCount: localWorkbenches.length,
      externalWorkbenchCount: externalWorkbenches.length
    }
  };
}

function make(tag, className, text) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

function githubPath(path) {
  const safe = String(path || "");
  if (!safe || safe.startsWith("/") || safe.split("/").some((part) => !part || part === "." || part === ".." || part.includes("\\"))) {
    return null;
  }
  return "https://github.com/Ivan-VHS/DAK/blob/main/" + safe.split("/").map(encodeURIComponent).join("/");
}

function addExternalLink(parent, href, label) {
  if (!href) return;
  const anchor = make("a", "", label);
  anchor.href = href;
  anchor.target = "_blank";
  anchor.rel = "noopener noreferrer";
  parent.append(anchor);
}

function renderSpine() {
  const root = document.getElementById("system-spine");
  root.replaceChildren();
  SYSTEM_SPINE.forEach((layer, index) => {
    const node = make("article", "spine-node");
    const top = make("div", "spine-index");
    top.append(make("span", "", "SYSTEM LAYER"), make("b", "", String(index + 1).padStart(2, "0")));
    node.append(top, make("h3", "", layer.name), make("p", "", layer.detail));
    root.append(node);
  });
}

function renderMetrics(model) {
  document.getElementById("metric-projects").textContent = String(model.stats.projectCount);
  document.getElementById("metric-interfaces").textContent = String(model.stats.interfaceCount);
  document.getElementById("metric-drift").textContent = String(model.stats.pinDriftCount);
  document.getElementById("metric-workbenches").textContent = String(model.stats.moraWorkbenchCount);
  document.getElementById("portfolio-summary").replaceChildren();
  const labels = [
    [model.stats.alignedCount, "PIN ALIGNED"],
    [model.stats.pinDriftCount, "PIN SPLIT"],
    [model.stats.unlinkedCount, "NO INTERFACE EDGE"],
    [model.stats.externalWorkbenchCount, "EXTERNAL WORKBENCH REFS"]
  ];
  for (const [value, label] of labels) {
    const item = make("span");
    item.append(make("b", "", String(value)), document.createTextNode(" " + label));
    document.getElementById("portfolio-summary").append(item);
  }
}

function projectMatches(project, query) {
  const haystack = [
    project.label, project.id, project.domain, project.responsibility,
    project.runtime_boundary, project.build_system, project.path, project.repository
  ].join(" ").toLocaleLowerCase();
  return haystack.includes(query);
}

function renderProjects(model, query = "") {
  const root = document.getElementById("portfolio-grid");
  root.replaceChildren();
  const filtered = model.projects.filter((project) => projectMatches(project, query));
  if (!filtered.length) {
    root.append(make("div", "empty-state", "Совпадений нет. Измени поисковый запрос."));
    return;
  }

  for (const project of filtered) {
    const card = make("article", "project-card");
    const top = make("div", "project-top");
    top.append(make("span", "project-domain", project.domain || project.id));
    const pinLabel = project.pinState === "aligned" ? "PIN ALIGNED"
      : project.pinState === "drift" ? "PIN SPLIT" : "NO GRAPH EDGE";
    const pinClass = project.pinState === "aligned" ? "flag flag--good" : "flag flag--warning";
    top.append(make("span", pinClass, pinLabel));
    card.append(top, make("h3", "", project.label), make("p", "project-role", project.responsibility || "Responsibility not recorded."));
    card.append(make("p", "project-boundary", project.runtime_boundary || "Runtime boundary not recorded."));

    const meta = make("div", "project-meta");
    const rows = [
      ["SOURCE", project.path],
      ["PIN", String(project.pinned_commit || "UNPINNED").slice(0, 12)],
      ["BUILD", project.build_system || "NOT DECLARED"],
      ["MORA", project.localWorkbench ? "LOCAL WORKBENCH" : "NO LOCAL LAUNCH ENTRY"]
    ];
    for (const [label, value] of rows) {
      const line = make("div", "meta-line");
      line.append(make("span", "", label), make("span", "", value));
      meta.append(line);
    }
    card.append(meta);

    const links = make("div", "project-links");
    addExternalLink(links, githubPath(project.path), "SOURCE ↗");
    addExternalLink(links, "https://github.com/" + project.repository, "REPOSITORY ↗");
    if (project.externalWorkbench) links.append(make("span", "flag flag--good", "EXTERNAL CATALOG"));
    card.append(links);
    root.append(card);
  }
}

function renderInterfaces(model) {
  const root = document.getElementById("interface-list");
  root.replaceChildren();
  for (const item of model.interfaces) {
    const row = make("article", "interface-row");
    const route = make("div", "interface-route");
    route.append(make("span", "", item.producerName), make("span", "arrow", "→"), make("span", "", item.consumerName));

    const contract = make("div", "interface-contract");
    contract.append(make("strong", "", item.contract || item.id), make("small", "", item.id));
    const artifacts = make("div", "interface-artifacts");
    for (const artifact of (Array.isArray(item.artifacts) ? item.artifacts : [])) {
      addExternalLink(artifacts, githubPath(artifact), "EVIDENCE ↗");
    }
    contract.append(artifacts);

    row.append(route, contract, make("div", "interface-transport", item.transport || "TRANSPORT NOT DECLARED"));
    const status = make("div", "interface-state");
    const implemented = item.status === "implemented_interop";
    status.append(make("span", implemented ? "flag flag--good" : "flag flag--warning", item.maturityLabel));
    row.append(status);
    root.append(row);
  }
  if (!model.interfaces.length) root.append(make("div", "empty-state", "В integration graph пока нет интерфейсов."));
}

function renderAudit(model) {
  const root = document.getElementById("audit-grid");
  root.replaceChildren();

  const drift = make("article", "audit-card audit-card--focus");
  drift.append(make("span", "audit-number", String(model.stats.pinDriftCount).padStart(2, "0")), make("h3", "", "Разные закреплённые версии"));
  drift.append(make("p", "", "Portfolio v4 и integration graph указывают на разные commit для общих проектов. Связь не считается автоматически синхронизированной."));
  const driftList = make("ul");
  for (const item of model.pinDrift) driftList.append(make("li", "", item.label + " · " + String(item.graphPin).slice(0, 8) + " ≠ " + String(item.pinned_commit).slice(0, 8)));
  drift.append(driftList);
  root.append(drift);

  const unlinked = make("article", "audit-card");
  unlinked.append(make("span", "audit-number", String(model.stats.unlinkedCount).padStart(2, "0")), make("h3", "", "Нет ребра интерфейса"));
  unlinked.append(make("p", "", "Проект находится в source portfolio, но не имеет записи в текущем integration graph."));
  const unlinkedList = make("ul");
  for (const item of model.unlinked) unlinkedList.append(make("li", "", item.label + " · " + item.path));
  unlinked.append(unlinkedList);
  root.append(unlinked);

  const coverage = make("article", "audit-card");
  coverage.append(make("span", "audit-number", String(model.stats.moraWorkbenchCount) + " / " + String(model.stats.projectCount)), make("h3", "", "Mora launch registry"));
  coverage.append(make("p", "", "Количество локальных записей workbench не означает, что остальные проекты сломаны: часть из них — developer control planes, research или отдельные host-инструменты."));
  const coverageList = make("ul");
  coverageList.append(make("li", "", String(model.extraExternal.length) + " external references отсутствуют в source portfolio."));
  coverageList.append(make("li", "", String(model.missingExternal.length) + " portfolio entries не перечислены в external-workbench registry."));
  coverage.append(coverageList);
  root.append(coverage);

  if (model.extraExternal.length || model.missingExternal.length) {
    const registry = make("article", "audit-card");
    registry.append(make("h3", "", "Различия между каталогами Mora"));
    registry.append(make("p", "", "Список внешних workbenches и source portfolio имеют разный охват. Это отдельный вопрос каталога, а не доказательство отсутствия исходников."));
    const list = make("ul");
    for (const item of model.extraExternal) list.append(make("li", "", "Внешняя ссылка без source pin: " + (item.name || item.project || item.id)));
    for (const item of model.missingExternal) list.append(make("li", "", "Нет external-workbench записи: " + item.label));
    registry.append(list);
    root.append(registry);
  }
}

async function fetchJson(path) {
  const response = await fetch(path, { cache: "no-store", headers: { Accept: "application/json" } });
  if (!response.ok) throw new Error(path + " → HTTP " + response.status);
  return response.json();
}

async function start() {
  const state = document.getElementById("data-source-state");
  state.textContent = "ПРОВЕРКА РЕЕСТРОВ…";
  try {
    const [sourcePortfolio, integrationGraph, moraWorkbenches, externalWorkbenches] = await Promise.all([
      fetchJson("../federation/repositories.v4.json"),
      fetchJson("../federation/integration-graph.v1.json"),
      fetchJson("../federation/mora-workbenches.v1.json"),
      fetchJson("../federation/mora-external-workbenches.v1.json")
    ]);
    const model = buildAtlasModel({ sourcePortfolio, integrationGraph, moraWorkbenches, externalWorkbenches });
    renderSpine();
    renderMetrics(model);
    renderProjects(model);
    renderInterfaces(model);
    renderAudit(model);
    document.getElementById("project-search").oninput = (event) =>
      renderProjects(model, event.target.value.trim().toLocaleLowerCase());
    state.textContent = "4 РЕЕСТРА ПРОЧИТАНЫ · " + new Date().toLocaleString();
    return model;
  } catch (error) {
    state.textContent = "РЕЕСТРЫ НЕ ПРОВЕРЕНЫ";
    const root = document.getElementById("portfolio-grid");
    root.replaceChildren(make("div", "load-error",
      "Не удалось собрать System Atlas. " + error.message +
      " Открой страницу через локальный HTTP-сервер из корня репозитория: python -m http.server 8080, затем /control-center/system-atlas.html."));
    throw error;
  }
}

if (typeof document !== "undefined") {
  renderSpine();
  document.getElementById("refresh")?.addEventListener("click", () => { start().catch(() => {}); });
  start().catch(() => {});
}
