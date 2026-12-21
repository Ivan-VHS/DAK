import test from 'node:test';
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';

const read = (path) => readFile(new URL(path, import.meta.url), 'utf8');

test('UI Foundry exposes a bounded native layout contract', async () => {
  const header = await read('../desktop-native/ui-foundry/include/dak/ui_foundry_layout.h');
  const source = await read('../desktop-native/ui-foundry/src/ui_foundry_layout.c');

  assert.match(header, /DAK_UI_FOUNDRY_MAX_NODES\s+256u/);
  assert.match(header, /DAK_UI_FLOW_GRID/);
  assert.match(header, /pixel_width/);
  assert.match(source, /node_count > DAK_UI_FOUNDRY_MAX_NODES/);
  assert.match(source, /memcpy\(output, temporary/);
  assert.doesNotMatch(source, /\b(malloc|calloc|realloc)\s*\(/);
});

test('native scene studio contains reusable material and interaction primitives', async () => {
  const [cmake, main, surface, depth, fold, button, adapter, theme] = await Promise.all([
    read('../desktop-native/ui-foundry/CMakeLists.txt'),
    read('../desktop-native/ui-foundry/qml/Main.qml'),
    read('../desktop-native/ui-foundry/qml/components/MaterialSurface.qml'),
    read('../desktop-native/ui-foundry/qml/components/DepthCard.qml'),
    read('../desktop-native/ui-foundry/qml/components/FoldSurface.qml'),
    read('../desktop-native/ui-foundry/qml/components/PrismButton.qml'),
    read('../desktop-native/ui-foundry/src/foundry_layout_engine.cpp'),
    read('../desktop-native/ui-foundry/qml/components/Theme.qml'),
  ]);

  assert.match(cmake, /Qt6::Quick/);
  assert.match(main, /LayoutEngine/);
  assert.match(surface, /property string material/);
  assert.match(depth, /elevation/);
  assert.match(fold, /ShapePath/);
  assert.match(button, /Accessible\.role/);
  assert.match(adapter, /dak_ui_foundry_layout/);
  assert.match(theme, /property color accent: "#FFE600"/);
  assert.match(adapter, /sourceNodes\.size\(\) > static_cast<qsizetype>\(DAK_UI_FOUNDRY_MAX_NODES\)/);
});

test('scene studio remains explicitly host-side and respects reduced visual noise', async () => {
  const docs = await read('../docs/UI_FOUNDRY_RENDERER_V1.md');
  const main = await read('../desktop-native/ui-foundry/qml/Main.qml');

  assert.match(docs, /host-side/);
  assert.match(docs, /kernel compositor/i);
  assert.match(docs, /C11/);
  assert.match(main, /theme\.accent/);
  assert.match(main, /theme\.page/);
  assert.doesNotMatch(main, /NumberAnimation|RotationAnimation|SequentialAnimation/);
});
