import { DATA_SCHEMA, MAX_ATTACHMENT_BYTES, MAX_BACKUP_BYTES, makeId, validateBackup } from './core.mjs';

const DB_NAME = 'duck-everyday-local';
const DB_VERSION = 1;
let dbPromise;
const memory = { records: new Map(), attachments: new Map() };
let persistenceMode = 'indexeddb';

function requestResult(request) {
  return new Promise((resolve, reject) => {
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error || new Error('Ошибка локального хранилища.'));
  });
}

function openDatabase() {
  if (!globalThis.indexedDB) {
    persistenceMode = 'memory';
    return Promise.resolve(null);
  }
  if (!dbPromise) {
    dbPromise = new Promise((resolve, reject) => {
      const request = indexedDB.open(DB_NAME, DB_VERSION);
      request.onupgradeneeded = () => {
        const db = request.result;
        if (!db.objectStoreNames.contains('records')) {
          const records = db.createObjectStore('records', { keyPath: 'id' });
          records.createIndex('appId', 'appId', { unique: false });
          records.createIndex('updatedAt', 'updatedAt', { unique: false });
        }
        if (!db.objectStoreNames.contains('attachments')) db.createObjectStore('attachments', { keyPath: 'id' });
      };
      request.onsuccess = () => resolve(request.result);
      request.onerror = () => reject(request.error || new Error('Не удалось открыть IndexedDB.'));
      request.onblocked = () => reject(new Error('Хранилище занято другой вкладкой. Закройте старые вкладки приложения и повторите.'));
    }).catch((error) => {
      dbPromise = null;
      persistenceMode = 'memory';
      console.warn('Duck Everyday storage fallback:', error);
      return null;
    });
  }
  return dbPromise;
}

async function transact(storeNames, mode, callback) {
  const db = await openDatabase();
  if (!db) return callback(null);
  return new Promise((resolve, reject) => {
    const tx = db.transaction(storeNames, mode);
    let result;
    try { result = callback(tx); } catch (error) { tx.abort(); reject(error); return; }
    tx.oncomplete = () => resolve(result);
    tx.onerror = () => reject(tx.error || new Error('Транзакция локального хранилища завершилась ошибкой.'));
    tx.onabort = () => reject(tx.error || new Error('Транзакция локального хранилища отменена.'));
  });
}

export async function initStore() {
  await openDatabase();
  return { mode: persistenceMode, durable: persistenceMode === 'indexeddb' };
}

export async function getAllRecords() {
  const db = await openDatabase();
  if (!db) return [...memory.records.values()];
  const tx = db.transaction('records', 'readonly');
  return requestResult(tx.objectStore('records').getAll());
}

export async function getRecords(appId) {
  const db = await openDatabase();
  if (!db) return [...memory.records.values()].filter((record) => record.appId === appId);
  const tx = db.transaction('records', 'readonly');
  return requestResult(tx.objectStore('records').index('appId').getAll(appId));
}

export async function putRecord(record) {
  const next = { ...record, updatedAt: new Date().toISOString() };
  const db = await openDatabase();
  if (!db) { memory.records.set(next.id, next); return next; }
  await transact(['records'], 'readwrite', (tx) => tx.objectStore('records').put(next));
  return next;
}

export async function deleteRecord(record) {
  const db = await openDatabase();
  if (!db) {
    memory.records.delete(record.id);
    if (record.attachmentId) memory.attachments.delete(record.attachmentId);
    return;
  }
  await transact(['records', 'attachments'], 'readwrite', (tx) => {
    tx.objectStore('records').delete(record.id);
    if (record.attachmentId) tx.objectStore('attachments').delete(record.attachmentId);
  });
}

export async function putAttachment(blob, name, kind) {
  if (!(blob instanceof Blob) || blob.size < 1 || blob.size > MAX_ATTACHMENT_BYTES) {
    throw new RangeError('Вложение должно быть непустым и не превышать 8 МиБ.');
  }
  const attachment = { id: makeId('file'), blob, name: String(name || 'attachment'), kind: String(kind || blob.type || 'application/octet-stream'), size: blob.size, createdAt: new Date().toISOString() };
  const db = await openDatabase();
  if (!db) { memory.attachments.set(attachment.id, attachment); return attachment.id; }
  await transact(['attachments'], 'readwrite', (tx) => tx.objectStore('attachments').put(attachment));
  return attachment.id;
}

export async function getAttachment(id) {
  if (!id) return null;
  const db = await openDatabase();
  if (!db) return memory.attachments.get(id) || null;
  const tx = db.transaction('attachments', 'readonly');
  return (await requestResult(tx.objectStore('attachments').get(id))) || null;
}

export async function getAllAttachments() {
  const db = await openDatabase();
  if (!db) return [...memory.attachments.values()];
  const tx = db.transaction('attachments', 'readonly');
  return requestResult(tx.objectStore('attachments').getAll());
}

function bytesToBase64(bytes) {
  let binary = '';
  const chunkSize = 0x8000;
  for (let index = 0; index < bytes.length; index += chunkSize) {
    binary += String.fromCharCode(...bytes.subarray(index, index + chunkSize));
  }
  return btoa(binary);
}

function base64ToBytes(base64) {
  const binary = atob(base64);
  const bytes = new Uint8Array(binary.length);
  for (let index = 0; index < binary.length; index += 1) bytes[index] = binary.charCodeAt(index);
  return bytes;
}

export async function exportBackup() {
  const records = await getAllRecords();
  const attachments = await getAllAttachments();
  let totalBytes = 0;
  const packed = [];
  for (const item of attachments) {
    const bytes = new Uint8Array(await item.blob.arrayBuffer());
    totalBytes += bytes.byteLength;
    if (totalBytes > MAX_BACKUP_BYTES) throw new RangeError('Вложения превышают лимит резервной копии 24 МиБ. Экспортируйте меньше файлов.');
    packed.push({ id: item.id, name: item.name, kind: item.kind, size: item.size, base64: bytesToBase64(bytes) });
  }
  return { schema: DATA_SCHEMA, exportedAt: new Date().toISOString(), records, attachments: packed };
}

export async function importBackup(snapshot) {
  validateBackup(snapshot);
  const attachments = snapshot.attachments.map((item) => {
    const bytes = base64ToBytes(item.base64);
    if (bytes.byteLength !== item.size || bytes.byteLength > MAX_ATTACHMENT_BYTES) throw new RangeError('Размер вложения не совпадает с манифестом или превышает 8 МиБ.');
    return { id: item.id, name: item.name, kind: item.kind, size: item.size, blob: new Blob([bytes], { type: item.kind }), createdAt: new Date().toISOString() };
  });
  const db = await openDatabase();
  if (!db) {
    memory.records.clear();
    memory.attachments.clear();
    snapshot.records.forEach((record) => memory.records.set(record.id, record));
    attachments.forEach((item) => memory.attachments.set(item.id, item));
    return;
  }
  await transact(['records', 'attachments'], 'readwrite', (tx) => {
    const recordStore = tx.objectStore('records');
    const fileStore = tx.objectStore('attachments');
    recordStore.clear();
    fileStore.clear();
    snapshot.records.forEach((record) => recordStore.put(record));
    attachments.forEach((item) => fileStore.put(item));
  });
}

export async function clearAllData() {
  const db = await openDatabase();
  if (!db) { memory.records.clear(); memory.attachments.clear(); return; }
  await transact(['records', 'attachments'], 'readwrite', (tx) => {
    tx.objectStore('records').clear();
    tx.objectStore('attachments').clear();
  });
}