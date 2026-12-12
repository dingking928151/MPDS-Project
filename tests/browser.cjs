const { chromium } = require('playwright');
const fs = require('node:fs'),
  path = require('node:path'),
  { spawn } = require('node:child_process'),
  assert = require('node:assert/strict');
const media = process.env.MPDS_MEDIA || path.resolve('test-scratch');
fs.mkdirSync(media, { recursive: true });
const root = process.cwd();
async function start(run, options = {}) {
  const temp = fs.mkdtempSync(path.join(media, 'check-'));
  for (const folder of ['samples', 'web'])
    fs.cpSync(path.join(root, folder), path.join(temp, folder), { recursive: true });
  const server = spawn(path.join(root, 'mpds.exe'), ['--serve'], { cwd: temp, windowsHide: true });
  server.stderr.on('data', (chunk) => console.log(chunk.toString()));
  let browser;
  const errors = [];
  try {
    const url = await new Promise((resolve, reject) => {
      let output = '';
      server.stdout.on('data', (chunk) => {
        output += chunk.toString();
        const match = output.match(/http:\/\/127\.0\.0\.1:\d+\//);
        if (match) resolve(match[0]);
      });
      server.once('exit', (code) => reject(Error('Server exit ' + code)));
    });
    browser = await chromium.launch({
      channel: 'msedge',
      headless: true,
      args: ['--disable-background-networking', '--disable-sync', '--no-first-run'],
    });
    const context = await browser.newContext({
      viewport: { width: 1440, height: 960 },
      locale: 'en-US',
      acceptDownloads: true,
      ...options,
    });
    const page = await context.newPage();
    page.setDefaultTimeout(6500);
    page.on('pageerror', (e) => {
      errors.push(e.message);
      console.log('ERROR', e.message);
    });
    const snap = async (name) => {
      await page.screenshot({
        path: path.join(media, name + '.png'),
        fullPage: true,
        animations: 'disabled',
      });
    };
    const idle = async () => page.waitForFunction(() => !document.body.hasAttribute('aria-busy'));
    const click = async (selector) => {
      await page.locator(selector).first().click();
      await idle();
    };
    const act = async (op) => click(`[data-action="${op}"]`);
    const set = async (name, val) => {
      await page.locator(`[name="${name}"]`).last().fill(val);
    };
    const shot = async (name, w, h) => {
      if (w) await page.setViewportSize({ width: w, height: h });
      await snap(name);
    };
    await page.goto(url);
    await page.locator('#auth').waitFor();
    await run({ page, context, shot, act, idle, click, set, temp, url, media, server, errors });
    assert.deepEqual(errors, []);
    console.log('Browser checks passed.');
  } finally {
    if (browser) await browser.close();
    server.kill();
  }
}
module.exports = { start };
