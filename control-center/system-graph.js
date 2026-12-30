const SVG_NS = "http://www.w3.org/2000/svg";

const MATURITY_LABELS = Object.freeze({
  native_partially_verified: "ЧАСТИЧНО ВЕРИФИЦИРОВАНО",
  policy_only: "ТОЛЬКО POLICY",
  host_only: "HOST ONLY",
  planned: "ЗАПЛАНИРОВАНО"
});

function html(tag, className, text) {
  const node = document.createElement(tag);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

function svg(tag, attributes) {
  const node = document.createElementNS(SVG_NS, tag);
  for (const [name, value] of Object.entries(attributes || {})) {
    node.setAttribute(name, String(value));
  }
  return node;
}

function safePath(value) {
  if (typeof value !== "string" || !value.trim() || value.includes("\\") ||
      value.includes("\0") || value.startsWith("/") ||
      value.split("/").some((part) => !part || part === "." || part === ".." || part.includes(":"))) {
    throw new Error("В дорожной карте обнаружен небезопасный путь.");
  }
  return value;
}

function sourceUrl(repository, path) {
  const encoded = safePath(path).split("/").map(encodeURIComponent).join("/");
  return "https://github.com/" + repository + "/blob/main/" + encoded;
}

function validateRoadmap(roadmap) {
  if (!roadmap || typeof roadmap !== "object" ||
      roadmap.schema !== "ivan-vhs.duckos-full-system-roadmap.v1" ||
      !Array.isArray(roadmap.domains) || roadmap.domains.length === 0) {
    throw new Error("Файл не соответствует схеме full-system-roadmap.v1.");
  }

  const byId = new Map();
  const numbers = new Set();
  for (const domain of roadmap.domains) {
    if (!domain || typeof domain.id !== "string" ||
        !/^[a-z][a-z0-9-]*$/.test(domain.id) || byId.has(domain.id)) {
      throw new Error("Обнаружен пустой или повторяющийся идентификатор домена.");
    }
    if (!Number.isInteger(domain.number) || domain.number < 1 || numbers.has(domain.number)) {
      throw new Error("Номер домена должен быть уникальным положительным числом.");
    }
    if (typeof domain.title !== "string" || !domain.title.trim() ||
        typeof domain.current_boundary !== "string" ||
        typeof domain.next_gate !== "string") {
      throw new Error("У домена отсутствует название, граница реализации или следующий gate.");
    }
    if (!Object.hasOwn(MATURITY_LABELS, domain.maturity)) {
      throw new Error("Неизвестный уровень зрелости: " + String(domain.maturity));
    }
    for (const field of ["depends_on", "current_evidence", "verification"]) {
      if (!Array.isArray(domain[field])) {
        throw new Error("У домена " + domain.id + " нет массива " + field + ".");
      }
    }
    if (new Set(domain.depends_on).size !== domain.depends_on.length) {
      throw new Error("Повторяющаяся зависимость у " + domain.id + ".");
    }
    for (const path of [...domain.current_evidence, ...domain.verification]) safePath(path);
    byId.set(domain.id, domain);
    numbers.add(domain.number);
  }

  for (const domain of roadmap.domains) {
    for (const dependency of domain.depends_on) {
      if (typeof dependency !== "string" || !byId.has(dependency) || dependency === domain.id) {
        throw new Error("Некорректная зависимость " + String(dependency) + " у " + domain.id + ".");
      }
    }
  }

  const depths = new Map();
  const visiting = new Set();
  function depthOf(id) {
    if (visiting.has(id)) throw new Error("Обнаружен цикл зависимостей возле " + id + ".");
    if (depths.has(id)) return depths.get(id);
    visiting.add(id);
    let depth = 0;
    for (const dependency of byId.get(id).depends_on) {
      depth = Math.max(depth, depthOf(dependency) + 1);
    }
    visiting.delete(id);
    depths.set(id, depth);
    return depth;
  }
  for (const domain of roadmap.domains) depthOf(domain.id);

  return {
    domains: [...roadmap.domains].sort((a, b) => a.number - b.number),
    byId,
    depths
  };
}

function wrapTitle(value, limit, maxLines) {
  const words = value.split(/\s+/);
  const lines = [];
  let current = "";
  for (const word of words) {
    const candidate = current ? current + " " + word : word;
    if (candidate.length > limit && current) {
      lines.push(current);
      current = word;
    } else {
      current = candidate;
    }
  }
  if (current) lines.push(current);
  if (lines.length > maxLines) {
    lines.length = maxLines;
    lines[maxLines - 1] = lines[maxLines - 1].replace(/[.,;:]?$/, "…");
  }
  return lines;
}

function makeLayout(domains, depths) {
  const maxDepth = Math.max(...domains.map((domain) => depths.get(domain.id)));
  const columns = Array.from({ length: maxDepth + 1 }, (_, depth) =>
    domains.filter((domain) => depths.get(domain.id) === depth)
      .sort((a, b) => a.number - b.number));
  const nodeWidth = 250;
  const nodeHeight = 132;
  const horizontalGap = 76;
  const verticalGap = 22;
  const padding = 26;
  const positions = new Map();

  columns.forEach((column, columnIndex) => {
    column.forEach((domain, rowIndex) => {
      const x = padding + columnIndex * (nodeWidth + horizontalGap);
      const y = padding + rowIndex * (nodeHeight + verticalGap);
      positions.set(domain.id, {
        x, y, width: nodeWidth, height: nodeHeight,
        centerY: y + nodeHeight / 2
      });
    });
  });

  const maxRows = Math.max(...columns.map((column) => column.length));
  return {
    positions,
    width: padding * 2 + columns.length * nodeWidth + Math.max(0, columns.length - 1) * horizontalGap,
    height: padding * 2 + maxRows * nodeHeight + Math.max(0, maxRows - 1) * verticalGap
  };
}

function makeNode(domain, position, onSelect) {
  const node = svg("g", {
    class: "sg-node",
    tabindex: "0",
    role: "button",
    "aria-label": domain.number + ". " + domain.title + ". " + MATURITY_LABELS[domain.maturity],
    "aria-pressed": "false",
    "data-id": domain.id,
    "data-maturity": domain.maturity
  });

  node.append(svg("rect", {
    class: "sg-node-surface",
    x: position.x, y: position.y,
    width: position.width, height: position.height, rx: 8
  }));

  const number = svg("text", { class: "sg-node-number", x: position.x + 14, y: position.y + 22 });
  number.textContent = String(domain.number).padStart(2, "0");
  node.append(number);

  wrapTitle(domain.title, 30, 3).forEach((line, index) => {
    const title = svg("text", {
      class: "sg-node-title",
      x: position.x + 14,
      y: position.y + 48 + index * 16
    });
    title.textContent = line;
    node.append(title);
  });

  const status = svg("text", {
    class: "sg-node-status",
    x: position.x + 14,
    y: position.y + position.height - 13
  });
  status.textContent = MATURITY_LABELS[domain.maturity];
  node.append(status);

  const tooltip = svg("title");
  tooltip.textContent = domain.title + " — " + MATURITY_LABELS[domain.maturity];
  node.append(tooltip);

  node.addEventListener("click", () => onSelect(domain.id));
  node.addEventListener("keydown", (event) => {
    if (event.key === "Enter" || event.key === " ") {
      event.preventDefault();
      onSelect(domain.id);
    }
  });
  return node;
}

function addPathList(parent, heading, paths, repository) {
  const section = html("section", "sg-inspector-section");
  section.append(html("h4", "", heading));
  if (paths.length === 0) {
    section.append(html("p", "sg-muted", "Нет записей."));
  } else {
    const list = html("ul", "sg-path-list");
    for (const path of paths) {
      const item = html("li");
      const anchor = html("a", "", path);
      anchor.href = sourceUrl(repository, path);
      anchor.target = "_blank";
      anchor.rel = "noopener noreferrer";
      item.append(anchor);
      list.append(item);
    }
    section.append(list);
  }
  parent.append(section);
}

function addRelatedList(parent, heading, domains, onSelect) {
  const section = html("section", "sg-inspector-section");
  section.append(html("h4", "", heading));
  if (domains.length === 0) {
    section.append(html("p", "sg-muted", "Нет связанных доменов."));
  } else {
    const list = html("div", "sg-related-list");
    for (const domain of domains) {
      const button = html("button", "sg-related-button",
        String(domain.number).padStart(2, "0") + "  " + domain.title);
      button.type = "button";
      button.addEventListener("click", () => onSelect(domain.id));
      list.append(button);
    }
    section.append(list);
  }
  parent.append(section);
}

export async function mountSystemGraph(container, repository) {
  container.replaceChildren(html("div", "sg-loading", "Загружается архитектурная карта…"));

  try {
    const response = await fetch("../.architecture/full-system-roadmap.v1.json", {
      cache: "no-store",
      headers: { Accept: "application/json" }
    });
    if (!response.ok) {
      throw new Error("Не удалось загрузить дорожную карту (HTTP " + response.status + ").");
    }

    const roadmap = await response.json();
    const { domains, byId, depths } = validateRoadmap(roadmap);
    const layout = makeLayout(domains, depths);

    const frame = html("div", "sg-frame");
    const header = html("div", "sg-header");
    const copy = html("div", "sg-header-copy");
    copy.append(
      html("div", "sg-eyebrow", "MORA / SYSTEM ATLAS"),
      html("h2", "", "Архитектура как единая система"),
      html("p", "", "Зависимости, границы реализации и проверочные доказательства — в одной карте.")
    );
    const meta = html("div", "sg-meta");
    const edgeCount = domains.reduce((sum, domain) => sum + domain.depends_on.length, 0);
    meta.append(
      html("span", "sg-meta-value", domains.length + " ДОМЕНОВ"),
      html("span", "sg-meta-value", edgeCount + " СВЯЗЕЙ"),
      html("span", "sg-meta-note", "СНИМОК " + (roadmap.updated || "БЕЗ ДАТЫ"))
    );
    header.append(copy, meta);

    const maturitySummary = html("div", "sg-maturity-summary");
    for (const [key, label] of Object.entries(MATURITY_LABELS)) {
      const count = domains.filter((domain) => domain.maturity === key).length;
      if (!count) continue;
      const chip = html("span", "sg-maturity-chip sg-maturity-" + key.replaceAll("_", "-"));
      chip.append(html("b", "", String(count)), document.createTextNode(" " + label));
      maturitySummary.append(chip);
    }

    const layoutPanel = html("div", "sg-layout");
    const diagramPanel = html("div", "sg-diagram-panel");
    const diagramHeading = html("div", "sg-diagram-heading");
    diagramHeading.append(
      html("span", "", "DEPENDENCY FLOW"),
      html("span", "sg-muted", "Стрелка ведёт от зависимости к использующему домену")
    );

    const diagramScroll = html("div", "sg-diagram-scroll");
    const graph = svg("svg", {
      class: "sg-diagram",
      width: layout.width,
      height: layout.height,
      viewBox: "0 0 " + layout.width + " " + layout.height,
      role: "group",
      "aria-label": "Граф зависимостей доменов DAK"
    });
    const defs = svg("defs");
    const marker = svg("marker", {
      id: "sg-arrow",
      markerWidth: 8, markerHeight: 8,
      refX: 6, refY: 3,
      orient: "auto",
      markerUnits: "strokeWidth"
    });
    marker.append(svg("path", { d: "M0,0 L0,6 L7,3 z", class: "sg-arrow-head" }));
    defs.append(marker);
    graph.append(defs);

    const edges = [];
    for (const domain of domains) {
      const target = layout.positions.get(domain.id);
      for (const dependencyId of domain.depends_on) {
        const source = layout.positions.get(dependencyId);
        const edge = svg("path", {
          class: "sg-edge",
          d: "M " + (source.x + source.width) + " " + source.centerY +
             " C " + (source.x + source.width + 34) + " " + source.centerY +
             ", " + (target.x - 34) + " " + target.centerY +
             ", " + target.x + " " + target.centerY,
          "marker-end": "url(#sg-arrow)",
          "data-from": dependencyId,
          "data-to": domain.id
        });
        edges.push(edge);
        graph.append(edge);
      }
    }

    const nodeElements = new Map();
    const inspector = html("aside", "sg-inspector");

    function collectAncestors(id, result) {
      for (const dependency of byId.get(id).depends_on) {
        if (!result.has(dependency)) {
          result.add(dependency);
          collectAncestors(dependency, result);
        }
      }
      return result;
    }

    function collectDescendants(id, result) {
      for (const domain of domains) {
        if (domain.depends_on.includes(id) && !result.has(domain.id)) {
          result.add(domain.id);
          collectDescendants(domain.id, result);
        }
      }
      return result;
    }

    function selectNode(id) {
      const related = new Set([id]);
      collectAncestors(id, related);
      collectDescendants(id, related);

      for (const [nodeId, element] of nodeElements) {
        const selected = nodeId === id;
        element.classList.toggle("is-selected", selected);
        element.classList.toggle("is-related", related.has(nodeId));
        element.classList.toggle("is-dimmed", !related.has(nodeId));
        element.setAttribute("aria-pressed", String(selected));
      }

      for (const edge of edges) {
        const active = related.has(edge.dataset.from) && related.has(edge.dataset.to);
        edge.classList.toggle("is-active", active);
      }

      const domain = byId.get(id);
      inspector.replaceChildren();
      inspector.append(
        html("div", "sg-inspector-kicker", "DOMAIN " + String(domain.number).padStart(2, "0")),
        html("h3", "", domain.title),
        html("span", "sg-inspector-status sg-maturity-" + domain.maturity.replaceAll("_", "-"),
          MATURITY_LABELS[domain.maturity]),
        html("p", "sg-inspector-boundary", domain.current_boundary)
      );

      const gate = html("section", "sg-next-gate");
      gate.append(html("h4", "", "NEXT GATE"), html("p", "", domain.next_gate));
      inspector.append(gate);

      addRelatedList(inspector, "ЗАВИСИТ ОТ",
        domain.depends_on.map((dependency) => byId.get(dependency)), selectNode);
      addRelatedList(inspector, "ИСПОЛЬЗУЕТСЯ В",
        domains.filter((item) => item.depends_on.includes(id)), selectNode);
      addPathList(inspector, "SOURCE EVIDENCE", domain.current_evidence, repository);
      addPathList(inspector, "VERIFICATION", domain.verification, repository);

      if (Array.isArray(domain.acceptance) && domain.acceptance.length > 0) {
        const section = html("section", "sg-inspector-section");
        section.append(html("h4", "", "КРИТЕРИИ ПРОДВИЖЕНИЯ"));
        const list = html("ul", "sg-acceptance-list");
        for (const criterion of domain.acceptance) list.append(html("li", "", criterion));
        section.append(list);
        inspector.append(section);
      }
    }

    for (const domain of domains) {
      const node = makeNode(domain, layout.positions.get(domain.id), selectNode);
      nodeElements.set(domain.id, node);
      graph.append(node);
    }

    diagramScroll.append(graph);
    diagramPanel.append(diagramHeading, diagramScroll);
    layoutPanel.append(diagramPanel, inspector);

    const footer = html("div", "sg-footer");
    footer.append(
      html("span", "", "АРХИТЕКТУРНЫЙ СНИМОК · НЕ LIVE-ТЕЛЕМЕТРИЯ И НЕ ДОКАЗАТЕЛЬСТВО KERNEL SESSION")
    );
    const source = html("a", "", "ОТКРЫТЬ ИСХОДНУЮ ДОРОЖНУЮ КАРТУ ↗");
    source.href = sourceUrl(repository, ".architecture/full-system-roadmap.v1.json");
    source.target = "_blank";
    source.rel = "noopener noreferrer";
    footer.append(source);

    frame.append(
      header,
      maturitySummary,
      layoutPanel,
      footer,
      html("p", "sg-hint", "Выбери узел, чтобы подсветить upstream-зависимости и downstream-потребителей, а также открыть исходники и проверки.")
    );
    container.replaceChildren(frame);
    selectNode(domains[0].id);
  } catch (error) {
    const panel = html("div", "sg-error");
    panel.append(
      html("strong", "", "Системная карта недоступна"),
      html("p", "", error.message),
      html("p", "sg-muted", "Проверь .architecture/full-system-roadmap.v1.json и ссылки в depends_on.")
    );
    container.replaceChildren(panel);
  }
}
