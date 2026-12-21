(() => {
  "use strict";

  const apps = [
    { id: "files", name: "Files", category: "Workspace", glyph: "▤", tone: "icon-files", description: "A mobile-first entry point for browsing your DAK workspace. File operations are not connected in this preview." },
    { id: "control", name: "Control", category: "Settings", glyph: "◈", tone: "icon-control", description: "Shell preferences and device settings surface. System-level settings require a future native service." },
    { id: "proof", name: "Proof", category: "Diagnostics", glyph: "⌁", tone: "icon-proof", description: "A place for verified build and runtime evidence. Live kernel and hardware telemetry are not connected." },
    { id: "poi", name: "Poi", category: "Notes", glyph: "✎", tone: "icon-poi", description: "A local note workspace. This demo does not sync or persist private notes." },
    { id: "mora", name: "Mora", category: "Shell", glyph: "◫", tone: "icon-control", description: "The DAK shell experience, adapted for a compact touch display." },
    { id: "sentinel", name: "Sentinel", category: "Security", glyph: "◇", tone: "icon-proof", description: "Security status surface. No scanning, monitoring or privileged action is performed." },
    { id: "restore", name: "Restore", category: "Recovery", glyph: "↺", tone: "icon-files", description: "Recovery information and restore planning. No disk or boot changes are available." },
    { id: "bridge", name: "Bridge", category: "Compatibility", glyph: "⇄", tone: "icon-poi", description: "A compatibility and integration overview, without connected system services." }
  ];

  const $ = (selector, root = document) => root.querySelector(selector);
  const screens = Array.from(document.querySelectorAll(".screen"));
  const navItems = Array.from(document.querySelectorAll(".nav-item[data-screen]"));
  const library = $("#library");
  const toast = $("#toast");
  let toastTimer = 0;
  let currentScreen = "home";
  let previousScreen = "home";

  function showToast(message) {
    if (!toast) return;
    toast.textContent = message;
    toast.classList.add("show");
    window.clearTimeout(toastTimer);
    toastTimer = window.setTimeout(() => toast.classList.remove("show"), 2600);
  }

  function focusScreen(screen) {
    const target = screen.querySelector("h1, h2, .back, button");
    if (!target) return;
    if (!target.hasAttribute("tabindex") && !target.matches("button, a, input")) target.tabIndex = -1;
    target.focus({ preventScroll: true });
  }

  function showScreen(id, options = {}) {
    const next = screens.find((item) => item.id === id);
    if (!next) return false;

    const track = options.track !== false;
    if (track && currentScreen !== id && currentScreen !== "panel") {
      previousScreen = currentScreen;
    }

    screens.forEach((screen) => {
      const active = screen === next;
      screen.classList.toggle("hidden", !active);
      screen.setAttribute("aria-hidden", String(!active));
    });

    document.querySelectorAll("#favorites .app-tile[data-app]").forEach((tile) => {
    tile.addEventListener("click", () => openApp(tile.dataset.app));
  });

  navItems.forEach((item) => {
      const active = item.dataset.screen === id;
      item.classList.toggle("active", active);
      if (active) item.setAttribute("aria-current", "page");
      else item.removeAttribute("aria-current");
    });

    currentScreen = id;
    if (options.focus !== false) focusScreen(next);

    const reduceMotion = document.documentElement.dataset.reduceMotion === "true";
    window.scrollTo({ top: 0, behavior: reduceMotion ? "auto" : "smooth" });
    return true;
  }

  function appTile(app) {
    const button = document.createElement("button");
    button.type = "button";
    button.className = "app-tile";
    button.dataset.app = app.id;
    button.setAttribute("aria-label", app.name + " — " + app.category);

    const icon = document.createElement("span");
    icon.className = "app-icon " + app.tone;
    icon.setAttribute("aria-hidden", "true");
    icon.textContent = app.glyph;

    const name = document.createElement("span");
    name.textContent = app.name;

    const category = document.createElement("small");
    category.textContent = app.category;

    button.append(icon, name, category);
    button.addEventListener("click", () => openApp(app.id));
    return button;
  }

  function renderApps(query = "") {
    if (!library) return;
    const normalized = query.trim().toLocaleLowerCase();
    library.replaceChildren();

    const matches = apps.filter((app) => (app.name + " " + app.category + " " + app.description)
      .toLocaleLowerCase().includes(normalized));

    matches.forEach((app) => library.append(appTile(app)));

    if (matches.length === 0) {
      const empty = document.createElement("p");
      empty.className = "footnote";
      empty.textContent = "No apps match this search.";
      library.append(empty);
    }
  }

  function buildPanel(app) {
    const content = $("#panel-content");
    if (!content) return;
    content.replaceChildren();

    const card = document.createElement("section");
    card.className = "panel-card";

    const eyebrow = document.createElement("span");
    eyebrow.className = "eyebrow";
    eyebrow.textContent = app.category.toUpperCase() + " / MOBILE DAK";

    const heading = document.createElement("h2");
    heading.textContent = app.name;

    const description = document.createElement("p");
    description.textContent = app.description;

    const status = document.createElement("div");
    status.className = "panel-state";
    status.textContent = "Preview mode · no privileged system connection";

    card.append(eyebrow, heading, description, status);
    content.append(card);
  }

  function openApp(id) {
    const app = apps.find((item) => item.id === id);
    if (!app) {
      showToast("App is not available in this preview");
      return;
    }
    if (currentScreen !== "panel") previousScreen = currentScreen;
    buildPanel(app);
    showScreen("panel", { track: false });
  }

  navItems.forEach((item) => {
    item.addEventListener("click", () => showScreen(item.dataset.screen));
  });

  $("#all-apps")?.addEventListener("click", () => showScreen("apps"));
  $("#back")?.addEventListener("click", () => showScreen(previousScreen));
  $("#app-search")?.addEventListener("input", (event) => renderApps(event.currentTarget.value));

  $("#profile")?.addEventListener("click", () => {
    showToast("DAK ANTHEM · local preview");
  });

  $("#theme-toggle")?.addEventListener("click", () => {
    const current = document.documentElement.dataset.theme || "dark";
    const next = current === "light" ? "dark" : "light";
    const bridge = window.DAKAnthemShellUX;
    if (!bridge || !bridge.setPreference("theme", next)) {
      document.documentElement.dataset.theme = next;
      $("#theme-toggle")?.setAttribute("aria-pressed", String(next === "light"));
    }
    showToast(next === "light" ? "Light appearance enabled" : "Noir appearance enabled");
  });

  $("#motion-toggle")?.addEventListener("click", () => {
    const active = document.documentElement.dataset.reduceMotion === "true";
    const bridge = window.DAKAnthemShellUX;
    if (!bridge || !bridge.setPreference("reduceMotion", !active)) {
      document.documentElement.dataset.reduceMotion = String(!active);
      $("#motion-toggle")?.setAttribute("aria-pressed", String(!active));
    }
    showToast(!active ? "Reduced motion enabled" : "Reduced motion disabled");
  });

  function updateClock() {
    const clock = $("#clock");
    if (!clock) return;
    const now = new Date();
    const value = now.toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" });
    clock.textContent = value;
    clock.setAttribute("aria-label", "Local time " + value);
  }

  renderApps();
  screens.forEach((screen) => {
    const active = screen.id === "home";
    screen.setAttribute("aria-hidden", String(!active));
  });
  showScreen("home", { track: false, focus: false });
  updateClock();
  window.setInterval(updateClock, 15000);

  if ("serviceWorker" in navigator && location.protocol !== "file:") {
    navigator.serviceWorker.register("./sw.js").catch(() => {
      showToast("Offline installation is unavailable in this browser");
    });
  }
})();