import test from 'node:test';
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { dirname, resolve } from 'node:path';

import {
  buildSystemAtlasModel,
  createSystemAtlasDependencyPlan,
  filterSystemAtlasComponents,
  validateSystemAtlasRegistry
} from '../mora/system-atlas.js';

const here = dirname(fileURLToPath(import.meta.url));
const root = resolve(here, '..');
const registry = JSON.parse(await readFile(resolve(root, 'catalogs/dak-component-fabric.v1.json'), 'utf8'));

test('canonical Component Fabric registry passes Atlas validation', () => {
  assert.deepEqual(validateSystemAtlasRegistry(registry), { valid: true, errors: [] });
});

test('system map exposes all layers, components and dependency edges', () => {
  const model = buildSystemAtlasModel(registry);
  assert.equal(model.summary.component_count, registry.components.length);
  assert.equal(model.summary.layer_count, registry.layers.length);
  assert.equal(model.summary.dependency_count,
    registry.components.reduce((total, item) => total + item.depends_on.length, 0));
  assert.ok(model.layers.every((layer) => Array.isArray(layer.components)));
});

test('desktop composition plan places prerequisites before Mora', () => {
  const plan = createSystemAtlasDependencyPlan(registry, 'desktop-framework');
  const ids = plan.map((item) => item.id);
  assert.equal(ids.at(-1), 'desktop-framework');
  assert.ok(ids.includes('contract-hub'));
  assert.ok(ids.includes('system-policy'));
  assert.ok(ids.indexOf('contract-hub') < ids.indexOf('system-policy'));
  assert.ok(ids.indexOf('system-policy') < ids.indexOf('desktop-framework'));
});

test('filters can combine free text, layer and maturity', () => {
  const model = buildSystemAtlasModel(registry);
  const matches = filterSystemAtlasComponents(model.components, {
    query: 'native', layer: 'foundation', status: 'partial'
  });
  assert.ok(matches.length > 0);
  assert.ok(matches.every((item) => item.layer === 'foundation' && item.status === 'partial'));
});

test('unknown targets and dependency cycles are rejected', () => {
  assert.throws(() => createSystemAtlasDependencyPlan(registry, 'not-a-component'), /Unknown component/);
  const changed = structuredClone(registry);
  changed.components.find((item) => item.id === 'contract-hub').depends_on = ['component-fabric'];
  assert.equal(validateSystemAtlasRegistry(changed).valid, false);
  assert.throws(() => createSystemAtlasDependencyPlan(changed, 'desktop-framework'), /invalid registry/i);
});

test('execution and build switches fail closed', () => {
  const changed = structuredClone(registry);
  changed.components[0].auto_execute = true;
  assert.ok(validateSystemAtlasRegistry(changed).errors.some((entry) => entry.includes('Automatic execution')));
});
