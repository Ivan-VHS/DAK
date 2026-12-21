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
    deviceScaleFactor: 1,
    selector: "#shell",
    ready: "() => { const node = document.querySelector('#shell .workspace'); return !!node && node.textContent.trim().length > 120; }"
  },
  {
    id: "anthem-mobile",
    name: "DAK ANTHEM",
    path: "/mobile-dak/",
    file: "anthem-mobile.png",
    viewport: { width: 430, height: 932 },
    deviceScaleFactor: 2,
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
    deviceScaleFactor: 1,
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
    const outputPath = path.join(captureDirectory, surface.file);
    await page.screenshot({
      path: outputPath,
      type: "png",
      fullPage: false,
      animations: "disabled",
      caret: "hide"
    });
    return {
      id: surface.id,
      name: surface.name,
      file: surface.file,
      path: "captures/" + surface.file,
      source: surface.path,
      viewport: surface.viewport,
      deviceScaleFactor: surface.deviceScaleFactor,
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
      commit: process.env.GITHUB_SHA || "local",
      browser: "Chromium " + browser.version(),
      captureSource: process.env.SCREENSHOT_ATLAS_BASE_URL
        ? "configured-running-host"
        : "local-static-server-from-current-checkout",
      screenshots: screenshots,
      note: "These are real browser-window captures of host-side web shells. They do not prove a DAK kernel session or native Windows application launch."
    };
    await writeFile(
      path.join(atlasDirectory, "latest.json"),
      JSON.stringify(manifest, null, 2) + "\n",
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
