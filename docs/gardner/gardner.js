// Gardner minichess (5x5): rules and oracle replay, written separately from the C++ and Python programs. No dependency.
// Same file format as replay.py: one byte per decision, positions visited first in first out.
// node gardner.js white.gz w     node gardner.js black-c4.gz b c4
(function (g) {
  'use strict';
  const START = 'RNBQKPPPPP.....ppppprnbqk';                       // a1..e1, ..., a5..e5
  const N = [[1,2],[2,1],[-1,2],[-2,1],[1,-2],[2,-1],[-1,-2],[-2,-1]], F = [[1,1],[1,-1],[-1,1],[-1,-1]], T = [[1,0],[-1,0],[0,1],[0,-1]];
  const white = c => c < 'a' && c !== '.', enemy = (c, w) => c !== '.' && white(c) !== w;
  const ray = (b, s, dirs, once, f) => { for (const [dx, dy] of dirs) { let x = s % 5 + dx, y = (s / 5 | 0) + dy; while (x >= 0 && x < 5 && y >= 0 && y < 5) { const t = 5 * y + x; if (f(t, b[t]) || b[t] !== '.' || once) break; x += dx; y += dy; } } };
  function attacked(b, s, w) {                                     // is s attacked by white (w) or black?
    let hit = false; const is = (c, k) => c !== '.' && white(c) === w && k.includes(c.toUpperCase());
    ray(b, s, N, true, (t, c) => { hit = hit || is(c, 'N'); }); ray(b, s, F.concat(T), true, (t, c) => { hit = hit || is(c, 'K'); });
    ray(b, s, F, false, (t, c) => { hit = hit || is(c, 'BQ'); }); ray(b, s, T, false, (t, c) => { hit = hit || is(c, 'RQ'); });
    ray(b, s, w ? [[1,-1],[-1,-1]] : [[1,1],[-1,1]], true, (t, c) => { hit = hit || is(c, 'P'); });
    return hit;
  }
  const check = (b, w) => attacked(b, b.indexOf(w ? 'K' : 'k'), !w);
  function play(b, m, w) { const a = b.split(''); a[m[1]] = m[2] ? (w ? m[2] : m[2].toLowerCase()) : a[m[0]]; a[m[0]] = '.'; return a.join(''); }
  function moves(b, w) {                                           // legal moves, sorted by (from, to, Q R B N)
    const l = [];
    for (let s = 0; s < 25; s++) {
      const c = b[s]; if (c === '.' || white(c) !== w) continue; const k = c.toUpperCase(), to = [];
      if (k === 'P') { const x = s % 5, y = (s / 5 | 0) + (w ? 1 : -1); if (y < 0 || y > 4) continue; for (const dx of [-1, 0, 1]) { if (x + dx < 0 || x + dx > 4) continue; const t = 5 * y + x + dx; if (dx ? enemy(b[t], w) : b[t] === '.') to.push(t); } }
      else ray(b, s, k === 'N' ? N : k === 'B' ? F : k === 'R' ? T : F.concat(T), k === 'N' || k === 'K', (t, d) => { if (d === '.' || enemy(d, w)) to.push(t); });
      to.sort((p, q) => p - q);
      for (const t of to) for (const q of k === 'P' && (t < 5 || t > 19) ? ['Q', 'R', 'B', 'N'] : ['']) { const m = [s, t, q]; if (!check(play(b, m, w), w)) l.push(m); }
    }
    return l;
  }
  // Names as in the article: squares b2..f6.
  const moveName = (b, m) => (b[m[0]].toUpperCase() === 'P' ? '' : b[m[0]].toUpperCase()) + (b[m[1]] !== '.' ? (b[m[0]].toUpperCase() === 'P' ? 'bcdef'[m[0] % 5] : '') + 'x' : '') + 'bcdef'[m[1] % 5] + '23456'[m[1] / 5 | 0] + (m[2] ? '=' + m[2] : '');
  // Generator, so that a page can stay responsive: yields the number of positions done. Returns {ok, text, decisions, replies, book}.
  function* replay(bytes, w, first, book) {
    const bare = b => ![...b].some(c => c !== '.' && c.toUpperCase() !== 'K' && white(c) !== w);
    const seen = new Set(), queue = []; let n = 0, replies = 0, fail = '';
    const add = b => { if (bare(b) || seen.has(b)) return; seen.add(b); if (!moves(b, w).length) { if (check(b, w)) fail = 'mated in ' + b; return; } queue.push(b); };
    const others = b => { if (bare(b)) return; for (const m of moves(b, !w)) { replies++; add(play(b, m, !w)); } };
    if (w) add(START); else { const m = moves(START, true).find(m => moveName(START, m) === first); if (m) add(play(START, m, true)); else fail = 'unknown first move'; }
    for (let i = 0; i < queue.length && !fail; i++) {
      const b = queue[i], l = moves(b, w), r = bytes[n++];
      if (r === undefined || r >= l.length) { fail = 'bad move in ' + b; break; }
      if (book) book.set(b, l[r]); others(play(b, l[r], w)); if (n % 2000 === 0) yield n;
    }
    if (!fail && n !== bytes.length) fail = 'bytes left over';
    return { ok: !fail, text: fail, decisions: n, replies };
  }
  const api = { START, moves, play, check, replay, white, moveName };
  if (typeof module !== 'undefined' && module.exports) {
    module.exports = api;
    if (require.main === module) {
      const w = process.argv[3] === 'w', it = replay(require('zlib').gunzipSync(require('fs').readFileSync(process.argv[2])), w, process.argv[4]); let r; do r = it.next(); while (!r.done);
      console.log((r.value.ok ? 'PASS ' : 'FAIL ' + r.value.text + ' ') + (w ? 'White never loses: ' : 'Black never loses after 1.' + process.argv[4] + ': ') + r.value.decisions + ' decisions, ' + r.value.replies + ' opponent replies checked'); process.exit(r.value.ok ? 0 : 1);
    }
  } else g.Gardner = api;
})(this);
