import {
  makeId, parseMoney, formatMoney, calculateBalances, simplifyDebts,
  forecastRecurring, monthlyEquivalent, warrantyState, buildShoppingList,
  composeCommuteQueue,
} from './core.mjs';
import {
  initStore, getAllRecords, getRecords, putRecord, deleteRecord,
  putAttachment, getAttachment, exportBackup, importBackup, clearAllData,
} from './storage.mjs';

const $ = (selector, root = document) => root.querySelector(selector);
const $$ = (selector, root = document) => [...root.querySelectorAll(selector)];
const dateOnly = (date = new Date()) => `${date.getFullYear()}-${String(date.getMonth() + 1).padStart(2, '0')}-${String(date.getDate()).padStart(2, '0')}`;
const addDays = (date, days) => {
  const value = new Date(`${date}T12:00:00.000Z`);
  value.setUTCDate(value.getUTCDate() + days);
  return value.toISOString().slice(0, 10);
};
const escapeHtml = (value) => String(value ?? '').replace(/[&<>"']/g, (char) => ({
  '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;',
}[char]));
const money = (value) => formatMoney(Number(value) || 0, 'UAH', 'uk-UA');
const initials = (text) => String(text || '?').trim().slice(0, 1).toLocaleUpperCase('uk-UA');

const APPS = [
  { id: 'splitrent', name: 'SplitRent', subtitle: 'Спільний дім без суперечок', icon: '↗', color: 'amber', description: 'Комунальні платежі, ремонт, депозити та точний баланс між сусідами.', accent: 'Паперовий ledger',
    fields: [
      ['title', 'Витрата', 'text', 'Наприклад, комунальні послуги'], ['amount', 'Сума, ₴', 'money', '0.00'],
      ['payer', 'Хто сплатив', 'text', 'Ім’я платника'], ['participants', 'Ділять витрату', 'text', 'Аня, Марк, Іра'],
      ['category', 'Категорія', 'select', '', ['Комунальні', 'Оренда', 'Ремонт', 'Побут', 'Інше']], ['date', 'Дата', 'date', ''],
    ] },
  { id: 'receiptpulse', name: 'ReceiptPulse', subtitle: 'Гарантії під контролем', icon: '◷', color: 'mint', description: 'Чеки, строки повернення й гарантії в одному локальному сейфі.', accent: 'Warranty vault',
    fields: [
      ['product', 'Покупка', 'text', 'Назва товару'], ['merchant', 'Магазин', 'text', 'Продавець'],
      ['amount', 'Вартість, ₴', 'money', '0.00'], ['purchaseDate', 'Дата покупки', 'date', ''],
      ['returnUntil', 'Повернення до', 'date', ''], ['warrantyUntil', 'Гарантія до', 'date', ''],
      ['note', 'Номер чека / примітка', 'text', 'Необов’язково'], ['attachment', 'Фото чека', 'file', 'image/*'],
    ] },
  { id: 'commuteaudio', name: 'CommuteAudio', subtitle: 'Звук, підігнаний під дорогу', icon: '♫', color: 'violet', description: 'Збирай короткі аудіоблоки в маршрут за хвилинами та слухай без мережі.', accent: 'Timeline player',
    fields: [
      ['route', 'Маршрут', 'text', 'Наприклад, Дім → Робота'], ['minutes', 'Час у дорозі, хв', 'number', '25'],
      ['clipTitle', 'Аудіоблок', 'text', 'Назва розбору / епізоду'], ['clipMinutes', 'Тривалість блоку, хв', 'number', '5'],
      ['position', 'Позиція в черзі', 'number', '1'], ['audio', 'Локальний аудіофайл', 'file', 'audio/*'],
    ] },
  { id: 'shiftswap', name: 'ShiftSwap', subtitle: 'Справедливий обмін змінами', icon: '⇄', color: 'coral', description: 'Календар змін, запити на обмін і локальне підтвердження менеджера.', accent: 'Shift exchange',
    fields: [
      ['role', 'Зміна / роль', 'text', 'Бариста · ранкова'], ['location', 'Локація', 'text', 'Кафе / склад / клініка'],
      ['employee', 'Працівник', 'text', 'Ім’я'], ['date', 'Дата', 'date', ''],
      ['start', 'Початок', 'time', '09:00'], ['end', 'Кінець', 'time', '17:00'], ['note', 'Примітка', 'text', 'Необов’язково'],
    ] },
  { id: 'rentcheck', name: 'RentCheck AR', subtitle: 'Огляд із доказами', icon: '⌖', color: 'blue', description: 'Приймання квартири чи авто: зона, стан, фото, нотатка та акт.', accent: 'Inspection map',
    fields: [
      ['location', 'Об’єкт', 'text', 'Адреса або авто'], ['room', 'Приміщення / зона', 'text', 'Кухня, кімната, кузов'],
      ['zone', 'Ділянка', 'text', 'Стіна, підлога, вікно'], ['item', 'Що перевіряємо', 'text', 'Наприклад, стан покриття'],
      ['condition', 'Стан', 'select', '', ['Добре', 'Є зауваження', 'Пошкодження', 'Не перевірено']],
      ['note', 'Опис / показники', 'textarea', 'Додайте деталі'], ['photo', 'Фото доказу', 'file', 'image/*'],
    ] },
  { id: 'mealslot', name: 'MealSlot', subtitle: 'Вечеря з того, що вже є', icon: '◒', color: 'olive', description: 'Комора, рецепти, план вечері й автоматичний список докупок.', accent: 'Pantry planner',
    fields: [
      ['name', 'Продукт', 'text', 'Наприклад, рис'], ['quantity', 'Кількість', 'number', '1'],
      ['unit', 'Одиниця', 'select', '', ['шт.', 'г', 'кг', 'мл', 'л', 'пачка']], ['expires', 'Придатне до', 'date', ''],
    ] },
  { id: 'subguard', name: 'SubGuard', subtitle: 'Передплати без сюрпризів', icon: '⌁', color: 'indigo', description: 'Пробні періоди, регулярні платежі та прогноз навантаження на 90 днів.', accent: 'Cash-flow radar',
    fields: [
      ['service', 'Сервіс', 'text', 'Назва підписки'], ['amount', 'Сума, ₴', 'money', '0.00'],
      ['period', 'Період оплати', 'select', '', ['Щотижня', 'Щомісяця', 'Щокварталу', 'Щороку', 'Одноразово']],
      ['nextCharge', 'Наступне списання', 'date', ''], ['status', 'Статус', 'select', '', ['Активна', 'Пробний період', 'Призупинена', 'Скасована']],
      ['trialEnds', 'Кінець пробного періоду', 'date', ''], ['category', 'Категорія', 'text', 'Робота, розваги, хмара…'],
    ] },
  { id: 'fieldnotes', name: 'FieldNotes Offline', subtitle: 'Польові нотатки, навіть без мережі', icon: '◉', color: 'teal', description: 'Голосові записи, текстова розшифровка, об’єкти та миттєвий локальний експорт.', accent: 'Offline notebook',
    fields: [
      ['title', 'Нотатка', 'text', 'Що потрібно зафіксувати?'], ['site', 'Об’єкт / місце', 'text', 'Будівля, обладнання, ділянка'],
      ['tags', 'Теги', 'text', 'огляд, кабель, замір'], ['transcript', 'Текст / розшифровка', 'textarea', 'Запишіть спостереження або вставте транскрипт'],
      ['audio', 'Аудіофайл (необов’язково)', 'file', 'audio/*'],
    ] },
  { id: 'petvitals', name: 'PetVitals', subtitle: 'Історія турботи про улюбленця', icon: '♡', color: 'rose', description: 'Вакцинації, вага, симптоми, візити та підготовка даних для ветеринара.', accent: 'Care timeline',
    fields: [
      ['pet', 'Ім’я улюбленця', 'text', 'Наприклад, Міла'], ['eventType', 'Подія', 'select', '', ['Вага', 'Вакцинація', 'Симптом', 'Візит', 'Ліки', 'Інше']],
      ['date', 'Дата', 'date', ''], ['weight', 'Вага, кг', 'number', 'Необов’язково'], ['details', 'Нотатка', 'textarea', 'Доза, реакція, запитання ветеринару'],
    ] },
  { id: 'eventsplit', name: 'EventSplit', subtitle: 'Спільний бюджет без хаосу', icon: '◈', color: 'plum', description: 'Поїздка, весілля чи подія: ліміти, витрати, внески та граф боргів.', accent: 'Group ledger',
    fields: [
      ['event', 'Подія', 'text', 'Наприклад, поїздка до Львова'], ['category', 'Категорія', 'select', '', ['Житло', 'Транспорт', 'Їжа', 'Квитки', 'Декор', 'Інше']],
      ['budget', 'Загальний бюджет, ₴', 'money', 'Необов’язково'], ['amount', 'Витрата, ₴', 'money', '0.00'],
      ['payer', 'Хто сплатив', 'text', 'Ім’я'], ['participants', 'Учасники поділу', 'text', 'Аня, Марк, Іра'], ['date', 'Дата', 'date', ''],
    ] },
];

const RECIPES = [
  { id: 'pasta', name: 'Паста з томатами', minutes: 20, ingredients: [{ name: 'паста', quantity: 250, unit: 'г' }, { name: 'томати', quantity: 2, unit: 'шт.' }, { name: 'часник', quantity: 2, unit: 'шт.' }] },
  { id: 'omelette', name: 'Омлет із зеленню', minutes: 10, ingredients: [{ name: 'яйця', quantity: 3, unit: 'шт.' }, { name: 'молоко', quantity: 80, unit: 'мл' }, { name: 'зелень', quantity: 1, unit: 'пучок' }] },
  { id: 'rice', name: 'Рисова миска', minutes: 25, ingredients: [{ name: 'рис', quantity: 180, unit: 'г' }, { name: 'курка', quantity: 250, unit: 'г' }, { name: 'огірок', quantity: 1, unit: 'шт.' }] },
  { id: 'salad', name: 'Салат із квасолею', minutes: 12, ingredients: [{ name: 'квасоля', quantity: 1, unit: 'пачка' }, { name: 'огірок', quantity: 1, unit: 'шт.' }, { name: 'томати', quantity: 2, unit: 'шт.' }] },
];

const state = { activeApp: 'dashboard', records: [], storageMode: 'indexeddb', pendingAudio: null, recorder: null, recordingStream: null, demoRecipes: [] };
const root = $('#workspace');
const nav = $('#appNavigation');
const search = $('#appSearch');
const toast = $('#toast');
let toastTimer;

function toastMessage(message, tone = 'normal') {
  toast.textContent = message;
  toast.dataset.tone = tone;
  toast.classList.add('visible');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toast.classList.remove('visible'), 3200);
}

function byApp(appId) { return state.records.filter((record) => record.appId === appId).sort((a, b) => b.createdAt.localeCompare(a.createdAt)); }
function getApp(appId) { return APPS.find((app) => app.id === appId); }
function statusBadge(label, status = 'neutral') { return `<span class="status-badge ${escapeHtml(status)}">${escapeHtml(label)}</span>`; }

function seedExamples() {
  const today = dateOnly();
  const common = (appId, data) => ({ id: makeId('demo'), appId, data, demo: true, createdAt: new Date().toISOString(), updatedAt: new Date().toISOString() });
  return [
    common('splitrent', { title: 'Комунальні послуги', amountMinor: 385000, payer: 'Аня', participants: ['Аня', 'Марк', 'Іра'], category: 'Комунальні', date: today }),
    common('splitrent', { title: 'Побутові дрібниці', amountMinor: 126500, payer: 'Марк', participants: ['Аня', 'Марк', 'Іра'], category: 'Побут', date: today }),
    common('receiptpulse', { product: 'Навушники', merchant: 'Приклад магазину', amountMinor: 249900, purchaseDate: today, returnUntil: addDays(today, 8), warrantyUntil: addDays(today, 365), note: 'Демонстраційний чек' }),
    common('commuteaudio', { route: 'Дім → Робота', minutes: 24, clipTitle: 'Короткий розбір дня', clipMinutes: 8, position: 1 }),
    common('commuteaudio', { route: 'Дім → Робота', minutes: 24, clipTitle: 'Музична пауза', clipMinutes: 12, position: 2 }),
    common('shiftswap', { role: 'Ранкова зміна', location: 'Кав’ярня · Центр', employee: 'Марко', date: addDays(today, 2), start: '08:00', end: '16:00', status: 'requested', note: 'Потрібен обмін на вечірню' }),
    common('rentcheck', { location: 'Квартира · приклад', room: 'Кухня', zone: 'Стільниця', item: 'Стан поверхні', condition: 'Є зауваження', note: 'На куті є подряпина. Зафіксувати в акті.', completed: false }),
    common('mealslot', { name: 'Рис', quantity: 400, unit: 'г', expires: addDays(today, 90) }),
    common('mealslot', { name: 'Яйця', quantity: 4, unit: 'шт.', expires: addDays(today, 12) }),
    common('mealslot', { name: 'Томати', quantity: 1, unit: 'шт.', expires: addDays(today, 5) }),
    common('subguard', { service: 'Музичний сервіс', amountMinor: 19900, period: 'month', nextCharge: addDays(today, 5), status: 'active', category: 'Розваги' }),
    common('subguard', { service: 'Хмарне сховище', amountMinor: 89900, period: 'year', nextCharge: addDays(today, 32), status: 'active', category: 'Робота' }),
    common('fieldnotes', { title: 'Огляд щита · корпус B', site: 'Об’єкт B', tags: ['огляд', 'електрика'], transcript: 'Приклад: маркування кабелів читабельне. Потрібно повторно перевірити кріплення після знеструмлення.' }),
    common('petvitals', { pet: 'Міла', eventType: 'Вага', date: today, weight: 4.2, details: 'Демонстраційний запис для прикладу таймлайну.' }),
    common('petvitals', { pet: 'Міла', eventType: 'Вакцинація', date: addDays(today, -60), details: 'Приклад події. Перевіряйте реальні документи ветеринара.' }),
    common('eventsplit', { event: 'Вікенд із друзями', category: 'Житло', budgetMinor: 900000, amountMinor: 540000, payer: 'Іра', participants: ['Іра', 'Олег', 'Ніна'], date: today }),
  ];
}

async function loadWorkspace() {
  const storage = await initStore();
  state.storageMode = storage.mode;
  state.records = await getAllRecords();
  const marker = state.records.find((record) => record.appId === '__meta__' && record.data?.seeded === true);
  if (!marker) {
    const examples = seedExamples();
    for (const record of examples) await putRecord(record);
    await putRecord({ id: 'workspace-seed-marker', appId: '__meta__', data: { seeded: true }, createdAt: new Date().toISOString() });
    state.records = await getAllRecords();
  }
}

function renderNavigation() {
  const groups = [
    { label: 'ОГЛЯД', items: [{ id: 'dashboard', name: 'Огляд', icon: '⌂', color: 'neutral' }] },
    { label: 'ПОВСЯКДЕННЕ', items: APPS.slice(0, 6) },
    { label: 'КОНТРОЛЬ І ТУРБОТА', items: APPS.slice(6) },
  ];
  nav.innerHTML = groups.map((group) => `
    <div class="nav-group"><div class="nav-label">${group.label}</div>
      ${group.items.map((app) => `<button class="nav-link ${state.activeApp === app.id ? 'active' : ''}" data-app-id="${app.id}" type="button"><span class="nav-icon ${app.color}">${escapeHtml(app.icon)}</span><span><strong>${escapeHtml(app.name)}</strong><small>${escapeHtml(app.subtitle || 'Ваш простір')}</small></span><span class="nav-arrow">↗</span></button>`).join('')}
    </div>`).join('');
}

function recordTitle(record) {
  const data = record.data || {};
  if (record.appId === 'petvitals') return [data.pet, data.eventType].filter(Boolean).join(' · ') || 'Подія';
  return data.title || data.product || data.clipTitle || data.role || data.item || data.name || data.service || data.site || data.event || 'Запис';
}

function summaryFor(appId, records) {
  if (appId === 'splitrent' || appId === 'eventsplit') {
    const balances = calculateBalances(records.map((record) => ({ amountMinor: record.data.amountMinor || 0, payer: record.data.payer, participants: record.data.participants || [] })));
    const transfers = simplifyDebts(balances);
    const total = records.reduce((sum, record) => sum + (record.data.amountMinor || 0), 0);
    return { main: money(total), label: 'Внесено витрат', detail: `${transfers.length} взаємних переказів для балансу`, transfers, balances };
  }
  if (appId === 'receiptpulse') {
    const urgent = records.filter((record) => ['soon', 'expired'].includes(warrantyState(record.data).state)).length;
    return { main: String(records.length), label: 'Чеків у сейфі', detail: `${urgent} строків потребують уваги` };
  }
  if (appId === 'commuteaudio') {
    const mins = records.reduce((sum, record) => sum + (Number(record.data.clipMinutes) || 0), 0);
    return { main: `${mins} хв`, label: 'Аудіо в бібліотеці', detail: `${records.filter((record) => record.attachmentId).length} локальних файлів` };
  }
  if (appId === 'shiftswap') {
    const requested = records.filter((record) => record.data.status === 'requested').length;
    return { main: String(requested), label: 'Запитів на підтвердження', detail: 'Локальна черга обміну змінами' };
  }
  if (appId === 'rentcheck') {
    const done = records.filter((record) => record.data.completed).length;
    return { main: `${done}/${records.length}`, label: 'Пункти огляду завершені', detail: 'Підтверджуйте кожну ділянку окремо' };
  }
  if (appId === 'mealslot') {
    const missing = buildShoppingList(state.demoRecipes, records.map((record) => record.data));
    return { main: String(records.length), label: 'Позицій у коморі', detail: `${missing.length} інгредієнтів у списку докупок`, shopping: missing };
  }
  if (appId === 'subguard') {
    const events = forecastRecurring(records.map((record) => ({ ...record.data, amountMinor: record.data.amountMinor || 0 })), dateOnly(), 90);
    const total = events.reduce((sum, event) => sum + event.amountMinor, 0);
    return { main: money(total), label: 'Прогноз на 90 днів', detail: `${events.length} очікуваних списань / завершень`, events };
  }
  if (appId === 'fieldnotes') {
    return { main: String(records.length), label: 'Польових нотаток', detail: `${records.filter((record) => record.attachmentId).length} мають аудіовкладення` };
  }
  if (appId === 'petvitals') {
    const pets = new Set(records.map((record) => record.data.pet).filter(Boolean));
    return { main: String(pets.size), label: 'Профілів улюбленців', detail: `${records.length} подій у таймлайні` };
  }
  return { main: String(records.length), label: 'Витрат у події', detail: 'Розподіл витрат між учасниками' };
}

function renderDashboard() {
  const totalRecords = state.records.filter((record) => record.appId !== '__meta__').length;
  const dueSubscriptions = summaryFor('subguard', byApp('subguard'));
  const urgentReceipts = summaryFor('receiptpulse', byApp('receiptpulse'));
  root.innerHTML = `
    <section class="hero-panel">
      <div class="hero-copy"><div class="eyebrow"><span class="pulse-dot"></span> ВАШ ЛОКАЛЬНИЙ НАБІР ІНСТРУМЕНТІВ</div>
        <h1>Речі в порядку.<br><em>Голова вільна.</em></h1>
        <p>Десять невеликих продуктів для дому, роботи, поїздок і турботи. Без акаунтів, реклами та прихованої синхронізації.</p>
        <div class="hero-actions"><button class="button primary" data-open-app="splitrent">Відкрити облік дому <span>↗</span></button><button class="button secondary" data-open-app="receiptpulse">Знайти чек <span>⌕</span></button></div>
      </div>
      <div class="hero-visual" aria-hidden="true"><div class="hero-orbit orbit-one"></div><div class="hero-orbit orbit-two"></div><div class="hero-glyph">D<span>+</span></div><div class="hero-note note-top">LOCAL FIRST <b>●</b></div><div class="hero-note note-bottom">10 ПРОСТОРІВ <b>01—10</b></div></div>
      <div class="hero-foot"><span>ДАНІ ЛИШАЮТЬСЯ НА ЦЬОМУ ПРИСТРОЇ</span><span>КЕРУЄТЕ ВИ · НЕ СЕРВЕР</span></div>
    </section>
    <section class="stats-grid">
      <article class="stat-card"><span>Записів у робочому просторі</span><strong>${totalRecords}</strong><small>Поточний локальний профіль</small></article>
      <article class="stat-card"><span>Прогноз підписок · 90 днів</span><strong>${dueSubscriptions.main}</strong><small>${dueSubscriptions.detail}</small></article>
      <article class="stat-card"><span>Гарантійний сейф</span><strong>${urgentReceipts.main}</strong><small>${urgentReceipts.detail}</small></article>
      <article class="stat-card"><span>Стан сховища</span><strong>${state.storageMode === 'indexeddb' ? 'OK' : 'RAM'}</strong><small>${state.storageMode === 'indexeddb' ? 'IndexedDB · локально' : 'Тимчасовий режим · експорт важливий'}</small></article>
    </section>
    <section class="section-heading"><div><div class="eyebrow">КАТАЛОГ</div><h2>Де потрібен порядок?</h2></div><span class="section-caption">Оберіть інструмент · кожен має власний сценарій</span></section>
    <section class="app-grid">${APPS.map((app, index) => {
      const summary = summaryFor(app.id, byApp(app.id));
      return `<button class="app-card ${app.color}" data-open-app="${app.id}" type="button"><span class="app-card-top"><span class="app-icon">${escapeHtml(app.icon)}</span><span class="app-number">${String(index + 1).padStart(2, '0')}</span></span><strong>${escapeHtml(app.name)}</strong><span class="app-subtitle">${escapeHtml(app.subtitle)}</span><p>${escapeHtml(app.description)}</p><span class="app-card-bottom"><span>${escapeHtml(summary.main)} <small>${escapeHtml(summary.label)}</small></span><i>↗</i></span></button>`;
    }).join('')}</section>
    <section class="bottom-note"><div><span class="note-icon">⌘</span><div><strong>Ваші дані — ваші.</strong><p>Зробіть резервну копію або перенесіть профіль на інший пристрій у будь-який момент.</p></div></div><button class="button outline" data-action="export">Експортувати дані ↗</button></section>
  `;
}

function fieldMarkup([name, label, type, placeholder, options]) {
  const required = !['note', 'tags', 'trialEnds', 'weight', 'budget', 'attachment', 'audio', 'photo'].includes(name);
  const common = `name="${name}" ${required ? 'required' : ''} placeholder="${escapeHtml(placeholder || '')}"`;
  if (type === 'select') return `<label class="field"><span>${escapeHtml(label)}</span><select ${common}>${(options || []).map((option) => `<option value="${escapeHtml(option)}">${escapeHtml(option)}</option>`).join('')}</select></label>`;
  if (type === 'textarea') return `<label class="field full"><span>${escapeHtml(label)}</span><textarea ${common} rows="3"></textarea></label>`;
  if (type === 'file') return `<label class="field full"><span>${escapeHtml(label)}</span><input type="file" name="${name}" accept="${escapeHtml(placeholder || '*/*')}" data-file-input></label>`;
  const inputType = type === 'money' ? 'text' : type;
  const attrs = type === 'number' ? 'min="0" step="any"' : type === 'money' ? 'inputmode="decimal" pattern="[0-9]+([.,][0-9]{1,2})?"' : '';
  const value = type === 'date' ? dateOnly() : type === 'time' ? placeholder : '';
  return `<label class="field"><span>${escapeHtml(label)}</span><input type="${inputType}" ${common} ${attrs} ${value ? `value="${value}"` : ''}></label>`;
}

function renderMetric(label, value, detail, tone = '') {
  return `<article class="module-metric ${tone}"><span>${escapeHtml(label)}</span><strong>${escapeHtml(value)}</strong><small>${escapeHtml(detail)}</small></article>`;
}

function renderMoneySummary(appId, records) {
  const data = records.map((record) => ({ amountMinor: record.data.amountMinor || 0, payer: record.data.payer, participants: record.data.participants || [] }));
  const balances = calculateBalances(data);
  const transfers = simplifyDebts(balances);
  const lines = transfers.length ? transfers.map((transfer) => `<div class="transfer-row"><span>${escapeHtml(transfer.from)}</span><i>→</i><span>${escapeHtml(transfer.to)}</span><strong>${money(transfer.amountMinor)}</strong></div>`).join('') : '<p class="quiet-copy">Усі учасники вже в балансі.</p>';
  return `<div class="ledger-panel"><div class="panel-head"><div><span class="eyebrow">РОЗРАХУНОК БАЛАНСУ</span><h3>Хто кому скільки винен</h3></div><span class="tiny-label">НЕ ВИКОНУЄ ПЕРЕКАЗИ</span></div><div class="balance-people">${Object.entries(balances).map(([person, value]) => `<div class="balance-person"><span class="avatar-dot">${escapeHtml(initials(person))}</span><span>${escapeHtml(person)}</span><strong class="${value >= 0 ? 'positive' : 'negative'}">${value > 0 ? '+' : ''}${money(value)}</strong></div>`).join('')}</div><div class="transfer-list">${lines}</div></div>`;
}

function renderSpecialPanel(appId, records) {
  if (appId === 'splitrent' || appId === 'eventsplit') return renderMoneySummary(appId, records);
  if (appId === 'subguard') {
    const events = forecastRecurring(records.map((record) => ({ ...record.data, amountMinor: record.data.amountMinor || 0 })), dateOnly(), 90);
    const total = events.reduce((sum, event) => sum + event.amountMinor, 0);
    return `<div class="ledger-panel"><div class="panel-head"><div><span class="eyebrow">90-ДЕННИЙ ГОРИЗОНТ</span><h3>${money(total)} запланованих подій</h3></div><span class="tiny-label">ПРОГНОЗ, НЕ СПИСАННЯ</span></div><div class="forecast-list">${events.slice(0, 6).map((event) => `<div class="forecast-row"><time>${escapeHtml(event.date)}</time><span>${escapeHtml(event.title)}</span><strong>${money(event.amountMinor)}</strong></div>`).join('') || '<p class="quiet-copy">Додайте підписку, щоб побудувати календар платежів.</p>'}</div></div>`;
  }
  if (appId === 'mealslot') {
    const pantry = records.map((record) => record.data);
    const shopping = buildShoppingList(state.demoRecipes, pantry);
    return `<div class="ledger-panel"><div class="panel-head"><div><span class="eyebrow">ІДЕЇ НА ВЕЧЕРЮ</span><h3>Готові сценарії до 30 хв</h3></div><span class="tiny-label">СПИСОК ДОКУПОК АВТОМАТИЧНИЙ</span></div><div class="recipe-grid">${RECIPES.map((recipe) => `<article class="recipe-chip"><div><strong>${escapeHtml(recipe.name)}</strong><small>${recipe.minutes} хв</small></div><button data-action="plan-recipe" data-recipe-id="${recipe.id}" type="button">Додати</button></article>`).join('')}</div><div class="shopping-list"><strong>Потрібно докупити</strong>${shopping.length ? shopping.map((item) => `<span>${escapeHtml(item.name)} · ${item.quantity} ${escapeHtml(item.unit)}</span>`).join('') : '<small>За вибраними рецептами запасів вистачає.</small>'}</div></div>`;
  }
  if (appId === 'commuteaudio') {
    const clips = records.map((record) => ({ ...record.data, id: record.id, position: Number(record.data.position) || 0 }));
    return `<div class="ledger-panel"><div class="panel-head"><div><span class="eyebrow">МАРШРУТНИЙ ПЛЕЙЛИСТ</span><h3>Зібрати блоки під тривалість дороги</h3></div><span class="tiny-label">ЛОКАЛЬНІ ФАЙЛИ</span></div><form id="commuteQueueForm" class="queue-form"><label class="field"><span>Доступно хвилин</span><input name="minutes" type="number" min="1" max="1440" value="25" required></label><button class="button secondary" type="submit">Підібрати чергу ↗</button></form><div id="commuteQueueResult" class="quiet-copy">Додайте аудіоблоки та розрахуйте чергу.</div></div>`;
  }
  if (appId === 'rentcheck') {
    const done = records.filter((record) => record.data.completed).length;
    return `<div class="ledger-panel"><div class="panel-head"><div><span class="eyebrow">АКТ ПРИЙМАННЯ</span><h3>${done} із ${records.length} пунктів підтверджено</h3></div><button class="button secondary" data-action="print-report" type="button">Друк акту ↗</button></div><div class="progress-line"><span style="width:${records.length ? (done / records.length) * 100 : 0}%"></span></div><p class="quiet-copy">Позиції пов’язані з кімнатою та ділянкою. Фото прив’язуються до конкретного запису. AR-розпізнавання простору не заявляється.</p></div>`;
  }
  if (appId === 'fieldnotes') {
    return `<div class="ledger-panel"><div class="panel-head"><div><span class="eyebrow">ГОЛОСОВА ФІКСАЦІЯ</span><h3>Записати на пристрій</h3></div><span class="tiny-label">ПІСЛЯ ДОЗВОЛУ МІКРОФОНА</span></div><div class="recording-bar"><button class="record-button" data-action="record-start" type="button">● Почати запис</button><button class="record-button stop" data-action="record-stop" type="button" disabled>■ Зупинити</button><span id="recordingState">Мікрофон не використовується.</span></div><p class="quiet-copy">Аудіо зберігається локально. Автоматична офлайн-транскрибація не підключена; текст можна внести вручну.</p></div>`;
  }
  if (appId === 'receiptpulse') {
    const soon = records.filter((record) => warrantyState(record.data).state === 'soon').length;
    const expired = records.filter((record) => warrantyState(record.data).state === 'expired').length;
    return `<div class="ledger-panel compact-metrics"><div class="panel-head"><div><span class="eyebrow">СТРОКИ ПОВЕРНЕННЯ ТА ГАРАНТІЇ</span><h3>Статус документів</h3></div><span class="tiny-label">ДАТУ ВКАЗУЄ КОРИСТУВАЧ</span></div><div class="metric-row">${renderMetric('Наближаються', String(soon), '14 днів або менше', 'warn')}${renderMetric('Завершені', String(expired), 'Потрібно перевірити', 'muted')}${renderMetric('Усього чеків', String(records.length), 'Локальний архів', '')}</div><p class="quiet-copy">Поля чека заповнюються вручну. OCR-провайдер не підключений, тому жодне розпізнане значення не вигадується.</p></div>`;
  }
  if (appId === 'petvitals') {
    return `<div class="ledger-panel"><div class="panel-head"><div><span class="eyebrow">ПІДГОТОВКА ДО ВІЗИТУ</span><h3>Зведення для ветеринара</h3></div><button class="button secondary" data-action="print-report" type="button">Друк картки ↗</button></div><p class="quiet-copy">Зберігайте дати, вагу, реакції та запитання. Записи не є діагнозом або ветеринарною рекомендацією.</p></div>`;
  }
  if (appId === 'shiftswap') {
    const requested = records.filter((record) => record.data.status === 'requested').length;
    const approved = records.filter((record) => record.data.status === 'approved').length;
    return `<div class="ledger-panel"><div class="panel-head"><div><span class="eyebrow">СТАН ЗМІН</span><h3>Запит і рішення менеджера</h3></div><span class="tiny-label">${requested} НА РОЗГЛЯДІ · ${approved} ПІДТВЕРДЖЕНО</span></div><p class="quiet-copy">Це локальний сценарій узгодження. Сповіщення працівникам та ідентифікація менеджера потребують серверного сервісу.</p></div>`;
  }
  return '';
}

function renderRecordCard(record, appId) {
  const data = record.data || {};
  const title = recordTitle(record);
  const detail = [];
  let badge = '';
  if (appId === 'splitrent' || appId === 'eventsplit') {
    detail.push(`${money(data.amountMinor || 0)} · сплатив ${data.payer || '—'}`);
    detail.push(`Ділять: ${(data.participants || []).join(', ') || data.payer || '—'}`);
  } else if (appId === 'receiptpulse') {
    const warranty = warrantyState(data);
    badge = statusBadge(warranty.label, warranty.state);
    detail.push(`${data.merchant || 'Продавець не вказаний'} · ${money(data.amountMinor || 0)}`);
    if (data.returnUntil) detail.push(`Повернення до ${data.returnUntil}`);
    if (data.warrantyUntil) detail.push(`Гарантія до ${data.warrantyUntil}`);
  } else if (appId === 'commuteaudio') {
    detail.push(`${data.route || 'Маршрут не вказаний'} · ${data.clipMinutes || 0} хв`);
    badge = record.attachmentId ? statusBadge('Аудіофайл є', 'good') : statusBadge('Текстовий блок', 'neutral');
  } else if (appId === 'shiftswap') {
    const statuses = { available: ['Вільна', 'neutral'], requested: ['Очікує менеджера', 'warn'], approved: ['Підтверджена', 'good'], rejected: ['Відхилена', 'danger'] };
    const current = statuses[data.status || 'available'];
    badge = statusBadge(current[0], current[1]);
    detail.push(`${data.date || 'Без дати'} · ${data.start || '—'}–${data.end || '—'}`);
    detail.push(`${data.employee || 'Працівник не вказаний'} · ${data.location || 'Локацію не вказано'}`);
  } else if (appId === 'rentcheck') {
    badge = statusBadge(data.completed ? 'Перевірено' : 'Не завершено', data.completed ? 'good' : 'warn');
    detail.push(`${data.room || 'Зона'} / ${data.zone || data.item || 'Ділянка'} · ${data.condition || 'Стан не визначено'}`);
    if (data.note) detail.push(data.note);
  } else if (appId === 'mealslot') {
    detail.push(`${data.quantity ?? 0} ${data.unit || ''}${data.expires ? ` · до ${data.expires}` : ''}`);
    badge = statusBadge(data.expires && data.expires < dateOnly() ? 'Строк минув' : 'У коморі', data.expires && data.expires < dateOnly() ? 'danger' : 'good');
  } else if (appId === 'subguard') {
    detail.push(`${money(data.amountMinor || 0)} · ${data.period === 'month' ? 'щомісяця' : data.period === 'week' ? 'щотижня' : data.period === 'quarter' ? 'щокварталу' : data.period === 'year' ? 'щороку' : 'разово'}`);
    detail.push(`Наступна дата: ${data.nextCharge || 'не задана'}`);
    const status = data.status || 'active';
    badge = statusBadge(status === 'trial' ? 'Пробний період' : status === 'paused' ? 'Призупинена' : status === 'cancelled' ? 'Скасована' : 'Активна', status === 'active' ? 'good' : 'neutral');
  } else if (appId === 'fieldnotes') {
    detail.push(data.site || 'Об’єкт не вказано');
    detail.push(data.tags || (Array.isArray(data.tags) ? data.tags.join(', ') : 'Без тегів'));
    badge = record.attachmentId ? statusBadge('Є аудіозапис', 'good') : statusBadge('Текстова нотатка', 'neutral');
  } else if (appId === 'petvitals') {
    detail.push(`${data.date || 'Без дати'} · ${data.eventType || 'Подія'}`);
    if (data.weight) detail.push(`${data.weight} кг`);
    if (data.details) detail.push(data.details);
  }
  const extra = appId === 'fieldnotes' && data.transcript ? `<p class="record-transcript">${escapeHtml(data.transcript)}</p>` : '';
  const image = appId === 'rentcheck' || appId === 'receiptpulse' ? (record.attachmentId ? `<div class="attachment-preview" data-attachment-id="${escapeHtml(record.attachmentId)}">Фото завантажується…</div>` : '') : '';
  const audio = record.attachmentId && (appId === 'commuteaudio' || appId === 'fieldnotes') ? `<audio class="record-audio" controls data-audio-id="${escapeHtml(record.attachmentId)}"></audio>` : '';
  const actions = [];
  if (appId === 'shiftswap') {
    if (!data.status || data.status === 'available') actions.push('<button data-record-action="request" type="button">Запросити обмін</button>');
    if (data.status === 'requested') actions.push('<button data-record-action="approve" type="button">Підтвердити</button><button data-record-action="reject" type="button">Відхилити</button>');
    if (data.status === 'approved' || data.status === 'rejected') actions.push('<button data-record-action="reopen" type="button">Повернути в доступні</button>');
  }
  if (appId === 'rentcheck') actions.push(`<button data-record-action="${data.completed ? 'reopen' : 'complete'}" type="button">${data.completed ? 'Скасувати перевірку' : 'Позначити перевіреним'}</button>`);
  if (appId === 'mealslot') actions.push('<button data-record-action="consume" type="button">Використано</button>');
  actions.push('<button class="delete-action" data-record-action="delete" type="button">Видалити</button>');
  return `<article class="record-card" data-record-id="${escapeHtml(record.id)}"><div class="record-main"><div class="record-icon ${getApp(appId)?.color || ''}">${escapeHtml(getApp(appId)?.icon || '·')}</div><div class="record-copy"><div class="record-title-row"><strong>${escapeHtml(title)}</strong>${badge}</div><div class="record-details">${detail.map((line) => `<span>${escapeHtml(line)}</span>`).join('')}</div>${extra}${image}${audio}<div class="record-actions">${actions.join('')}</div></div></div><time>${escapeHtml((record.createdAt || '').slice(0, 10))}</time></article>`;
}

function renderModule(appId) {
  const app = getApp(appId);
  if (!app) return renderDashboard();
  const records = byApp(appId);
  const summary = summaryFor(appId, records);
  const formFields = app.fields.map(fieldMarkup).join('');
  const amountField = app.fields.some((field) => field[0] === 'amount') || app.fields.some((field) => field[0] === 'budget');
  root.innerHTML = `
    <section class="module-heading ${app.color}"><div class="module-heading-top"><span class="module-icon">${escapeHtml(app.icon)}</span><span class="eyebrow">DUCK EVERYDAY / ${escapeHtml(app.id.toUpperCase())}</span><span class="module-accent">${escapeHtml(app.accent)}</span></div><h1>${escapeHtml(app.name)}</h1><p>${escapeHtml(app.description)}</p><div class="module-kpis">${renderMetric(summary.label, summary.main, summary.detail)}${renderMetric('Записів', String(records.length), 'Збережено локально')}${renderMetric('Статус', state.storageMode === 'indexeddb' ? 'Сховище OK' : 'Тимчасово', state.storageMode === 'indexeddb' ? 'IndexedDB' : 'Без IndexedDB')}</div></section>
    ${renderSpecialPanel(appId, records)}
    <section class="workspace-columns"><div class="records-column"><div class="section-heading tight"><div><div class="eyebrow">РОБОЧА ІСТОРІЯ</div><h2>${appId === 'petvitals' ? 'Таймлайн подій' : appId === 'mealslot' ? 'Запаси комори' : appId === 'rentcheck' ? 'Пункти огляду' : 'Ваші записи'}</h2></div><span class="section-caption">${records.length} у цьому просторі</span></div><div class="record-list">${records.length ? records.map((record) => renderRecordCard(record, appId)).join('') : '<div class="empty-state"><span>✳</span><strong>Поки що чистий аркуш</strong><p>Створіть перший запис у формі праворуч. Він залишиться на цьому пристрої.</p></div>'}</div></div>
    <aside class="create-column"><div class="form-panel"><div class="panel-head"><div><span class="eyebrow">ШВИДКА ДІЯ</span><h3>${appId === 'mealslot' ? 'Додати продукт' : appId === 'petvitals' ? 'Додати подію' : appId === 'rentcheck' ? 'Новий пункт огляду' : 'Новий запис'}</h3></div><span class="form-plus">＋</span></div><form id="recordForm" class="record-form" data-app-id="${appId}"><div class="fields-grid">${formFields}</div>${appId === 'fieldnotes' ? '<div class="audio-pending" id="audioPending">Аудіо ще не записано.</div>' : ''}<button class="button primary submit-button" type="submit">Зберегти запис <span>↗</span></button><p class="form-footnote">Дані не надсилаються в інтернет. Видалити запис можна в будь-який момент.</p></form></div><div class="local-card"><span class="local-shield">⌂</span><strong>Локально та прозоро</strong><p>Зміни записуються у сховище пристрою. Живої синхронізації з іншими людьми поки немає.</p></div></aside></section>
  `;
  bindRecordForm(appId);
  bindSpecialForms(appId);
  bindAttachmentPreviews();
}

async function bindAttachmentPreviews() {
  for (const node of $$('[data-attachment-id]')) {
    const attachment = await getAttachment(node.dataset.attachmentId);
    if (attachment?.blob) {
      const image = document.createElement('img');
      image.alt = 'Додане локальне фото';
      image.src = URL.createObjectURL(attachment.blob);
      node.replaceChildren(image);
    }
  }
  for (const node of $$('audio[data-audio-id]')) {
    const attachment = await getAttachment(node.dataset.audioId);
    if (attachment?.blob) node.src = URL.createObjectURL(attachment.blob);
  }
}

function normalizeData(appId, formData) {
  const data = Object.fromEntries(formData.entries());
  delete data.attachment; delete data.audio; delete data.photo;
  if (Object.hasOwn(data, 'amount')) {
    data.amountMinor = parseMoney(data.amount);
    delete data.amount;
  }
  if (Object.hasOwn(data, 'budget') && String(data.budget).trim()) {
    data.budgetMinor = parseMoney(data.budget);
  }
  if (Object.hasOwn(data, 'participants')) data.participants = [...new Set(data.participants.split(',').map((value) => value.trim()).filter(Boolean))];
  if (appId === 'shiftswap') data.status = 'available';
  if (appId === 'rentcheck') data.completed = false;
  if (appId === 'petvitals') data.weight = data.weight ? Number(data.weight) : null;
  if (appId === 'mealslot') data.quantity = Number(data.quantity);
  if (appId === 'commuteaudio') {
    data.minutes = Number(data.minutes);
    data.clipMinutes = Number(data.clipMinutes);
    data.position = Number(data.position) || 0;
  }
  if (appId === 'subguard') {
    const periodMap = { 'Щотижня': 'week', 'Щомісяця': 'month', 'Щокварталу': 'quarter', 'Щороку': 'year', 'Одноразово': 'once' };
    const statusMap = { 'Активна': 'active', 'Пробний період': 'trial', 'Призупинена': 'paused', 'Скасована': 'cancelled' };
    data.period = periodMap[data.period] || 'month';
    data.status = statusMap[data.status] || 'active';
  }
  if (appId === 'receiptpulse' && data.amountMinor === undefined) data.amountMinor = 0;
  if (appId === 'eventsplit' && data.budgetMinor === undefined) data.budgetMinor = 0;
  return data;
}

function validateFormData(appId, data) {
  if (['splitrent', 'eventsplit'].includes(appId)) {
    if (!data.payer) throw new TypeError('Вкажіть, хто сплатив витрату.');
    if (!data.participants?.length) throw new TypeError('Додайте учасників через кому.');
  }
  if (appId === 'commuteaudio' && (data.minutes < 1 || data.minutes > 1440 || data.clipMinutes < 1 || data.clipMinutes > 1440)) throw new RangeError('Тривалість має бути від 1 до 1440 хвилин.');
  if (appId === 'mealslot' && (!Number.isFinite(data.quantity) || data.quantity < 0 || data.quantity > 1000000)) throw new RangeError('Перевірте кількість продукту.');
  if (appId === 'petvitals' && data.weight !== null && (!Number.isFinite(data.weight) || data.weight < 0 || data.weight > 500)) throw new RangeError('Перевірте значення ваги.');
  if (appId === 'subguard' && data.amountMinor < 0) throw new RangeError('Сума не може бути від’ємною.');
}

async function bindRecordForm(appId) {
  const form = $('#recordForm');
  form?.addEventListener('submit', async (event) => {
    event.preventDefault();
    const submit = $('.submit-button', form);
    submit.disabled = true;
    try {
      const data = normalizeData(appId, new FormData(form));
      validateFormData(appId, data);
      const record = { id: makeId(appId), appId, data, createdAt: new Date().toISOString() };
      const fileInput = $('[data-file-input]', form);
      const file = fileInput?.files?.[0];
      if (file) {
        if (file.size > 8 * 1024 * 1024) throw new RangeError('Файл має бути меншим за 8 МіБ.');
        record.attachmentId = await putAttachment(file, file.name, file.type);
      } else if (appId === 'fieldnotes' && state.pendingAudio) {
        record.attachmentId = await putAttachment(state.pendingAudio, `fieldnote-${Date.now()}.webm`, state.pendingAudio.type || 'audio/webm');
      }
      await putRecord(record);
      state.records = await getAllRecords();
      state.pendingAudio = null;
      renderModule(appId);
      toastMessage('Запис збережено локально.', 'success');
    } catch (error) {
      toastMessage(error.message || 'Не вдалося зберегти запис.', 'error');
    } finally {
      submit.disabled = false;
    }
  });
}

function bindSpecialForms(appId) {
  if (appId === 'commuteaudio') {
    $('#commuteQueueForm')?.addEventListener('submit', (event) => {
      event.preventDefault();
      try {
        const minutes = Number(new FormData(event.currentTarget).get('minutes'));
        const clips = byApp('commuteaudio').map((record) => ({ id: record.id, title: record.data.clipTitle, minutes: Number(record.data.clipMinutes), position: Number(record.data.position) || 0, route: record.data.route }));
        const result = composeCommuteQueue(clips, minutes);
        $('#commuteQueueResult').innerHTML = `<div class="queue-result"><strong>${result.plannedMinutes} із ${minutes} хв заплановано</strong>${result.queue.map((clip) => `<div><span>${escapeHtml(clip.title)}</span><small>${clip.scheduledMinutes} хв ${clip.clipped ? '· обрізано за часом' : ''}</small></div>`).join('') || '<small>Додайте аудіоблоки до бібліотеки.</small>'}<p>Залишок маршруту: ${result.unusedMinutes} хв.</p></div>`;
      } catch (error) { toastMessage(error.message, 'error'); }
    });
  }
  if (appId === 'fieldnotes') {
    $('[data-action="record-start"]')?.addEventListener('click', startRecording);
    $('[data-action="record-stop"]')?.addEventListener('click', stopRecording);
  }
}

async function startRecording() {
  if (!navigator.mediaDevices?.getUserMedia || typeof MediaRecorder === 'undefined') {
    toastMessage('Запис аудіо недоступний у цьому браузері. Можна прикріпити готовий файл.', 'error');
    return;
  }
  try {
    state.recordingStream = await navigator.mediaDevices.getUserMedia({ audio: true });
    const mime = ['audio/webm;codecs=opus', 'audio/webm', 'audio/mp4'].find((type) => MediaRecorder.isTypeSupported(type));
    state.recorder = new MediaRecorder(state.recordingStream, mime ? { mimeType: mime } : undefined);
    const chunks = [];
    state.recorder.ondataavailable = (event) => { if (event.data.size) chunks.push(event.data); };
    state.recorder.onstop = () => {
      state.pendingAudio = new Blob(chunks, { type: state.recorder?.mimeType || 'audio/webm' });
      state.recordingStream?.getTracks().forEach((track) => track.stop());
      state.recordingStream = null;
      $('#recordingState').textContent = `Запис готовий · ${(state.pendingAudio.size / 1024).toFixed(0)} КіБ. Збережіть нотатку.`;
      $('#audioPending').textContent = 'Голосовий файл буде збережено разом із нотаткою.';
      $('[data-action="record-start"]').disabled = false;
      $('[data-action="record-stop"]').disabled = true;
    };
    state.recorder.start();
    $('[data-action="record-start"]').disabled = true;
    $('[data-action="record-stop"]').disabled = false;
    $('#recordingState').textContent = '● Запис триває. Зупиніть його перед збереженням нотатки.';
  } catch (error) {
    toastMessage(`Мікрофон не надано: ${error.message}`, 'error');
  }
}

function stopRecording() {
  if (state.recorder && state.recorder.state !== 'inactive') state.recorder.stop();
}

async function handleRecordAction(button) {
  const card = button.closest('[data-record-id]');
  const record = state.records.find((item) => item.id === card?.dataset.recordId);
  if (!record) return;
  const action = button.dataset.recordAction;
  const data = { ...record.data };
  if (action === 'delete') {
    if (!confirm('Видалити цей запис і його вкладення?')) return;
    await deleteRecord(record);
  } else {
    if (record.appId === 'shiftswap') {
      data.status = ({ request: 'requested', approve: 'approved', reject: 'rejected', reopen: 'available' })[action] || data.status;
    } else if (record.appId === 'rentcheck') data.completed = action === 'complete';
    else if (record.appId === 'mealslot' && action === 'consume') {
      if (Number(data.quantity) <= 0) { toastMessage('Запас уже дорівнює нулю.', 'error'); return; }
      data.quantity = Math.max(0, Number(data.quantity) - 1);
    }
    await putRecord({ ...record, data });
  }
  state.records = await getAllRecords();
  renderModule(state.activeApp);
  toastMessage(action === 'delete' ? 'Запис видалено.' : 'Стан запису оновлено.', 'success');
}

function printReport() {
  const appId = state.activeApp;
  const app = getApp(appId);
  const records = byApp(appId);
  const lines = records.map((record) => `<tr><td>${escapeHtml(recordTitle(record))}</td><td>${escapeHtml(Object.values(record.data).filter((value) => typeof value === 'string').join(' · '))}</td></tr>`).join('');
  const html = `<!doctype html><html lang="uk"><meta charset="utf-8"><title>${escapeHtml(app.name)} · звіт</title><style>body{font:14px Arial,sans-serif;margin:36px;color:#202321}h1{font-size:26px}p{color:#555}table{border-collapse:collapse;width:100%}td,th{border-bottom:1px solid #ccc;padding:10px;text-align:left;vertical-align:top}small{color:#777}</style><h1>${escapeHtml(app.name)}</h1><p>Створено ${new Date().toLocaleString('uk-UA')} · Дані з локального профілю Duck Everyday</p><table><thead><tr><th>Запис</th><th>Деталі</th></tr></thead><tbody>${lines}</tbody></table><p><small>Звіт містить лише введені користувачем дані. Перевірте їх до підписання або передачі третім особам.</small></p></html>`;
  const url = URL.createObjectURL(new Blob([html], { type: 'text/html' }));
  const popup = window.open(url, '_blank', 'noopener');
  if (!popup) { URL.revokeObjectURL(url); toastMessage('Браузер заблокував вікно друку.', 'error'); return; }
  popup.addEventListener('load', () => { popup.print(); URL.revokeObjectURL(url); }, { once: true });
}

async function exportData() {
  try {
    const snapshot = await exportBackup();
    const blob = new Blob([JSON.stringify(snapshot, null, 2)], { type: 'application/json' });
    const url = URL.createObjectURL(blob);
    const anchor = document.createElement('a');
    anchor.href = url;
    anchor.download = `duck-everyday-backup-${dateOnly()}.json`;
    anchor.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    toastMessage('Резервну копію створено.', 'success');
  } catch (error) { toastMessage(error.message, 'error'); }
}

async function importData(file) {
  if (!file) return;
  if (file.size > 26 * 1024 * 1024) { toastMessage('Файл резервної копії перевищує 26 МіБ.', 'error'); return; }
  try {
    const snapshot = JSON.parse(await file.text());
    if (!confirm(`Імпорт замінить поточний профіль (${state.records.filter((r) => r.appId !== '__meta__').length} записів). Продовжити?`)) return;
    await importBackup(snapshot);
    await putRecord({ id: 'workspace-seed-marker', appId: '__meta__', data: { seeded: true }, createdAt: new Date().toISOString() });
    state.records = await getAllRecords();
    renderActiveView();
    toastMessage('Профіль відновлено з резервної копії.', 'success');
  } catch (error) { toastMessage(`Імпорт відхилено: ${error.message}`, 'error'); }
}

async function handleAction(action, target) {
  if (action === 'export') await exportData();
  else if (action === 'import') $('#backupInput').click();
  else if (action === 'reset') {
    if (!confirm('Видалити всі локальні дані та повернути демонстраційний профіль?')) return;
    await clearAllData();
    await loadWorkspace();
    renderActiveView();
    toastMessage('Демонстраційний профіль відновлено.', 'success');
  } else if (action === 'print-report') printReport();
  else if (action === 'plan-recipe') {
    const recipe = RECIPES.find((item) => item.id === target.dataset.recipeId);
    if (recipe) {
      state.demoRecipes = [...state.demoRecipes.filter((item) => item.id !== recipe.id), recipe];
      renderModule('mealslot');
      toastMessage(`«${recipe.name}» додано до плану вечері.`, 'success');
    }
  }
}

function renderActiveView() {
  renderNavigation();
  if (state.activeApp === 'dashboard') renderDashboard();
  else renderModule(state.activeApp);
  $('#storageStatus').textContent = state.storageMode === 'indexeddb' ? 'Локально збережено' : 'Тимчасове сховище';
  $('#storageStatus').className = state.storageMode === 'indexeddb' ? 'storage-pill good' : 'storage-pill warn';
}

function navigate(appId) {
  state.activeApp = APPS.some((app) => app.id === appId) ? appId : 'dashboard';
  renderActiveView();
}

nav.addEventListener('click', (event) => {
  const button = event.target.closest('[data-app-id]');
  if (button) navigate(button.dataset.appId);
});

root.addEventListener('click', async (event) => {
  const appButton = event.target.closest('[data-open-app]');
  if (appButton) { navigate(appButton.dataset.openApp); return; }
  const recordAction = event.target.closest('[data-record-action]');
  if (recordAction) { await handleRecordAction(recordAction); return; }
  const actionButton = event.target.closest('[data-action]');
  if (actionButton) await handleAction(actionButton.dataset.action, actionButton);
});

search.addEventListener('input', () => {
  const query = search.value.trim().toLocaleLowerCase('uk-UA');
  $$('.nav-link', nav).forEach((button) => {
    button.hidden = !button.textContent.toLocaleLowerCase('uk-UA').includes(query);
  });
});

$('#backupExport').addEventListener('click', exportData);
$('#backupImport').addEventListener('click', () => $('#backupInput').click());
$('#backupInput').addEventListener('change', (event) => {
  importData(event.target.files?.[0]);
  event.target.value = '';
});
$('#resetWorkspace').addEventListener('click', () => handleAction('reset'));

$('#themeToggle').addEventListener('click', () => {
  document.documentElement.dataset.theme = document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark';
  localStorage.setItem('duck-everyday-theme', document.documentElement.dataset.theme);
});

async function boot() {
  document.documentElement.dataset.theme = localStorage.getItem('duck-everyday-theme') || 'light';
  const now = new Date();
  $('#todayLabel').textContent = now.toLocaleDateString('uk-UA', { weekday: 'long', day: 'numeric', month: 'long' });
  await loadWorkspace();
  renderActiveView();
  if ('serviceWorker' in navigator && location.protocol !== 'file:') navigator.serviceWorker.register('./service-worker.js').catch((error) => console.warn('Offline cache unavailable:', error));
}

boot().catch((error) => {
  root.innerHTML = `<section class="fatal-state"><h1>Не вдалося відкрити Duck Everyday</h1><p>${escapeHtml(error.message)}</p><p>Спробуйте перезавантажити сторінку. Ваші дані не видаляються.</p></section>`;
});