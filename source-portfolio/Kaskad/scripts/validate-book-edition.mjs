import { createHash } from 'node:crypto';
import { mkdir, readFile, writeFile } from 'node:fs/promises';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const manifestPath = path.join(root, 'book', 'edition.v1.json');
const buildRequested = process.argv.includes('--build');

function fail(message) {
  console.error('BOOK-PREFLIGHT ERROR: ' + message);
  process.exitCode = 1;
}

function resolveInsideRepository(relativePath, label) {
  if (typeof relativePath !== 'string' || relativePath.length === 0 || path.isAbsolute(relativePath)) {
    fail(label + ' must be a non-empty repository-relative path');
    return null;
  }

  const absolutePath = path.resolve(root, relativePath);
  const relative = path.relative(root, absolutePath);
  if (relative === '..' || relative.startsWith('..' + path.sep) || path.isAbsolute(relative)) {
    fail(label + ' escapes the repository: ' + relativePath);
    return null;
  }
  return absolutePath;
}

async function readRepoFile(relativePath, label) {
  const absolutePath = resolveInsideRepository(relativePath, label);
  if (!absolutePath) return null;
  try {
    return await readFile(absolutePath, 'utf8');
  } catch {
    fail(label + ' does not exist or cannot be read: ' + relativePath);
    return null;
  }
}

function sha256(value) {
  return createHash('sha256').update(value, 'utf8').digest('hex');
}

function isInsideBookBuild(relativePath) {
  return typeof relativePath === 'string'
    && relativePath.startsWith('book/build/')
    && !relativePath.split('/').includes('..');
}

async function main() {
  let manifestText;
  let manifest;
  try {
    manifestText = await readFile(manifestPath, 'utf8');
    manifest = JSON.parse(manifestText);
  } catch (error) {
    fail('cannot read or parse book/edition.v1.json: ' + error.message);
    return;
  }

  if (manifest.schema_version !== '1.0.0') fail('unsupported schema_version');
  if (manifest.identity?.project?.id !== 'KASKAD') fail('project identity must be KASKAD');
  if (manifest.identity?.institute?.id !== 'KASKAD-ISM') fail('the Institute identity must remain KASKAD-ISM');
  if (manifest.identity?.book_series?.id !== 'KASKAD-MATHEMATICAL-LIBRARY') fail('the book-series identity must remain KASKAD-MATHEMATICAL-LIBRARY');
  if (manifest.identity?.institute?.legal_entity_claimed !== false) fail('legal-entity status must not be claimed without external evidence');
  if (manifest.identity?.book_series?.legal_publisher_claimed !== false) fail('a separate legal publisher must not be claimed without external evidence');

  const volume = manifest.volume ?? {};
  if (!volume.id || !volume.title || !volume.subtitle || !volume.author_id) fail('volume metadata is incomplete');
  if (volume.edition_status !== 'editorial-preparation') fail('the first volume must remain editorial-preparation at this stage');
  if (volume.isbn !== null || volume.doi !== null || volume.public_release_tag !== null) fail('ISBN, DOI, and public release tag must remain null until verified evidence exists');

  const authors = await readRepoFile('AUTHORS.md', 'author registry');
  if (authors && !authors.includes(volume.author_id)) fail('author_id is not listed in AUTHORS.md: ' + volume.author_id);
  await readRepoFile(volume.license_source, 'license source');
  await readRepoFile(volume.rights_policy, 'rights policy');
  await readRepoFile(manifest.identity?.institute?.charter_path, 'Institute charter');

  if (!Array.isArray(manifest.sources) || manifest.sources.length === 0) {
    fail('sources must be a non-empty array');
    return;
  }

  const ids = new Set();
  const paths = new Set();
  const orders = new Set();
  const loaded = [];
  const fullText = [];

  for (const source of manifest.sources) {
    if (!source.id || !source.path || !source.role || !Number.isInteger(source.order)) {
      fail('each source requires id, path, role, inclusion, and integer order');
      continue;
    }
    if (ids.has(source.id)) fail('duplicate source id: ' + source.id);
    if (paths.has(source.path)) fail('duplicate source path: ' + source.path);
    if (orders.has(source.order)) fail('duplicate source order: ' + source.order);
    ids.add(source.id);
    paths.add(source.path);
    orders.add(source.order);

    if (!['full-text', 'reference-only'].includes(source.inclusion)) {
      fail('unsupported inclusion mode for ' + source.id);
    }
    const text = await readRepoFile(source.path, 'source ' + source.id);
    if (text !== null) loaded.push({ ...source, text, sha256: sha256(text) });
    if (source.inclusion === 'full-text') fullText.push(source);
  }

  if (fullText.length !== 1) fail('the initial volume must have exactly one full-text canonical source');
  if (fullText.length === 1 && fullText[0].path !== volume.canonical_source) {
    fail('canonical_source must match the only full-text source');
  }

  const build = manifest.build ?? {};
  if (!isInsideBookBuild(build.draft_output)) fail('draft_output must be inside book/build/');
  if (!isInsideBookBuild(build.provenance_output)) fail('provenance_output must be inside book/build/');
  if (build.public_release_enabled !== false) fail('public release must remain disabled until a separate release gate exists');
  if (!Array.isArray(build.public_formats_enabled) || build.public_formats_enabled.length !== 0) {
    fail('public output formats must remain disabled until format-specific validation exists');
  }

  if (process.exitCode) return;

  console.log('BOOK-PREFLIGHT OK');
  console.log('Series: ' + manifest.identity.book_series.name);
  console.log('Volume: ' + volume.title + ' — ' + volume.edition_version);
  console.log('Canonical source: ' + volume.canonical_source);
  console.log('Reference-only sources: ' + loaded.filter(item => item.inclusion === 'reference-only').length);
  console.log('Public release: disabled');

  if (!buildRequested) return;

  const mainSource = loaded.find(item => item.inclusion === 'full-text');
  const manuscriptPath = resolveInsideRepository(build.draft_output, 'build.draft_output');
  const provenancePath = resolveInsideRepository(build.provenance_output, 'build.provenance_output');
  if (!mainSource || !manuscriptPath || !provenancePath) {
    fail('cannot resolve manuscript output paths or canonical source');
    return;
  }

  const references = loaded
    .filter(item => item.inclusion === 'reference-only')
    .sort((a, b) => a.order - b.order)
    .map(item => {
      const target = path.relative(path.dirname(manuscriptPath), resolveInsideRepository(item.path, item.id)).split(path.sep).join('/');
      return '- [' + item.path + '](' + target + ') — ' + item.role;
    });

  const cover = [
    '# ' + volume.title,
    '',
    '## ' + volume.subtitle,
    '',
    '**Серия:** ' + manifest.identity.book_series.name,
    '',
    '**Авторский идентификатор:** ' + volume.author_id,
    '',
    '**Редакция:** ' + volume.edition_version + ' (редакционная подготовка; не публичный выпуск)',
    '',
    '**Язык исходной рукописи:** ' + volume.language,
    '',
    '**Канонический источник:** ' + volume.canonical_source,
    '',
    '> Эта рукопись собрана автоматически из канонического источника. Редакционный статус книги не является оценкой истинности или независимой проверки содержащихся в ней математических утверждений.',
    '',
    '---',
    ''
  ].join('\n');

  const referenceSection = [
    '',
    '---',
    '',
    '## Сопутствующие математические источники',
    '',
    'Эти документы не дублируются в основном тексте; они доступны как нормативные и критические материалы для читателя.',
    '',
    ...references,
    ''
  ].join('\n');

  const manuscript = cover + mainSource.text.trimEnd() + referenceSection;
  const provenance = {
    schema_version: '1.0.0',
    series_id: manifest.identity.book_series.id,
    volume_id: volume.id,
    edition_version: volume.edition_version,
    edition_status: volume.edition_status,
    source_revision: process.env.GITHUB_SHA || 'working-tree',
    manifest_sha256: sha256(manifestText),
    manuscript_sha256: sha256(manuscript),
    sources: loaded.map(item => ({
      id: item.id,
      path: item.path,
      role: item.role,
      inclusion: item.inclusion,
      order: item.order,
      sha256: item.sha256
    }))
  };

  await mkdir(path.dirname(manuscriptPath), { recursive: true });
  await mkdir(path.dirname(provenancePath), { recursive: true });
  await writeFile(manuscriptPath, manuscript, 'utf8');
  await writeFile(provenancePath, JSON.stringify(provenance, null, 2) + '\n', 'utf8');

  console.log('Review manuscript: ' + path.relative(root, manuscriptPath));
  console.log('Provenance manifest: ' + path.relative(root, provenancePath));
}

main().catch(error => fail(error && error.stack ? error.stack : String(error)));
