const VALID_STATUSES = new Set(["implemented", "partial", "specified", "source-pinned"]);

function isRecord(value) {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

export function validateSystemAtlasRegistry(registry) {
  const errors = [];
  if (!isRecord(registry)) return { valid: false, errors: ["Registry must be an object."] };
  if (registry.schema !== "dak.component-fabric.v1") errors.push("Unsupported Component Fabric schema.");
  if (registry.version !== 1) errors.push("Unsupported Component Fabric version.");
  if (!isRecord(registry.policy)) errors.push("Registry policy is missing.");
  else {
    for (const key of ["runtime_loading", "automatic_build", "automatic_execution"]) {
      if (registry.policy[key] !== false) errors.push("Unsafe registry policy: " + key + " must be false.");
    }
  }
  if (!Array.isArray(registry.layers) || registry.layers.length === 0) errors.push("At least one layer is required.");
  if (!Array.isArray(registry.components) || registry.components.length === 0 || registry.components.length > 128) {
    errors.push("Component count must be between 1 and 128.");
  }
  if (errors.length) return { valid: false, errors };

  const layerIds = new Set();
  for (const layer of registry.layers) {
    if (!isRecord(layer) || typeof layer.id !== "string" || !layer.id || typeof layer.name !== "string") {
      errors.push("Every layer must have a stable ID and name.");
      continue;
    }
    if (layerIds.has(layer.id)) errors.push("Duplicate layer ID: " + layer.id);
    layerIds.add(layer.id);
  }

  const ids = new Set();
  for (const component of registry.components) {
    if (!isRecord(component) || typeof component.id !== "string" || !component.id ||
        typeof component.name !== "string" || !Array.isArray(component.depends_on)) {
      errors.push("Every component must have an ID, name and dependency list.");
      continue;
    }
    if (ids.has(component.id)) errors.push("Duplicate component ID: " + component.id);
    ids.add(component.id);
    if (!layerIds.has(component.layer)) errors.push("Unknown layer for " + component.id + ": " + component.layer);
    if (!VALID_STATUSES.has(component.status)) errors.push("Unknown maturity for " + component.id + ": " + component.status);
    if (component.auto_build !== false) errors.push("Automatic build must remain disabled for " + component.id);
    if (component.auto_execute !== false) errors.push("Automatic execution must remain disabled for " + component.id);
    if (!Array.isArray(component.paths) || !Array.isArray(component.contracts) || !Array.isArray(component.provides)) {
      errors.push("Component metadata arrays are incomplete for " + component.id);
    }
  }

  for (const component of registry.components) {
    if (!isRecord(component) || typeof component.id !== "string" || !Array.isArray(component.depends_on)) continue;
    const seen = new Set();
    for (const dependency of component.depends_on) {
      if (typeof dependency !== "string" || !ids.has(dependency)) {
        errors.push("Unknown dependency for " + component.id + ": " + String(dependency));
      } else if (dependency === component.id) {
        errors.push("Self dependency: " + component.id);
      } else if (seen.has(dependency)) {
        errors.push("Duplicate dependency for " + component.id + ": " + dependency);
      }
      seen.add(dependency);
    }
  }

  const byId = new Map(registry.components.filter((item) => isRecord(item) && typeof item.id === "string").map((item) => [item.id, item]));
  const visiting = new Set();
  const visited = new Set();
  function visit(id) {
    if (visiting.has(id)) {
      errors.push("Dependency cycle includes " + id);
      return;
    }
    if (visited.has(id)) return;
    visiting.add(id);
    const item = byId.get(id);
    for (const dependency of Array.isArray(item?.depends_on) ? item.depends_on : []) {
      if (byId.has(dependency)) visit(dependency);
    }
    visiting.delete(id);
    visited.add(id);
  }
  for (const item of byId.values()) visit(item.id);
  return { valid: errors.length === 0, errors };
}

export function buildSystemAtlasModel(registry) {
  const validation = validateSystemAtlasRegistry(registry);
  if (!validation.valid) throw new Error("Component Fabric registry is invalid: " + validation.errors.join("; "));
  const componentById = new Map(registry.components.map((item) => [item.id, item]));
  const dependents = new Map(registry.components.map((item) => [item.id, []]));
  for (const component of registry.components) {
    for (const dependency of component.depends_on) dependents.get(dependency).push(component.id);
  }
  const layers = registry.layers.slice().sort((a, b) => a.order - b.order).map((layer) => ({
    ...layer,
    components: registry.components.filter((item) => item.layer === layer.id).map((item) => ({
      ...item, dependent_ids: dependents.get(item.id).slice()
    }))
  }));
  const components = registry.components.map((item) => ({
    ...item,
    layer_name: registry.layers.find((layer) => layer.id === item.layer)?.name ?? item.layer,
    dependent_ids: dependents.get(item.id).slice(),
    dependency_names: item.depends_on.map((id) => componentById.get(id)?.name ?? id)
  }));
  const statusCounts = Object.fromEntries(Array.from(VALID_STATUSES, (status) => [
    status, components.filter((item) => item.status === status).length
  ]));
  return {
    layers,
    components,
    summary: {
      component_count: components.length,
      layer_count: layers.length,
      dependency_count: components.reduce((total, item) => total + item.depends_on.length, 0),
      external_count: components.filter((item) => item.kind === "external-project").length,
      implemented_count: statusCounts.implemented,
      status_counts: statusCounts
    }
  };
}

export function filterSystemAtlasComponents(components, filters = {}) {
  const query = String(filters.query ?? "").trim().toLocaleLowerCase();
  const layer = filters.layer ?? "all";
  const status = filters.status ?? "all";
  return components.filter((component) => {
    if (layer !== "all" && component.layer !== layer) return false;
    if (status !== "all" && component.status !== status) return false;
    if (!query) return true;
    const searchable = [
      component.id, component.name, component.kind, component.layer, component.description,
      ...(component.paths ?? []), ...(component.contracts ?? []),
      ...(component.provides ?? []), ...(component.depends_on ?? [])
    ].join(" ").toLocaleLowerCase();
    return searchable.includes(query);
  });
}

export function createSystemAtlasDependencyPlan(registry, targetId) {
  const validation = validateSystemAtlasRegistry(registry);
  if (!validation.valid) throw new Error("Cannot plan an invalid registry: " + validation.errors.join("; "));
  const byId = new Map(registry.components.map((item) => [item.id, item]));
  if (!byId.has(targetId)) throw new Error("Unknown component: " + targetId);
  const included = new Set();
  function collect(id) {
    if (included.has(id)) return;
    included.add(id);
    for (const dependency of byId.get(id).depends_on) collect(dependency);
  }
  collect(targetId);

  const ordered = [];
  const visited = new Set();
  const visiting = new Set();
  function append(id) {
    if (visited.has(id)) return;
    if (visiting.has(id)) throw new Error("Dependency cycle includes " + id);
    visiting.add(id);
    for (const dependency of byId.get(id).depends_on) append(dependency);
    visiting.delete(id);
    visited.add(id);
    ordered.push(byId.get(id));
  }
  for (const item of registry.components) if (included.has(item.id)) append(item.id);
  return ordered;
}

function appendText(parent, tag, className, value) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  node.textContent = String(value ?? "");
  parent.append(node);
  return node;
}

function appendChips(parent, title, values, onChoose) {
  if (!Array.isArray(values) || values.length === 0) return;
  const group = document.createElement("section");
  group.className = "atlas-detail-group";
  appendText(group, "h4", "", title);
  const chips = document.createElement("div");
  chips.className = "atlas-chips";
  for (const value of values) {
    const chip = document.createElement("button");
    chip.type = "button";
    chip.className = "atlas-chip";
    chip.textContent = value.label;
    chip.title = value.title ?? value.label;
    if (onChoose && value.id) chip.addEventListener("click", () => onChoose(value.id));
    else chip.disabled = true;
    chips.append(chip);
  }
  group.append(chips);
  parent.append(group);
}

export async function initializeSystemAtlasPanel(appWindow) {
  const root = appWindow.querySelector("[data-system-atlas]");
  if (!root) return;
  const summaryNode = root.querySelector("[data-atlas-summary]");
  const noticeNode = root.querySelector("[data-atlas-notice]");
  const searchInput = root.querySelector("[data-atlas-search]");
  const layerSelect = root.querySelector("[data-atlas-layer]");
  const statusSelect = root.querySelector("[data-atlas-status]");
  const graphNode = root.querySelector("[data-atlas-graph]");
  const inspectorNode = root.querySelector("[data-atlas-inspector]");
  const planNode = root.querySelector("[data-atlas-plan]");
  const resetButton = root.querySelector("[data-atlas-reset]");
  const planButton = root.querySelector("[data-atlas-build-plan]");
  if (!summaryNode || !noticeNode || !searchInput || !layerSelect || !statusSelect ||
      !graphNode || !inspectorNode || !planNode || !planButton) return;

  let registry;
  let model;
  let selectedId = "";
  let activePlan = [];
  let filtered = [];

  const choose = (id) => {
    if (!model.components.some((item) => item.id === id)) return;
    selectedId = id;
    activePlan = [];
    render();
  };

  const renderSummary = () => {
    summaryNode.replaceChildren();
    const cards = [
      [model.summary.component_count, "компонентов"],
      [model.summary.layer_count, "слоёв системы"],
      [model.summary.dependency_count, "связей-зависимостей"],
      [model.summary.external_count, "внешних workbench"]
    ];
    for (const [value, label] of cards) {
      const card = document.createElement("div");
      card.className = "atlas-summary-card";
      appendText(card, "strong", "", value);
      appendText(card, "span", "", label);
      summaryNode.append(card);
    }
  };

  const renderGraph = () => {
    graphNode.replaceChildren();
    const visibleIds = new Set(filtered.map((item) => item.id));
    for (const layer of model.layers) {
      const members = layer.components.filter((item) => visibleIds.has(item.id));
      if (members.length === 0) continue;
      const section = document.createElement("section");
      section.className = "atlas-layer";
      const heading = document.createElement("div");
      heading.className = "atlas-layer-heading";
      appendText(heading, "h3", "", layer.name);
      appendText(heading, "span", "", members.length + " / " + layer.components.length);
      section.append(heading);
      const nodes = document.createElement("div");
      nodes.className = "atlas-layer-nodes";
      for (const component of members) {
        const button = document.createElement("button");
        button.type = "button";
        button.className = "atlas-node";
        button.dataset.atlasNode = component.id;
        button.setAttribute("aria-pressed", String(component.id === selectedId));
        appendText(button, "strong", "atlas-node-title", component.name);
        appendText(button, "span", "atlas-node-meta", component.kind + " · " + component.status);
        appendText(button, "span", "atlas-node-links",
          component.depends_on.length + " prerequisites · " + component.dependent_ids.length + " dependents");
        button.addEventListener("click", () => choose(component.id));
        nodes.append(button);
      }
      section.append(nodes);
      graphNode.append(section);
    }
    if (filtered.length === 0) appendText(graphNode, "p", "atlas-empty", "Ничего не найдено. Измените запрос или фильтры.");
  };

  const renderInspector = () => {
    inspectorNode.replaceChildren();
    const component = model.components.find((item) => item.id === selectedId);
    if (!component) {
      appendText(inspectorNode, "p", "atlas-empty", "Выберите компонент на карте.");
      return;
    }
    appendText(inspectorNode, "p", "atlas-kicker", component.layer_name);
    appendText(inspectorNode, "h3", "atlas-inspector-title", component.name);
    const status = appendText(inspectorNode, "span", "atlas-status atlas-status-" + component.status, component.status);
    status.title = "Зрелость из каталога Component Fabric";
    appendText(inspectorNode, "p", "atlas-description", component.description);
    appendText(inspectorNode, "p", "atlas-meta-line", component.kind + " · " + component.id);
    appendChips(inspectorNode, "Зависит от", component.depends_on.map((id) => ({
      id, label: model.components.find((item) => item.id === id)?.name ?? id
    })), choose);
    appendChips(inspectorNode, "От него зависят", component.dependent_ids.map((id) => ({
      id, label: model.components.find((item) => item.id === id)?.name ?? id
    })), choose);
    appendChips(inspectorNode, "Предоставляет", (component.provides ?? []).map((label) => ({ label })));
    appendChips(inspectorNode, "Контракты", (component.contracts ?? []).map((label) => ({ label })));
    const paths = document.createElement("section");
    paths.className = "atlas-detail-group";
    appendText(paths, "h4", "", "Владение исходниками");
    const list = document.createElement("ul");
    list.className = "atlas-path-list";
    for (const path of component.paths ?? []) appendText(list, "li", "", path);
    paths.append(list);
    inspectorNode.append(paths);
    const note = appendText(inspectorNode, "p", "atlas-boundary-note",
      component.status === "source-pinned"
        ? "Исходный проект закреплён в портфеле. Это не означает его автоматическую сборку или включение в ядро."
        : "Зрелость отражает запись каталога. Она не является сигналом работающего процесса или подтверждением загрузки в ядро.");
    note.dataset.atlasBoundary = "true";
  };

  const renderPlan = () => {
    planNode.replaceChildren();
    if (activePlan.length === 0) {
      appendText(planNode, "p", "atlas-plan-empty", "План ещё не построен. Он покажет только порядок зависимостей, без запуска и сборки.");
      return;
    }
    const heading = appendText(planNode, "p", "atlas-plan-caption",
      "Порядок для " + activePlan[activePlan.length - 1].name + " · " + activePlan.length + " компонентов");
    heading.setAttribute("aria-live", "polite");
    const list = document.createElement("ol");
    list.className = "atlas-plan-list";
    activePlan.forEach((item, index) => {
      const row = document.createElement("li");
      appendText(row, "span", "atlas-plan-index", String(index + 1).padStart(2, "0"));
      const copy = document.createElement("div");
      appendText(copy, "strong", "", item.name);
      appendText(copy, "small", "", item.id + " · " + item.status);
      row.append(copy);
      list.append(row);
    });
    planNode.append(list);
  };

  const render = () => {
    if (!model) return;
    filtered = filterSystemAtlasComponents(model.components, {
      query: searchInput.value,
      layer: layerSelect.value,
      status: statusSelect.value
    });
    if (!filtered.some((item) => item.id === selectedId)) {
      const nextSelectedId = filtered[0]?.id ?? "";
      if (nextSelectedId !== selectedId) activePlan = [];
      selectedId = nextSelectedId;
    }
    renderGraph();
    renderInspector();
    renderPlan();
    noticeNode.textContent = "Каталог проверен · " + model.summary.component_count +
      " компонентов · источник: Component Fabric v1. Данные декларативные; live kernel / process telemetry не подключена.";
  };

  try {
    noticeNode.textContent = "Читаю канонический каталог Component Fabric…";
    const response = await fetch("../catalogs/dak-component-fabric.v1.json", { cache: "no-store" });
    if (!response.ok) throw new Error("HTTP " + response.status + " при чтении каталога Component Fabric.");
    registry = await response.json();
    const validation = validateSystemAtlasRegistry(registry);
    if (!validation.valid) throw new Error(validation.errors.join("; "));
    model = buildSystemAtlasModel(registry);
    selectedId = model.components.some((item) => item.id === "desktop-framework")
      ? "desktop-framework" : model.components[0]?.id ?? "";

    layerSelect.replaceChildren();
    const allLayers = document.createElement("option");
    allLayers.value = "all";
    allLayers.textContent = "Все слои";
    layerSelect.append(allLayers);
    for (const layer of model.layers) {
      const option = document.createElement("option");
      option.value = layer.id;
      option.textContent = layer.name;
      layerSelect.append(option);
    }

    renderSummary();
    render();
    searchInput.addEventListener("input", render);
    layerSelect.addEventListener("change", render);
    statusSelect.addEventListener("change", render);
    if (resetButton) {
      resetButton.addEventListener("click", () => {
        searchInput.value = "";
        layerSelect.value = "all";
        statusSelect.value = "all";
        selectedId = model.components.some((item) => item.id === "desktop-framework")
          ? "desktop-framework" : model.components[0]?.id ?? "";
        activePlan = [];
        render();
      });
    }
    planButton.addEventListener("click", () => {
      try {
        activePlan = createSystemAtlasDependencyPlan(registry, selectedId);
        renderPlan();
      } catch (error) {
        activePlan = [];
        renderPlan();
        noticeNode.textContent = error instanceof Error ? error.message : "Не удалось построить граф зависимостей.";
      }
    });
  } catch (error) {
    noticeNode.textContent = error instanceof Error ? error.message : "Не удалось загрузить System Atlas.";
    noticeNode.classList.add("atlas-notice-error");
    graphNode.replaceChildren();
    inspectorNode.replaceChildren();
    planNode.replaceChildren();
    appendText(graphNode, "p", "atlas-empty", "System Atlas недоступен: проверьте доступность каталога Component Fabric.");
    appendText(inspectorNode, "p", "atlas-empty", "Инспектор скрыт, поскольку источник не прошёл проверку.");
  }
}
