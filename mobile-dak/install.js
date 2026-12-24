(() => {
  "use strict";

  const byId = (id) => document.getElementById(id);
  const userAgent = navigator.userAgent || "";
  const isIPadOS = /Macintosh/.test(userAgent) && navigator.maxTouchPoints > 1;
  const isIOS = /iPhone|iPad|iPod/.test(userAgent) || isIPadOS;
  const isSafari = /Safari/i.test(userAgent) &&
    !/(CriOS|FxiOS|EdgiOS|OPiOS|DuckDuckGo|YaBrowser|GSA)/i.test(userAgent);
  const isStandalone = Boolean(navigator.standalone) ||
    Boolean(window.matchMedia && window.matchMedia("(display-mode: standalone)").matches);

  function setStatus(title, copy, tone) {
    byId("status-title").textContent = title;
    byId("status-copy").textContent = copy;
    byId("status-mark").style.backgroundColor =
      tone === "warning" ? "#D2A34C" : tone === "ready" ? "#A0A672" : "#E12C28";
  }

  function refreshStatus() {
    if (!window.isSecureContext) {
      setStatus(
        "НУЖЕН HTTPS",
        "Открой DAK ANTHEM по защищённому HTTPS-адресу. Обычный HTTP не подходит для установки PWA.",
        "warning"
      );
      return;
    }

    if (isStandalone) {
      setStatus(
        "DAK ANTHEM УЖЕ УСТАНОВЛЕН",
        "Страница открыта в автономном режиме с домашнего экрана. Нажми «Открыть DAK ANTHEM», чтобы перейти в оболочку.",
        "ready"
      );
      return;
    }

    if (isIOS && isSafari) {
      setStatus(
        "ГОТОВО К УСТАНОВКЕ",
        "Ты в Safari на устройстве Apple. Выполни три шага ниже — отдельный установочный файл не нужен.",
        "ready"
      );
      return;
    }

    if (isIOS) {
      setStatus(
        "ОТКРОЙ В SAFARI",
        "Для установки на домашний экран открой этот же адрес в Safari, затем используй «Поделиться» → «На экран Домой».",
        "warning"
      );
      return;
    }

    setStatus(
      "МОБИЛЬНАЯ ВЕБ-ВЕРСИЯ",
      "Эта инструкция рассчитана на iPhone и iPad. Для установки на Apple-устройство используй Safari.",
      "warning"
    );
  }

  function registerOfflineCache() {
    const secureOrigin = window.isSecureContext ||
      location.hostname === "localhost" ||
      location.hostname === "127.0.0.1";

    if (!secureOrigin || !("serviceWorker" in navigator)) return;

    navigator.serviceWorker.register("./sw.js").catch((error) => {
      console.warn("DAK ANTHEM offline cache registration failed:", error);
    });
  }

  byId("check-install").addEventListener("click", refreshStatus);
  document.addEventListener("visibilitychange", () => {
    if (!document.hidden) refreshStatus();
  });
  window.addEventListener("pageshow", refreshStatus);

  refreshStatus();
  registerOfflineCache();
})();
