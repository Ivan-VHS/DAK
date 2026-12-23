"use strict";

(() => {
  const $ = (selector, root = document) => root.querySelector(selector);
  const pages = [...document.querySelectorAll("[data-page-view]")];
  const navLinks = [...document.querySelectorAll("[data-page]")];
  const toastNode = $("#toast");
  const deviceForm = $("#device-form");
  const targetCount = $("#target-count");
  const hostLabel = $("#host-label");
  const deviceStatus = $("#device-status");
  const installerStatus = $("#installer-status");

  // A browser preview must never write to disks, partitions or phone boot slots.
  const canWrite = false;
  let profileManifest = { contract: "dak-anthem.device-ports.v1", version: 1, supportedDevices: [] };
  let toastTimer = 0;
  let selectedOs = "dak";

  function toast(message) {
    toastNode.textContent = message;
    toastNode.classList.add("show");
    window.clearTimeout(toastTimer);
    toastTimer = window.setTimeout(() => toastNode.classList.remove("show"), 3400);
  }

  function go(page) {
    if (!pages.some(item => item.dataset.pageView === page)) return;
    pages.forEach(item => item.classList.toggle("active", item.dataset.pageView === page));
    const navPage = page === "device" || page === "recovery" ? "systems" : page;
    navLinks.forEach(item => item.classList.toggle("active", item.dataset.page === navPage));
    window.scrollTo({ top: 0, behavior: "smooth" });
  }

  navLinks.forEach(button => button.addEventListener("click", () => go(button.dataset.page)));
  document.querySelectorAll("[data-go]").forEach(button => {
    button.addEventListener("click", () => go(button.dataset.go));
  });

  function hostReady() {
    const host = window.DAKAnthemInstallerHost;
    const detected = !!host && typeof host.getStatus === "function";
    hostLabel.textContent = detected ? "HOST DETECTED · UNVERIFIED" : "NATIVE HOST OFFLINE";
    if (installerStatus) installerStatus.textContent = detected ? "HOST DETECTED" : "NOT AVAILABLE";
    return detected;
  }

  function getProfile() {
    return {
      manufacturer: $("#manufacturer").value.trim(),
      model: $("#model").value.trim(),
      codename: $("#codename").value.trim().toLowerCase(),
      soc: $("#soc").value.trim().toLowerCase(),
      firmware: $("#firmware").value.trim(),
      bootloader: $("#bootloader").value
    };
  }

  function findSupportedProfile(profile) {
    return profileManifest.supportedDevices.find(item =>
      String(item.manufacturer || "").toLowerCase() === profile.manufacturer.toLowerCase() &&
      String(item.model || "").toLowerCase() === profile.model.toLowerCase() &&
      String(item.codename || "").toLowerCase() === profile.codename &&
      String(item.soc || "").toLowerCase() === profile.soc &&
      String(item.vendorFirmwareBaseline || "").toLowerCase() === profile.firmware.toLowerCase()
    ) || null;
  }

  function updateInstallGate() {
    const selected = $(".system-choice.selected");
    selectedOs = selected ? selected.dataset.os : selectedOs;
    const names = { dak: "DAK", anthem: "DAK ANTHEM", android: "ANDROID", recovery: "RECOVERY" };
    const notes = {
      dak: "DAK desktop setup выбран для проверки. Установочный носитель и подписанный образ пока не подключены.",
      anthem: "DAK ANTHEM выбран для проверки. Нужны точный порт устройства, подписанный образ и проверенный путь восстановления.",
      android: "Выбрано сохранение текущей системы Android. Загрузчик и настройки устройства не изменялись.",
      recovery: "Выбран просмотр восстановления. Пакет должен соответствовать точной модели и версии заводской прошивки."
    };
    $("#selected-os-name").textContent = names[selectedOs] || names.dak;
    $("#selected-os-note").textContent = notes[selectedOs] || notes.dak;
    $("#final-gate-detail").textContent =
      "Нативный установщик и проверенный профиль устройства не подключены. Установка, разметка разделов и изменение загрузочных слотов отключены.";
    $("#install-button").disabled = !canWrite;
    $("#install-button").title = "Установка отключена до появления проверенного нативного установщика и подписанного образа.";
    $("#bootmanager-status").textContent = "BOOT MANAGER OFFLINE";
    hostReady();
  }

  function selectOs(os) {
    const choice = document.querySelector('.system-choice[data-os="' + os + '"]');
    if (!choice) return;
    document.querySelectorAll(".system-choice").forEach(item => {
      const active = item === choice;
      item.classList.toggle("selected", active);
      item.setAttribute("aria-pressed", String(active));
    });
    updateInstallGate();
  }

  document.querySelectorAll("[data-launch-os]").forEach(button => {
    button.addEventListener("click", () => {
      const os = button.dataset.launchOs;
      selectOs(os);
      if (os === "anthem") go("device");
      else go("systems");
    });
  });

  document.querySelectorAll(".system-choice").forEach(button => {
    button.addEventListener("click", () => selectOs(button.dataset.os));
  });

  function refreshProfile() {
    const profile = getProfile();
    const complete = Boolean(
      profile.manufacturer && profile.model && profile.codename && profile.soc && profile.firmware
    );
    const supported = complete ? findSupportedProfile(profile) : null;
    const chip = $("#compatibility-chip");

    if (!complete) {
      chip.textContent = "НЕ ПОЛНО";
      chip.classList.add("blocked");
      $("#compatibility-title").textContent = "Профиль не заполнен";
      $("#compatibility-detail").textContent = "Укажите производителя, точную модель, codename, SoC и заводскую прошивку.";
    } else if (!supported) {
      chip.textContent = "НЕТ СОВПАДЕНИЯ";
      chip.classList.add("blocked");
      $("#compatibility-title").textContent = "Порт не подтверждён";
      $("#compatibility-detail").textContent = "Точное устройство отсутствует в проверенном каталоге DAK ANTHEM.";
    } else {
      chip.textContent = "ПОРТ НАЙДЕН";
      chip.classList.remove("blocked");
      $("#compatibility-title").textContent = "Профиль найден";
      $("#compatibility-detail").textContent = "Совпадение найдено. Подпись образа, нативный мост и восстановление требуют отдельной проверки.";
    }

    targetCount.textContent = profileManifest.supportedDevices.length + " VERIFIED DEVICES";
    deviceStatus.textContent = complete ? "PROFILE ENTERED" : "NOT CONNECTED";
  }

  if (deviceForm) {
    deviceForm.addEventListener("submit", event => {
      event.preventDefault();
      refreshProfile();
      const profile = getProfile();
      const complete = Boolean(
        profile.manufacturer && profile.model && profile.codename && profile.soc && profile.firmware
      );
      if (!complete) {
        toast("Заполните точную модель, codename, SoC и заводскую прошивку.");
        return;
      }
      const supported = findSupportedProfile(profile);
      toast(supported
        ? "Порт найден. Продолжите проверку подписи и восстановления."
        : "Для этой модели нет проверенного порта. Установка остаётся отключённой.");
    });

    ["manufacturer", "model", "codename", "soc", "firmware"].forEach(id => {
      $("#" + id).addEventListener("input", refreshProfile);
    });
    $("#bootloader").addEventListener("change", refreshProfile);
  }

  const bridge = window.DAKAnthemInstallerHost;
  if (bridge && typeof bridge.getStatus === "function") {
    Promise.resolve().then(() => bridge.getStatus()).then(status => {
      const ready = status &&
        status.contract === "dak-anthem.installer-host.v1" &&
        Array.isArray(status.capabilities) &&
        status.capabilities.includes("device.read");
      hostLabel.textContent = ready ? "HOST CONNECTED · READ ONLY" : "HOST CONTRACT INVALID";
      installerStatus.textContent = ready ? "READ ONLY" : "UNVERIFIED";
    }).catch(() => {
      hostLabel.textContent = "HOST ERROR";
      installerStatus.textContent = "UNAVAILABLE";
    });
  } else {
    hostReady();
  }

  ["backup-check", "recovery-check", "power-check", "consent-check"].forEach(id => {
    const checkbox = $("#" + id);
    if (checkbox) checkbox.addEventListener("change", updateInstallGate);
  });

  async function loadPortManifest() {
    try {
      const response = await fetch("./supported-devices.v1.json", { cache: "no-store" });
      if (!response.ok) throw new Error("HTTP " + response.status);
      const data = await response.json();
      if (data.contract !== "dak-anthem.device-ports.v1" || !Array.isArray(data.supportedDevices)) {
        throw new Error("Unsupported device-port contract");
      }
      profileManifest = data;
    } catch (_) {
      profileManifest = { contract: "dak-anthem.device-ports.v1", version: 1, supportedDevices: [] };
      toast("Каталог устройств недоступен. Совместимость не подтверждена.");
    }

    targetCount.textContent = profileManifest.supportedDevices.length + " VERIFIED DEVICES";
    if (deviceForm) refreshProfile();
  }

  targetCount.textContent = profileManifest.supportedDevices.length + " VERIFIED DEVICES";
  updateInstallGate();
  loadPortManifest();

  document.querySelectorAll("a[target='_blank']").forEach(link => {
    link.rel = "noopener noreferrer";
  });
})();