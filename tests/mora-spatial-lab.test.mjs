import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import test from 'node:test';
import vm from 'node:vm';

const root = new URL('../', import.meta.url);
const read = file => readFile(new URL(file, root), 'utf8');
const [html, css, js] = await Promise.all([
  read('desktop/mora-spatial/index.html'),
  read('desktop/mora-spatial/styles.css'),
  read('desktop/mora-spatial/app.js')
]);

test('MORA Spatial Studio loads only local assets and has no remote dependency', () => {
  assert.match(html, /href="styles\.css"/);
  assert.match(html, /src="app\.js"/);
  assert.doesNotMatch(html, /(?:src|href)=["']https?:\/\//i);
  assert.doesNotMatch(css, /@import\s+url\(/i);
  assert.doesNotMatch(js, /\bfetch\s*\(/);
});

test('the ten form-factor profiles have unique stable identifiers and scene renderers', () => {
  const ids = [...js.matchAll(/\['([a-z0-9-]+)','\d{2}'/g)].map(match => match[1]);
  assert.equal(ids.length, 10);
  assert.equal(new Set(ids).size, 10);
  for (const id of ['fluid-glass', 'holo-swarm', 'bio-hybrid', 'origami-fold', 'retinal-hud', 'nanocube-cluster', 'quantum-crystal', 'ferro-morph', 'cyber-textile', 'micro-fluid']) {
    assert.ok(ids.includes(id), `missing profile: ${id}`);
    assert.match(js, new RegExp(`['"]${id}['"]\\s*:`), `missing scene renderer: ${id}`);
  }
});

test('the studio exposes accessible selection, search, apply and reset controls', () => {
  for (const id of ['profileSearch', 'profileGrid', 'sceneViewport', 'applyProfile', 'resetProfile', 'profileStatus']) {
    assert.match(html, new RegExp(`id="${id}"`));
  }
  assert.match(html, /aria-live="polite"/);
  assert.match(js, /aria-pressed/);
  assert.match(css, /:focus-visible/);
  assert.match(css, /prefers-reduced-motion/);
  assert.doesNotThrow(() => new vm.Script(js, { filename: 'desktop/mora-spatial/app.js' }));
});

test('profile persistence is local, versioned and guarded against unavailable storage', () => {
  assert.match(js, /dak\.mora\.spatial-profile\.v1/);
  assert.match(js, /localStorage\.setItem/);
  assert.match(js, /try\s*\{/);
  assert.match(js, /catch\s*\{/);
  assert.match(html, /визуальный предпросмотр/i);
});
