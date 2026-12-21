import test from "node:test";
import assert from "node:assert/strict";
import { readFile, readdir } from "node:fs/promises";
const root=new URL("../",import.meta.url);
const read=(path)=>readFile(new URL(path,root),"utf8");
const catalog=JSON.parse(await read("desktop/wallpapers/wallpapers.v1.json"));
const desktopHtml=await read("desktop/index.html");
const desktopCss=await read("desktop/mora-2027.css");
const desktopJs=await read("desktop/app.js");
const sharedCss=await read("design-system/dak-mora-2027.css");
const theme=JSON.parse(await read("design-system/dak-mora-2027.json"));
const mobileHtml=await read("mobile-dak/index.html");
const mobileCss=await read("mobile-dak/mora-2027.css");
const mobileWorker=await read("mobile-dak/sw.js");
const mobileManifest=JSON.parse(await read("mobile-dak/manifest.webmanifest"));
test("Mora 2027 catalogue contains 12 original local vector wallpapers",async()=>{
 assert.equal(catalog.schema,"dak.mora.wallpapers.v1");assert.equal(catalog.wallpapers.length,12);assert.equal(catalog.default,"quiet-orbit");
 assert.equal(new Set(catalog.wallpapers.map(x=>x.id)).size,12);
 const listed=new Set((await readdir(new URL("desktop/wallpapers/",root))).filter(x=>x.endsWith(".svg")));
 for(const item of catalog.wallpapers){const file=item.file.split("/").at(-1);const src=await read("desktop/wallpapers/"+file);assert.ok(listed.has(file));assert.match(src,/viewBox="0 0 1920 1080"/);assert.match(src,/<title/);assert.doesNotMatch(src,/<image\b|https?:\/\//i);}
});
test("desktop uses a person-free wallpaper selector with local persistence",()=>{
 assert.match(desktopHtml,/data-theme="dark" data-wallpaper="quiet-orbit"/);assert.match(desktopHtml,/id="wallpaperSelect"/);
 assert.match(desktopJs,/dak\.mora\.wallpaper\.v1/);assert.match(desktopCss,/--mora-wallpaper/);assert.match(desktopCss,/prefers-reduced-motion/);
});
test("shared theme contract provides dark/light palettes, AA contrast floor and 44px targets",()=>{
 assert.equal(theme.schema,"dak.mora.visual-system.v1");assert.equal(theme.geometry.minimumTargetPx,44);
 assert.equal(theme.accessibility.normalTextContrastMinimum,4.5);assert.match(sharedCss,/--mora-2027-accent:\s*#CCA000/);assert.match(sharedCss,/data-theme="light"/);
});
test("mobile PWA consumes the same local tokens and caches them offline",()=>{
 assert.match(mobileHtml,/mora-2027\.css/);assert.match(mobileCss,/--mora-2027-accent/);
 assert.match(mobileWorker,/dak-anthem-shell-v4-mora-2027/);assert.match(mobileWorker,/dak-mora-2027\.css/);assert.equal(mobileManifest.theme_color,"#0A0A0A");
});
test("desktop and mobile style adapters avoid remote fonts",async()=>{
 const oldDesktop=await read("desktop/styles.css"),oldMobile=await read("mobile-dak/styles.css");
 for(const css of [oldDesktop,oldMobile,desktopCss,mobileCss,sharedCss])assert.doesNotMatch(css,/@import\s+url\(['"]?https?:/i);
});
