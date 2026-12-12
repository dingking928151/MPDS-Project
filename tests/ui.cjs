const { start } = require('./browser.cjs');
const assert = require('node:assert/strict'),
  fs = require('node:fs'),
  path = require('node:path');
start(async ({ page, act, click, set, idle, url, temp, shot }) => {
  let n = 0;
  const eq = (name, actual, expected) => {
    assert.deepEqual(actual, expected, name);
    console.log(`W${++n} PASS  ${name} = ${expected}`);
  };
  const txt = (s) => page.locator(s).first().innerText();
  const save = () => click('#editor button.primary');
  const filter = () => click('#filter .primary');
  const select = (name, v) => page.locator(`#filter [name=${name}]`).selectOption(v);
  await act('demo');
  eq('December net', await txt('.balance strong'), '¥4,798.50');
  eq('Savings rate', await txt('.balance small'), '54.8% savings rate');
  await click('[data-action="category"][data-cat="Food"]');
  eq('Category drilldown', await page.locator('.row').count(), 3);
  await select('sort', 'amount-asc');
  await filter();
  eq('Cheapest food first', await txt('.rowtext b'), 'Campus cafe');
  const waitDownload = page.waitForEvent('download');
  await act('export');
  const file = await waitDownload;
  const lines = fs
    .readFileSync(await file.path(), 'utf8')
    .trim()
    .split(/\r?\n/);
  eq('CSV data row count', lines.length - 1, 3);
  eq('CSV order', lines[1].includes('Campus cafe'), true);
  await act('clear');
  await act('forward');
  eq('Second page count', await page.locator('.row').count(), 2);
  await act('back');
  await act('add');
  await set('amount', '0');
  await set('category', 'Food');
  await set('note', 'Tea, "A"');
  await save();
  eq('Reject zero', await txt('#editor .error'), 'Amount must be greater than zero.');
  await set('amount', '162');
  await save();
  eq('Limit warning', (await txt('#toast')).includes('100%'), true);
  await act('budgets');
  eq('Food limit reached', (await txt('button.progress.limit')).includes('Limit reached'), true);
  await act('entries');
  await click('.row:has-text("Tea,")');
  await set('amount', '1.25');
  await save();
  eq('Watch warning', (await txt('#toast')).includes('80%'), true);
  await click('.row:has-text("Tea,")');
  await act('confirmDelete');
  await act('close');
  eq('Cancel deletion', await page.locator('.row:has-text("Tea,")').count(), 1);
  await click('.row:has-text("Tea,")');
  await act('confirmDelete');
  await click('.solid');
  await act('overview');
  eq('Reconcile after delete', await txt('.balance strong'), '¥4,798.50');
  await act('prev');
  eq('Previous month', (await txt('.month label')).trim(), 'November 2026');
  await act('next');
  await act('reports');
  eq('Top five', await page.locator('.row').count(), 5);
  eq('ASCII amount', (await txt('pre')).includes('Net 4798.50'), true);
  await act('logout');
  await act('register');
  await set('name', 'case_user');
  await set('password', 'Local-demo-47');
  await click('#auth .primary');
  eq('New account has no history', await txt('.balance strong'), '¥0.00');
  await act('budgets');
  await act('budget');
  await set('category', '餐饮');
  await set('amount', '500');
  await save();
  eq('Unicode category', await txt('.progress b'), '餐饮');
  await act('schedule');
  await act('rule');
  await set('category', '餐饮');
  await set('amount', '10');
  await set('note', '早餐');
  await save();
  eq('Rule saved', await page.locator('.rule').count(), 1);
  for (const i of [1, 2]) {
    await act('logout');
    await set('name', 'case_user');
    await set('password', 'Local-demo-47');
    await click('#auth .primary');
    eq('Posting after login ' + i, await txt('.balance strong'), '−¥10.00');
  }
  await act('schedule');
  await act('toggle');
  eq('Pause rule', await txt('[data-action=toggle]'), 'Resume');
  await act('logout');
  for (const w of [1440, 1280, 1024, 768, 390, 360, 320]) {
    await page.setViewportSize({ width: w, height: 844 });
    await act('demo');
    for (const section of ['overview', 'entries', 'budgets', 'schedule', 'reports']) {
      await act(section);
      const width = await page.evaluate(() => document.documentElement.scrollWidth);
      assert.equal(width, w, `${section} overflows at ${w}`);
    }
    eq('All five views fit ' + w, true, true);
    await act('logout');
  }
  await page.setViewportSize({ width: 1440, height: 950 });
  await act('demo');
  eq('Six-month trend', await page.locator('.flow button').count(), 6);
  await act('daily');
  eq('Daily view', await page.locator('.timeline>div').count(), 31);
  await act('monthly');
  await act('entries');
  await set('keyword', 'CAFE');
  eq('Stale export disabled', await page.locator('[data-action=export]').isDisabled(), true);
  await filter();
  eq('Keyword result', await txt('.rowtext b'), 'Campus cafe');
  await act('trash');
  await act('restore');
  await act('overview');
  eq('Restore reconciles', await txt('.balance strong'), '¥4,797.25');
  await act('budgets');
  await act('next');
  await act('copy');
  eq('Copied limits', await page.locator('.limits .progress').count(), 6);
  await act('copy');
  eq('Repeat copy', await txt('#toast'), 'Budgets copied: 0');
  await act('prev');
  await act('add');
  await set('category', 'Food');
  await set('amount', '200');
  eq('Before-save warning', (await txt('#preview')).includes('over budget'), true);
  await act('close');
  await idle();
  await act('overview');
  await act('language');
  eq('Chinese heading', await txt('h1'), '总览');
  eq('Language preserves totals', await txt('.balance strong'), '¥4,797.25');
  await act('add');
  await set('category', 'Food');
  await set('amount', '0');
  await save();
  eq('Chinese validation', await txt('#editor .error'), '金额必须大于零。');
  await act('close');
  await act('entries');
  await set('keyword', 'CAFE');
  await filter();
  await act('language');
  eq('Query survives locale change', await txt('.rowtext b'), 'Campus cafe');
  await act('language');
  for (const w of [1280, 768, 390, 320]) {
    await page.setViewportSize({ width: w, height: 844 });
    for (const section of ['overview', 'entries', 'budgets', 'schedule', 'reports']) {
      await act(section);
      assert.equal(await page.evaluate(() => document.documentElement.scrollWidth), w);
    }
  }
  eq('Chinese layouts', true, true);
}).catch((e) => {
  console.error(e);
  process.exitCode = 1;
});
