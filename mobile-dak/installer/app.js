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

  // The browser preview intentionally has no path to destructive device operations.
  // A future native host must introduce a separately reviewed, signed capability contract.
  const canWrite = false;

  let profileManifest = { contract: "dak-anthem.device-ports.v1", version: 1, supportedDevices: [] };
  let toastTimer = 0;
  let selectedOs = "dak";

  function toast(message) {
    toastNode.textContent = message;
    toastNode.classList.add("show");
    window.clearTimeout(toastTimer);
    toastTimer = window.setTimeout(() => toastNode.classList.remove("show"), 3600);
  }

  function go(page) {
    if (!pages.some(item => item.dataset.pageView === page)) return;
    pages.forEach(item => item.classList.toggle("active", item.dataset.pageView === page));
    navLinks.forEach(item => item.classList.toggle("active", item.dataset.page === page));
    window.scrollTo({ top: 0, behavior: "smooth" });
  }

  navLinks.forEach(button => button.addEventListener("click", () => go(button.dataset.page)));
  document.querySelectorAll("[data-go]").forEach(button => button.addEventListener("click", () => go(button.dataset.go)));

  function hostReady() {
    const host = window.DAKAnthemInstallerHost;
    const valid = !!host && typeof host.getStatus === "function";
    hostLabel.textContent = valid ? "HOST DETECTED · UNVERIFIED" : "NATIVE HOST OFFLINE";
    installerStatus.textContent = valid ? "HOST DETECTED" : "NOT AVAILABLE";
    return valid;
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

  function refreshProfile() {
    const profile = getProfile();
    const complete = Boolean(
      profile.manufacturer && profile.model && profile.codename && profile.soc && profile.firmware
    );
    const supported = complete ? findSupportedProfile(profile) : null;
    const chip = $("#compatibility-chip");

    if (!complete) {
      chip.textContent = "INCOMPLETE";
      chip.classList.add("blocked");
      $("#compatibility-title").textContent = "Profile incomplete";
      $("#compatibility-detail").textContent =
        "Enter manufacturer, exact model, codename, SoC and vendor firmware baseline.";
    } else if (!supported) {
      chip.textContent = "NO MATCH";
      chip.classList.add("blocked");
      $("#compatibility-title").textContent = "No qualified device port";
      $("#compatibility-detail").textContent =
        "The exact device identity is not present in the verified DAK ANTHEM port catalogue.";
    } else {
      chip.textContent = "PORT FOUND";
      chip.classList.remove("blocked");
      $("#compatibility-title").textContent = "Device port found";
      $("#compatibility-detail").textContent =
        "A matching profile exists. Native bridge, image signature, backup and recovery checks are still required.";
    }

    targetCount.textContent = profileManifest.supportedDevices.length + " QUALIFIED";
    deviceStatus.textContent = complete ? "PROFILE ENTERED" : "NOT CONNECTED";
    updateInstallGate();
  }

  function updateInstallGate() {
    const selected = document.querySelector(".system-choice.selected");
    selectedOs = selected ? selected.dataset.os : selectedOs;

    const names = {
      dak: "DAK",
      anthem: "DAK ANTHEM",
      android: "ANDROID",
      recovery: "RECOVERY"
    };
    const notes = {
      dak: "DAK desktop setup is selected for review. The host-side media builder and signed PC image are not connected.",
      anthem: "DAK ANTHEM mobile setup is selected. An exact device port, signed image and verified recovery path are required.",
      android: "Keep the Android system already installed on this phone. No boot order or system setting has changed.",
      recovery: "Recovery is a review option only. The correct rescue package must be verified for the exact phone."
    };

    $("#selected-os-name").textContent = names[selectedOs] || names.dak;
    $("#selected-os-note").textContent = notes[selectedOs] || notes.dak;
    $("#final-gate-detail").textContent =
      "The interface is not connected to a qualified device port or signed native installer. Installation, partitioning and boot-slot changes remain disabled.";

    $("#install-button").disabled = !canWrite;
    $("#install-button").title = canWrite
      ? "A separately verified native installation flow is available."
      : "Install is disabled until signed images, qualified device support and a reviewed native host are available.";
    $("#bootmanager-status").textContent = "BOOT MANAGER OFFLINE";
    hostReady();
  }

  deviceForm.addEventListener("submit", event => {
    event.preventDefault();
    refreshProfile();

    const profile = getProfile();
    const complete = Boolean(
      profile.manufacturer && profile.model && profile.codename && profile.soc && profile.firmware
    );
    if (!complete) {
      toast("Add the exact model, codename, SoC and firmware before checking the profile.");
      return;
    }

    const supported = findSupportedProfile(profile);
    toast(
      supported
        ? "A matching device port exists. Continue with signature and recovery review."
        : "No verified port for this exact device. Install remains blocked."
    );
  });

  document.querySelectorAll(".system-choice").forEach(button => {
    button.addEventListener("click", () => {
      selectedOs = button.dataset.os;
      document.querySelectorAll(".system-choice").forEach(item => {
        const active = item === button;
        item.classList.toggle("selected", active);
        item.setAttribute("aria-pressed", String(active));
      });
      updateInstallGate();
    });
  });

  ["backup-check", "recovery-check", "power-check", "consent-check"].forEach(id =>
    $("#" + id).addEventListener("change", updateInstallGate)
  );
  ["manufacturer", "model", "codename", "soc", "firmware"].forEach(id =>
    $("#" + id).addEventListener("input", refreshProfile)
  );
  $("#bootloader").addEventListener("change", refreshProfile);

  const bridge = window.DAKAnthemInstallerHost;
  if (bridge && typeof bridge.getStatus === "function") {
    Promise.resolve()
      .then(() => bridge.getStatus())
      .then(status => {
        const ready = status &&
          status.contract === "dak-anthem.installer-host.v1" &&
          Array.isArray(status.capabilities) &&
          status.capabilities.includes("device.read");

        hostLabel.textContent = ready ? "HOST CONNECTED · READ ONLY" : "HOST CONTRACT INVALID";
        installerStatus.textContent = ready ? "READ-ONLY" : "UNVERIFIED";
      })
      .catch(() => {
        hostLabel.textContent = "HOST ERROR";
        installerStatus.textContent = "UNAVAILABLE";
      });
  } else {
    hostReady();
  }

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
      toast("Device-port catalogue unavailable. Compatibility remains unverified.");
    }

    targetCount.textContent = profileManifest.supportedDevices.length + " QUALIFIED";
    refreshProfile();
  }

  targetCount.textContent = profileManifest.supportedDevices.length + " QUALIFIED";
  updateInstallGate();
  loadPortManifest();

  document.querySelectorAll("a[target='_blank']").forEach(link => {
    link.rel = "noopener noreferrer";
  });
})();