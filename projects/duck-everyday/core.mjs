export const DATA_SCHEMA = 'duck.everyday.workspace.v1';
export const MAX_ATTACHMENT_BYTES = 8 * 1024 * 1024;
export const MAX_BACKUP_BYTES = 24 * 1024 * 1024;

export function makeId(prefix = 'item') {
  const random = globalThis.crypto?.randomUUID?.();
  return `${prefix}-${random || `${Date.now().toString(36)}-${Math.random().toString(36).slice(2, 10)}`}`;
}

export function parseMoney(value) {
  const source = String(value ?? '').trim().replace(',', '.');
  if (!/^(?:0|[1-9]\d*)(?:\.\d{1,2})?$/.test(source)) {
    throw new TypeError('Введите сумму числом, максимум с двумя знаками после запятой.');
  }
  const [whole, fraction = ''] = source.split('.');
  const minor = Number(whole) * 100 + Number((fraction + '00').slice(0, 2));
  if (!Number.isSafeInteger(minor) || minor < 0) {
    throw new RangeError('Сумма выходит за допустимый диапазон.');
  }
  return minor;
}

export function formatMoney(minor, currency = 'UAH', locale = 'uk-UA') {
  if (!Number.isSafeInteger(minor)) throw new TypeError('Сумма должна быть целым количеством копеек.');
  return new Intl.NumberFormat(locale, {
    style: 'currency', currency, minimumFractionDigits: 2, maximumFractionDigits: 2,
  }).format(minor / 100);
}

export function splitMinorUnits(totalMinor, participants) {
  if (!Number.isSafeInteger(totalMinor) || totalMinor < 0) throw new RangeError('Некорректная сумма.');
  const people = [...new Set((participants || []).map((name) => String(name).trim()).filter(Boolean))];
  if (!people.length) throw new RangeError('Добавьте хотя бы одного участника.');
  const base = Math.floor(totalMinor / people.length);
  let remainder = totalMinor % people.length;
  return people.map((person) => ({ person, amountMinor: base + (remainder-- > 0 ? 1 : 0) }));
}

export function calculateBalances(expenses) {
  const balances = Object.create(null);
  for (const expense of expenses || []) {
    const amount = expense.amountMinor;
    if (!Number.isSafeInteger(amount) || amount < 0) throw new TypeError('Расход содержит некорректную сумму.');
    const payer = String(expense.payer || '').trim();
    if (!payer) throw new TypeError('Для расхода не указан плательщик.');
    const people = [...new Set([...(expense.participants || []), payer].map((name) => String(name).trim()).filter(Boolean))];
    const shares = splitMinorUnits(amount, people);
    const payerBalance = (balances[payer] || 0) + amount;
    if (!Number.isSafeInteger(payerBalance)) throw new RangeError('Баланс вышел за безопасный диапазон целых копеек.');
    balances[payer] = payerBalance;
    for (const share of shares) {
      const nextBalance = (balances[share.person] || 0) - share.amountMinor;
      if (!Number.isSafeInteger(nextBalance)) throw new RangeError('Баланс вышел за безопасный диапазон целых копеек.');
      balances[share.person] = nextBalance;
    }
  }
  return balances;
}

export function simplifyDebts(balances) {
  const creditors = Object.entries(balances || {}).filter(([, amount]) => amount > 0)
    .map(([person, amountMinor]) => ({ person, amountMinor })).sort((a, b) => b.amountMinor - a.amountMinor);
  const debtors = Object.entries(balances || {}).filter(([, amount]) => amount < 0)
    .map(([person, amount]) => ({ person, amountMinor: -amount })).sort((a, b) => b.amountMinor - a.amountMinor);
  const transfers = [];
  let i = 0;
  let j = 0;
  while (i < debtors.length && j < creditors.length) {
    const amountMinor = Math.min(debtors[i].amountMinor, creditors[j].amountMinor);
    if (amountMinor > 0) transfers.push({ from: debtors[i].person, to: creditors[j].person, amountMinor });
    debtors[i].amountMinor -= amountMinor;
    creditors[j].amountMinor -= amountMinor;
    if (debtors[i].amountMinor === 0) i += 1;
    if (creditors[j].amountMinor === 0) j += 1;
  }
  return transfers;
}

export function addPeriod(dateValue, period) {
  const date = new Date(`${dateValue}T12:00:00.000Z`);
  if (!Number.isFinite(date.getTime())) throw new TypeError('Некорректная дата.');
  if (period === 'week') date.setUTCDate(date.getUTCDate() + 7);
  else if (period === 'year') date.setUTCFullYear(date.getUTCFullYear() + 1);
  else if (period === 'month') {
    const day = date.getUTCDate();
    date.setUTCDate(1);
    date.setUTCMonth(date.getUTCMonth() + 1);
    const lastDay = new Date(Date.UTC(date.getUTCFullYear(), date.getUTCMonth() + 1, 0)).getUTCDate();
    date.setUTCDate(Math.min(day, lastDay));
  } else throw new TypeError(`Неизвестный период: ${period}`);
  return date.toISOString().slice(0, 10);
}

export function forecastRecurring(subscriptions, fromDate = new Date().toISOString().slice(0, 10), horizonDays = 90) {
  if (!Number.isInteger(horizonDays) || horizonDays < 1 || horizonDays > 366) throw new RangeError('Горизонт прогноза должен быть от 1 до 366 дней.');
  const start = new Date(`${fromDate}T00:00:00.000Z`);
  if (!Number.isFinite(start.getTime())) throw new TypeError('Некорректная начальная дата.');
  const end = new Date(start.getTime() + horizonDays * 86400000);
  const events = [];
  for (const subscription of subscriptions || []) {
    if (subscription.status === 'paused' || subscription.status === 'cancelled') continue;
    const amountMinor = subscription.amountMinor;
    if (!Number.isSafeInteger(amountMinor) || amountMinor < 0) continue;
    if (subscription.trialEnds && subscription.status === 'trial') {
      const trialDate = subscription.trialEnds;
      const trial = new Date(`${trialDate}T00:00:00.000Z`);
      if (trial >= start && trial <= end) events.push({ date: trialDate, title: `${subscription.name}: конец пробного периода`, amountMinor, type: 'trial' });
    }
    let next = subscription.nextCharge;
    if (!next) continue;
    for (let count = 0; count < 500; count += 1) {
      const chargeDate = new Date(`${next}T00:00:00.000Z`);
      if (!Number.isFinite(chargeDate.getTime()) || chargeDate > end) break;
      if (chargeDate >= start) events.push({ date: next, title: subscription.name, amountMinor, type: 'charge' });
      if (subscription.period === 'once') break;
      next = addPeriod(next, subscription.period);
    }
  }
  return events.sort((a, b) => a.date.localeCompare(b.date) || a.title.localeCompare(b.title));
}

export function monthlyEquivalent(amountMinor, period) {
  if (!Number.isSafeInteger(amountMinor) || amountMinor < 0) throw new RangeError('Некорректная сумма.');
  const factors = { week: 52 / 12, month: 1, quarter: 1 / 3, year: 1 / 12 };
  if (!(period in factors)) throw new TypeError('Неизвестный период подписки.');
  return Math.round(amountMinor * factors[period]);
}

export function warrantyState(record, now = new Date()) {
  const deadline = record.warrantyUntil || record.returnUntil;
  if (!deadline) return { state: 'unknown', days: null, label: 'Срок не указан' };
  if (!/^\d{4}-\d{2}-\d{2}$/.test(deadline)) return { state: 'unknown', days: null, label: 'Проверьте дату' };
  const [year, month, day] = deadline.split('-').map(Number);
  const end = new Date(year, month - 1, day);
  if (!Number.isFinite(end.getTime()) || end.getFullYear() !== year ||
      end.getMonth() !== month - 1 || end.getDate() !== day) {
    return { state: 'unknown', days: null, label: 'Проверьте дату' };
  }
  const today = new Date(now.getFullYear(), now.getMonth(), now.getDate());
  const days = Math.round((end.getTime() - today.getTime()) / 86400000);
  if (days < 0) return { state: 'expired', days, label: 'Срок завершён' };
  if (days <= 14) return { state: 'soon', days, label: days === 0 ? 'Последний день' : `Осталось ${days} дн.` };
  return { state: 'active', days, label: `Ещё ${days} дн.` };
}

export function buildShoppingList(recipes, pantry) {
  const stock = new Map();
  for (const item of pantry || []) {
    const key = String(item.name || '').trim().toLocaleLowerCase();
    if (key) stock.set(key, (stock.get(key) || 0) + (Number(item.quantity) || 0));
  }
  const needed = new Map();
  for (const recipe of recipes || []) {
    for (const ingredient of recipe.ingredients || []) {
      const key = String(ingredient.name || '').trim().toLocaleLowerCase();
      if (!key) continue;
      const amount = Math.max(0, Number(ingredient.quantity) || 0);
      const existing = needed.get(key);
      const unit = ingredient.unit || existing?.unit || '';
      if (existing && existing.unit && ingredient.unit && existing.unit !== ingredient.unit) {
        throw new TypeError(`Для ингредиента «${ingredient.name}» указаны несовместимые единицы.`);
      }
      needed.set(key, {
        name: existing?.name || ingredient.name,
        quantity: (existing?.quantity || 0) + amount,
        unit,
      });
    }
  }
  return [...needed.entries()].map(([key, value]) => ({
    ...value, quantity: Math.max(0, value.quantity - (stock.get(key) || 0)),
  })).filter((item) => item.quantity > 0).sort((a, b) => a.name.localeCompare(b.name, 'ru'));
}

export function composeCommuteQueue(clips, availableMinutes) {
  if (!Number.isFinite(availableMinutes) || availableMinutes <= 0 || availableMinutes > 1440) throw new RangeError('Укажите время поездки от 1 до 1440 минут.');
  const ordered = [...(clips || [])].filter((clip) => Number.isFinite(clip.minutes) && clip.minutes > 0)
    .sort((a, b) => (a.position ?? 0) - (b.position ?? 0));
  const queue = [];
  let remaining = availableMinutes;
  for (const clip of ordered) {
    if (remaining <= 0) break;
    const minutes = Math.min(clip.minutes, remaining);
    queue.push({ ...clip, scheduledMinutes: minutes, clipped: minutes < clip.minutes });
    remaining -= minutes;
  }
  return { queue, plannedMinutes: availableMinutes - remaining, unusedMinutes: remaining };
}

export function validateBackup(snapshot) {
  if (!snapshot || snapshot.schema !== DATA_SCHEMA || !Array.isArray(snapshot.records) || !Array.isArray(snapshot.attachments)) {
    throw new TypeError('Файл не является резервной копией Duck Everyday v1.');
  }
  if (snapshot.records.length > 10000 || snapshot.attachments.length > 500) throw new RangeError('В резервной копии слишком много записей.');
  const ids = new Set();
  for (const record of snapshot.records) {
    if (!record || typeof record.id !== 'string' || !record.id || typeof record.appId !== 'string' ||
        !/^[a-z0-9_-]{1,48}$/i.test(record.appId) || !record.data || typeof record.data !== 'object' || Array.isArray(record.data)) {
      throw new TypeError('В резервной копии есть некорректная запись.');
    }
    if (ids.has(record.id)) throw new TypeError('В резервной копии повторяется идентификатор записи.');
    ids.add(record.id);
  }
  let totalBytes = 0;
  const attachmentIds = new Set();
  for (const attachment of snapshot.attachments) {
    if (!attachment || typeof attachment.id !== 'string' || !attachment.id || typeof attachment.base64 !== 'string' ||
        !Number.isSafeInteger(attachment.size) || attachment.size < 1 || attachment.size > MAX_ATTACHMENT_BYTES ||
        attachment.base64.length % 4 !== 0 || !/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(attachment.base64)) {
      throw new TypeError('Некорректное вложение в резервной копии.');
    }
    if (attachmentIds.has(attachment.id)) throw new TypeError('В резервной копии повторяется идентификатор вложения.');
    attachmentIds.add(attachment.id);
    const decodedBytes = Math.floor(attachment.base64.length * 3 / 4) - (attachment.base64.endsWith('==') ? 2 : attachment.base64.endsWith('=') ? 1 : 0);
    if (decodedBytes !== attachment.size) throw new TypeError('Размер вложения не совпадает с его base64-содержимым.');
    totalBytes += decodedBytes;
    if (totalBytes > MAX_BACKUP_BYTES) throw new RangeError('Резервная копия превышает 24 МиБ.');
  }
  for (const record of snapshot.records) {
    if (record.attachmentId && !attachmentIds.has(record.attachmentId)) {
      throw new TypeError('Запись ссылается на отсутствующее вложение.');
    }
  }
  return true;
}