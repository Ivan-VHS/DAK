const DEFAULT_API_BASE = "http://127.0.0.1:8765";
const sessions = new WeakMap();

export function normalizeLocalApiBase(value) {
  let url;
  try {
    url = new URL(value);
  } catch {
    throw new Error("Введите корректный URL локального DAK API.");
  }
  if (url.protocol !== "http:" ||
      !["127.0.0.1", "localhost"].includes(url.hostname) ||
      url.username || url.password || url.search || url.hash ||
      (url.pathname !== "/" && url.pathname !== "")) {
    throw new Error("Разрешён только локальный HTTP endpoint 127.0.0.1 или localhost.");
  }
  if (!url.port) throw new Error("Укажите явный порт локального API.");
  return url.origin;
}

function renderJson(target, value) {
  target.textContent = JSON.stringify(value, null, 2);
}

export function continuityPanelMarkup() {
  return `
    <div class="continuity-panel">
      <p class="window-kicker">LCO · CRYSTALLINE PACT · DIGITAL NECROPOLIS</p>
      <h2 class="window-heading">Центр наблюдений и цифрового наследия</h2>
      <p class="window-copy">Read-only панель к локальному DAK API. Она показывает environmental observations, SASV summaries и межрепозиторные evidence receipts. Панель не управляет датчиками, архивами, моделями или оборудованием.</p>
      <div class="setting-block">
        <label for="continuity-api-base"><strong>Локальный API</strong></label>
        <input id="continuity-api-base" class="text-input" type="url" data-continuity-api-base value="${DEFAULT_API_BASE}" autocomplete="url" spellcheck="false">
        <label for="continuity-api-token"><strong>Bearer token</strong></label>
        <input id="continuity-api-token" class="text-input" type="password" data-continuity-api-token autocomplete="off" spellcheck="false" placeholder="Вставьте локальный API token">
        <p class="window-copy">Токен хранится только в памяти открытого окна. Он не записывается в localStorage, IndexedDB, URL или журнал запросов.</p>
        <div class="approval-actions">
          <button class="action-button" type="button" data-continuity-action="summary">Проверить связь и сводку</button>
          <button class="subtle-button" type="button" data-continuity-action="observations">Наблюдения</button>
          <button class="subtle-button" type="button" data-continuity-action="evidence">Evidence feed</button>
        </div>
      </div>
      <p class="intent-status" data-continuity-status role="status" aria-live="polite">API не подключён.</p>
      <pre class="inspection-report" data-continuity-output aria-label="Результат чтения DAK API">Нет данных.</pre>
      <div class="system-notice warning"><span class="notice-dot"></span><span>Для браузерного подключения запустите backend с точным локальным --cors-origin, совпадающим с адресом MORA. Данные gateway отмечены как producer_asserted_unverified, пока подписи и CI-attestations не проверены.</span></div>
    </div>`;
}

export function initializeContinuityPanel(owner) {
  const state = { busy: false };
  sessions.set(owner, state);
  const endpoint = owner.querySelector("[data-continuity-api-base]");
  const token = owner.querySelector("[data-continuity-api-token]");
  const status = owner.querySelector("[data-continuity-status]");
  const output = owner.querySelector("[data-continuity-output]");
  const buttons = [...owner.querySelectorAll("[data-continuity-action]")];

  function setStatus(message, kind = "neutral") {
    status.textContent = message;
    status.dataset.status = kind;
  }

  async function request(path) {
    const base = normalizeLocalApiBase(endpoint.value.trim());
    const bearer = token.value;
    if (bearer.length < 32) throw new Error("Bearer token должен содержать не менее 32 символов.");
    const response = await fetch(base + path, {
      method: "GET",
      mode: "cors",
      credentials: "omit",
      cache: "no-store",
      redirect: "error",
      headers: { Authorization: "Bearer " + bearer, Accept: "application/json" }
    });
    const type = response.headers.get("content-type") || "";
    if (!type.includes("application/json")) throw new Error("Локальный API вернул неожиданный формат.");
    const body = await response.json();
    if (!response.ok) {
      const detail = typeof body.detail === "string" ? body.detail : body.error || "request_failed";
      throw new Error("HTTP " + response.status + ": " + detail);
    }
    return body;
  }

  async function load(action) {
    if (state.busy) return;
    state.busy = true;
    buttons.forEach((button) => { button.disabled = true; });
    setStatus("Запрос к локальному DAK API…", "pending");
    output.textContent = "Загрузка…";
    try {
      let result;
      if (action === "summary") {
        const [health, summary] = await Promise.all([
          fetch(normalizeLocalApiBase(endpoint.value.trim()) + "/health", {
            method: "GET", mode: "cors", credentials: "omit", cache: "no-store", redirect: "error"
          }).then(async (response) => {
            if (!response.ok) throw new Error("Health check failed: HTTP " + response.status);
            return response.json();
          }),
          request("/v1/lco/summary")
        ]);
        result = { health, lco: summary };
      } else if (action === "observations") {
        result = await request("/v1/lco/observations?limit=100");
      } else if (action === "evidence") {
        result = await request("/v1/ecosystem/evidence?limit=100");
      } else {
        throw new Error("Неизвестное действие панели.");
      }
      renderJson(output, result);
      setStatus("Данные получены. Режим чтения; команды устройствам не отправлялись.", "success");
    } catch (error) {
      output.textContent = error instanceof Error ? error.message : "Не удалось прочитать локальный API.";
      setStatus("Нет подтверждённого соединения.", "error");
    } finally {
      state.busy = false;
      buttons.forEach((button) => { button.disabled = false; });
    }
  }

  buttons.forEach((button) => {
    button.addEventListener("click", () => load(button.dataset.continuityAction));
  });
  return () => {
    state.busy = true;
    token.value = "";
    sessions.delete(owner);
  };
}
