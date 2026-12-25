// node render.js <scene dir> <texture png dir> <three/build dir> <views.json> <out dir>    (needs playwright)
const { chromium } = require('playwright'), http = require('http'), fs = require('fs'), path = require('path');
const [scene, tex, three, views, out] = process.argv.slice(2);
(async () => {
  const srv = http.createServer((q, r) => { const u = q.url.split('?')[0]; const f = u === '/' ? path.join(__dirname, 'render.html') : u.startsWith('/tex/') ? path.join(tex, path.basename(u)) : u.startsWith('/scene') ? path.join(scene, path.basename(u)) : path.join(three, path.basename(u));
    fs.readFile(f, (e, b) => { if (e) { r.writeHead(404); return r.end(); } r.writeHead(200, { 'content-type': f.endsWith('.js') ? 'text/javascript' : f.endsWith('.html') ? 'text/html' : 'application/octet-stream' }); r.end(b); }); }).listen(0);
  const b = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 1920, height: 1080 } }); p.on('console', m => m.type() !== 'warning' && console.log(m.text().slice(0, 400))); p.on('pageerror', e => console.log('ERR', e.message));
  await p.goto('http://localhost:' + srv.address().port); await p.waitForFunction('window.ready', null, { timeout: 100000 });
  for (const [n, v] of Object.entries(JSON.parse(fs.readFileSync(views)))) { const u = await p.evaluate(v => { window.shot(v); return document.querySelector('canvas').toDataURL('image/jpeg', .9); }, v); fs.writeFileSync(path.join(out, n + '.jpg'), Buffer.from(u.split(',')[1], 'base64')); }
  await b.close(); srv.close();
})();
