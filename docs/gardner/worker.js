// Replays an oracle off the page's main thread. / Rejoue un oracle sans bloquer la page.
importScripts('gardner.js');
onmessage = async ({ data: d }) => {
  try {
    const r = await fetch(d.url); if (!r.ok) throw 0; let b = new Uint8Array(await r.arrayBuffer());
    if (b[0] === 0x1f && b[1] === 0x8b) b = new Uint8Array(await new Response(new Blob([b]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer());
    const it = Gardner.replay(b, !d.first, d.first); let s, k = 0;
    while (!(s = it.next()).done) if (++k % 10 === 0) postMessage({ n: s.value, total: b.length });
    postMessage(s.value);
  } catch (e) { postMessage({ error: true }); }
};
