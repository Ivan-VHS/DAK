import { cp, mkdir, readFile, rm, writeFile } from "node:fs/promises";
import path from "node:path";
import { fileURLToPath } from "node:url";

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "..");
const portal = path.join(root, "portal");
const anthem = path.join(portal, "anthem");

const required = [
  "mobile-dak/index.html",
  "mobile-dak/app.js",
  "mobile-dak/styles.css",
  "mobile-dak/shell-ux.css",
  "mobile-dak/shell-ux.js",
  "mobile-dak/blackline-theme.css",
  "mobile-dak/blackline.html",
  "mobile-dak/manifest.webmanifest",
  "mobile-dak/sw.js",
  "mobile-dak/bridge/anthem-host.js",
  "mobile-dak/catalog/mobile-app-catalog.v1.json",
  "mobile-dak/assets/dak-mark.svg",
  "mobile/anthem.tokens.css",
  "design-system/ivhs-concept-2027.css"
];

for (const relative of required) {
  await readFile(path.join(root, relative));
}

await rm(anthem, { recursive: true, force: true });
await mkdir(anthem, { recursive: true });

for (const relative of required) {
  const source = path.join(root, relative);
  let destination;
  if (relative.startsWith("mobile-dak/")) {
    destination = path.join(anthem, relative.slice("mobile-dak/".length));
  } else if (relative === "mobile/anthem.tokens.css") {
    destination = path.join(anthem, "shared/anthem.tokens.css");
  } else {
    destination = path.join(anthem, "shared/ivhs-concept-2027.css");
  }
  await mkdir(path.dirname(destination), { recursive: true });
  await cp(source, destination);
}

const indexPath = path.join(anthem, "index.html");
let indexHtml = await readFile(indexPath, "utf8");
indexHtml = indexHtml
  .replace("../mobile/anthem.tokens.css", "./shared/anthem.tokens.css")
  .replace("../design-system/ivhs-concept-2027.css", "./shared/ivhs-concept-2027.css");
indexHtml = indexHtml.replace(
  "</body>",
  '<script>if ("serviceWorker" in navigator) { window.addEventListener("load", function () { navigator.serviceWorker.register("./sw.js", { scope: "./" }).catch(function () {}); }); }</script></body>'
);
await writeFile(indexPath, indexHtml, "utf8");

const blacklinePath = path.join(anthem, "blackline.html");
let blacklineHtml = await readFile(blacklinePath, "utf8");
blacklineHtml = blacklineHtml
  .replace("../mobile/anthem.tokens.css", "./shared/anthem.tokens.css")
  .replace("../design-system/ivhs-concept-2027.css", "./shared/ivhs-concept-2027.css");
blacklineHtml = blacklineHtml.replace(
  '<meta name="theme-color" content="#101114">',
  '<meta name="theme-color" content="#101114">' +
    '<meta name="description" content="DAK ANTHEM touch-first companion preview.">' +
    '<meta name="apple-mobile-web-app-capable" content="yes">' +
    '<link rel="manifest" href="./manifest.webmanifest">' +
    '<link rel="icon" href="./assets/dak-mark.svg" type="image/svg+xml">'
);
blacklineHtml = blacklineHtml.replace(
  "</body>",
  '<script>if ("serviceWorker" in navigator) { window.addEventListener("load", function () { navigator.serviceWorker.register("./sw.js", { scope: "./" }).catch(function () {}); }); }</script></body>'
);
await writeFile(blacklinePath, blacklineHtml, "utf8");

const serviceWorkerPath = path.join(anthem, "sw.js");
let serviceWorker = await readFile(serviceWorkerPath, "utf8");
serviceWorker = serviceWorker
  .replace('const CACHE="dak-anthem-shell-v4";', 'const CACHE="dak-anthem-shell-v5-download-center";')
  .replace('"./shell-ux.css"]', '"./shell-ux.css","./blackline-theme.css","./shared/anthem.tokens.css","./shared/ivhs-concept-2027.css"]');
await writeFile(serviceWorkerPath, serviceWorker, "utf8");

const manifest = JSON.parse(await readFile(path.join(anthem, "manifest.webmanifest"), "utf8"));
if (manifest.start_url !== "./blackline.html" || manifest.scope !== "./") {
  throw new Error("DAK ANTHEM PWA manifest scope/start_url contract changed.");
}
if (!blacklineHtml.includes('rel="manifest"') ||
    !blacklineHtml.includes('navigator.serviceWorker.register')) {
  throw new Error("BLACKLINE start page must expose the PWA manifest and service worker.");
}
if (!serviceWorker.includes("./shared/anthem.tokens.css")) {
  throw new Error("PWA offline cache is missing the shared theme assets.");
}

console.log("Download Center site prepared: portal/downloads/ and portal/anthem/.");
