/* Demo: beantwortet die Anfragen der Einstellungsseite im Browser (statt station/web.cpp).
   Das Display zeichnet derselbe Code wie auf dem Gerät, als WebAssembly (emu/emu.cpp). */
window.DEMO = true;
(function () {
  var real = window.fetch, t0 = Date.now(), nets = ['FRITZ!Box Demo'], appass = 0, scanAt = 0, view = 0, viewAt = t0, X = null, p = {}, log = [], loadedAt = t0;
  var found = [['FRITZ!Box Demo', -52, 0], ['Werkstatt', -64, 0], ['Nachbar', -78, 0], ['Gast', -83, 1]];
  var places = [{ name: 'München', lat: 48.1374, lon: 11.5755 }, { name: 'Hamburg', lat: 53.5507, lon: 9.993 }], cur = 0;
  window.demoWeather = { scene: null, night: 0 };   // null: je Ort ein anderes Beispiel
  function say(t) { log.push([Math.floor(Date.now() / 1000), Math.round((Date.now() - t0) / 1000), t]); if (log.length > 40) { log.shift(); } }
  function mem() { return new Uint8Array(X.memory.buffer); }
  function text(at) { var m = mem(), e = at; while (m[e]) { e++; } return new TextDecoder().decode(m.slice(at, e)); }
  var bytes = Uint8Array.from(atob('/*WASM*/'), function (c) { return c.charCodeAt(0); });
  var none = new Proxy({}, { get: function () { return function () { return 0; }; } });   // die Anzeige braucht keine Systemaufrufe
  var ready = WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: none }).then(function (r) {
    X = r.instance.exports;
    if (X._initialize) { X._initialize(); }
    for (var i = 0; i < X.params(); i++) { p[text(X.key(i))] = [X.limit(i, 2), X.limit(i, 0), X.limit(i, 1), X.limit(i, 2)]; }
    say('Wetterstation Demo'); say('Verbunden: http://weather-station.local'); say('Wetter geladen: ' + places[0].name);
  });
  function apply() { Object.keys(p).forEach(function (k, i) { X.set(i, p[k][0]); }); }
  function config() { return { p: p, places: places, cur: cur }; }
  function screen() {
    var n;
    if (!places.length || !nets.length) { n = X.info(); } else {
      var name = new TextEncoder().encode(places[cur].name).slice(0, 47), at = X.place(), m = mem(), auto = p.auto[0] * 1000;
      m.fill(0, at, at + 48); m.set(name, at);
      X.scene(window.demoWeather.scene === null ? [0, 2, 1, 4, 3, 5][Math.abs(Math.round(places[cur].lat * 7)) % 6] : window.demoWeather.scene, window.demoWeather.night);
      if (!X.hasView(view) || (auto && Date.now() - viewAt >= auto)) { view = X.nextView(view); viewAt = Date.now(); }
      n = X.draw(view, Date.now() - t0 + 1);
    }
    var d = X.data(); return mem().slice(d, d + n);
  }
  function answer(path, d) {
    if (path === '/api/config') { for (var k in p) { if (d.has(k)) { p[k][0] = Math.min(p[k][2], Math.max(p[k][1], +d.get(k))); } } apply(); return config(); }
    if (path === '/api/defaults') { for (var q in p) { if (q !== 'lang') { p[q][0] = p[q][3]; } } apply(); return config(); }
    if (path === '/api/place') {
      var lat = +d.get('lat'), lon = +d.get('lon'), at = places.findIndex(function (x) { return Math.abs(x.lat - lat) < 0.005 && Math.abs(x.lon - lon) < 0.005; });
      if (at < 0) { if (places.length >= 8) { return { r: 'fullplaces' }; } at = places.push({ name: d.get('name'), lat: lat, lon: lon }) - 1; say('Wetter geladen: ' + d.get('name')); }
      cur = at; return { r: 'ok' };
    }
    if (path === '/api/place/select') { cur = +d.get('i'); return { r: 'ok' }; }
    if (path === '/api/place/delete') { var i = +d.get('i'); places.splice(i, 1); if (cur > i || cur >= places.length) { cur = Math.max(0, cur - 1); } return { r: 'ok' }; }
    if (path === '/api/button') {
      if (d.get('k') === 'key') { if (places.length) { cur = (cur + 1) % places.length; } } else { view = X.nextView(view); viewAt = Date.now(); }
      return { r: 'ok' };
    }
    if (path === '/api/refresh') { loadedAt = Date.now(); places.forEach(function (x) { say('Wetter geladen: ' + x.name); }); return { r: 'ok' }; }
    if (path === '/api/log') { return { log: log }; }
    if (path === '/api/status') {
      var on = nets.length > 0;
      return { online: +on, ssid: nets[0] || '', ip: on ? '192.168.178.42' : '', rssi: on ? -52 : 0, ap: +!on, appass: appass,
               weather: on && places.length ? 'ready' : 'waiting', age: on && places.length ? Math.floor((Date.now() - loadedAt) / 60000) % 15 : -1, error: '',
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
    if (path === '/api/appass') { appass = d.get('pw') ? 1 : 0; return { r: 'ok' }; }
    if (path === '/api/reset') { nets = []; places = []; cur = 0; appass = 0; log = []; for (var z in p) { p[z][0] = p[z][3]; } apply(); say('Wetterstation Demo'); setTimeout(function () { location.reload(); }, 4000); return { r: 'ok' }; }
  }
  window.fetch = function (url, opt) {
    if (String(url).indexOf('/api/') !== 0) { return real.apply(this, arguments); }
    return ready.then(function () {
      if (url === '/api/screen') { return new Response(screen()); }
      return new Response(JSON.stringify(answer(url, (opt && opt.body) || new URLSearchParams())), { headers: { 'Content-Type': 'application/json' } });
    });
  };
})();
