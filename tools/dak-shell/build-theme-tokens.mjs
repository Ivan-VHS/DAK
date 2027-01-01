import fs from "node:fs";
import path from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(here, "../..");
const sourcePath = path.join(repoRoot, "design-system/dak-shell.tokens.v1.json");
const kebab = (value) => value.replace(/([a-z0-9])([A-Z])/g, "$1-$2").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "");
const titleCase = (value) => value[0].toUpperCase() + value.slice(1);

export function validateTokens(tokens) {
  if (tokens.schema !== "dak.shell.design-tokens.v1" || tokens.version !== 1) throw new Error("Unsupported DAK Shell token schema.");
  const required = ["voidBlack", "carbonSurface", "sovereignGold", "plasmaCyan", "warningAmber", "criticalCrimson", "successEmerald", "primaryText", "secondaryText"];
  for (const key of required) {
    if (!/^#[0-9A-Fa-f]{6}$/.test(tokens.base?.colors?.[key] ?? "")) throw new Error("Invalid or missing color token: " + key);
  }
  if (tokens.base.spacing.unitPx !== 8 || !Array.isArray(tokens.base.spacing.scale)) throw new Error("Spacing must use the 8px baseline grid.");
  for (const step of tokens.base.spacing.scale) if (!Number.isInteger(step) || step < 0) throw new Error("Spacing steps must be non-negative integers.");
  for (const [name, theme] of Object.entries(tokens.themes ?? {})) {
    if (!tokens.base.colors[theme.accent]) throw new Error("Unknown accent token in theme " + name + ".");
    if (!(theme.uiScale >= 1 && theme.uiScale <= 1.5)) throw new Error("Invalid UI scale in theme " + name + ".");
  }
}

function cssFor(tokens, themeName, theme) {
  const lines = [':root[data-dak-theme="' + kebab(themeName) + '"] {'];
  for (const [name, value] of Object.entries(tokens.base.colors)) lines.push("  --dak-" + kebab(name) + ": " + value + ";");
  for (const [kind, typography] of Object.entries(tokens.base.typography)) {
    lines.push("  --dak-font-" + kind + ": " + typography.families.map((family) => JSON.stringify(family)).join(", ") + ";");
    lines.push("  --dak-font-" + kind + "-min: " + typography.minPx + "px;", "  --dak-font-" + kind + "-max: " + typography.maxPx + "px;");
  }
  lines.push("  --dak-accent: var(--dak-" + kebab(theme.accent) + ");");
  for (const step of tokens.base.spacing.scale) lines.push("  --dak-space-" + step + ": " + (step * tokens.base.spacing.unitPx) + "px;");
  for (const [name, value] of Object.entries(tokens.base.radiiPx)) lines.push("  --dak-radius-" + name + ": " + value + "px;");
  for (const [name, value] of Object.entries(tokens.base.motion.durationsMs)) lines.push("  --dak-motion-" + name + ": " + (theme.reducedMotion ? 0 : value) + "ms;");
  lines.push("  --dak-ui-scale: " + theme.uiScale + ";", "}");
  return lines.join("\n") + "\n";
}

function xamlFor(tokens, theme) {
  const colors = { ...tokens.base.colors, accent: tokens.base.colors[theme.accent] };
  const lines = ['<ResourceDictionary xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml" xmlns:sys="clr-namespace:System;assembly=mscorlib">'];
  for (const [name, value] of Object.entries(colors)) lines.push('  <Color x:Key="Dak' + titleCase(name) + '">#FF' + value.slice(1) + "</Color>");
  for (const [kind, typography] of Object.entries(tokens.base.typography)) {
    lines.push('  <FontFamily x:Key="Dak' + titleCase(kind) + 'FontFamily">' + typography.families.join(", ") + "</FontFamily>");
    lines.push('  <sys:Double x:Key="Dak' + titleCase(kind) + 'FontMin">' + typography.minPx + "</sys:Double>");
    lines.push('  <sys:Double x:Key="Dak' + titleCase(kind) + 'FontMax">' + typography.maxPx + "</sys:Double>");
  }
  for (const [name, value] of Object.entries(tokens.base.radiiPx)) lines.push('  <sys:Double x:Key="DakRadius' + titleCase(name) + '">' + value + "</sys:Double>");
  lines.push("</ResourceDictionary>");
  return lines.join("\n") + "\n";
}

function swiftFor(tokens, theme) {
  const colors = { ...tokens.base.colors, accent: tokens.base.colors[theme.accent] };
  const lines = ["import SwiftUI", "", "extension Color {"];
  for (const [name, value] of Object.entries(colors)) {
    const rgb = value.slice(1).match(/.{2}/g).map((part) => Number.parseInt(part, 16) / 255);
    lines.push("    static let dak" + titleCase(name) + " = Color(red: " + rgb[0].toFixed(6) + ", green: " + rgb[1].toFixed(6) + ", blue: " + rgb[2].toFixed(6) + ")");
  }
  lines.push("}", "", "extension Font {",
    '    static func dakDisplay(_ size: CGFloat = 48) -> Font { .custom("Monument Extended", size: size, relativeTo: .largeTitle) }',
    '    static func dakBody(_ size: CGFloat = 16) -> Font { .custom("Inter", size: size, relativeTo: .body) }',
    '    static func dakCode(_ size: CGFloat = 14) -> Font { .custom("JetBrains Mono", size: size, relativeTo: .body) }',
    "}");
  return lines.join("\n") + "\n";
}

function androidFor(tokens, theme) {
  const colors = { ...tokens.base.colors, accent: tokens.base.colors[theme.accent] };
  const lines = ['<?xml version="1.0" encoding="utf-8"?>', "<resources>"];
  for (const [name, value] of Object.entries(colors)) lines.push('  <color name="dak_' + kebab(name).replaceAll("-", "_") + '">' + value + "</color>");
  for (const [kind, typography] of Object.entries(tokens.base.typography)) {
    lines.push('  <string name="dak_' + kind + '_font_family">' + typography.families.join(", ") + "</string>");
    lines.push('  <dimen name="dak_' + kind + '_font_min">' + typography.minPx + "sp</dimen>");
    lines.push('  <dimen name="dak_' + kind + '_font_max">' + typography.maxPx + "sp</dimen>");
  }
  for (const [name, value] of Object.entries(tokens.base.radiiPx)) lines.push('  <dimen name="dak_radius_' + name + '">' + value + "dp</dimen>");
  lines.push("</resources>");
  return lines.join("\n") + "\n";
}

export function compileThemeTokens(tokens, outputRoot) {
  validateTokens(tokens);
  fs.mkdirSync(outputRoot, { recursive: true });
  const generated = [];
  for (const [themeName, theme] of Object.entries(tokens.themes)) {
    const slug = kebab(themeName);
    const outputs = [
      ["css/" + slug + ".css", cssFor(tokens, themeName, theme)],
      ["windows/" + slug + ".xaml", xamlFor(tokens, theme)],
      ["macos/" + slug + ".swift", swiftFor(tokens, theme)],
      ["android/" + slug + ".xml", androidFor(tokens, theme)]
    ];
    for (const [relative, contents] of outputs) {
      const destination = path.join(outputRoot, relative);
      fs.mkdirSync(path.dirname(destination), { recursive: true });
      fs.writeFileSync(destination, contents, "utf8");
      generated.push(relative);
    }
  }
  return generated;
}

if (process.argv[1] && import.meta.url === pathToFileURL(path.resolve(process.argv[1])).href) {
  const outputRoot = path.resolve(process.argv[2] ?? path.join(repoRoot, "build/dak-shell-theme-tokens"));
  const tokens = JSON.parse(fs.readFileSync(sourcePath, "utf8"));
  const generated = compileThemeTokens(tokens, outputRoot);
  console.log("Generated " + generated.length + " platform token files in " + outputRoot);
}
