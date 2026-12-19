import test from 'node:test';
import assert from 'node:assert/strict';
import {
  DATA_SCHEMA,
  addPeriod,
  buildShoppingList,
  calculateBalances,
  composeCommuteQueue,
  forecastRecurring,
  monthlyEquivalent,
  parseMoney,
  simplifyDebts,
  splitMinorUnits,
  validateBackup,
  warrantyState,
} from '../core.mjs';

const money = (value) => parseMoney(value);

test('money parsing uses integer minor units and rejects ambiguous input', () => {
  assert.equal(money('0'), 0);
  assert.equal(money('19'), 1900);
  assert.equal(money('19,5'), 1950);
  assert.equal(money('19.05'), 1905);
  for (const value of ['', '-1', '01', '1.234', '1.', '1x', '  ']) {
    assert.throws(() => money(value));
  }
  assert.throws(() => money('999999999999999999999999'));
});

test('splitting cents conserves every minor unit and handles repeated names', () => {
  const shares = splitMinorUnits(100, ['A', 'B', 'C', 'A']);
  assert.deepEqual(shares, [
    { person: 'A', amountMinor: 34 },
    { person: 'B', amountMinor: 33 },
    { person: 'C', amountMinor: 33 },
  ]);
  assert.equal(shares.reduce((sum, item) => sum + item.amountMinor, 0), 100);
  assert.deepEqual(splitMinorUnits(2, ['A', 'B', 'C']), [
    { person: 'A', amountMinor: 1 },
    { person: 'B', amountMinor: 1 },
    { person: 'C', amountMinor: 0 },
  ]);
});

test('balance calculation is zero-sum and simplified debts settle all balances', () => {
  const balances = calculateBalances([
    { payer: 'A', participants: ['A', 'B', 'C'], amountMinor: 1000 },
    { payer: 'B', participants: ['A', 'B'], amountMinor: 500 },
  ]);
  assert.equal(Object.values(balances).reduce((sum, value) => sum + value, 0), 0);
  assert.throws(() => calculateBalances([
    { payer: 'A', participants: ['B'], amountMinor: Number.MAX_SAFE_INTEGER },
    { payer: 'A', participants: ['B'], amountMinor: Number.MAX_SAFE_INTEGER },
    { payer: 'A', participants: ['B'], amountMinor: Number.MAX_SAFE_INTEGER },
  ]), RangeError);
  const transfers = simplifyDebts(balances);
  const settled = { ...balances };
  for (const transfer of transfers) {
    settled[transfer.from] += transfer.amountMinor;
    settled[transfer.to] -= transfer.amountMinor;
  }
  assert.ok(Object.values(settled).every((value) => value === 0));
  assert.throws(() => calculateBalances([{ payer: '', participants: [], amountMinor: 1 }]));
});

test('calendar month addition clamps month-end dates without drifting', () => {
  assert.equal(addPeriod('2027-01-31', 'month'), '2027-02-28');
  assert.equal(addPeriod('2028-01-31', 'month'), '2028-02-29');
  assert.equal(addPeriod('2027-01-31', 'year'), '2028-01-31');
  assert.throws(() => addPeriod('2027-01-01', 'fortnight'));
});

test('recurring payment forecasts are bounded, ordered and pause-aware', () => {
  const events = forecastRecurring([
    { name: 'Monthly', amountMinor: 1200, nextCharge: '2027-01-31', period: 'month' },
    { name: 'Paused', amountMinor: 100, nextCharge: '2027-01-01', period: 'month', status: 'paused' },
    { name: 'Annual', amountMinor: 600, nextCharge: '2027-03-01', period: 'year' },
  ], '2027-01-01', 90);
  assert.deepEqual(events.map((event) => event.date), ['2027-01-31', '2027-02-28', '2027-03-28', '2027-03-01'].sort());
  assert.equal(monthlyEquivalent(1200, 'year'), 100);
  assert.throws(() => forecastRecurring([], '2027-01-01', 0));
});

test('warranty state distinguishes expired, urgent, active and missing dates', () => {
  const now = new Date('2027-01-01T12:00:00');
  assert.equal(warrantyState({ warrantyUntil: '2026-12-31' }, now).state, 'expired');
  assert.equal(warrantyState({ warrantyUntil: '2027-01-10' }, now).state, 'soon');
  assert.equal(warrantyState({ warrantyUntil: '2027-03-01' }, now).state, 'active');
  assert.equal(warrantyState({}, now).state, 'unknown');
});

test('shopping list subtracts pantry inventory and aggregates recipe ingredients', () => {
  const list = buildShoppingList([
    { ingredients: [{ name: 'Rice', quantity: 2, unit: 'kg' }, { name: 'Beans', quantity: 1, unit: 'can' }] },
    { ingredients: [{ name: 'rice', quantity: 1, unit: 'kg' }] },
  ], [{ name: 'Rice', quantity: 1 }]);
  assert.deepEqual(list, [
    { name: 'Beans', quantity: 1, unit: 'can' },
    { name: 'Rice', quantity: 2, unit: 'kg' },
  ]);
});

test('commute queue respects duration budget and reports unused time', () => {
  const result = composeCommuteQueue([
    { title: 'A', minutes: 8, position: 0 },
    { title: 'B', minutes: 12, position: 1 },
  ], 15);
  assert.equal(result.plannedMinutes, 15);
  assert.equal(result.unusedMinutes, 0);
  assert.equal(result.queue[1].scheduledMinutes, 7);
  assert.equal(result.queue[1].clipped, true);
  assert.throws(() => composeCommuteQueue([], 1441));
});

test('backup validation rejects unsupported schemas and duplicate record IDs', () => {
  const snapshot = { schema: DATA_SCHEMA, records: [], attachments: [] };
  assert.equal(validateBackup(snapshot), true);
  assert.throws(() => validateBackup({ ...snapshot, schema: 'unknown' }));
  assert.throws(() => validateBackup({ ...snapshot, attachments: [{ id: 'a', name: 'x', kind: 'image/png', size: 1, base64: '!!!=' }] }));
  assert.throws(() => validateBackup({
    ...snapshot,
    records: [{ id: 'record', appId: 'splitrent', attachmentId: 'missing', data: {} }],
  }));
  assert.throws(() => validateBackup({
    ...snapshot,
    attachments: [
      { id: 'same', name: 'a', kind: 'image/png', size: 1, base64: 'AA==' },
      { id: 'same', name: 'b', kind: 'image/png', size: 1, base64: 'AA==' },
    ],
  }));
  assert.throws(() => validateBackup({
    ...snapshot,
    records: [
      { id: 'same', appId: 'splitrent', data: {} },
      { id: 'same', appId: 'receiptpulse', data: {} },
    ],
  }));
});