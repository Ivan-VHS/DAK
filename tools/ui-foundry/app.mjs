import {
  buildCssVariables,
  buildQtStyleSheet,
  contrastRatio,
  createMaterialSvg,
  createStressFixtures,
  springSamples,
  validateCopyLabels
} from './engine.mjs';

const $ = selector => document.querySelector(selector);
const $$ = selector => Array.from(document.querySelectorAll(selector));
let sourceTokens = null;
let activeMaterial = 'graphite';
let stressEnabled = false;
let gestureRecording = false;
let gestureEvents = [];

function downloadFile(filename, content, mime) {
  const blob = new Blob([content], { type: mime });
  const url = URL.createObjectURL(blob);
  const anchor = document.createElement('a');
  anchor.href = url;
  anchor.download = filename;
  anchor.click();
  setTimeout(() => URL.revokeObjectURL(url), 0);
}

function setStatus(message) {
  $('#statusLine').textContent = message;
}

function applyMaterials() {
  const accent = $('#accentColor').value;
  const depth = Number($('#surfaceDepth').value);
  const radius = Number($('#cornerRadius').value);
  const grain = Number($('#grainAmount').value);
  sourceTokens.colors.accent = accent;
  const stage = $('#previewWindow');
  stage.dataset.material = activeMaterial;
  stage.style.setProperty('--foundry-accent', accent);
  stage.style.setProperty('--foundry-depth', String(depth / 100));
  stage.style.setProperty('--foundry-radius', radius + 'px');
  stage.style.setProperty('--foundry-grain', String(grain / 100));
  $('#depthValue').textContent = depth + '%';
  $('#radiusValue').textContent = radius + ' px';
  $('#grainValue').textContent = grain + '%';
  $('#previewMaterialName').textContent = activeMaterial.toUpperCase();
  $('#accentName').textContent = accent.toUpperCase();
  $$('[data-material]').forEach(button => {
    const selected = button.dataset.material === activeMaterial;
    button.classList.toggle('is-active', selected);
    button.setAttribute('aria-pressed', String(selected));
  });
  runAudit();
}

function setTab(name) {
  $$('[data-tab]').forEach(button => {
    const selected = button.dataset.tab === name;
    button.classList.toggle('is-active', selected);
    button.setAttribute('aria-pressed', String(selected));
  });
  $$('.tool-panel').forEach(panel => {
    panel.hidden = panel.dataset.panel !== name;
  });
}

function renderMotion() {
  const mass = Number($('#springMass').value);
  const stiffness = Number($('#springStiffness').value);
  const damping = Number($('#springDamping').value);
  const result = springSamples({ mass, stiffness, damping, durationMs: 900, fps: 60 });
  const width = 520;
  const height = 150;
  const pad = 16;
  const points = result.samples.map(sample => {
    const x = pad + sample.timeMs / 900 * (width - pad * 2);
    const y = height - pad - sample.value * (height - pad * 2);
    return x.toFixed(1) + ',' + y.toFixed(1);
  });
  $('#springPath').setAttribute('d', 'M ' + points.join(' L '));
  $('#settleMetric').textContent = result.settlingTimeMs == null
    ? 'Not settled in 900 ms'
    : result.settlingTimeMs + ' ms';
  $('#springSummary').textContent =
    'm ' + mass.toFixed(1) + ' · k ' + stiffness + ' · c ' + damping;
  $('#massValue').textContent = mass.toFixed(1);
  $('#stiffnessValue').textContent = String(stiffness);
  $('#dampingValue').textContent = String(damping);
  const preview = $('#springPreview');
  preview.style.setProperty('--spring-duration', '900ms');
  preview.classList.remove('is-running');
  void preview.offsetWidth;
  if (!window.matchMedia('(prefers-reduced-motion: reduce)').matches) {
    preview.classList.add('is-running');
  }
}

function renderStress() {
  const grid = $('#stressGrid');
  grid.replaceChildren();
  if (stressEnabled) {
    for (const fixture of createStressFixtures(20261221, 12)) {
      const card = document.createElement('article');
      card.className = 'stress-card';
      const title = document.createElement('strong');
      title.textContent = fixture.title;
      const path = document.createElement('code');
      path.textContent = fixture.subtitle;
      const state = document.createElement('span');
      state.className = 'stress-state';
      state.textContent = fixture.state;
      const progress = document.createElement('div');
      progress.className = 'stress-progress';
      const fill = document.createElement('i');
      fill.style.width = fixture.progress + '%';
      progress.append(fill);
      card.append(title, path, state, progress);
      grid.append(card);
    }
  }
  grid.hidden = !stressEnabled;
  $('#stressToggle').textContent = stressEnabled ? 'Hide stress data' : 'Generate stress data';
  $('#stressToggle').setAttribute('aria-pressed', String(stressEnabled));
}

function runAudit() {
  if (!sourceTokens) return;
  const background = sourceTokens.colors.canvas;
  const textRatio = contrastRatio(sourceTokens.colors.text, background);
  const accentRatio = contrastRatio(sourceTokens.colors.accent, background);
  const controls = $$('#previewWindow button, #previewWindow a, #previewWindow input');
  const smallTargets = controls.filter(element => {
    const box = element.getBoundingClientRect();
    return box.width < 44 || box.height < 44;
  });
  const effects = $$('#previewWindow *').reduce((count, element) => {
    const style = getComputedStyle(element);
    return count + Number(
      (style.backdropFilter !== 'none' && style.backdropFilter !== '') ||
      (style.transform !== 'none') ||
      (style.boxShadow !== 'none')
    );
  }, 0);
  $('#contrastAudit').textContent =
    'Text ' + textRatio.toFixed(2) + ':1 · accent ' + accentRatio.toFixed(2) + ':1';
  $('#targetAudit').textContent = smallTargets.length
    ? smallTargets.length + ' targets below 44 px'
    : 'No undersized native targets in preview';
  $('#layerAudit').textContent = effects + ' effect-bearing DOM elements';
  $('#targetAudit').classList.toggle('warning', smallTargets.length > 0);
  $('#contrastAudit').classList.toggle('warning', textRatio < 4.5);
}

function recordPointerEvent(event) {
  if (!gestureRecording) return;
  const rect = $('#previewWindow').getBoundingClientRect();
  gestureEvents.push({
    type: event.type,
    x: Number(((event.clientX - rect.left) / rect.width).toFixed(4)),
    y: Number(((event.clientY - rect.top) / rect.height).toFixed(4)),
    pressure: Number(event.pressure || 0),
    pointerType: event.pointerType || 'unknown',
    timeMs: Math.round(performance.now())
  });
  $('#gestureCount').textContent = gestureEvents.length + ' events';
}

function initialize() {
  $$('[data-tab]').forEach(button => button.addEventListener('click', () => setTab(button.dataset.tab)));
  $$('[data-material]').forEach(button => button.addEventListener('click', () => {
    activeMaterial = button.dataset.material;
    applyMaterials();
    setStatus('Material profile: ' + button.textContent.trim());
  }));

  ['surfaceDepth', 'cornerRadius', 'grainAmount', 'accentColor'].forEach(id => {
    $('#' + id).addEventListener('input', applyMaterials);
  });
  ['springMass', 'springStiffness', 'springDamping'].forEach(id => {
    $('#' + id).addEventListener('input', renderMotion);
  });

  $('#profilePreset').addEventListener('change', event => {
    const profile = event.target.value;
    if (profile === 'daylight') {
      $('#surfaceDepth').value = '42';
      $('#grainAmount').value = '8';
      $('#accentColor').value = '#FFD700';
    } else if (profile === 'low-power') {
      $('#surfaceDepth').value = '22';
      $('#grainAmount').value = '3';
      $('#accentColor').value = '#FFD700';
    } else {
      $('#surfaceDepth').value = '68';
      $('#grainAmount').value = '16';
      $('#accentColor').value = '#FFD700';
    }
    $('#previewWindow').dataset.lighting = profile;
    applyMaterials();
    setStatus('Adaptive profile loaded: ' + profile);
  });

  $('#viewportPreset').addEventListener('change', event => {
    const sizes = {
      studio: [1180, 620],
      laptop: [980, 620],
      compact: [760, 620],
      mobile: [390, 680]
    };
    const [width, height] = sizes[event.target.value];
    $('#previewWindow').style.width = 'min(100%, ' + width + 'px)';
    $('#previewWindow').style.minHeight = height + 'px';
    $('#previewWindow').classList.toggle('is-mobile', event.target.value === 'mobile');
    setStatus('Viewport profile: ' + width + ' × ' + height);
  });

  $('#stressToggle').addEventListener('click', () => {
    stressEnabled = !stressEnabled;
    renderStress();
    setStatus(stressEnabled ? 'Deterministic stress fixtures enabled' : 'Stress fixtures cleared');
  });

  $('#exportCss').addEventListener('click', () => {
    downloadFile('dak-ui-foundry.tokens.css', buildCssVariables(sourceTokens), 'text/css');
    setStatus('CSS token sheet exported');
  });
  $('#exportQss').addEventListener('click', () => {
    downloadFile('dak-ui-foundry.qss', buildQtStyleSheet(sourceTokens), 'text/plain');
    setStatus('Qt Style Sheet exported');
  });
  $('#exportJson').addEventListener('click', () => {
    downloadFile('dak-ui-foundry.tokens.json', JSON.stringify(sourceTokens, null, 2) + '\n', 'application/json');
    setStatus('Token JSON exported');
  });
  $('#exportMaterial').addEventListener('click', () => {
    const grain = Number($('#grainAmount').value) / 100;
    const svg = createMaterialSvg(activeMaterial, 20261221, grain);
    downloadFile('dak-material-' + activeMaterial + '.svg', svg, 'image/svg+xml');
    setStatus('Deterministic SVG material tile exported');
  });

  $('#resetFoundry').addEventListener('click', () => {
    $('#accentColor').value = '#FFD700';
    $('#surfaceDepth').value = '68';
    $('#cornerRadius').value = '20';
    $('#grainAmount').value = '16';
    $('#springMass').value = '1';
    $('#springStiffness').value = '260';
    $('#springDamping').value = '25';
    $('#profilePreset').value = 'studio';
    $('#viewportPreset').value = 'studio';
    $('#previewWindow').style.width = '';
    $('#previewWindow').style.minHeight = '';
    $('#previewWindow').classList.remove('is-mobile');
    $('#previewWindow').dataset.lighting = 'studio';
    activeMaterial = 'graphite';
    stressEnabled = false;
    renderStress();
    applyMaterials();
    renderMotion();
    setStatus('Foundry defaults restored');
  });

  $('#gestureRecord').addEventListener('click', () => {
    gestureRecording = !gestureRecording;
    if (gestureRecording) gestureEvents = [];
    $('#gestureRecord').textContent = gestureRecording ? 'Stop recording' : 'Record gesture';
    $('#gestureRecord').classList.toggle('is-recording', gestureRecording);
    setStatus(gestureRecording ? 'Recording pointer trajectory locally' : 'Gesture recording stopped');
  });
  $('#gestureExport').addEventListener('click', () => {
    downloadFile('dak-gesture-trace.json', JSON.stringify({
      schema: 'dak.ui-foundry.gesture.v1',
      events: gestureEvents
    }, null, 2) + '\n', 'application/json');
    setStatus('Gesture trajectory exported');
  });
  $('#previewWindow').addEventListener('pointerdown', recordPointerEvent);
  $('#previewWindow').addEventListener('pointermove', recordPointerEvent);
  $('#previewWindow').addEventListener('pointerup', recordPointerEvent);

  $('#copyLint').addEventListener('click', () => {
    const labels = $$('#previewWindow button, #previewWindow h2, #previewWindow h3')
      .map(element => element.textContent.trim())
      .filter(Boolean);
    const issues = validateCopyLabels(labels, 28).filter(item => !item.passed);
    $('#copyAudit').textContent = issues.length
      ? issues.length + ' labels exceed 28 characters'
      : 'Labels fit the 28-character microcopy budget';
    $('#copyAudit').classList.toggle('warning', issues.length > 0);
  });

  $('#runQualityAudit').addEventListener('click', () => {
    runAudit();
    setStatus('Contrast and interaction geometry audit completed');
  });

  applyMaterials();
  renderMotion();
  renderStress();
  setTab('materials');
}

async function bootstrap() {
  try {
    const response = await fetch('./dak.tokens.json', { cache: 'no-store' });
    if (!response.ok) throw new Error('Token preset could not be loaded (' + response.status + ').');
    sourceTokens = await response.json();
    initialize();
    setStatus('Foundry ready · local-only session');
  } catch (error) {
    setStatus('Foundry startup failed: ' + error.message);
  }
}

bootstrap();
