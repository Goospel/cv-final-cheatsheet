// site/template.html -> index.html
//   <!--file:src/answers/x.cpp-->  : whole file, HTML-escaped
//   <!--snips:ch05-->               : every "// [snip:ch05-...] title" ... "// [/snip]" block in src/parts/*.cpp, as cards
// Exits 1 on a missing file, an empty snip group or an unclosed snip, so the page never ships with holes.
import { readFileSync, writeFileSync, readdirSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
const read = p => readFileSync(join(root, p), 'utf8').replace(/\r\n/g, '\n').replace(/^\uFEFF/, '');
const die = m => { console.error('gen: ' + m); process.exit(1); };

// collect snips
const snips = [];
for (const f of readdirSync(join(root, 'src/parts')).filter(f => f.endsWith('.cpp'))) {
  const lines = read('src/parts/' + f).split('\n');
  let cur = null;
  for (const line of lines) {
    const open = line.match(/^\s*\/\/ \[snip:([\w-]+)\]\s*(.*)$/);
    if (open) { if (cur) die(`unclosed snip ${cur.id} in ${f}`); cur = { id: open[1], title: open[2].trim(), body: [] }; continue; }
    if (/^\s*\/\/ \[\/snip\]/.test(line)) { if (!cur) die(`stray [/snip] in ${f}`); snips.push(cur); cur = null; continue; }
    if (cur) cur.body.push(line);
  }
  if (cur) die(`unclosed snip ${cur.id} in ${f}`);
}

// snips cut from inside main() carry its indentation; strip the common leading whitespace
const dedent = lines => {
  const ind = Math.min(...lines.filter(l => l.trim()).map(l => l.match(/^[ \t]*/)[0].length));
  return lines.map(l => l.slice(Math.min(ind, l.match(/^[ \t]*/)[0].length))).join('\n');
};

const card = (id, title, code) =>
  `<div class="card" id="${id}"><div class="card-h"><span class="t">${esc(title)}</span><span class="id">${id}</span><button class="copy">복사</button></div><pre><code>${esc(code)}</code></pre></div>`;

let html = read('site/template.html');
const used = [];
html = html.replace(/<!--file:([^>]+?)-->/g, (_, p) => {
  let src; try { src = read(p.trim()); } catch { die('missing ' + p); }
  used.push(p.trim());
  return `<pre><code>${esc(src.trimEnd())}</code></pre>`;
});
html = html.replace(/<!--snips:([\w-]+)-->/g, (_, g) => {
  const list = snips.filter(s => s.id.startsWith(g + '-'));
  if (!list.length) die('no snips for ' + g);
  return list.map(s => card(s.id, s.title, dedent(s.body).replace(/^\n+|\s+$/g, ''))).join('\n');
});

// self-check: no placeholder left, every skeleton/answers file is on the page
if (/<!--(file|snips):/.test(html)) die('placeholder left');
for (const dir of ['skeleton', 'answers'])
  for (const f of readdirSync(join(root, 'src', dir)).filter(f => f.endsWith('.cpp')))
    if (!used.includes(`src/${dir}/${f}`)) die(`src/${dir}/${f} is not on the page`);

writeFileSync(join(root, 'index.html'), html);
console.log(`gen: index.html (${snips.length} snips, ${used.length} files)`);
