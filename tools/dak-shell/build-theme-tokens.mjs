import fs from "node:fs";
import path from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(here, "../..");
const sourcePath = path.join(repoRoot, "design-system/dak-shell.tokens.v1.json");
const kebab = (value) => value.replace(/([a-z0-9])([A-Z])/g, "$1-$2").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "");
const titleCase = (value) => value[0].toUpperCase() + value.slice(1);
const rgb = (value) => value.slice(1).match(/.{2}/g).map((part) => Number.parseInt(part, 16));
const rgba = (value, alpha) => "rgba(" + rgb(value).join(", ") + ", " + alpha + ")";

export function validateTokens(tokens) {
  if (tokens.schema !== "dak.shell.design-tokens.v1" || tokens.version !== 1) throw new Error("Unsupported DAK Shell token schema.");
  const required = ["voidBlack", "carbonSurface", "sovereignGold", "plasmaCyan", "warningAmber", "criticalCrimson", "successEmerald", "primaryText", "secondaryText"];
  for (const key of required) if (!/^#[0-9A-Fa-f]{6}$/.test(tokens.base?.colors?.[key] ?? "")) throw new Error("Invalid or missing color token: " + key);
  if (tokens.base.spacing.unitPx !== 8 || !Array.isArray(tokens.base.spacing.scale)) throw new Error("Spacing must use the 8px baseline grid.");
  for (const step of tokens.base.spacing.scale) if (!Number.isInteger(step) || step < 0) throw new Error("Spacing steps must be non-negative integers.");
  for (const [name, theme] of Object.entries(tokens.themes ?? {})) {
    if (!tokens.base.colors[theme.accent]) throw new Error("Unknown accent token in theme " + name + ".");
    if (!(theme.uiScale >= 1 && theme.uiScale <= 1.5)) throw new Error("Invalid UI scale in theme " + name + ".");
  }
  if (tokens.base.elevation?.length !== 3) throw new Error("Exactly three elevation tiers are required.");
  if (tokens.base.iconography?.strokePx !== 2) throw new Error("DAK line icons must use a 2px stroke.");
}

function cssFor(tokens, themeName, theme) {
  const accent = tokens.base.colors[theme.accent];
  const lines = [':root[data-dak-theme="' + kebab(themeName) + '"] {'];
  for (const [name, value] of Object.entries(tokens.base.colors)) lines.push("  --dak-" + kebab(name) + ": " + value + ";");
  for (const [kind, type] of Object.entries(tokens.base.typography)) {
    lines.push("  --dak-font-" + kind + ": " + type.families.map((family) => JSON.stringify(family)).join(", ") + ";");
    lines.push("  --dak-font-" + kind + "-min: " + type.minPx + "px;", "  --dak-font-" + kind + "-max: " + type.maxPx + "px;");
  }
  lines.push("  --dak-accent: " + accent + ";");
  for (const step of tokens.base.spacing.scale) lines.push("  --dak-space-" + step + ": " + (step * tokens.base.spacing.unitPx) + "px;");
  for (const [name, value] of Object.entries(tokens.base.radiiPx)) lines.push("  --dak-radius-" + name + ": " + value + "px;");
  for (const item of tokens.base.elevation) lines.push("  --dak-shadow-" + item.name + ": " + item.xPx + "px " + item.yPx + "px " + item.blurPx + "px " + item.spreadPx + "px " + rgba(accent, item.alpha) + ";");
  for (const [name, value] of Object.entries(tokens.base.motion.durationsMs)) lines.push("  --dak-motion-" + name + ": " + (theme.reducedMotion ? 0 : value) + "ms;");
  lines.push("  --dak-motion-curve: " + tokens.base.motion.curves.standard + ";");
  lines.push("  --dak-icon-stroke: " + tokens.base.iconography.strokePx + "px;");
  lines.push("  --dak-ui-scale: " + theme.uiScale + ";", "}");
  return lines.join("\n") + "\n";
}

function xamlFor(tokens, themeName, theme) {
  const colors = { ...tokens.base.colors, accent: tokens.base.colors[theme.accent] };
  const lines = ['<ResourceDictionary xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml" xmlns:sys="clr-namespace:System;assembly=mscorlib">'];
  for (const [name, value] of Object.entries(colors)) lines.push('  <Color x:Key="Dak' + titleCase(name) + '">#FF' + value.slice(1) + "</Color>");
  for (const [kind, type] of Object.entries(tokens.base.typography)) {
    lines.push('  <FontFamily x:Key="Dak' + titleCase(kind) + 'FontFamily">' + type.families.join(", ") + "</FontFamily>");
    lines.push('  <sys:Double x:Key="Dak' + titleCase(kind) + 'FontMin">' + type.minPx + "</sys:Double>");
    lines.push('  <sys:Double x:Key="Dak' + titleCase(kind) + 'FontMax">' + type.maxPx + "</sys:Double>");
  }
  for (const [name, value] of Object.entries(tokens.base.spacing.scale.reduce((all, step) => ({ ...all, ["space" + step]: step * tokens.base.spacing.unitPx }), {}))) lines.push('  <sys:Double x:Key="Dak' + titleCase(name) + '">' + value + "</sys:Double>");
  for (const [name, value] of Object.entries(tokens.base.radiiPx)) lines.push('  <sys:Double x:Key="DakRadius' + titleCase(name) + '">' + value + "</sys:Double>");
  for (const item of tokens.base.elevation) lines.push('  <sys:String x:Key="DakShadow' + titleCase(item.name) + '">' + item.xPx + " " + item.yPx + " " + item.blurPx + " " + item.alpha + "</sys:String>");
  for (const [name, value] of Object.entries(tokens.base.motion.durationsMs)) lines.push('  <sys:Double x:Key="DakMotion' + titleCase(name) + '">' + (theme.reducedMotion ? 0 : value) + "</sys:Double>");
  lines.push('  <sys:String x:Key="DakMotionCurve">' + tokens.base.motion.curves.standard + "</sys:String>");
  lines.push("</ResourceDictionary>");
  return lines.join("\n") + "\n";
}

function swiftFor(tokens, theme) {
  const colors = { ...tokens.base.colors, accent: tokens.base.colors[theme.accent] };
  const lines = ["import SwiftUI", "", "extension Color {"];
  for (const [name, value] of Object.entries(colors)) {
    const channels = rgb(value).map((part) => (part / 255).toFixed(6));
    lines.push("    static let dak" + titleCase(name) + " = Color(red: " + channels[0] + ", green: " + channels[1] + ", blue: " + channels[2] + ")");
  }
  lines.push("}", "", "extension Font {",
    '    static func dakDisplay(_ size: CGFloat = 48) -> Font { .custom("Monument Extended", size: size, relativeTo: .largeTitle) }',
    '    static func dakBody(_ size: CGFloat = 16) -> Font { .custom("Inter", size: size, relativeTo: .body) }',
    '    static func dakCode(_ size: CGFloat = 14) -> Font { .custom("JetBrains Mono", size: size, relativeTo: .body) }',
    "}", "", "enum DAKShellMetrics {");
  for (const step of tokens.base.spacing.scale) lines.push("    static let space" + step + ": CGFloat = " + (step * tokens.base.spacing.unitPx));
  for (const [name, value] of Object.entries(tokens.base.radiiPx)) lines.push("    static let radius" + titleCase(name) + ": CGFloat = " + value);
  for (const item of tokens.base.elevation) lines.push("    static let shadow" + titleCase(item.name) + "Blur: CGFloat = " + item.blurPx);
  for (const [name, value] of Object.entries(tokens.base.motion.durationsMs)) lines.push("    static let motion" + titleCase(name) + ": TimeInterval = " + ((theme.reducedMotion ? 0 : value) / 1000).toFixed(2));
  lines.push("}");
  return lines.join("\n") + "\n";
}

function androidFor(tokens, themeName, theme) {
  const prefix = "dak_" + kebab(themeName).replaceAll("-", "_");
  const colors = { ...tokens.base.colors, accent: tokens.base.colors[theme.accent] };
  const lines = ['<?xml version="1.0" encoding="utf-8"?>', "<resources>"];
  for (const [name, value] of Object.entries(colors)) lines.push('  <color name="' + prefix + "_" + kebab(name).replaceAll("-", "_") + '">' + value + "</color>");
  for (const [kind, type] of Object.entries(tokens.base.typography)) {
    lines.push('  <string name="' + prefix + "_" + kind + '_font_family">' + type.families.join(", ") + "</string>");
    lines.push('  <dimen name="' + prefix + "_" + kind + '_font_min">' + type.minPx + "sp</dimen>");
    lines.push('  <dimen name="' + prefix + "_" + kind + '_font_max">' + type.maxPx + "sp</dimen>");
  }
  for (const step of tokens.base.spacing.scale) lines.push('  <dimen name="' + prefix + "_space_" + step + '">' + (step * tokens.base.spacing.unitPx) + "dp</dimen>");
  for (const [name, value] of Object.entries(tokens.base.radiiPx)) lines.push('  <dimen name="' + prefix + "_radius_" + name + '">' + value + "dp</dimen>");
  for (const item of tokens.base.elevation) lines.push('  <dimen name="' + prefix + "_shadow_" + item.name + '">' + item.blurPx + "dp</dimen>");
  for (const [name, value] of Object.entries(tokens.base.motion.durationsMs)) lines.push('  <integer name="' + prefix + "_motion_" + name + '">' + (theme.reducedMotion ? 0 : value) + "</integer>");
  lines.push('  <string name="' + prefix + '_motion_curve">' + tokens.base.motion.curves.standard + "</string>");
  lines.push('  <dimen name="' + prefix + '_icon_stroke">' + tokens.base.iconography.strokePx + "dp</dimen>");
  lines.push("</resources>");
  return lines.join("\n") + "\n";
}

function qtFor(tokens, theme) {
  const colors = tokens.base.colors;
  const accent = colors[theme.accent];
  const elevated = "#" + rgb(colors.carbonSurface).map((part) => Math.min(255, part + 18).toString(16).padStart(2, "0")).join("");
  const brandHover = "#" + rgb(accent).map((part) => Math.min(255, Math.round(part + (255 - part) * 0.16)).toString(16).padStart(2, "0")).join("");
  const border = rgba(colors.secondaryText, 0.24);
  const selection = rgba(accent, 0.22);
  const lines = [
    "/* Generated from design-system/dak-shell.tokens.v1.json. Do not edit by hand. */",
    "QWidget { background: " + colors.voidBlack + "; color: " + colors.primaryText + "; font-family: \\"Inter\\", \\"Satoshi\\", sans-serif; font-size: 10pt; }",
    "QMainWindow, QDialog { background: " + colors.voidBlack + "; }",
    "QFrame, QGroupBox { background: " + colors.carbonSurface + "; color: " + colors.primaryText + "; border: 1px solid " + border + "; border-radius: " + tokens.base.radiiPx.card + "px; }",
    "QDialog { border-radius: " + tokens.base.radiiPx.modal + "px; }",
    "QPushButton { background: " + elevated + "; color: " + colors.primaryText + "; border: 1px solid " + border + "; border-radius: " + tokens.base.radiiPx.button + "px; padding: 8px 12px; min-height: 32px; font-weight: 650; }",
    "QPushButton:hover { background: " + colors.carbonSurface + "; border-color: " + accent + "; }",
    "QPushButton:pressed { background: " + selection + "; }",
    "QPushButton:focus, QLineEdit:focus, QComboBox:focus, QPlainTextEdit:focus { border: 2px solid " + accent + "; }",
    "QPushButton[primary=\\"true\\"], QPushButton#primaryButton, QPushButton#launchButton { background: " + accent + "; color: " + colors.voidBlack + "; border-color: " + accent + "; font-weight: 800; }",
    "QPushButton[primary=\\"true\\"]:hover, QPushButton#primaryButton:hover, QPushButton#launchButton:hover { background: " + brandHover + "; border-color: " + brandHover + "; }",
    "QLineEdit, QComboBox, QSpinBox, QPlainTextEdit, QTextEdit { background: " + elevated + "; color: " + colors.primaryText + "; border: 1px solid " + border + "; border-radius: " + tokens.base.radiiPx.button + "px; padding: 8px 10px; min-height: 28px; selection-background-color: " + accent + "; selection-color: " + colors.voidBlack + "; }",
    "QLabel#brandMark, QLabel#eyebrow, QLabel#panelKicker { color: " + accent + "; font-weight: 800; }",
    "QLabel#mutedText, QLabel#heroCopy, QLabel#muted { color: " + colors.secondaryText + "; }",
    "QProgressBar { background: " + elevated + "; color: " + colors.primaryText + "; border: 1px solid " + border + "; border-radius: " + tokens.base.radiiPx.button + "px; min-height: 12px; }",
    "QProgressBar::chunk { background: " + accent + "; border-radius: " + tokens.base.radiiPx.button + "px; }",
    "QHeaderView::section { color: " + colors.primaryText + "; background: " + elevated + "; border: 0; border-bottom: 1px solid " + border + "; padding: 8px 10px; font-weight: 700; }",
    "QToolTip { color: " + colors.primaryText + "; background: " + elevated + "; border: 1px solid " + accent + "; padding: 6px 8px; }",
    "QScrollArea { border: 0; background: transparent; }",
    "QScrollArea QWidget { background: transparent; }"
  ];
  return lines.join("\\n") + "\\n";
}

export function compileThemeTokens(tokens, outputRoot) {
  validateTokens(tokens);
  fs.mkdirSync(outputRoot, { recursive: true });
  const generated = [];
  for (const [themeName, theme] of Object.entries(tokens.themes)) {
    const slug = kebab(themeName);
    const outputs = [
      ["css/" + slug + ".css", cssFor(tokens, themeName, theme)],
      ["qt/" + slug + ".qss", qtFor(tokens, theme)],
      ["windows/" + slug + ".xaml", xamlFor(tokens, themeName, theme)],
      ["macos/" + slug + ".swift", swiftFor(tokens, theme)],
      ["android/" + slug + ".xml", androidFor(tokens, themeName, theme)]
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
