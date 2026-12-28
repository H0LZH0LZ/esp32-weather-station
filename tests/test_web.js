// Prüft Projektseite und Einstellungsseite (site/, vorher tools/build_web.sh) in Chromium: Handy und Desktop, hell und dunkel, beide Sprachen.
//   node tests/test_web.js [Ordner für Bilder]
const { chromium } = require('playwright'), http = require('http'), fs = require('fs'), path = require('path');
const root = path.join(__dirname, '../site'), out = process.argv[2];
let bad = 0, n = 0;
const check = (ok, what) => { n++; if (!ok) { bad++; console.log('FEHLER: ' + what); } };
const HITS = { results: [{ name: 'Neustadt an der Weinstraße', latitude: 55.758, longitude: 2.4437, country: 'Deutschland', admin1: 'Rheinland-Pfalz' }, { name: 'Neustadt <b>', latitude: 50.1, longitude: 9.1, country: 'Deutschland' }] };

(async () => {
  const server = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split('?')[0]), f = path.join(root, path.normalize(u.endsWith('/') ? u + 'index.html' : u));
    fs.readFile(f, (e, d) => { r.writeHead(e ? 404 : 200, { 'Content-Type': { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.woff2': 'font/woff2', '.json': 'application/json' }[path.extname(f)] || 'application/octet-stream' }); r.end(d); }); }).listen(0);
  const url = `http://127.0.0.1:${server.address().port}/`, browser = await chromium.launch({ args: ['--host-resolver-rules=MAP weather-station.local 127.0.0.1'] });
  const open = async (o, query, { block, limit, time } = {}) => {
    const ctx = await browser.newContext(o), page = await ctx.newPage();
    page.errors = []; page.forecasts = 0;
    page.on('pageerror', e => page.errors.push(e.message));
    page.on('console', m => { if (m.type() === 'error') page.errors.push(m.text()); });
    page.on('dialog', d => d.accept());
    await ctx.route('https://geocoding-api.open-meteo.com/**', r => block ? r.abort() : r.fulfill({ json: r.request().url().includes('nix') ? {} : HITS }));
    await ctx.route('https://api.open-meteo.com/**', r => { page.forecasts++; return r.fulfill(limit ? { status: 429, json: { error: true, reason: 'Daily API request limit exceeded. Please try again tomorrow.' } } : { path: path.join(__dirname, 'data/openmeteo-nachgebaut.json'), contentType: 'application/json' }); });
    await ctx.route('https://api.brightsky.dev/**', r => { page.radars = (page.radars || 0) + 1; return r.fulfill({ path: path.join(__dirname, 'data/radar-rand.json'), contentType: 'application/json' }); });
    if (time) await page.clock.setFixedTime(time);
    await page.goto(url + 'demo/' + query);
    await page.waitForFunction(() => document.querySelectorAll('#places .cur').length && document.querySelectorAll('#status .srow').length > 5 && live);
    return page;
  };
  const sizes = { handy: { viewport: { width: 360, height: 740 }, isMobile: true, hasTouch: true }, desktop: { viewport: { width: 1280, height: 900 } } };
  await Promise.all(Object.entries(sizes).flatMap(([size, o]) => ['light', 'dark'].flatMap(colorScheme => ['de', 'en'].map(async lang => {
    const name = `${size}-${colorScheme}-${lang}`, page = await open({ ...o, colorScheme, deviceScaleFactor: 2 }, '?lang=' + lang);
    check(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), name + ': Seite zu breit');
    const small = await page.evaluate(() => [...document.querySelectorAll('main button, main select, main .seg label, main .chk, main input[type=text], main input[type=password], .list li.tap')]
      .filter(e => e.offsetParent && !e.matches('.bk-line') && e.getBoundingClientRect().height < 43.5).map(e => e.id || e.textContent));   // .bk-line: nur Text, gedrückt wird am Board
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
  for (const i of [0, 1, 2, 4]) await p.uncheck('#vw' + i);
  await p.click('#vw3'); check(await value('views') === 8 && await p.isChecked('#vw3'), 'letzte Ansicht bleibt');
  await p.click('#defBtn'); await waits(() => cfg.p.views[0] === 31 && cfg.p.fahr[0] === 0, 'Standard');
  await p.waitForTimeout(300);
  const before = await picture(); await p.click('.bk-boot'); await p.waitForTimeout(400); check(before !== await picture(), 'BOOT wechselt die Ansicht');
  await p.click('.bk-key'); await waits(() => /Hamburg · wird angezeigt/.test(document.querySelector('#places').textContent), 'KEY wechselt den Ort');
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
  const offline = await open({ ...sizes.handy }, '?lang=de', { block: true }); await offline.fill('#q', 'Ulm'); await offline.click('#qBtn'); await offline.waitForFunction(() => /Suche nicht möglich/.test(document.querySelector('#msg').textContent)); check(true, 'Suche ohne Internet');
  // Live-Bild: wischen, Punkte, Pfeile, Tasten; nur wählbare Ansichten
  await Promise.all(Object.entries(sizes).map(async ([size, o]) => {
    const g = await open({ ...o }, '?lang=de');
    const at = async (i, what) => { await g.waitForFunction(() => !going, null, { timeout: 4000 }).catch(() => {}); await g.waitForTimeout(150);
      const [c, dot, t] = await g.evaluate(() => { const d = document.querySelector('#dotList [aria-current]'); return [cur, d ? +d.dataset.v : -1, new DOMMatrix(getComputedStyle(lcd).transform).m41]; });
      check(c === i && dot === i && Math.abs(t) < 1, `Live-Bild ${size}, ${what}: Ansicht ${c}, Punkt ${dot}, Versatz ${t} statt ${i}`); };
    await at(0, 'Anfang');
    await g.click('#next'); await at(1, 'Pfeil vor'); await g.click('#prev'); await at(0, 'Pfeil zurück'); await g.click('#prev'); await at(3, 'über den Anfang');
    await g.locator('#dotList .dot').nth(2).click(); await at(4, 'Punkt: Radar an dritter Stelle');
    await g.focus('#lcd'); await g.keyboard.press('ArrowLeft'); await at(1, 'Pfeiltaste');
    await g.evaluate(() => scrollTo(0, 0));
    const b = await g.locator('#lcd').boundingBox(), y = b.y + b.height / 2, mid = b.x + b.width / 2;
    const cdp = size === 'handy' && await g.context().newCDPSession(g);
    const swipe = async dx => {
      if (!cdp) { await g.mouse.move(mid - dx / 2, y); await g.mouse.down(); await g.mouse.move(mid + dx / 2, y, { steps: 6 }); await g.mouse.up(); return; }
      await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [{ x: mid - dx / 2, y }] });
      for (let i = 1; i <= 8; i++) { await cdp.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ x: mid - dx / 2 + dx * i / 8, y }] }); await g.waitForTimeout(12); }
      await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
    };
    await swipe(-180); await at(4, 'nach links wischen'); await swipe(180); await at(1, 'nach rechts wischen'); await swipe(18); await at(1, 'kleine Bewegung zählt nicht');
    await g.uncheck('#vw4'); await g.waitForFunction(() => avail.length === 4); await g.evaluate(() => scrollTo(0, 0)); await swipe(-180); await at(2, 'abgewählte Ansicht übersprungen');
    if (cdp) {   // senkrecht scrollt die Seite, statt zu blättern
      await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [{ x: mid, y }] });
      for (let i = 1; i <= 8; i++) { await cdp.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ x: mid, y: y - 20 * i }] }); await g.waitForTimeout(12); }
      await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] }); await g.waitForTimeout(300);
      check(await g.evaluate(() => scrollY > 50), 'senkrecht scrollt die Seite'); await at(2, 'senkrecht blättert nicht');
    }
    if (out) { await g.evaluate(() => scrollTo(0, 0)); await g.screenshot({ path: path.join(out, 'demo-' + size + '.png') }); }
    check(!g.errors.length, 'Live-Bild: ' + g.errors);
  }));

  // Demo mit echten Werten (nachgebaute Antwort, passende Uhrzeit)
  const SAMPLE = new Date(1781267520 * 1000), l = await open({ ...sizes.handy }, '?lang=de', { time: SAMPLE });
  const lw = (f, what) => l.waitForFunction(f, null, { timeout: 4000 }).then(() => check(true, what), () => check(false, what));
  check(l.forecasts === 0, 'ohne Zutun keine Abfrage bei Open-Meteo');
  await l.fill('#q', 'Neustadt'); await l.click('#qBtn'); await l.locator('#hits .tap').first().click();
  await lw(() => /Wetter geladen: Neustadt an der Weinstraße/.test(document.querySelector('#log').textContent) || (loadLog(), false), 'gesuchter Ort mit echten Werten');
  check(await l.inputValue('#dweather') === 'live' && !await l.isVisible('#dtime') && l.forecasts === 1, 'Demo auf echte Werte umgeschaltet');
  await l.waitForTimeout(400); if (out) await l.locator('#lcd').screenshot({ path: path.join(out, 'echt.png') });
  for (let i = 0; i < 2; i++) { check(!l.radars, 'Radar erst laden, wenn die Ansicht offen ist'); await l.click('.bk-boot'); await l.waitForTimeout(250); }
  await lw(() => /Radar geladen: Neustadt/.test(document.querySelector('#log').textContent) || (loadLog(), false), 'echtes Radar geladen');
  await l.waitForTimeout(300); check(l.radars === 1, 'Radar nur einmal geladen'); if (out) await l.locator('#lcd').screenshot({ path: path.join(out, 'radar.png') });
  const shotNow = () => l.evaluate(() => { let h = 0; for (const v of px) h = (h * 31 + v) | 0; return h; }), was = await shotNow();
  await l.selectOption('#dweather', '3'); await l.selectOption('#dnight', '1'); await l.waitForTimeout(400); check(was !== await shotNow(), 'Beispielwetter umgeschaltet');
  check(!l.errors.length, 'echte Werte: ' + l.errors);
  const h = await open({ ...sizes.desktop }, '?lang=de');
  await h.hover('.bk-key'); await h.mouse.down(); await h.waitForTimeout(800); await h.mouse.up(); await h.waitForTimeout(500);
  check(await h.inputValue('#bright') === '55', 'KEY lang: Helligkeit');
  const w0 = await h.evaluate(() => px.reduce((a, v) => (a * 31 + v) | 0, 0)); await h.hover('.bk-boot'); await h.mouse.down(); await h.waitForTimeout(800); await h.mouse.up(); await h.waitForTimeout(500);
  check(w0 !== await h.evaluate(() => px.reduce((a, v) => (a * 31 + v) | 0, 0)), 'BOOT lang: WLAN-Info'); if (out) await h.locator('#lcd').screenshot({ path: path.join(out, 'info.png') });
  const lim = await open({ ...sizes.handy }, '?lang=de', { limit: true }); await lim.selectOption('#dweather', 'live');
  await lim.waitForFunction(() => { loadStatus(); return /Daily API request limit/.test(document.querySelector('#status').textContent); }, null, { polling: 300, timeout: 4000 }).then(() => check(true), () => check(false, 'Abfragegrenze wird angezeigt'));

  // Aktueller Standort: direkt (sichere Seite) und über die Hilfsseite (Gerät im Heimnetz, HTTP)
  const HERE = { latitude: 50.93812, longitude: 6.95999 }, HELP = 'https://h0lzh0lz.github.io';
  const saved = async (page, name) => { await page.waitForFunction(n => document.querySelector('#places .cur')?.textContent.startsWith(n), name, { timeout: 4000 }).catch(() => {});
    return page.evaluate(() => cfg.places[cfg.cur]); };
  const s1 = await open({ ...sizes.handy, geolocation: HERE, permissions: ['geolocation'] }, '?lang=de');
  await s1.click('#locBtn'); await s1.waitForSelector('#f_loc:not([hidden])', { timeout: 4000 });
  check(await s1.inputValue('#locName') === 'Mein Standort' && /50,94 \/ 6,96/.test(await s1.textContent('#locAt')), 'Standort gefunden und gerundet');
  if (out) await s1.screenshot({ path: path.join(out, 'standort.png') });
  await s1.fill('#locName', 'Zuhause'); await s1.click('#f_loc button'); let spot = await saved(s1, 'Zuhause');
  check(spot.name === 'Zuhause' && spot.lat === 50.94 && spot.lon === 6.96 && !await s1.isVisible('#f_loc'), 'Standort gespeichert: ' + JSON.stringify(spot));
  check(!s1.errors.length, 'Standort: ' + s1.errors);
  const s2 = await open({ ...sizes.handy }, '?lang=de'); await s2.click('#locBtn');
  await s2.waitForFunction(() => /nicht erlaubt|nicht gefunden/.test(document.querySelector('#msg').textContent), null, { timeout: 4000 }).then(() => check(true), () => check(false, 'Standort verweigert: Hinweis'));

  const ctx3 = await browser.newContext({ ...sizes.handy, geolocation: HERE, locale: 'de-DE' }), s3 = await ctx3.newPage(), device = url.replace('127.0.0.1', 'weather-station.local'), seen = [];
  await ctx3.grantPermissions(['geolocation'], { origin: HELP });
  await ctx3.route(HELP + '/**', r => { const u = new URL(r.request().url()); seen.push(u.href); const f = path.join(root, u.pathname.replace('/esp32-weather-station', '').replace(/\/$/, '/index.html')); return r.fulfill({ path: f }); });
  // Die Demo steht hier für das Gerät: sie liegt auf dem Testserver unter demo/, das Gerät unter /
  await ctx3.route(device, r => r.fulfill({ path: path.join(root, 'demo/index.html'), contentType: 'text/html; charset=utf-8' }));
  await s3.goto(device); await s3.waitForFunction(() => cfg && st); check(!await s3.evaluate(() => isSecureContext), 'Testseite ist wie das Gerät unverschlüsselt');
  await s3.click('#locBtn'); await s3.waitForURL(HELP + '/**'); check((await s3.textContent('#t')).includes('weather-station.local'), 'Hilfsseite nennt das Ziel');
  if (out) await s3.screenshot({ path: path.join(out, 'hilfsseite.png') });
  await s3.click('#go'); await s3.waitForURL(device + '**'); await s3.waitForSelector('#f_loc:not([hidden])', { timeout: 4000 });
  check(!s3.url().includes('ort='), 'Standort steht nicht mehr in der Adresse'); check(!seen.some(u => /50\.9|6\.9/.test(u)), 'Standort geht nicht an die Hilfsseite');
  await s3.click('#f_loc button'); spot = await saved(s3, 'Mein Standort'); check(spot.name === 'Mein Standort' && spot.lat === 50.94 && spot.lon === 6.96, 'Standort am Gerät gespeichert: ' + JSON.stringify(spot));
  for (const [back, ok] of [['https://boese.example/', 0], ['http://boese.example/', 0], ['http://192.168.178.42/', 1], ['http://192.168.boese.example/', 0], ['http://weather-station.local@boese.example/', 0], ['http://weather-station.local.boese.example/', 0],
    ['http://10.0.0.5/x?y', 1], ['http://weather-station-2.local/', 1], ['http://wetter.boese.local/', 0], ['http://local/', 0], ['http://172.32.0.1/', 0], ['http://172.20.0.1/', 1], ['http://8.8.8.8/', 0], ['javascript:alert(1)', 0], ['', 0]]) {
    await s3.goto(HELP + '/esp32-weather-station/standort/?lang=de&back=' + encodeURIComponent(back));
    check(await s3.isVisible('#go') === !!ok, 'Rücksprung nach ' + back);
  }
  await s3.goto(device + '#ort=99,400'); await s3.waitForFunction(() => cfg); check(!await s3.isVisible('#f_loc'), 'unsinniger Standort wird ignoriert');

  // Projektseite
  await Promise.all(Object.entries(sizes).flatMap(([size, o]) => ['light', 'dark'].flatMap(colorScheme => ['de', 'en'].map(async lang => {
    const name = `projekt-${size}-${colorScheme}-${lang}`, ctx = await browser.newContext({ ...o, colorScheme, deviceScaleFactor: 2 }), page = await ctx.newPage(), errors = [], foreign = [];
    page.on('pageerror', e => errors.push(e.message)); page.on('console', m => { if (m.type() === 'error') errors.push(m.text()); });
    page.on('response', r => { if (r.status() >= 400) errors.push(r.status() + ' ' + r.url()); });
    page.on('request', r => { if (!r.url().startsWith(url) && !r.url().startsWith('data:')) foreign.push(r.url()); });
    await page.goto(url + '?lang=' + lang); await page.waitForTimeout(500);
    check(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), name + ': Seite zu breit');
    check(await page.evaluate(async () => { await document.fonts.ready; return [...document.fonts].some(f => f.status === 'loaded'); }), name + ': Schrift nicht geladen');
    check(await page.evaluate(() => { const c = document.querySelector('.lcd'), d = c.getContext('2d').getImageData(0, 0, 320, 170).data; return new Set(d).size > 20; }), name + ': Anzeige leer');
    const dead = await page.evaluate(() => [...document.querySelectorAll('a[href^="#"]')].filter(a => !document.getElementById(a.getAttribute('href').slice(1))).map(a => a.href));
    check(!dead.length, name + ': tote Sprungziele ' + dead);
    const mixed = await page.evaluate(l => [...document.querySelectorAll('[data-l]')].filter(e => (e.dataset.l === l) !== !!e.getClientRects().length && !e.closest('nav,thead,.closed,esp-web-install-button')).length, lang);
    check(!mixed, name + ': Sprachen gemischt ' + mixed);
    const thin = await page.evaluate(() => [...document.querySelectorAll('#pick select,.demobtn,.dots button')].filter(e => e.getBoundingClientRect().height < 43.5).length);
    check(!thin, name + ': Tippflächen zu klein');
    if (out) await page.screenshot({ path: path.join(out, name + '.png'), fullPage: true });
    if (size === 'desktop') { const pic = () => page.evaluate(() => document.querySelector('.lcd').toDataURL()), p0 = await pic(); await page.selectOption('#weather', '3'); const p1 = await pic(); await page.selectOption('#night', '1'); check(p0 !== p1 && p1 !== await pic(), name + ': Wetter und Tageszeit umschalten');
      await page.selectOption('#sLang', lang === 'de' ? 'en' : 'de'); check(await page.inputValue('#weather') === '3' && await page.inputValue('#night') === '1', name + ': Auswahl bleibt beim Sprachwechsel'); await page.selectOption('#sLang', lang); await page.click('#allBtn'); check(await page.locator('.grp.closed').count() === 8, name + ': alle einklappen'); await page.click('#nav a[href="#technik"]'); check(await page.isVisible('#technik ~ section'), name + ': Menü öffnet Abschnitt'); }
    check(!errors.length, name + ': ' + errors); check(!foreign.length, name + ': fremde Adressen ' + foreign);
  }))));
  // Blättern: Pfeile, Punkte, Tasten, Finger, Maus
  for (const [size, o] of Object.entries(sizes)) {
    const ctx = await browser.newContext(o), page = await ctx.newPage(), errors = []; page.on('pageerror', e => errors.push(e.message));
    await page.goto(url + '?lang=de'); await page.waitForTimeout(400);
    const still = () => page.evaluate(async () => {   // bis sich 250 ms lang nichts mehr bewegt
      const s = document.querySelector('#shows'); let last = -1, since = Date.now();
      while (Date.now() - since < 250) { if (s.scrollLeft !== last) { last = s.scrollLeft; since = Date.now(); } await new Promise(f => setTimeout(f, 30)); } });
    const at = async (i, what) => {
      // auf langsamen Rechnern stockt das Blättern unterwegs: bis zu 5 s auf die Endlage warten, dann erst messen
      await page.waitForFunction(i => { const s = document.querySelector('#shows'); return Math.abs(s.scrollLeft / s.clientWidth - i) < 0.02; }, i, { timeout: 5000 }).catch(() => {});
      await page.waitForTimeout(500); await still(); const [dot, pos] = await page.evaluate(() => { const s = document.querySelector('#shows'); return [[...document.querySelectorAll('.dot')].findIndex(d => d.getAttribute('aria-current')), s.scrollLeft / s.clientWidth]; });
      check(dot === i && Math.abs(pos - i) < 0.02, `Blättern ${size}, ${what}: Punkt ${dot}, Lage ${pos.toFixed(2)} statt ${i}`); };
    await at(0, 'Anfang');
    await page.click('#next'); await at(1, 'Pfeil vor');
    await page.click('#prev'); await at(0, 'Pfeil zurück'); await page.click('#prev'); await at(4, 'Pfeil zurück über den Anfang');
    check(await page.evaluate(() => { const c = document.querySelectorAll('.lcd')[4], d = c.getContext('2d').getImageData(0, 0, 320, 170).data; return new Set(d).size > 20; }), 'Radar gezeichnet');
    await page.click('#next'); await at(0, 'Pfeil vor über das Ende');
    await page.locator('.dot').nth(2).click(); await at(2, 'Punkt');
    check(/Regenradar/.test(await page.locator('#shows figure').nth(2).textContent()), 'Projektseite: Radar an dritter Stelle');
    await page.focus('#shows'); await page.keyboard.press('ArrowRight'); await at(3, 'Pfeiltaste');
    const b = await page.locator('#shows').boundingBox(), y = b.y + b.height / 3;
    if (size === 'handy') {
      const cdp = await ctx.newCDPSession(page), swipe = async (x0, x1) => {   // echte Berührung, Punkt für Punkt
        await cdp.send('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [{ x: x0, y }] });
        for (let i = 1; i <= 12; i++) { await cdp.send('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ x: x0 + (x1 - x0) * i / 12, y }] }); await page.waitForTimeout(12); }
        await cdp.send('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
      };
      await swipe(b.x + b.width * 0.8, b.x + b.width * 0.2); await at(4, 'nach links wischen');
      await swipe(b.x + b.width * 0.2, b.x + b.width * 0.8); await at(3, 'nach rechts wischen'); await swipe(b.x + b.width * 0.2, b.x + b.width * 0.8); await at(2, 'noch einmal nach rechts');
    } else {
      const drag = async dx => { await page.mouse.move(b.x + b.width / 2, y); await page.mouse.down(); await page.mouse.move(b.x + b.width / 2 + dx, y, { steps: 6 }); await page.mouse.up(); };
      await drag(-160); await at(4, 'mit der Maus nach links'); await drag(-160); await at(4, 'am Ende bleibt es stehen');
      await drag(160); await at(3, 'mit der Maus nach rechts'); await drag(15); await at(3, 'kleine Bewegung zählt nicht');
    }
    if (out) await page.screenshot({ path: path.join(out, 'blaettern-' + size + '.png') });
    check(!errors.length, 'Blättern: ' + errors);
  }
  await browser.close(); server.close();
  console.log(`${n} Prüfungen, ${bad} Fehler`); process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
