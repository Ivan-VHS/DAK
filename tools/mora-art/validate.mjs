import assert from "node:assert/strict";
import { readFile, stat } from "node:fs/promises";
import { pathToFileURL } from "node:url";
import { resolve } from "node:path";

const root = new URL("../../", import.meta.url);
const readJson = async (path) => JSON.parse(await readFile(new URL(path, root), "utf8"));

function channel(hex, shift) {
  const value = Number.parseInt(hex.slice(1), 16);
  const raw = ((value >> shift) & 255) / 255;
  return raw <= 0.04045 ? raw / 12.92 : ((raw + 0.055) / 1.055) ** 2.4;
}
function luminance(hex) {
  return 0.2126 * channel(hex, 16) + 0.7152 * channel(hex, 8) + 0.0722 * channel(hex, 0);
}
function contrast(foreground, background) {
  const a = luminance(foreground), b = luminance(background);
  return (Math.max(a, b) + 0.05) / (Math.min(a, b) + 0.05);
}

export async function validateWallpaperPack() {
  const manifest = await readJson("desktop/wallpapers/wallpapers.v1.json");
  const tokens = await readJson("design-system/mora-visual-tokens.v1.json");
  assert.equal(manifest.schema, "dak.mora.wallpapers.v1", "unexpected wallpaper manifest schema");
  assert.ok(Array.isArray(manifest.wallpapers) && manifest.wallpapers.length >= 12, "the art pack must contain at least 12 scenes");
  assert.equal(new Set(manifest.wallpapers.map((item) => item.id)).size, manifest.wallpapers.length, "wallpaper IDs must be unique");
  assert.ok(manifest.wallpapers.some((item) => item.id === manifest.default), "default wallpaper must exist in the manifest");

  for (const item of manifest.wallpapers) {
    assert.match(item.id, /^[a-z0-9-]+$/, "invalid wallpaper id: " + item.id);
    assert.ok(item.file.startsWith("./wallpapers/") && !item.file.includes(".."), "asset path must remain local: " + item.file);
    const path = new URL("desktop/" + item.file.slice(2), root);
    const source = await readFile(path, "utf8");
    const metadata = await stat(path);
    assert.ok(metadata.size > 300 && metadata.size <= 512 * 1024, item.file + " has an implausible file size");
    assert.match(source, /<svg\b[^>]*width="1920"[^>]*height="1080"[^>]*viewBox="0 0 1920 1080"/i, item.file + " must use the 1920×1080 artboard");
    assert.match(source, /<title\b[^>]*>[^<]+<\/title>/i, item.file + " needs an accessible title");
    assert.match(source, /<desc\b[^>]*>[^<]+<\/desc>/i, item.file + " needs an accessible description");
    assert.doesNotMatch(source, /<(?:image|script|foreignObject)\b/i, item.file + " may not embed raster, script or HTML content");
    assert.doesNotMatch(source, /(?:href|xlink:href)\s*=\s*["']https?:/i, item.file + " may not link external assets");
    assert.doesNotMatch(source, /url\(\s*["']?https?:/i, item.file + " may not load external paint resources");
  }

  assert.equal(tokens.schema, "dak.mora.visual-system.v1", "unexpected design token schema");
  assert.ok(tokens.geometry.minimumTargetPx >= 44, "minimum interaction size must be at least 44px");
  assert.ok(tokens.accessibility.normalTextContrastMinimum >= 4.5, "text contrast contract must be WCAG AA");
  for (const [mode, palette] of Object.entries(tokens.palettes)) {
    assert.match(palette.text, /^#[0-9A-F]{6}$/i, mode + " text token must be hex");
    assert.match(palette.surface, /^#[0-9A-F]{6}$/i, mode + " surface token must be hex");
    assert.ok(contrast(palette.text, palette.surface) >= tokens.accessibility.normalTextContrastMinimum,
      mode + " primary text/surface contrast is below the declared floor");
  }
  return { wallpapers: manifest.wallpapers.length, default: manifest.default, themeModes: Object.keys(tokens.palettes).length };
}

if (process.argv[1] && import.meta.url === pathToFileURL(resolve(process.argv[1])).href) {
  try {
    const result = await validateWallpaperPack();
    process.stdout.write("MORA art pack valid: " + result.wallpapers + " wallpapers, default " + result.default + ", " + result.themeModes + " theme modes.\n");
  } catch (error) {
    process.stderr.write("MORA art pack invalid: " + error.message + "\n");
    process.exitCode = 1;
  }
}
