import { spawn } from "node:child_process";
import { mkdir, writeFile } from "node:fs/promises";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { chromium } from "playwright";

const scriptDirectory = path.dirname(fileURLToPath(import.meta.url));
const repositoryRoot = path.resolve(scriptDirectory, "../..");
const atlasDirectory = path.join(repositoryRoot, "docs", "screenshot-atlas");
const captureDirectory = path.join(atlasDirectory, "captures");
const port = Number(process.env.SCREENSHOT_ATLAS_PORT || 4173);
const baseUrl = process.env.SCREENSHOT_ATLAS_BASE_URL || ("http://127.0.0.1:" + port);
const python = process.env.PYTHON || (process.platform === "win32" ? "py" : "python3");
const PIXEL_MULTIPLIER = 10;
const DEVICE_SCALE_FACTOR = Math.sqrt(PIXEL_MULTIPLIER);
const pythonArgs = process.platform === "win32" && python === "py"
  ? ["-3", "-m", "http.server", String(port), "--bind", "127.0.0.1"]
  : ["-m", "http.server", String(port), "--bind", "127.0.0.1"];

async function waitForServer(url, child) {
  const deadline = Date.now() + 20000;
  let lastError = null;
  while (Date.now() < deadline) {
    if (child && child.exitCode !== null) {
      throw new Error("Static server exited early with code " + child.exitCode);
    }
    try {
      const response = await fetch(url);
      if (response.ok) return;
    } catch (error) {
      lastError = error;
    }
    await new Promise(resolve => setTimeout(resolve, 250));
  }
  throw new Error("Static server did not become ready: " + (lastError || url));
}

async function waitForReady(page, selector, readinessExpression) {
  await page.locator(selector).waitFor({ state: "visible", timeout: 20000 });
  await page.waitForFunction(readinessExpression, null, { timeout: 25000 });
  await page.evaluate(async () => {
    if (document.fonts && document.fonts.ready) {
      await Promise.race([
        document.fonts.ready,
        new Promise(resolve => setTimeout(resolve, 5000))
      ]);
    }
  });
  await page.waitForTimeout(400);
}

const surfaces = [
  {
    id: "mora-desktop",
    name: "Mora Desktop",
    path: "/desktop/",
    file: "mora-desktop.png",
    viewport: { width: 1600, height: 1000 },
    deviceScaleFactor: DEVICE_SCALE_FACTOR,
    selector: "#shell",
    ready: "() => { const node = document.querySelector('#shell .workspace'); return !!node && node.textContent.trim().length > 120; }"
  },
  {
    id: "anthem-mobile",
    name: "DAK ANTHEM",
    path: "/mobile-dak/",
    file: "anthem-mobile.png",
    viewport: { width: 430, height: 932 },
    deviceScaleFactor: DEVICE_SCALE_FACTOR,
    isMobile: true,
    hasTouch: true,
    selector: ".device",
    ready: "() => { const node = document.querySelector('.device #home'); return !!node && node.textContent.trim().length > 80; }"
  },
  {
    id: "control-center",
    name: "Mora Control Center",
    path: "/control-center/",
    file: "control-center.png",
    viewport: { width: 1600, height: 1000 },
    deviceScaleFactor: DEVICE_SCALE_FACTOR,
    selector: ".app-frame",
    ready: "() => { const node = document.querySelector('#screen'); return !!node && !node.querySelector('.loading-state') && node.textContent.trim().length > 100; }"
  }
];

async function captureSurface(browser, surface) {
  const page = await browser.newPage({
    viewport: surface.viewport,
    deviceScaleFactor: surface.deviceScaleFactor,
    isMobile: Boolean(surface.isMobile),
    hasTouch: Boolean(surface.hasTouch),
    colorScheme: "dark",
    reducedMotion: "reduce"
  });
  const pageErrors = [];
  page.on("pageerror", error => pageErrors.push(error.message));
  page.on("console", message => {
    if (message.type() === "error") pageErrors.push(message.text());
  });

  try {
    const response = await page.goto(baseUrl + surface.path, {
      waitUntil: "domcontentloaded",
      timeout: 30000
    });
    if (!response || !response.ok()) {
      throw new Error(surface.name + " returned HTTP " + (response ? response.status() : "no response"));
    }
    await waitForReady(page, surface.selector, surface.ready);
    await page.waitForTimeout(300);
    if (pageErrors.length > 0) {
      throw new Error(surface.name + " has browser runtime errors:\n- " + pageErrors.join("\n- "));
    }
    const layoutMetrics = await page.evaluate(() => {
      const root = document.documentElement;
      const surfaceNode = document.querySelector("#shell") ||
        document.querySelector(".device") ||
        document.querySelector(".app-frame");
      const bounds = surfaceNode ? surfaceNode.getBoundingClientRect() : null;
      const horizontalOverflow = Math.max(0, root.scrollWidth - window.innerWidth);
      return {
        viewport: { width: window.innerWidth, height: window.innerHeight },
        document: { width: root.scrollWidth, height: root.scrollHeight },
        horizontalOverflow,
        surface: bounds ? {
          x: Math.round(bounds.x * 100) / 100,
          y: Math.round(bounds.y * 100) / 100,
          width: Math.round(bounds.width * 100) / 100,
          height: Math.round(bounds.height * 100) / 100,
          aspectRatio: Math.round((bounds.width / Math.max(1, bounds.height)) * 10000) / 10000
        } : null
      };
    });
    if (layoutMetrics.horizontalOverflow > 2) {
      throw new Error(surface.name + " has " + layoutMetrics.horizontalOverflow +
        " CSS pixels of horizontal overflow at " + surface.viewport.width + "px.");
    }
    const outputPath = path.join(captureDirectory, surface.file);
    await page.screenshot({
      path: outputPath,
      type: "png",
      fullPage: false,
      animations: "disabled",
      caret: "hide",
      scale: "device"
    });
    return {
      id: surface.id,
      name: surface.name,
      file: surface.file,
      path: "captures/" + surface.file,
      source: surface.path,
      viewport: surface.viewport,
      deviceScaleFactor: surface.deviceScaleFactor,
      pixelMultiplier: PIXEL_MULTIPLIER,
      expectedImagePixels: {
        width: Math.round(surface.viewport.width * surface.deviceScaleFactor),
        height: Math.round(surface.viewport.height * surface.deviceScaleFactor)
      },
      layoutMetrics,
      status: "captured",
      runtimeErrors: pageErrors
    };
  } finally {
    await page.close();
  }
}

async function main() {
  await mkdir(captureDirectory, { recursive: true });
  let server = null;
  let browser = null;
  try {
    if (!process.env.SCREENSHOT_ATLAS_BASE_URL) {
      server = spawn(python, pythonArgs, {
        cwd: repositoryRoot,
        stdio: ["ignore", "ignore", "pipe"],
        windowsHide: true
      });
      let serverErrors = "";
      server.stderr.on("data", chunk => { serverErrors += chunk.toString(); });
      await waitForServer(baseUrl, server).catch(error => {
        throw new Error(error.message + "\n" + serverErrors);
      });
    }

    browser = await chromium.launch({ headless: true });
    const capturedAt = new Date().toISOString();
    const screenshots = [];
    for (const surface of surfaces) {
      const shot = await captureSurface(browser, surface);
      shot.capturedAt = capturedAt;
      screenshots.push(shot);
      process.stdout.write("Captured " + shot.name + ": " +
        shot.viewport.width + "x" + shot.viewport.height + " @" +
        shot.deviceScaleFactor + "x\n");
    }

    const manifest = {
      schemaVersion: 1,
      status: "complete",
      capturedAt: capturedAt,
      commit: process.env.DAK_PREVIEW_SHA || process.env.GITHUB_SHA || "local",
      ref: process.env.DAK_PREVIEW_REF || process.env.GITHUB_REF || "local",
      event: process.env.DAK_PREVIEW_EVENT || process.env.GITHUB_EVENT_NAME || "local",
      runUrl: process.env.DAK_PREVIEW_RUN_URL || null,
      browser: "Chromium " + browser.version(),
      pixelMultiplier: PIXEL_MULTIPLIER,
      deviceScaleFactor: DEVICE_SCALE_FACTOR,
      captureSource: process.env.SCREENSHOT_ATLAS_BASE_URL
        ? "configured-running-host"
        : "local-static-server-from-current-checkout",
      screenshots: screenshots,
      note: "These are real browser-window captures of host-side web shells. They do not prove a DAK kernel session or native Windows application launch."
    };
    const escapeHtml = value => String(value).replace(/[&<>"']/g, character => ({
      "&": "&amp;", "<": "&lt;", ">": "&gt;", "\"": "&quot;", "'": "&#39;"
    })[character]);
    const cards = screenshots.map(shot => (
      "<article class=\"shot\"><a href=\"./" + escapeHtml(shot.path) +
      "\"><img loading=\"lazy\" src=\"./" + escapeHtml(shot.path) +
      "\" alt=\"" + escapeHtml(shot.name) + "\"></a><div><strong>" +
      escapeHtml(shot.name) + "</strong><span>" +
      shot.viewport.width + " × " + shot.viewport.height + " CSS px · " +
      escapeHtml(shot.status.toUpperCase()) + "</span></div></article>"
    )).join("\\n");
    const previewHtml = `<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="dark">
<title>DAK Preview · ${escapeHtml(manifest.commit.slice(0, 12))}</title>
<style>
:root{color-scheme:dark;--black:#050505;--white:#f7f7f3;--yellow:#ffe600}
*{box-sizing:border-box}body{margin:0;padding:32px;background:var(--black);color:var(--white);font:14px/1.5 Inter,Segoe UI,Arial,sans-serif}
main{max-width:1500px;margin:auto}header{display:flex;justify-content:space-between;gap:20px;align-items:flex-end;padding:18px 0 28px;border-bottom:1px solid #353535}
h1{margin:0;color:var(--yellow);font-size:clamp(28px,5vw,54px);letter-spacing:-.06em}p,small{color:#aaa}code{color:var(--yellow);overflow-wrap:anywhere}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,420px),1fr));gap:18px;margin-top:24px}
.shot{overflow:hidden;border:1px solid #333;border-radius:14px;background:#111}.shot img{display:block;width:100%;height:auto}.shot div{display:flex;justify-content:space-between;gap:12px;padding:14px}.shot span{color:#999;font:10px ui-monospace,monospace;text-align:right}
.note{margin-top:22px;padding:14px;border-left:3px solid var(--yellow);background:#111;color:#bbb}
@media(max-width:650px){body{padding:16px}header{align-items:flex-start;flex-direction:column}.shot div{flex-direction:column}.shot span{text-align:left}}
</style>
</head>
<body><main>
<header><div><h1>DAK Preview</h1><p>Точный снимок host-side оболочек из одной ревизии репозитория.</p></div>
<div><small>COMMIT</small><br><code>${escapeHtml(manifest.commit)}</code><br><small>${escapeHtml(manifest.ref)} · ${escapeHtml(manifest.browser)}</small></div></header>
<section class="grid">${cards}</section>
<p class="note">Это browser preview Mora Desktop, DAK ANTHEM и Control Center. Он не доказывает загрузку ядра DAK, наличие native kernel desktop session или работоспособность драйверов.</p>
</main></body></html>`;
    await writeFile(path.join(atlasDirectory, "preview.html"), previewHtml, "utf8");
    await writeFile(
      path.join(atlasDirectory, "latest.json"),
      JSON.stringify(manifest, null, 2) + "\\n",
      "utf8"
    );
  } finally {
    if (browser) await browser.close();
    if (server && server.exitCode === null) server.kill();
  }
}

main().catch(error => {
  process.stderr.write("Screenshot Atlas capture failed: " + (error.stack || error.message) + "\n");
  process.exitCode = 1;
});
