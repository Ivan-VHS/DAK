import { chromium } from 'playwright';
import { mkdir, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
const outputRoot = path.resolve(process.env.DAK_SCREENSHOT_DIR || path.join(root, 'assets/screenshots'));
const desktopUrl = process.env.DAK_DESKTOP_URL || 'http://127.0.0.1:4173/desktop/';
const mobileUrl = process.env.DAK_MOBILE_URL || 'http://127.0.0.1:4173/mobile-dak/';
const captures = [];

async function preparePage(browser, url, viewport, deviceScaleFactor, selector) {
  const context = await browser.newContext({
    viewport,
    deviceScaleFactor,
    colorScheme: 'dark',
    reducedMotion: 'reduce'
  });
  const page = await context.newPage();
  const errors = [];
  page.on('pageerror', error => errors.push(error.message));
  await page.goto(url, { waitUntil: 'domcontentloaded' });
  await page.locator(selector || 'body').waitFor({ state: 'visible', timeout: 15000 });
  await page.evaluate(async () => {
    await document.fonts.ready;
    await Promise.all(Array.from(document.images, image =>
      image.decode().catch(() => undefined)
    ));
  });
  await page.addStyleTag({
    content: [
      '*, *::before, *::after {',
      'animation-duration: 0s !important;',
      'animation-delay: 0s !important;',
      'transition-duration: 0s !important;',
      'scroll-behavior: auto !important;',
      'caret-color: transparent !important;',
      '}'
    ].join('\n')
  });
  await page.waitForTimeout(100);
  return { context, page, errors };
}

async function capture(browser, options) {
  const destination = path.join(outputRoot, options.name);
  await mkdir(path.dirname(destination), { recursive: true });
  const prepared = await preparePage(
    browser, options.url, options.viewport,
    options.deviceScaleFactor, options.expectedSelector
  );
  try {
    if (options.setup) await options.setup(prepared.page);
    await prepared.page.evaluate(() => window.scrollTo(0, 0));
    await prepared.page.waitForTimeout(80);
    const metrics = await prepared.page.evaluate(() => ({
      viewportWidth: window.innerWidth,
      viewportHeight: window.innerHeight,
      documentWidth: document.documentElement.scrollWidth,
      documentHeight: document.documentElement.scrollHeight,
      devicePixelRatio: window.devicePixelRatio,
      missingImages: Array.from(document.images)
        .filter(image => image.complete && image.currentSrc && image.naturalWidth === 0)
        .map(image => image.currentSrc)
    }));
    if (metrics.documentWidth > metrics.viewportWidth + 2) {
      throw new Error(options.name + ': horizontal overflow ' +
        metrics.documentWidth + 'px > ' + metrics.viewportWidth + 'px');
    }
    if (metrics.missingImages.length) {
      throw new Error(options.name + ': broken images: ' + metrics.missingImages.join(', '));
    }
    await prepared.page.screenshot({
      path: destination,
      fullPage: false,
      animations: 'disabled',
      type: 'png'
    });
    if (prepared.errors.length) {
      throw new Error(options.name + ': runtime errors: ' + prepared.errors.join(' | '));
    }
    const result = {
      name: options.name,
      file: path.relative(root, destination).split(path.sep).join('/'),
      viewport: options.viewport,
      deviceScaleFactor: options.deviceScaleFactor,
      outputPixels: {
        width: options.viewport.width * options.deviceScaleFactor,
        height: options.viewport.height * options.deviceScaleFactor
      },
      ...metrics,
      passed: true
    };
    captures.push(result);
    process.stdout.write('Captured ' + result.file + ' (' +
      result.outputPixels.width + 'x' + result.outputPixels.height + ')\n');
  } finally {
    await prepared.context.close();
  }
}

async function main() {
  const browser = await chromium.launch({ headless: true });
  try {
    const desktop = { width: 1920, height: 1080 };
    await capture(browser, {
      name: 'dak-desktop.png',
      url: desktopUrl,
      viewport: desktop,
      deviceScaleFactor: 2,
      expectedSelector: '#shell'
    });
    await capture(browser, {
      name: 'atlas/02-command-palette.png',
      url: desktopUrl,
      viewport: desktop,
      deviceScaleFactor: 2,
      expectedSelector: '#shell',
      setup: async page => {
        await page.keyboard.press('Control+k');
        await page.locator('#commandDialog[open]').waitFor({ state: 'visible' });
        await page.locator('#commandInput').fill('Ventu');
      }
    });
    await capture(browser, {
      name: 'atlas/03-shell-controls.png',
      url: desktopUrl,
      viewport: desktop,
      deviceScaleFactor: 2,
      expectedSelector: '#shell',
      setup: async page => {
        await page.locator('.quick-control[data-toggle="motion"]').click();
        await page.locator('#brightness').evaluate(input => {
          input.value = '64';
          input.dispatchEvent(new Event('input', { bubbles: true }));
        });
      }
    });
    await capture(browser, {
      name: 'atlas/04-file-manager.png',
      url: desktopUrl,
      viewport: desktop,
      deviceScaleFactor: 2,
      expectedSelector: '#shell',
      setup: async page => {
        await page.locator('.nav-item[data-app="Файлы"]').click();
        await page.locator('#appDialog[open]').waitFor({ state: 'visible' });
        await page.locator('#fileWorkbench').waitFor({ state: 'visible' });
      }
    });
    await capture(browser, {
      name: 'atlas/05-project-window.png',
      url: desktopUrl,
      viewport: desktop,
      deviceScaleFactor: 2,
      expectedSelector: '#shell',
      setup: async page => {
        await page.locator('.project-item[data-app="VentuSample"]').click();
        await page.locator('#appDialog[open]').waitFor({ state: 'visible' });
        await page.locator('#dialogHeading').waitFor({ state: 'visible' });
      }
    });
    await capture(browser, {
      name: 'atlas/06-notification-center.png',
      url: desktopUrl,
      viewport: desktop,
      deviceScaleFactor: 2,
      expectedSelector: '#shell',
      setup: async page => {
        await page.locator('#notificationsTrigger').click();
        await page.locator('#notificationsPanel').waitFor({ state: 'visible' });
        await page.locator('#notificationsPanel').scrollIntoViewIfNeeded();
      }
    });
    await capture(browser, {
      name: 'dak-mobile.png',
      url: mobileUrl,
      viewport: { width: 390, height: 844 },
      deviceScaleFactor: 3,
      expectedSelector: 'body'
    });
    await capture(browser, {
      name: 'atlas/08-mobile-hires.png',
      url: mobileUrl,
      viewport: { width: 430, height: 932 },
      deviceScaleFactor: 3,
      expectedSelector: 'body'
    });

    await capture(browser, {
      name: 'atlas/09-ui-foundry.png',
      url: 'http://127.0.0.1:4173/tools/ui-foundry/',
      viewport: desktop,
      deviceScaleFactor: 2,
      expectedSelector: '#foundryShell'
    });

    const manifest = {
      schema: 'dak.screenshot-atlas.v1',
      generatedAt: new Date().toISOString(),
      renderer: 'Playwright Chromium',
      rules: {
        deterministicMotion: true,
        desktopOutput: '3840x2160 (1920x1080 @2x)',
        mobileOutput: '1170x2532 (390x844 @3x)',
        overflowToleranceCssPixels: 2,
        verifyBrokenImages: true,
        verifyBrowserRuntimeErrors: true
      },
      captures
    };
    await mkdir(path.join(outputRoot, 'atlas'), { recursive: true });
    await writeFile(
      path.join(outputRoot, 'atlas', 'manifest.json'),
      JSON.stringify(manifest, null, 2) + '\n',
      'utf8'
    );
    process.stdout.write('Screenshot Atlas complete: ' + captures.length + ' scenes.\n');
  } finally {
    await browser.close();
  }
}

main().catch(error => {
  process.stderr.write(String(error.stack || error) + '\n');
  process.exitCode = 1;
});
