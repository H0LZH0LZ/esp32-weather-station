// Prüft die Einstellungsseite (docs/demo/) in Chromium: Handy und Desktop, hell und dunkel, beide Sprachen.
//   node tests/test_web.js [Ordner für Bilder]
const { chromium } = require('playwright'), http = require('http'), fs = require('fs'), path = require('path');
const root = path.join(__dirname, '../docs/demo'), out = process.argv[2];
let bad = 0, n = 0;
const check = (ok, what) => { n++; if (!ok) { bad++; console.log('FEHLER: ' + what); } };
const HITS = { results: [{ name: 'Neustadt an der Weinstraße', latitude: 49.35009, longitude: 8.13886, country: 'Deutschland', admin1: 'Rheinland-Pfalz' }, { name: 'Neustadt <b>', latitude: 50.1, longitude: 9.1, country: 'Deutschland' }] };

(async () => {
  const server = http.createServer((q, r) => { const f = path.join(root, q.url.split('?')[0] === '/' ? 'index.html' : path.basename(q.url.split('?')[0]));
    fs.readFile(f, (e, d) => { r.writeHead(e ? 404 : 200, { 'Content-Type': f.endsWith('html') ? 'text/html; charset=utf-8' : 'font/woff2' }); r.end(d); }); }).listen(0);
  const url = `http://127.0.0.1:${server.address().port}/`, browser = await chromium.launch();
  const open = async (o, query, block) => {
    const ctx = await browser.newContext(o), page = await ctx.newPage();
    page.errors = [];
    page.on('pageerror', e => page.errors.push(e.message));
    page.on('console', m => { if (m.type() === 'error') page.errors.push(m.text()); });
    page.on('dialog', d => d.accept());
    await ctx.route('https://geocoding-api.open-meteo.com/**', r => block ? r.abort() : r.fulfill({ json: r.request().url().includes('nix') ? {} : HITS }));
    await page.goto(url + query);
    await page.waitForFunction(() => document.querySelectorAll('#places .cur').length && document.querySelectorAll('#status .srow').length > 5 && live);
    return page;
  };
  const sizes = { handy: { viewport: { width: 360, height: 740 }, isMobile: true, hasTouch: true }, desktop: { viewport: { width: 1280, height: 900 } } };
  await Promise.all(Object.entries(sizes).flatMap(([size, o]) => ['light', 'dark'].flatMap(colorScheme => ['de', 'en'].map(async lang => {
    const name = `${size}-${colorScheme}-${lang}`, page = await open({ ...o, colorScheme, deviceScaleFactor: 2 }, '?lang=' + lang);
    check(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), name + ': Seite zu breit');
    const small = await page.evaluate(() => [...document.querySelectorAll('main button, main select, main .seg label, main .chk, main input[type=text], main input[type=password], .list li.tap')]
      .filter(e => e.offsetParent && e.getBoundingClientRect().height < 43.5).map(e => e.id || e.textContent));
    check(!small.length, name + ': Tippflächen zu klein: ' + small);
    const look = await page.evaluate(async () => { await document.fonts.ready; const c = getComputedStyle(document.documentElement), b = getComputedStyle(document.querySelector('#f_net button[type=submit]'));
      return { font: document.fonts.check('16px Raleway') && [...document.fonts].some(f => f.status === 'loaded'), empty: ['--bg', '--card', '--card2', '--fg', '--mute', '--line', '--hov', '--acc', '--accfg', '--ok', '--warn', '--err'].filter(v => !c.getPropertyValue(v)), button: b.backgroundColor }; });
    check(look.font, name + ': Schrift nicht geladen');
    check(!look.empty.length && look.button !== 'rgba(0, 0, 0, 0)', name + ': Farben fehlen: ' + look.empty);
    check(await page.evaluate(() => [...document.querySelectorAll('#places li>span:first-child')].every(e => e.scrollWidth <= e.clientWidth + 1 && e.offsetWidth >= 100)), name + ': Ortsnamen zu schmal');
    const missing = await page.evaluate(() => [...document.querySelectorAll('[data-i]')].map(e => e.dataset.i).filter(k => EN[k] === undefined));
    check(!missing.length, name + ': ohne Übersetzung: ' + missing);
    if (out) await page.screenshot({ path: path.join(out, name + '.png'), fullPage: true });
    check(!page.errors.length, name + ': ' + page.errors);
  }))));

  // Bedienung
  const p = await open({ ...sizes.handy }, '?lang=de'), picture = () => p.evaluate(() => { let h = 0; for (const v of px) h = (h * 31 + v) | 0; return h; });
  const value = k => p.evaluate(k => fetch('/api/config').then(r => r.json()).then(c => c.p[k][0]), k), list = () => p.locator('#places li').allTextContents();
  const waits = (f, what) => p.waitForFunction(f, null, { timeout: 4000 }).then(() => check(true, what), () => check(false, what));
  await p.click('label[for=fahr1]'); check(await value('fahr') === 1, '°F');
  await p.click('label[for=wind2]'); check(await value('wind') === 2, 'mph');
  await p.click('label[for=h121]'); await waits(() => document.querySelector('#nfrom').selectedOptions[0].text === '10 pm', '12 Stunden auch in der Auswahl');
  await p.click('label[for=theme1]'); await waits(() => (px[0] & 255) > 200, 'helles Display im Live-Bild');
  await p.selectOption('#nfrom', '23'); check(await value('nfrom') === 23, 'Nacht ab 23 Uhr');
  await p.locator('#auto').fill('3'); await waits(() => document.querySelector('#v_auto').textContent === '15 s', 'Wechsel alle 15 s'); check(await value('auto') === 15, 'Stufe gespeichert');
  await p.uncheck('#night'); await waits(() => document.querySelector('#nightbox').hidden, 'Nachtfelder ausgeblendet');
  for (const i of [0, 1, 2]) await p.uncheck('#vw' + i);
  await p.click('#vw3'); check(await value('views') === 8 && await p.isChecked('#vw3'), 'letzte Ansicht bleibt');
  await p.click('#defBtn'); await waits(() => cfg.p.views[0] === 15 && cfg.p.fahr[0] === 0, 'Standard');
  await p.waitForTimeout(300);
  const before = await picture(); await p.click('[data-k=boot]'); await p.waitForTimeout(400); check(before !== await picture(), 'BOOT wechselt die Ansicht');
  await p.click('[data-k=key]'); await waits(() => /Hamburg · wird angezeigt/.test(document.querySelector('#places').textContent), 'KEY wechselt den Ort');
  await p.fill('#q', 'nix'); await p.click('#qBtn'); await waits(() => /Nichts gefunden/.test(document.querySelector('#hits').textContent), 'kein Treffer');
  await p.fill('#q', 'Neustadt'); await p.click('#qBtn'); await p.waitForSelector('#hits .tap');
  check(await p.locator('#hits b').count() === 0, 'fremder Text wird nicht als HTML gelesen');
  await p.locator('#hits .tap').first().click(); await waits(() => /Neustadt an der Weinstraße · wird angezeigt/.test(document.querySelector('#places').textContent), 'Ort gespeichert');
  await p.locator('#places li', { hasText: 'Neustadt' }).getByRole('button', { name: /Löschen/ }).click(); await waits(() => document.querySelectorAll('#places li').length === 2, 'Ort gelöscht');
  await p.click('#scanBtn'); await p.waitForSelector('#scanList .tap', { timeout: 5000 }); await p.locator('#scanList .tap', { hasText: 'Werkstatt' }).click();
  check(await p.inputValue('#ssid') === 'Werkstatt', 'Netz übernommen');
  await p.fill('#npw', 'kurz'); await p.click('#f_net button[type=submit]'); check(/8–63/.test(await p.textContent('#msg')), 'zu kurzes Passwort');
  await p.fill('#npw', 'geheim-123'); await p.click('#f_net button[type=submit]'); await waits(() => /Werkstatt/.test(document.querySelector('#nets').textContent), 'Netz gespeichert');
  check(!(await p.content()).includes('geheim-123') && await p.inputValue('#npw') === '', 'Passwort wird nicht mehr angezeigt');
  check(await p.locator('#log div').count() > 2, 'Protokoll');
  await p.click('#menuBtn'); await p.selectOption('#langSel', 'en'); check(await value('lang') === 1 && /Places/.test(await p.textContent('#s_place')), 'Sprache gilt auch für das Display');
  await p.keyboard.press('Escape');
  await p.click('#wipeBtn'); await waits(() => cfg, 'Werkszustand'); await p.waitForTimeout(400);
  if (out) await p.locator('#lcd').screenshot({ path: path.join(out, 'einrichtung.png') });
  check(!p.errors.length, 'Bedienung: ' + p.errors);
  const offline = await open({ ...sizes.handy }, '?lang=de', true); await offline.fill('#q', 'Ulm'); await offline.click('#qBtn'); await offline.waitForFunction(() => /Suche nicht möglich/.test(document.querySelector('#msg').textContent)); check(true, 'Suche ohne Internet');
  await browser.close(); server.close();
  console.log(`${n} Prüfungen, ${bad} Fehler`); process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
