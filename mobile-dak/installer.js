(() => {
  "use strict";

  const button = document.querySelector("#installButton");
  const buttonLabel = document.querySelector(".button-label");
  const installStatus = document.querySelector("#installStatus");
  const platformHint = document.querySelector("#platformHint");
  const instructions = document.querySelector("#instructions");
  const instructionsTitle = document.querySelector("#instructionsTitle");
  const instructionSteps = document.querySelector("#instructionSteps");
  const instructionNote = document.querySelector("#instructionNote");
  const clock = document.querySelector("#clock");

  let deferredPrompt = null;
  let installed = isStandalone();

  function isStandalone() {
    return window.matchMedia("(display-mode: standalone)").matches ||
      window.navigator.standalone === true;
  }

  function platform() {
    const ua = window.navigator.userAgent || "";
    const isAppleMobile = /iPhone|iPad|iPod/i.test(ua) ||
      (window.navigator.platform === "MacIntel" && window.navigator.maxTouchPoints > 1);

    if (isAppleMobile) return "ios";
    if (/Android/i.test(ua)) return "android";
    return "other";
  }

  function setStatus(message) {
    installStatus.textContent = message;
  }

  function setInstalledState() {
    installed = true;
    buttonLabel.innerHTML = "ОТКРЫТЬ<br>ДАК АНТЕМ";
    button.setAttribute("aria-label", "Открыть ДАК АНТЕМ");
    setStatus("ПРИЛОЖЕНИЕ УЖЕ УСТАНОВЛЕНО");
    platformHint.textContent = "DAK ANTHEM / ГОТОВО К ЗАПУСКУ";
    instructions.hidden = true;
  }

  function showInstructions(kind) {
    const content = {
      ios: {
        title: "Добавить на экран iPhone",
        steps: [
          "Откройте эту страницу в Safari.",
          "Нажмите кнопку «Поделиться» в панели браузера.",
          "Выберите «На экран Домой».",
          "Подтвердите действие кнопкой «Добавить»."
        ],
        note: "После добавления значок ДАК АНТЕМ появится на домашнем экране. Для установки требуется HTTPS."
      },
      android: {
        title: "Установить на Android",
        steps: [
          "Откройте меню браузера (обычно ⋮ в верхнем углу).",
          "Выберите «Установить приложение» или «Добавить на главный экран».",
          "Подтвердите установку в системном окне браузера."
        ],
        note: "В Chrome и совместимых браузерах может появиться системное окно установки. Название пункта меню зависит от браузера."
      },
      other: {
        title: "Добавить на главный экран",
        steps: [
          "Откройте меню браузера или значок установки в адресной строке.",
          "Выберите «Установить приложение» или «Добавить на главный экран».",
          "Следуйте подсказкам браузера."
        ],
        note: "Доступность установки зависит от браузера и операционной системы. Используйте актуальный браузер и HTTPS."
      }
    }[kind];

    instructionsTitle.textContent = content.title;
    instructionSteps.replaceChildren();
    content.steps.forEach(step => {
      const item = document.createElement("li");
      item.textContent = step;
      instructionSteps.append(item);
    });
    instructionNote.textContent = content.note;
    instructions.hidden = false;
    instructions.scrollIntoView({ behavior: "smooth", block: "nearest" });
  }

  async function beginInstall() {
    if (installed || isStandalone()) {
      window.location.assign("./blackline.html");
      return;
    }

    if (!window.isSecureContext) {
      setStatus("ДЛЯ УСТАНОВКИ НУЖЕН HTTPS");
      showInstructions(platform());
      instructionNote.textContent = "Браузер разрешает установку PWA только в безопасном контексте HTTPS (или на localhost).";
      return;
    }

    if (deferredPrompt) {
      const promptEvent = deferredPrompt;
      deferredPrompt = null;
      try {
        await promptEvent.prompt();
        const choice = await promptEvent.userChoice;
        if (choice && choice.outcome === "accepted") {
          setStatus("ЗАПРОС ПРИНЯТ · ЗАВЕРШИТЕ УСТАНОВКУ В БРАУЗЕРЕ");
          showInstructions("other");
          instructionNote.textContent = "После подтверждения значок ДАК АНТЕМ появится на главном экране.";
        } else {
          setStatus("УСТАНОВКА НЕ ПОДТВЕРЖДЕНА");
        }
      } catch (error) {
        setStatus("БРАУЗЕР НЕ ЗАВЕРШИЛ УСТАНОВКУ");
        showInstructions(platform());
      }
      return;
    }

    setStatus("ВЫБЕРИТЕ УСТАНОВКУ В МЕНЮ БРАУЗЕРА");
    showInstructions(platform());
  }

  function updateClock() {
    clock.textContent = new Intl.DateTimeFormat(undefined, {
      hour: "2-digit",
      minute: "2-digit"
    }).format(new Date());
  }

  button.addEventListener("click", beginInstall);

  window.addEventListener("beforeinstallprompt", event => {
    event.preventDefault();
    deferredPrompt = event;
    if (!installed) setStatus("ПРИЛОЖЕНИЕ ГОТОВО К УСТАНОВКЕ");
  });

  window.addEventListener("appinstalled", () => {
    setInstalledState();
  });

  if (installed) {
    setInstalledState();
  } else {
    const kind = platform();
    platformHint.textContent = kind === "ios"
      ? "IPHONE / SAFARI / ADD TO HOME SCREEN"
      : kind === "android"
        ? "ANDROID / PWA INSTALL"
        : "PWA / INSTALL THROUGH YOUR BROWSER";
    if (!window.isSecureContext) {
      setStatus("ОТКРОЙТЕ СТРАНИЦУ ПО HTTPS");
    }
  }

  updateClock();
  window.setInterval(updateClock, 30000);

  if ("serviceWorker" in navigator && window.isSecureContext) {
    navigator.serviceWorker.register("./sw.js", { scope: "./" })
      .then(() => {
        if (!installed && installStatus.textContent === "ПОДГОТАВЛИВАЕМ УСТАНОВКУ") {
          setStatus("ОБОЛОЧКА ГОТОВА · МОЖНО УСТАНАВЛИВАТЬ");
        }
      })
      .catch(() => {
        if (!installed) setStatus("ОФЛАЙН-КЭШ НЕДОСТУПЕН · УСТАНОВКА ЧЕРЕЗ БРАУЗЕР");
      });
  }
})();
