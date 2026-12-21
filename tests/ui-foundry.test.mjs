import test from 'node:test';
import assert from 'node:assert/strict';
import {
  buildCssVariables,
  buildQtStyleSheet,
  contrastRatio,
  createMaterialSvg,
  createStressFixtures,
  resolveTokens,
  springSamples,
  validateCopyLabels
} from '../tools/ui-foundry/engine.mjs';

const tokens = {
  schema: 'test',
  colors: { canvas:'#050505', text:'#FFFFFF', accent:'{colors.text}' },
  geometry: { radius:'12px' }
};

test('token references resolve and CSS variables are generated', () => {
  const resolved = resolveTokens(tokens);
  assert.equal(resolved.colors.accent, '#FFFFFF');
  assert.match(buildCssVariables(tokens), /--uf-colors-accent: #FFFFFF;/);
});

test('cyclic token references fail with a useful error', () => {
  assert.throws(() => resolveTokens({ a:'{b}', b:'{a}' }), /Circular token reference/);
});

test('Qt style sheet includes target size, focus and surface rules', () => {
  const qss = buildQtStyleSheet({
    colors:{canvas:'#050505',surface:'#111111',surfaceRaised:'#222222',text:'#FFFFFF',border:'#333333',accent:'#FFD700'},
    geometry:{radiusCard:'16px',radiusControl:'10px',targetMin:'44px',space2:'8px',space4:'16px'},
    typography:{uiFamily:'Segoe UI'}
  });
  assert.match(qss,/QPushButton:focus/);
  assert.match(qss,/min-height: 44px/);
});

test('spring solver returns a sampled physical response', () => {
  const curve = springSamples({mass:1,stiffness:260,damping:25,durationMs:900,fps:60});
  assert.equal(curve.samples[0].value,0);
  assert.ok(curve.samples.length > 30);
  assert.ok(curve.samples.at(-1).value > 0.9);
});

test('WCAG contrast gives 21:1 for white on black', () => {
  assert.equal(contrastRatio('#FFFFFF','#000000'),21);
  assert.ok(contrastRatio('#FFD700','#050505') > 4.5);
  assert.throws(() => contrastRatio('#FFF','#000000'),/six-digit/);
});

test('stress fixtures are deterministic and retain mixed alphabets', () => {
  const first = createStressFixtures(1234,12);
  const second = createStressFixtures(1234,12);
  assert.deepEqual(first,second);
  assert.equal(first.length,12);
  assert.ok(first.some(item => /研究|Довгий|very long/.test(item.title)));
});

test('material SVG generation and microcopy lint are deterministic', () => {
  assert.equal(createMaterialSvg('brass',42),createMaterialSvg('brass',42));
  assert.match(createMaterialSvg('paper',42),/<svg/);
  assert.equal(validateCopyLabels(['Open','A label that is far too long'],12).filter(item => !item.passed).length,1);
});
