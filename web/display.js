/* Display der Wetterstation im Browser: der unveränderte Zeichencode der Firmware als WebAssembly (emu/emu.cpp).
   Benutzt von der Projektseite und von der Demo (mock-api.js). */
window.WeatherDisplay = function () {
  var X = null, self = this, keys = [], live = false;
  var bytes = Uint8Array.from(atob('/*WASM*/'), function (c) { return c.charCodeAt(0); });
  var none = new Proxy({}, { get: function () { return function () { return 0; }; } });   // die Anzeige braucht keine Systemaufrufe
  function mem() { return new Uint8Array(X.memory.buffer); }
  function text(at) { var m = mem(), e = at; while (m[e]) { e++; } return new TextDecoder().decode(m.slice(at, e)); }
  function packed(n) { var d = X.data(); return mem().slice(d, d + n); }
  function name(s) { var b = new TextEncoder().encode(s).slice(0, 47), at = X.place(), m = mem(); m.fill(0, at, at + 48); m.set(b, at); }
  self.ready = WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: none }).then(function (r) {
    X = r.instance.exports;
    if (X._initialize) { X._initialize(); }
    for (var i = 0; i < X.params(); i++) { keys.push(text(X.key(i))); }
  });
  // Grenzen und Standardwerte kommen aus derselben Tabelle wie in der Firmware: [Wert, min, max, Standard]
  self.params = function () { var p = {}; keys.forEach(function (k, i) { p[k] = [X.limit(i, 2), X.limit(i, 0), X.limit(i, 1), X.limit(i, 2)]; }); return p; };
  self.set = function (key, value) { X.set(keys.indexOf(key), value); };
  self.nextView = function (v) { return X.nextView(v); };
  self.hasView = function (v) { return !!X.hasView(v); };
  self.scene = function (s, night, place, lat, lon) { name(place); X.scene(s, night ? 1 : 0, lat, lon); live = false; };
  self.url = function (lat, lon) { return text(X.url(lat, lon)); };
  self.live = function (json, place) {   // Antwort von Open-Meteo; Rückgabe: '' oder Fehlermeldung
    name(place);
    var n = put(json);
    live = !X.parse(n, Date.now() / 1000);
    return live ? '' : text(X.error());
  };
  function put(text) { var b = new TextEncoder().encode(text), at = X.input(b.length); mem().set(b, at); return b.length; }
  self.covers = function (lat, lon) { return !!X.covers(lat, lon); };   // vergisst das bisherige Radarbild
  self.radarUrl = function (lat, lon) { return text(X.radarUrl(lat, lon)); };
  self.radar = function (json, lat, lon) { return X.parseRadar(put(json), lat, lon, Date.now() / 1000) ? text(X.error()) : ''; };
  self.draw = function (view, ms) { return packed(X.draw(view, ms, live ? Date.now() / 1000 : 0)); };
  self.info = function (online) { return packed(X.info(online ? 1 : 0)); };
  self.loading = function () { return packed(X.loading()); };
};
/* Bild auspacken: Läufe aus Länge und RGB565-Farbe, siehe station/rle.h */
window.WeatherDisplay.paint = function (canvas, b) {
  var ctx = canvas.getContext('2d'), img = ctx.createImageData(320, 170), px = new Uint32Array(img.data.buffer), n = 0;
  for (var i = 0; i + 2 < b.length; i += 3) {
    var c = b[i + 1] | b[i + 2] << 8, r = c >> 11, g = c >> 5 & 63, l = c & 31;
    px.fill((255 << 24 | (l << 3 | l >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2)) >>> 0, n, n += b[i]);
  }
  ctx.putImageData(img, 0, 0);
};
