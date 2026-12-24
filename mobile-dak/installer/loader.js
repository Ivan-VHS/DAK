"use strict";

const CATALOG_URL = "../../mobile-os/contracts/device-delivery-targets.v1.json";
const MAX_BROWSER_VERIFY_BYTES = 128 * 1024 * 1024;
const targetList = document.getElementById("target-list");
const releaseState = document.getElementById("release-state");
const fileInput = document.getElementById("artifact-file");
const verifyButton = document.getElementById("verify-file");
const verifyResult = document.getElementById("verify-result");
const expectedDigestNode = document.getElementById("expected-digest");

let expectedArtifact = null;
let selectedFile = null;

function element(tagName, className, text) {
  const node = document.createElement(tagName);
  if (className) node.className = className;
  if (text !== undefined) node.textContent = text;
  return node;
}

function safeGithubUrl(value) {
  try {
    const url = new URL(value);
    return url.protocol === "https:" &&
      (url.hostname === "github.com" || url.hostname === "api.github.com")
      ? url.href : null;
  } catch (_error) {
    return null;
  }
}

function statusLabel(profile) {
  const labels = {
    available: "PWA доступна",
    experimental: "Экспериментальный образ",
    "release-pending": "APK ещё не опубликован",
    unsupported: "Не поддерживается"
  };
  return labels[profile.support] || "Статус неизвестен";
}

function addAction(card, label, url, secondary) {
  const safeUrl = safeGithubUrl(url);
  if (!safeUrl) return;
  const link = element("a", secondary ? "action-link secondary" : "action-link", label);
  link.href = safeUrl;
  link.target = "_blank";
  link.rel = "noopener noreferrer";
  card.querySelector(".actions").append(link);
}

function addLocalAction(card, label, url) {
  const link = element("a", "action-link", label);
  link.href = url;
  card.querySelector(".actions").append(link);
}

function makeCard(product, profile) {
  const card = element("article", "target-card");
  card.append(element("span", "tag " + (
    profile.support === "available" ? "available" :
    profile.support === "experimental" ? "experimental" :
    profile.support === "unsupported" ? "unsupported" : "pending"
  ), statusLabel(profile)));
  card.append(element("p", "eyebrow", product.name));
  card.append(element("h3", "", profile.name));
  const details = profile.limitations || [];
  details.forEach(function (item) {
    card.append(element("p", "", item));
  });
  card.append(element("div", "actions"));
  return card;
}

async function fetchReleases(url) {
  const response = await fetch(url, {
    headers: { "Accept": "application/vnd.github+json" },
    cache: "no-store"
  });
  if (!response.ok) throw new Error("GitHub Releases вернул HTTP " + response.status);
  const releases = await response.json();
  if (!Array.isArray(releases)) throw new Error("GitHub Releases вернул неожиданный формат");
  return releases;
}

function findReleaseAsset(releases, profile) {
  const matcher = new RegExp(profile.release_asset_pattern);
  for (const release of releases) {
    if (release.draft || release.prerelease) continue;
    const asset = (release.assets || []).find(function (item) {
      return matcher.test(item.name);
    });
    if (!asset) continue;
    const checksumConfig = profile.checksum || {};
    const checksumName = checksumConfig.mode === "sidecar"
      ? asset.name + (checksumConfig.suffix || "")
      : checksumConfig.asset;
    const checksum = (release.assets || []).find(function (item) {
      return item.name === checksumName;
    });
    return { release: release, asset: asset, checksum: checksum || null };
  }
  return null;
}

function showExpectedDigest(asset) {
  const digest = typeof asset.digest === "string" && asset.digest.startsWith("sha256:")
    ? asset.digest.slice(7).toLowerCase() : null;
  if (!digest || !/^[a-f0-9]{64}$/.test(digest)) {
    expectedArtifact = null;
    expectedDigestNode.textContent = "GitHub не предоставил SHA-256 в метаданных этого файла. Для проверки используйте Python CLI с release checksum.";
    return;
  }
  expectedArtifact = { name: asset.name, digest: digest };
  expectedDigestNode.textContent = "GitHub SHA-256 · " + asset.name + ": " + digest;
  verifyButton.disabled = !selectedFile;
}

function renderUnavailable(card, message) {
  card.append(element("p", "", message));
}

function renderImageProfile(card, match) {
  if (!match) {
    renderUnavailable(card, "Совместимый образ с контрольной суммой не найден среди опубликованных стабильных релизов.");
    return;
  }
  const releaseUrl = safeGithubUrl(match.release.html_url);
  const assetUrl = safeGithubUrl(match.asset.browser_download_url);
  const checksumUrl = safeGithubUrl(match.checksum.browser_download_url);
  if (releaseUrl) addAction(card, "Релиз " + match.release.tag_name, releaseUrl, true);
  if (assetUrl) addAction(card, "Скачать образ .zst", assetUrl, false);
  if (checksumUrl) addAction(card, "Файл SHA-256", checksumUrl, true);
  card.append(element("p", "", "Дата релиза: " +
    (match.release.published_at ? match.release.published_at.slice(0, 10) : "не указана") +
    ". Файл: " + match.asset.name + "."));
  showExpectedDigest(match.asset);
}

function renderPwaProfile(card, profile) {
  addLocalAction(card, "Открыть DAK ANTHEM", profile.entry_url);
  card.append(element("p", "", "Добавьте веб-приложение на главный экран средствами браузера. На iPhone это не замена iOS и не вторая загружаемая ОС."));
}

function renderAndroidProfile(card, profile, releases) {
  const match = findReleaseAsset(releases, profile);
  if (!match || !match.checksum) {
    renderUnavailable(card, "Подписанный APK пока не опубликован в GitHub Releases. Не подменяем его debug-сборкой из CI.");
    addAction(card, "Открыть workflow релиза", profile.build_workflow_url, true);
    addAction(card, "Посмотреть релизы", "https://github.com/Ivan-VHS/DAK/releases", true);
    return;
  }
  const url = safeGithubUrl(match.asset.browser_download_url);
  if (url) addAction(card, "Скачать Android APK", url, false);
  showExpectedDigest(match.asset);
}

function renderUnsupported(card) {
  renderUnavailable(card, "Нативная прошивка телефона сейчас не поддерживается. Нужны точная модель, устройство-зависимые ядро/драйверы, recovery и проверенная цепочка загрузки.");
  addAction(card, "План портирования", "https://github.com/Ivan-VHS/DAK/tree/main/mobile-os", true);
}

async function initialize() {
  try {
    const response = await fetch(CATALOG_URL, { cache: "no-store" });
    if (!response.ok) throw new Error("Каталог вернул HTTP " + response.status);
    const catalog = await response.json();
    const releases = await fetchReleases(catalog.releases_api_url);
    targetList.replaceChildren();
    for (const product of catalog.products) {
      for (const profile of product.profiles) {
        const card = makeCard(product, profile);
        if (profile.delivery === "image-download") {
          renderImageProfile(card, findReleaseAsset(releases, profile));
        } else if (profile.delivery === "pwa") {
          renderPwaProfile(card, profile);
        } else if (profile.delivery === "android-apk") {
          renderAndroidProfile(card, profile, releases);
        } else {
          renderUnsupported(card);
        }
        targetList.append(card);
      }
    }
    releaseState.textContent = "Каталог обновлён · " + releases.length + " релизов проверено";
  } catch (error) {
    releaseState.textContent = "Не удалось обновить релизы";
    targetList.replaceChildren(element("article", "target-card", String(error.message || error)));
  }
}

fileInput.addEventListener("change", function () {
  selectedFile = fileInput.files && fileInput.files[0] ? fileInput.files[0] : null;
  verifyButton.disabled = !selectedFile || !expectedArtifact;
  verifyResult.className = "verify-result";
  verifyResult.textContent = selectedFile
    ? "Выбран файл: " + selectedFile.name + " (" + selectedFile.size.toLocaleString("ru-RU") + " байт)."
    : "Файл ещё не выбран.";
});

verifyButton.addEventListener("click", async function () {
  if (!selectedFile || !expectedArtifact) return;
  if (selectedFile.name !== expectedArtifact.name) {
    verifyResult.className = "verify-result fail";
    verifyResult.textContent = "Имя файла не совпадает с ожидаемым релизным артефактом.";
    return;
  }
  if (selectedFile.size > MAX_BROWSER_VERIFY_BYTES) {
    verifyResult.className = "verify-result fail";
    verifyResult.textContent = "Файл больше 128 МиБ. Для потоковой проверки используйте tools/dak_device_loader.py.";
    return;
  }
  verifyButton.disabled = true;
  verifyResult.className = "verify-result";
  verifyResult.textContent = "Вычисляем SHA-256…";
  try {
    const bytes = await selectedFile.arrayBuffer();
    const digestBytes = await crypto.subtle.digest("SHA-256", bytes);
    const actual = Array.from(new Uint8Array(digestBytes)).map(function (value) {
      return value.toString(16).padStart(2, "0");
    }).join("");
    const good = actual === expectedArtifact.digest;
    verifyResult.className = "verify-result " + (good ? "ok" : "fail");
    verifyResult.textContent = good
      ? "SHA-256 совпадает с дайджестом GitHub Releases."
      : "SHA-256 НЕ совпадает. Не используйте этот файл.";
  } catch (error) {
    verifyResult.className = "verify-result fail";
    verifyResult.textContent = "Не удалось проверить файл: " + (error.message || error);
  } finally {
    verifyButton.disabled = false;
  }
});

initialize();
