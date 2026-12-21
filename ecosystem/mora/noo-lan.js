import {
  NOO_LAN_PROFILE_KEY,
  normalizeNooLanProfile
} from "./noo-lan-policy.js";

const button = document.getElementById("noo-lan-toggle");
const stateLabel = document.getElementById("noo-lan-state");

if (button && stateLabel) {
  let profile = readProfile();
  let acknowledged = false;
  let busy = false;

  function readProfile() {
    try {
      return normalizeNooLanProfile(JSON.parse(
        window.localStorage.getItem(NOO_LAN_PROFILE_KEY) || "{}"
      ));
    } catch {
      return normalizeNooLanProfile(null);
    }
  }

  function saveProfile(nextProfile) {
    try {
      window.localStorage.setItem(NOO_LAN_PROFILE_KEY, JSON.stringify(nextProfile));
      return true;
    } catch {
      return false;
    }
  }

  function render(message) {
    button.disabled = busy;
    button.setAttribute("aria-pressed", String(profile.enabled));
    button.dataset.nooLanState = profile.enabled ? "active" : "inactive";
    stateLabel.textContent = message || (profile.enabled
      ? (acknowledged ? "PWA · ВКЛ" : "ОЖИДАНИЕ")
      : "ВЫКЛ");
    button.title = profile.enabled
      ? "NOO LAN ограничивает запросы только внутри контролируемой MORA PWA. Это не системный firewall DAK."
      : "Включить офлайн-ограничение запросов MORA PWA. Системная защита ядра пока не подключена.";
  }

  function withinShellScope(rawUrl) {
    try {
      const target = new URL(rawUrl, window.location.href);
      const scopePath = new URL("./", window.location.href).pathname;
      return target.origin === window.location.origin &&
        (target.pathname === scopePath.slice(0, -1) || target.pathname.startsWith(scopePath));
    } catch {
      return false;
    }
  }

  async function sendProfileToWorker(nextProfile) {
    if (!("serviceWorker" in navigator) || !("MessageChannel" in window)) {
      throw new Error("Service Worker или MessageChannel недоступен.");
    }

    const registration = await navigator.serviceWorker.register("./service-worker.js", {
      scope: "./",
      type: "module"
    });
    await navigator.serviceWorker.ready;

    const worker = navigator.serviceWorker.controller ||
      registration.active || registration.waiting;
    if (!worker) {
      throw new Error("Активный офлайн-провайдер не найден.");
    }

    return new Promise((resolve, reject) => {
      const channel = new MessageChannel();
      const timeout = window.setTimeout(() => {
        channel.port1.close();
        reject(new Error("Офлайн-провайдер не подтвердил политику."));
      }, 3000);

      channel.port1.onmessage = (event) => {
        window.clearTimeout(timeout);
        channel.port1.close();
        if (event.data && event.data.ok === true &&
            event.data.scope === "mora-pwa-only" &&
            event.data.enabled === nextProfile.enabled) {
          resolve(event.data);
        } else {
          reject(new Error("Офлайн-провайдер отклонил политику."));
        }
      };

      try {
        worker.postMessage({
          type: "DAK_NOO_LAN_SET_V1",
          profile: nextProfile
        }, [channel.port2]);
      } catch (error) {
        window.clearTimeout(timeout);
        channel.port1.close();
        reject(error);
      }
    });
  }

  async function applyProfile(nextEnabled) {
    if (busy || nextEnabled === profile.enabled) return;

    const previousProfile = profile;
    const nextProfile = normalizeNooLanProfile({ enabled: nextEnabled });
    busy = true;
    acknowledged = false;
    profile = nextProfile;
    render(nextEnabled ? "ПРОВЕРКА…" : "ОТКЛЮЧЕНИЕ…");

    if (!saveProfile(profile)) {
      profile = previousProfile;
      busy = false;
      render("НЕТ ХРАНИЛИЩА");
      return;
    }

    try {
      await sendProfileToWorker(profile);
      acknowledged = true;
      busy = false;
      render();
    } catch (error) {
      profile = previousProfile;
      saveProfile(profile);
      acknowledged = false;
      busy = false;
      render("НЕ ПОДТВЕРЖДЕНО");
      button.title = String(error && error.message
        ? error.message
        : "Не удалось подтвердить офлайн-политику.");
    }
  }

  button.addEventListener("click", () => {
    void applyProfile(!profile.enabled);
  });

  document.addEventListener("click", (event) => {
    if (!profile.enabled) return;
    const anchor = event.target && event.target.closest
      ? event.target.closest("a[href]")
      : null;
    if (anchor && !withinShellScope(anchor.href)) {
      event.preventDefault();
      event.stopImmediatePropagation();
      stateLabel.textContent = "ВНЕШНИЙ ПЕРЕХОД ЗАКРЫТ";
    }
  }, true);

  document.addEventListener("submit", (event) => {
    if (!profile.enabled) return;
    const form = event.target;
    if (form && form.action && !withinShellScope(form.action)) {
      event.preventDefault();
      stateLabel.textContent = "ВНЕШНЯЯ ФОРМА ЗАКРЫТА";
    }
  }, true);

  if (profile.enabled) {
    render("ПРОВЕРКА…");
    void sendProfileToWorker(profile).then(() => {
      acknowledged = true;
      render();
    }).catch(() => {
      acknowledged = false;
      render("НЕ ПОДТВЕРЖДЕНО");
    });
  } else {
    render();
  }

  navigator.serviceWorker?.addEventListener("controllerchange", () => {
    if (profile.enabled) {
      void sendProfileToWorker(profile).then(() => {
        acknowledged = true;
        render();
      }).catch(() => {
        acknowledged = false;
        render("НЕ ПОДТВЕРЖДЕНО");
      });
    }
  });
}
