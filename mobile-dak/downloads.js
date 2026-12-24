"use strict";
(() => {
  const API = "https://api.github.com/repos/Ivan-VHS/DAK/releases?per_page=50";
  const state = document.querySelector("#release-state");
  const list = document.querySelector("#downloads");
  const error = document.querySelector("#release-error");
  const androidStatus = document.querySelector("#android-status");
  const androidLink = document.querySelector("#android-link");
  const maxAssetBytes = 8 * 1024 * 1024 * 1024;

  function node(tag, className, value) {
    const item = document.createElement(tag);
    if (className) item.className = className;
    if (value !== undefined) item.textContent = String(value);
    return item;
  }

  function safeAssetUrl(value) {
    try {
      const url = new URL(value);
      return url.protocol === "https:" &&
        ["github.com", "objects.githubusercontent.com", "release-assets.githubusercontent.com"].includes(url.hostname)
        ? url.href : null;
    } catch {
      return null;
    }
  }

  function digestLabel(asset) {
    return typeof asset.digest === "string" && /^sha256:[a-f0-9]{64}$/i.test(asset.digest)
      ? asset.digest : "SHA-256 от издателя не предоставлен";
  }

  function formatSize(bytes) {
    if (!Number.isFinite(bytes) || bytes < 0) return "размер не указан";
    const units = ["B", "KiB", "MiB", "GiB"];
    let value = bytes, index = 0;
    while (value >= 1024 && index < units.length - 1) {
      value /= 1024;
      index += 1;
    }
    return value.toFixed(index ? 1 : 0) + " " + units[index];
  }

  function findNewestAsset(releases, prefixes, pattern, includePrerelease) {
    const matcher = new RegExp(pattern, "i");
    const candidates = [];
    for (const release of releases) {
      if (!release || release.draft || !prefixes.some(prefix => String(release.tag_name || "").startsWith(prefix))) continue;
      if (release.prerelease && !includePrerelease) continue;
      for (const asset of Array.isArray(release.assets) ? release.assets : []) {
        if (!asset || typeof asset.name !== "string" || !matcher.test(asset.name)) continue;
        if (!Number.isSafeInteger(asset.size) || asset.size <= 0 || asset.size > maxAssetBytes) continue;
        if (!safeAssetUrl(asset.browser_download_url)) continue;
        candidates.push({ release, asset });
      }
    }
    candidates.sort((left, right) =>
      String(right.release.published_at || "").localeCompare(String(left.release.published_at || ""))
    );
    return candidates[0] || null;
  }

  function addAssetCard(title, label, description, candidate, kind) {
    const article = node("article", "card");
    article.append(node("div", "eyebrow", kind));
    article.append(node("h2", "", title));
    article.append(node("div", "status", label));
    article.append(node("p", "", description));
    if (candidate) {
      const release = candidate.release;
      const asset = candidate.asset;
      const details = node("div", "meta");
      details.append(node("div", "", "Release: " + release.tag_name));
      details.append(node("div", "", "Asset: " + asset.name + " · " + formatSize(asset.size)));
      details.append(node("div", "digest", digestLabel(asset)));
      article.append(details);
      const url = safeAssetUrl(asset.browser_download_url);
      if (url) {
        const link = node("a", "action", "СКАЧАТЬ ФАЙЛ ↗");
        link.href = url;
        link.rel = "noopener noreferrer";
        link.target = "_blank";
        article.append(link);
      } else {
        article.append(node("div", "status off", "URL ЗАГРУЗКИ ОТКЛОНЁН"));
      }
    } else {
      article.append(node("div", "status warn", "АРТЕФАКТ НЕ ОПУБЛИКОВАН"));
    }
    list.append(article);
  }

  async function start() {
    try {
      const response = await fetch(API, {
        headers: { Accept: "application/vnd.github+json" },
        cache: "no-store"
      });
      if (!response.ok) throw new Error("GitHub API: HTTP " + response.status);
      const releases = await response.json();
      if (!Array.isArray(releases)) throw new Error("GitHub вернул некорректный каталог релизов");

      const desktop = findNewestAsset(releases, ["dak-desktop-", "dak-", "duckos-"], "x86_64\\.iso\\.zst$", false);
      addAssetCard(
        "DAK · PC x86-64",
        desktop ? "BOOT PREVIEW AVAILABLE" : "NO COMPATIBLE IMAGE",
        "Экспериментальный BIOS/UEFI boot-preview для x86-64. Не является универсальным установщиком или готовой desktop OS.",
        desktop,
        "DESKTOP / X86-64"
      );

      const android = findNewestAsset(releases, ["dak-anthem-v"], "\\.apk$", false);
      if (android) {
        androidStatus.textContent = "SIGNED RELEASE ASSET PUBLISHED";
        androidStatus.className = "status";
        androidLink.textContent = "СКАЧАТЬ APK ↗";
        androidLink.href = safeAssetUrl(android.asset.browser_download_url);
        androidLink.target = "_blank";
        androidLink.rel = "noopener noreferrer";
        androidLink.classList.remove("disabled");
        androidLink.removeAttribute("aria-disabled");
        const details = document.createElement("div");
        details.className = "meta";
        details.append(node("div", "", "Release: " + android.release.tag_name));
        details.append(node("div", "", "Asset: " + android.asset.name + " · " + formatSize(android.asset.size)));
        details.append(node("div", "digest", digestLabel(android.asset)));
        androidStatus.after(details);
      } else {
        androidStatus.textContent = "ПОДПИСАННЫЙ APK ПОКА НЕ ОПУБЛИКОВАН";
        androidStatus.className = "status warn";
      }
      state.textContent = "GitHub releases checked · " + releases.length + " entries · " + new Date().toLocaleString();
    } catch (problem) {
      state.textContent = "НЕ УДАЛОСЬ ПОЛУЧИТЬ АКТУАЛЬНЫЙ КАТАЛОГ";
      error.textContent = (problem instanceof Error ? problem.message : "Unknown error") +
        ". Ссылки на прошивки не создаются автоматически.";
      addAssetCard(
        "DAK · PC x86-64",
        "CATALOGUE UNAVAILABLE",
        "Открой страницу релизов GitHub для просмотра опубликованных файлов.",
        null,
        "DESKTOP / X86-64"
      );
    }
  }

  start();
})();
