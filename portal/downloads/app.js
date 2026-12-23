"use strict";

const OWNER = "Ivan-VHS";
const REPOSITORY = "DAK";
const RELEASES_URL = "https://api.github.com/repos/" + OWNER + "/" + REPOSITORY + "/releases?per_page=100";
const $ = (id) => document.getElementById(id);
const deviceSelect = $("device");
const archSelect = $("architecture");
let releases = [];

function setStatus(id, message, kind = "") {
  const node = $(id);
  node.textContent = message;
  node.className = "status" + (kind ? " " + kind : "");
}

function lockLink(id, message) {
  const node = $(id);
  node.textContent = message;
  node.href = "#";
  node.setAttribute("aria-disabled", "true");
  node.removeAttribute("download");
}

function allowLink(id, asset) {
  const node = $(id);
  node.textContent = "Download " + asset.name;
  node.href = asset.browser_download_url;
  node.target = "_self";
  node.rel = "noopener noreferrer";
  node.removeAttribute("aria-disabled");
  node.setAttribute("download", "");
}

function sidecarFor(asset, assets) {
  return assets.find((candidate) =>
    candidate.name === asset.name + ".sha256" ||
    candidate.name === asset.name + ".sha256sum"
  ) || assets.find((candidate) =>
    candidate.name === "SHA256SUMS" || candidate.name === "SHA256SUMS.txt"
  );
}

function hasPublishedChecksum(asset, assets) {
  const digest = typeof asset.digest === "string" && /^sha256:[a-f0-9]{64}$/i.test(asset.digest);
  return Boolean(digest || sidecarFor(asset, assets));
}

function latestAsset(predicate) {
  const candidates = [];
  for (const release of releases) {
    if (release.draft || !Array.isArray(release.assets)) continue;
    for (const asset of release.assets) {
      if (predicate(asset, release) && hasPublishedChecksum(asset, release.assets)) {
        candidates.push({ asset, release });
      }
    }
  }
  candidates.sort((left, right) =>
    String(right.release.published_at || right.release.created_at)
      .localeCompare(String(left.release.published_at || left.release.created_at))
  );
  return candidates[0] || null;
}

function showChecksum(id, asset, release) {
  const node = $(id);
  const sidecar = sidecarFor(asset, release.assets);
  if (sidecar && (sidecar.name === asset.name + ".sha256" ||
                  sidecar.name === asset.name + ".sha256sum")) {
    allowLink(id, sidecar);
    return;
  }
  const digest = String(asset.digest || "");
  node.textContent = digest ? "SHA-256 " + digest.slice(7, 19) + "…" : "Checksum in release";
  node.href = release.html_url;
  node.target = "_blank";
  node.rel = "noopener noreferrer";
  node.removeAttribute("aria-disabled");
  node.title = digest || "Open the release and its SHA256SUMS file.";
}

function currentProfile() {
  return { device: deviceSelect.value, architecture: archSelect.value };
}

function renderDownloads() {
  const profile = currentProfile();
  lockLink("dak-download", "Not available for this device");
  lockLink("dak-checksum", "SHA-256");
  lockLink("apk-download", "Not available for this device");
  lockLink("apk-checksum", "SHA-256");
  setStatus("dak-status", "Only published x86_64 images with a checksum are eligible.");
  setStatus("apk-status", "Only signed DAK ANTHEM release APK files are eligible.");

  if (profile.device === "desktop" && profile.architecture === "x86_64") {
    const found = latestAsset((asset) => {
      const name = String(asset.name || "").toLowerCase();
      return name.endsWith(".iso") || name.endsWith(".iso.zst");
    });
    if (found) {
      allowLink("dak-download", found.asset);
      showChecksum("dak-checksum", found.asset, found.release);
      const legacy = found.release.tag_name === "duckos-4gib-2026-11-25";
      setStatus("dak-status",
        (legacy ? "Earlier experimental preview" : "Published image") +
        " · " + found.release.tag_name +
        " · x86_64 BIOS/UEFI. Read release notes; not a complete production OS.",
        "warn");
    } else {
      setStatus("dak-status", "No checksum-backed DAK ISO is currently published.", "error");
    }
  } else if (profile.device === "desktop") {
    setStatus("dak-status", "DAK native image is currently x86_64 only; select x86_64 to see that release.", "warn");
  } else {
    setStatus("dak-status", "DAK ISO is a PC boot image and is not offered to phones or tablets.", "warn");
  }

  if (profile.device === "android" &&
      (profile.architecture === "arm64" || profile.architecture === "x86_64")) {
    const found = latestAsset((asset, release) =>
      String(asset.name || "").toLowerCase().endsWith(".apk") &&
      String(release.tag_name || "").startsWith("dak-anthem-v"));
    if (found) {
      allowLink("apk-download", found.asset);
      showChecksum("apk-checksum", found.asset, found.release);
      setStatus("apk-status",
        "Published signed-release workflow tag " + found.release.tag_name +
        " · companion app only, not an OS image.", "good");
    } else {
      setStatus("apk-status",
        "No signed DAK ANTHEM APK with a published checksum is available yet. CI debug APKs are not public releases.",
        "warn");
    }
  } else if (profile.device === "android") {
    setStatus("apk-status",
      "Choose ARM64 or x86_64 only when you know your device ABI. 32-bit and unknown Android targets are not qualified.",
      "warn");
  } else if (profile.device === "ios") {
    setStatus("apk-status",
      "Android APK is not compatible with iPhone/iPad. Use the DAK ANTHEM PWA; no iOS OS replacement or IPA is published.",
      "warn");
  } else {
    setStatus("apk-status", "The native companion is an Android package, not a desktop application.", "warn");
  }
}

function detectProfile() {
  const ua = navigator.userAgent || "";
  const platform = (navigator.userAgentData && navigator.userAgentData.platform) ||
    navigator.platform || "";
  const hint = (platform + " " + ua).toLowerCase();
  const ipad = /macintosh/.test(hint) && Number(navigator.maxTouchPoints || 0) > 1;

  if (/iphone|ipad|ipod/.test(hint) || ipad) {
    deviceSelect.value = "ios";
    archSelect.value = "arm64";
  } else if (/android/.test(hint)) {
    deviceSelect.value = "android";
    archSelect.value = "unknown";
  } else {
    deviceSelect.value = "desktop";
    archSelect.value = /arm64|aarch64/.test(hint) ? "arm64" :
      (/x86_64|win64|x64|amd64/.test(hint) ? "x86_64" : "unknown");
  }
  $("detected").textContent = "Detected: " + deviceSelect.value + " · confirm architecture";
}

function renderReleaseHistory() {
  const container = $("releases");
  const list = releases.filter((release) => !release.draft).slice(0, 8);
  container.replaceChildren();
  if (!list.length) {
    container.textContent = "No public releases were returned by GitHub.";
    return;
  }

  for (const release of list) {
    const row = document.createElement("a");
    row.className = "release";
    row.href = release.html_url;
    row.target = "_blank";
    row.rel = "noopener noreferrer";
    const left = document.createElement("span");
    const title = document.createElement("strong");
    title.textContent = release.name || release.tag_name;
    const meta = document.createElement("small");
    const count = Array.isArray(release.assets) ? release.assets.length : 0;
    meta.textContent = release.tag_name + " · " + count + " attached asset(s) · " +
      (release.published_at || release.created_at || "date unavailable");
    left.append(title, meta);
    const right = document.createElement("span");
    right.className = "tag";
    right.textContent = count ? "ASSETS" : "SOURCE ONLY";
    row.append(left, right);
    container.append(row);
  }
}

async function loadReleases() {
  $("catalog-state").textContent = "Reading published GitHub releases…";
  try {
    const response = await fetch(RELEASES_URL, {
      headers: { Accept: "application/vnd.github+json" },
      cache: "no-store"
    });
    if (!response.ok) throw new Error("GitHub returned HTTP " + response.status);
    const value = await response.json();
    if (!Array.isArray(value)) throw new Error("Invalid release response");
    releases = value;
    renderReleaseHistory();
    $("catalog-state").textContent = releases.length + " public release record(s)";
    renderDownloads();
  } catch (error) {
    $("catalog-state").textContent = "Release lookup unavailable";
    setStatus("dak-status", "Could not verify published release metadata: " + error.message, "error");
    setStatus("apk-status", "Could not verify published release metadata. No binary is offered without a fresh lookup.", "error");
    lockLink("dak-download", "Release lookup unavailable");
    lockLink("apk-download", "Release lookup unavailable");
    $("releases").textContent = "GitHub release metadata could not be loaded. Try the repository Releases page directly.";
  }
}

deviceSelect.addEventListener("change", renderDownloads);
archSelect.addEventListener("change", renderDownloads);
detectProfile();
loadReleases();
