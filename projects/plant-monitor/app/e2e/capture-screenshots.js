// Captures the app's main screens from the Expo web MOCK builds (demo data, no backend, no phone) for
// projects/plant-monitor/app/screenshots/<date>/. Phone-sized viewport (390x844) at deviceScaleFactor 2.
// Two builds: free (EXPO_PUBLIC_MOCK_AUTH=1) and premium (+ EXPO_PUBLIC_MOCK_PREMIUM=1).
// Run from projects/plant-monitor/app:  CHROMIUM_PATH=/usr/bin/google-chrome node e2e/capture-screenshots.js
// Env: OUT_DIR (default ./screenshots/2026-12-14), CHROMIUM_PATH (optional; unset = Playwright's own build).
// A screen that cannot be reached is logged as MISSING with the reason; no image is drawn by hand.
'use strict';
const { chromium } = require('playwright');
const { spawnSync } = require('node:child_process');
const fs = require('node:fs');
const http = require('node:http');
const os = require('node:os');
const path = require('node:path');

const APP_DIR = path.resolve(__dirname, '..');
const OUT_DIR = process.env.OUT_DIR || path.join(APP_DIR, 'screenshots', '2026-12-14');
const TMP = fs.mkdtempSync(path.join(os.tmpdir(), 'plant-shots-'));
const MIME = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.json': 'application/json', '.png': 'image/png', '.jpg': 'image/jpeg', '.ico': 'image/x-icon', '.ttf': 'font/ttf', '.svg': 'image/svg+xml', '.woff2': 'font/woff2', '.woff': 'font/woff' };
const SAMPLE_CODE = 'NW1:nw-a1b2c3d4e5f6:7KQ2M9XD'; // fake label from fakeProvisioning.ts (mock only)
const log = [];

function build(name, env, dir) {
  const r = spawnSync('npx', ['expo', 'export', '--platform', 'web', '--output-dir', dir], {
    cwd: APP_DIR, env: { ...process.env, ...env }, stdio: ['ignore', 'ignore', 'inherit'], timeout: 540000,
  });
  if (r.status !== 0) throw new Error(`expo export failed for ${name}`);
}

function serve(root) {
  return http.createServer((req, res) => {
    const urlPath = decodeURIComponent(new URL(req.url, 'http://x').pathname);
    let file = path.join(root, urlPath);
    if (!file.startsWith(root) || !fs.existsSync(file) || fs.statSync(file).isDirectory()) file = path.join(root, 'index.html');
    res.writeHead(200, { 'Content-Type': MIME[path.extname(file)] || 'application/octet-stream' });
    fs.createReadStream(file).pipe(res);
  });
}

async function session(browser, base) {
  const ctx = await browser.newContext({ viewport: { width: 390, height: 844 }, deviceScaleFactor: 2, isMobile: true, locale: 'en-US' });
  const page = await ctx.newPage();
  await page.goto(base);
  await page.getByText('Know when your plants are thirsty').waitFor({ timeout: 90000 });
  return { ctx, page };
}

// Runs one capture; a failure is recorded as MISSING with its reason and the run goes on.
async function shot(page, name, label, steps) {
  try {
    await steps();
    await page.evaluate(() => document.fonts.ready);
    await page.waitForTimeout(400);
    await page.screenshot({ path: path.join(OUT_DIR, name), animations: 'disabled' });
    log.push(`OK      ${name}  (${label})`);
  } catch (e) {
    log.push(`MISSING ${name}  (${label}): ${String(e.message).split('\n')[0]}`);
    await page.screenshot({ path: path.join(TMP, `debug-${name}`) }).catch(() => {});
  }
}

async function signUp(page) {
  await page.getByRole('button', { name: 'Create account' }).click();
  await page.getByLabel('E-mail', { exact: true }).fill('demo@example.com');
  await page.getByLabel('Password', { exact: true }).fill('correct-horse-1');
  await page.getByRole('button', { name: 'Create account' }).click();
  await page.getByText('My plants', { exact: true }).first().waitFor({ timeout: 15000 });
}

async function openTab(page, name) { await page.getByRole('tab', { name }).click(); }

async function openBasil(page) {
  await page.getByText('Basil', { exact: true }).first().click();
  await page.getByText('Latest reading').waitFor();
}

// Screens name their back control "Go back" (a11y.back) or "Back" (common.back); try both.
async function back(page) {
  const go = page.getByRole('button', { name: 'Go back' });
  if (await go.count()) return go.first().click();
  return page.getByRole('button', { name: 'Back', exact: true }).first().click();
}

async function freeCapture(browser, base) {
  const { ctx, page } = await session(browser, base);
  await shot(page, '01-onboarding-welcome.png', 'onboarding: Welcome, route /', async () => {
    await page.getByText('Know when your plants are thirsty').waitFor();
  });
  await signUp(page);
  await shot(page, '02-plant-list.png', 'Plants tab, route /plants (5 demo plants)', async () => {
    await page.getByText('Rubber tree', { exact: true }).first().waitFor();
  });
  await openBasil(page);
  await shot(page, '03-plant-detail-7-day-chart.png', 'plant detail, top: latest reading and 7-day hourly chart', async () => {
    await page.getByText('Soil moisture, last 7 days (hourly)').scrollIntoViewIfNeeded();
  });
  await shot(page, '04-plant-detail-hourly-table.png', 'plant detail, hourly readings table (last 7 days)', async () => {
    await page.getByText('Hourly readings, last 7 days').scrollIntoViewIfNeeded();
  });
  await page.getByRole('button', { name: 'Care tips' }).scrollIntoViewIfNeeded();
  await shot(page, '05-care-tips-free-locked.png', 'Care tips, free account (premium gate), from plant detail', async () => {
    await page.getByRole('button', { name: 'Care tips' }).click();
    await page.getByText(/Premium/).first().waitFor({ timeout: 15000 });
  });
  // Free accounts do not see the dashboard or Connect-AI entries on Profile (ProfileScreen, FR-P04), so no free capture of those.
  await back(page); // care tips -> plant detail
  await back(page); // plant detail -> plant list
  await openTab(page, 'Profile');
  await shot(page, '06-setup-find-sensor.png', 'device setup, step 1: find sensor (mock BLE, no Bluetooth)', async () => {
    await page.getByRole('button', { name: 'Add a sensor' }).click();
    await page.getByRole('button', { name: 'Find my sensor' }).click();
    await page.getByText('NW-d4e5f6').waitFor({ timeout: 15000 });
  });
  await shot(page, '07-setup-connect-code.png', 'device setup, step 2: type the sensor code (fake label)', async () => {
    await page.getByText('NW-d4e5f6').first().click();
    await page.getByText('Connect to your sensor').waitFor({ timeout: 15000 });
  });
  await page.getByLabel('Sensor code (from the label)').fill(SAMPLE_CODE).catch(() => {});
  await page.getByRole('button', { name: 'Connect', exact: true }).click().catch(() => {});
  await shot(page, '08-setup-wifi.png', 'device setup, step 3: Wi-Fi choice (fake networks)', async () => {
    await page.getByText('Choose your Wi-Fi').waitFor({ timeout: 15000 });
  });
  await page.getByText('HomeNet-2G', { exact: true }).click().catch(() => {});
  await page.getByLabel('Wi-Fi password').fill('correct-horse').catch(() => {});
  await page.getByRole('button', { name: 'Continue' }).click().catch(() => {});
  await shot(page, '09-setup-name-sensor.png', 'device setup, step 4: name the sensor', async () => {
    await page.getByText('Name your sensor').waitFor({ timeout: 30000 });
  });
  await page.getByLabel('Sensor name').fill('Basil on the sill').catch(() => {});
  await page.getByRole('button', { name: 'Connect sensor' }).click().catch(() => {});
  await shot(page, '10-setup-photo.png', 'device setup, step 5: plant photo (skip available)', async () => {
    await page.getByText('Take a photo').waitFor({ timeout: 30000 });
  });
  await page.getByRole('button', { name: 'Skip for now' }).click().catch(() => {});
  await shot(page, '11-setup-plant-details.png', 'device setup, step 6: plant details', async () => {
    await page.getByText('About your plant').waitFor({ timeout: 30000 });
  });
  await page.getByLabel('Plant name').fill('Basil').catch(() => {});
  await page.getByText('House', { exact: true }).click().catch(() => {});
  await page.getByLabel('Room or area').fill('Kitchen window').catch(() => {});
  await page.getByLabel('City').fill('Berlin').catch(() => {});
  await page.getByRole('button', { name: 'Save plant' }).click().catch(() => {});
  await shot(page, '12-setup-done.png', 'device setup, step 7: done (fake save, nothing stored)', async () => {
    await page.getByText('is connected', { exact: false }).waitFor({ timeout: 30000 });
  });
  await ctx.close();
}

async function premiumCapture(browser, base) {
  const { ctx, page } = await session(browser, base);
  await signUp(page);
  await openTab(page, 'Profile');
  await shot(page, '13-premium-dashboard-30-day.png', 'premium dashboard, 30-day window, route profile -> dashboard', async () => {
    await page.getByRole('button', { name: 'Premium dashboard' }).click();
    await page.getByText('Last 30 days', { exact: false }).first().waitFor({ timeout: 20000 });
    await page.getByText('Daily soil moisture', { exact: true }).scrollIntoViewIfNeeded();
  });
  await shot(page, '14-premium-dashboard-90-day.png', 'premium dashboard, 90-day window (switch button)', async () => {
    await page.getByRole('button', { name: '90 days' }).click();
    await page.getByText('Last 90 days', { exact: false }).first().waitFor({ timeout: 20000 });
    await page.getByText('Daily soil moisture', { exact: true }).scrollIntoViewIfNeeded();
  });
  await back(page);
  await openTab(page, 'Plants');
  await openBasil(page);
  await shot(page, '15-care-tips-premium.png', 'Care tips, premium account (tips client not wired in mock build)', async () => {
    await page.getByRole('button', { name: 'Care tips' }).click();
    await page.getByText('Care tips', { exact: true }).first().waitFor({ timeout: 15000 });
    await page.waitForTimeout(1500);
  });
  await back(page); // care tips -> plant detail
  await back(page); // plant detail -> plant list
  await openTab(page, 'Profile');
  await shot(page, '16-connect-ai-premium.png', 'Connect your AI, premium account (key service not wired in mock build)', async () => {
    await page.getByRole('button', { name: 'Connect your AI' }).click();
    await page.getByText('Connect your AI', { exact: true }).first().waitFor({ timeout: 15000 });
    await page.waitForTimeout(1500);
  });
  await ctx.close();
}

(async () => {
  fs.mkdirSync(OUT_DIR, { recursive: true });
  const freeDir = path.join(TMP, 'free');
  const premDir = path.join(TMP, 'premium');
  build('free', { EXPO_PUBLIC_MOCK_AUTH: '1' }, freeDir);
  build('premium', { EXPO_PUBLIC_MOCK_AUTH: '1', EXPO_PUBLIC_MOCK_PREMIUM: '1' }, premDir);
  const srvFree = serve(freeDir); const srvPrem = serve(premDir);
  await new Promise((r) => srvFree.listen(0, '127.0.0.1', r));
  await new Promise((r) => srvPrem.listen(0, '127.0.0.1', r));
  const browser = await chromium.launch(process.env.CHROMIUM_PATH ? { executablePath: process.env.CHROMIUM_PATH } : undefined);
  try {
    await freeCapture(browser, `http://127.0.0.1:${srvFree.address().port}/`);
    await premiumCapture(browser, `http://127.0.0.1:${srvPrem.address().port}/`);
  } finally {
    console.log(log.join('\n'));
    await browser.close();
    srvFree.close(); srvPrem.close();
  }
})().catch((e) => { console.error(e); process.exit(1); });
