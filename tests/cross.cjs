const { start } = require('./browser.cjs');
const { spawnSync } = require('node:child_process');
const assert = require('node:assert/strict'),
  fs = require('node:fs'),
  path = require('node:path');
const exe = path.resolve('mpds.exe');
let dir,
  n = 0;
const test = (label, pass) => {
  assert.ok(pass, label);
  console.log(`X${++n} PASS  ${label}`);
};
const category = '国际交通及日常通勤记账示例分类';
const user = 'sample_account_123456789';
const password = 'Accounting-26';
const memo = 'Large entry 票据 ' + 'a'.repeat(188);
const runConsole = (input) =>
  spawnSync(exe, [], { input: input.join('\n') + '\n', encoding: 'utf8', cwd: dir, windowsHide: true });
start(async ({ page, act, click, set, idle, temp, shot }) => {
  dir = temp;
  const locked = runConsole(['0']);
  test('Second process refuses a locked ledger', locked.status === 1 && locked.stderr.includes('busy'));
  await act('register');
  await set('name', user);
  await set('password', password);
  await click('#auth .primary');
  await act('budgets');
  await act('budget');
  await set('category', category);
  await set('amount', '99999999.99');
  await click('#editor .primary');
  await act('add');
  await set('category', category);
  await set('amount', '99999999.99');
  await set('note', memo);
  await click('#editor .primary');
  test('Largest amount is saved', (await page.locator('.progress.limit').count()) === 1);
  await act('schedule');
  await act('rule');
  await set('category', category);
  await set('amount', '99999999.99');
  await set('note', memo);
  await click('#editor .primary');
  await act('toggle');
  const trouble = [];
  for (const w of [1440, 1280, 1024, 990, 768, 390, 320]) {
    await page.setViewportSize({ width: w, height: 800 });
    for (const section of ['overview', 'entries', 'budgets', 'schedule', 'reports']) {
      await act(section);
      const bad = await page.evaluate(() =>
        Array.from(
          document.querySelectorAll(
            'html,.row,.progress,.metric,.profile,.rule,.limits,.panel,.summary,.budget-summary,.work'
          )
        )
          .filter((el) => el.scrollWidth > el.clientWidth + 1)
          .map((el) => [el.className, el.scrollWidth, el.clientWidth])
      );
      if (bad.length) trouble.push([section, w, bad]);
      if (w === 320 && process.env.MPDS_MEDIA) await shot('stress-' + section);
    }
  }
  if (trouble.length) console.log(JSON.stringify(trouble));
  test('Long notes and maximum amounts fit all 35 page sizes', trouble.length === 0);
  await act('logout');
  await idle();
})
  .then(() => {
    const month = new Date().toLocaleDateString('sv-SE').slice(0, 7);
    const output = runConsole([
      '1',
      user,
      password,
      '6',
      month,
      '4',
      '',
      '',
      category,
      'expense',
      'amount-desc',
      'Large',
      'y',
      '0',
    ]);
    test('Console reopens browser CSV files', output.status === 0);
    test('Console monthly total agrees', output.stdout.includes('Net -99999999.99'));
    test(
      'Unicode fields survive UI to console',
      output.stdout.includes(category) && output.stdout.includes(memo)
    );
    const csvDir = path.join(dir, 'exports');
    const csv = fs.readFileSync(path.join(csvDir, fs.readdirSync(csvDir)[0]), 'utf8').trim();
    test('Console export includes one matching row', csv.split('\n').length === 2 && csv.includes(category));
    const again = runConsole([
      '1',
      user,
      password,
      '1',
      '2026-01-01',
      'income',
      'Pay',
      '1.20',
      'Test',
      '6',
      '2026-01',
      '0',
    ]);
    test(
      'Console mutation saved',
      again.stdout.includes('Added #') &&
        fs.readFileSync(path.join(dir, 'data/transactions.csv'), 'utf8').includes('income,Pay,1.20,Test')
    );
    const eof = runConsole(['bad input', '2']);
    test('Invalid input and EOF recover', eof.status === 0 && eof.stdout.includes('Error:'));
  })
  .catch((e) => {
    console.error(e);
    process.exitCode = 1;
  });
