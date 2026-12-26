/* Demo: beantwortet die Anfragen der Einstellungsseite im Browser (statt station/web.cpp). */
window.DEMO = true;
window.DEMO_EN = {demo:'<b>Demo:</b> this is the page your board serves. The device is simulated. Place search and real values come from Open-Meteo, the real radar from Bright Sky, everything else stays in this browser.',
  dw:'Weather in the demo',dlive:'Real values',d0:'Sun',d1:'Clouds',d2:'Rain',d3:'Snow',d4:'Thunderstorm',d5:'Fog',dt:'Time of day',dday:'Day',dnight:'Night'};
(function () {
  var real = window.fetch, t0 = Date.now(), nets = ['FRITZ!Box Demo'], appass = 0, host = 'weather-station', scanAt = 0, view = 0, viewAt = t0, p = null, log = [], infoUntil = 0, seen = -1, covered = true;
  var found = [['FRITZ!Box Demo', -52, 0], ['Werkstatt', -64, 0], ['Nachbar', -78, 0], ['Gast', -83, 1]];
  var places = [{ name: 'München', lat: 48.1374, lon: 11.5755 }, { name: 'Hamburg', lat: 53.5507, lon: 9.993 }], cur = 0;
  var D = new WeatherDisplay(), mode = '1', night = 0, shown = '', cache = {};   // mode: 'live' oder Nummer des Beispiels
  function say(t) { log.push([Math.floor(Date.now() / 1000), Math.round((Date.now() - t0) / 1000), t]); if (log.length > 40) { log.shift(); } }
  var ready = D.ready.then(function () {
    p = D.params();
    say('Wetterstation Demo'); say('Verbunden: http://weather-station-1.local'); say('Beispielwetter');
  });
  function key(x) { return x.lat + ',' + x.lon; }
  function load(x) {   // höchstens alle 15 Minuten je Ort, wie das Gerät
    var c = cache[key(x)];
    if (c && (c.busy || Date.now() - c.at < 900000)) { return c; }
    c = cache[key(x)] = { busy: true, at: Date.now(), json: '', error: '' };
    real(D.url(x.lat, x.lon)).then(function (r) { return r.text(); }).then(function (t) { c.json = t; }).catch(function () { c.error = 'keine Verbindung zu Open-Meteo'; })
      .then(function () {
        if (c.json) { c.error = D.live(c.json, x.name); }
        c.busy = false; shown = '';
        say(c.error ? 'Wetter für ' + x.name + ': ' + c.error : 'Wetter geladen: ' + x.name);
      });
    return c;
  }
  function loadRadar(x) {   // Radar vom DWD über Bright Sky, wie das Gerät alle 10 Minuten
    var c = cache[key(x)];
    if (c.radarAt && Date.now() - c.radarAt < 600000) { return; }
    c.radarAt = Date.now();
    var done = function (t) { c.radar = t; var e = shown.indexOf(key(x)) >= 0 ? D.radar(t, x.lat, x.lon) : ''; say(e ? 'Radar für ' + x.name + ': ' + e : 'Radar geladen: ' + x.name); };
    real(D.radarUrl(x.lat, x.lon)).then(function (r) { return r.text(); }).then(done, function () { done(''); });
  }
  window.demoWeather = function (m, n) { mode = m; night = n; };
  function apply() { for (var k in p) { D.set(k, p[k][0]); } }
  function config() { return { p: p, places: places, cur: cur }; }
  function screen() {
    seen = -1;
    if (!places.length || !nets.length || Date.now() < infoUntil) { return D.info(nets.length > 0); }
    var x = places[cur], auto = p.auto[0] * 1000, c = mode === 'live' ? load(x) : null;
    if (c && c.busy) { return D.loading(); }
    var want = [mode, night, key(x), x.name, c && c.at].join();
    if (want !== shown) {
      covered = D.covers(x.lat, x.lon);
      if (!c || c.error || D.live(c.json, x.name)) { D.scene(c ? 1 : +mode, night, x.name, x.lat, x.lon); }
      else if (covered && c.radar !== undefined) { D.radar(c.radar, x.lat, x.lon); }
      shown = want;
    }
    if (!D.hasView(view) || (auto && Date.now() - viewAt >= auto)) { view = D.nextView(view); viewAt = Date.now(); }
    if (c && !c.error && view === 4) { loadRadar(x); }
    seen = view;
    return D.draw(view, Date.now() - t0 + 1);
  }
  function views() { return covered ? p.views[0] : p.views[0] & 15; }   // Radar nur im Radarbereich
  function answer(path, d) {
    if (path === '/api/config') { for (var k in p) { if (d.has(k)) { p[k][0] = Math.min(p[k][2], Math.max(p[k][1], +d.get(k))); } } apply(); return config(); }
    if (path === '/api/defaults') { for (var q in p) { if (q !== 'lang') { p[q][0] = p[q][3]; } } apply(); return config(); }
    if (path === '/api/place') {
      var lat = +d.get('lat'), lon = +d.get('lon'), at = places.findIndex(function (x) { return Math.abs(x.lat - lat) < 0.005 && Math.abs(x.lon - lon) < 0.005; });
      if (at < 0) { if (places.length >= 8) { return { r: 'fullplaces' }; } at = places.push({ name: d.get('name'), lat: lat, lon: lon }) - 1; }
      cur = at; return { r: 'ok' };
    }
    if (path === '/api/place/select') { cur = +d.get('i'); return { r: 'ok' }; }
    if (path === '/api/place/delete') { var i = +d.get('i'); places.splice(i, 1); if (cur > i || cur >= places.length) { cur = Math.max(0, cur - 1); } return { r: 'ok' }; }
    if (path === '/api/button') {
      var long = d.get('long') === '1';
      if (d.get('k') === 'key') {
        if (long) { p.bright[0] = [100, 55, 25, 8].find(function (b) { return b < p.bright[0]; }) || 100; }
        else if (places.length) { cur = (cur + 1) % places.length; }
      } else if (long) { infoUntil = Date.now() + 60000; }
      else if (Date.now() < infoUntil) { infoUntil = 0; }
      else { view = D.nextView(view); viewAt = Date.now(); }
      return { r: 'ok' };
    }
    if (path === '/api/view') {
      var v = +d.get('v');
      if (!(v >= 0 && v < 5)) { return { r: 'invalid' }; }
      if (views() >> v & 1) { view = v; viewAt = Date.now(); infoUntil = 0; }
      return { r: 'ok' };
    }
    if (path === '/api/refresh') { cache = {}; shown = ''; return { r: 'ok' }; }
    if (path === '/api/log') { return { log: log }; }
    if (path === '/api/status') {
      var on = nets.length > 0, c = mode === 'live' && places.length ? cache[key(places[cur])] : null;
      return { base: host, host: host + '-1', boards: [], online: +on, ssid: nets[0] || '', ip: on ? '192.168.178.42' : '', rssi: on ? -52 : 0, ap: +!on, appass: appass,
               weather: !on || !places.length ? 'waiting' : c && c.busy ? 'loading' : c && c.error ? 'error' : 'ready',
               age: !on || !places.length || (c && (c.busy || c.error)) ? -1 : c ? Math.floor((Date.now() - c.at) / 60000) : 0, error: c ? c.error : '',
               fps: 25, heap: 96, up: Math.round((Date.now() - t0) / 1000) + 5400, v: 'Demo', nets: nets };
    }
    if (path === '/api/scan') { scanAt = Date.now(); return { running: 1 }; }
    if (path === '/api/scan?poll') {
      return Date.now() - scanAt < 1500 ? { running: 1 } : { running: 0, networks: found.map(function (f) { return { ssid: f[0], rssi: f[1], open: f[2] }; }) };
    }
    if (path === '/api/wifi') {
      var s = d.get('ssid');
      if (nets.indexOf(s) < 0) { if (nets.length >= 8) { return { r: 'full' }; } nets.push(s); }
      return { r: 'ok' };
    }
    if (path === '/api/wifi/delete') { nets = nets.filter(function (n) { return n !== d.get('ssid'); }); return { r: 'ok' }; }
    if (path === '/api/host') { if (!/^[a-z0-9]([a-z0-9-]{0,30}[a-z0-9])?$/i.test(d.get('name'))) { return { r: 'badname' }; } host = d.get('name').toLowerCase(); return { r: 'ok' }; }
    if (path === '/api/appass') { appass = d.get('pw') ? 1 : 0; return { r: 'ok' }; }
    if (path === '/api/reset') { nets = []; places = []; cur = 0; appass = 0; log = []; for (var z in p) { p[z][0] = p[z][3]; } apply(); say('Wetterstation Demo'); setTimeout(function () { location.reload(); }, 4000); return { r: 'ok' }; }
  }
  window.fetch = function (url, opt) {
    if (String(url).indexOf('/api/') !== 0) { return real.apply(this, arguments); }
    return ready.then(function () {
      if (url === '/api/screen') { var b = screen(); return new Response(b, { headers: { 'X-View': seen + '/' + views() } }); }
      return new Response(JSON.stringify(answer(url, (opt && opt.body) || new URLSearchParams())), { headers: { 'Content-Type': 'application/json' } });
    });
  };
})();
