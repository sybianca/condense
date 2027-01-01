/* Canvas renderers for Condense's history and transfer displays. */
(function (root) {
  'use strict';

  const COLORS = {
    bg: '#191c1e', panel: '#202427', grid: '#343a3e', faint: '#596267',
    text: '#dce2e5', muted: '#8f999f', blue: '#70bafa', orange: '#ffa45f',
    white: '#f4f6f7'
  };
  const FONT = 'IBM Plex Sans, sans-serif';
  const H = { l: 42, r: 30, t: 43, b: 35 };
  const C = { l: 34, r: 10, t: 43, b: 32 };

  function setup(canvas) {
    if (!canvas) return null;
    const rect = canvas.getBoundingClientRect();
    const w = Math.max(1, rect.width || canvas.clientWidth || 1);
    const h = Math.max(1, rect.height || canvas.clientHeight || 1);
    const dpr = Math.max(1, root.devicePixelRatio || 1);
    const pw = Math.round(w * dpr), ph = Math.round(h * dpr);
    if (canvas.width !== pw || canvas.height !== ph) {
      canvas.width = pw;
      canvas.height = ph;
    }
    const ctx = canvas.getContext('2d');
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, w, h);
    ctx.fillStyle = COLORS.bg;
    ctx.fillRect(0, 0, w, h);
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';
    return { ctx, w, h };
  }

  function label(ctx, text, x, y, color, size, align) {
    ctx.fillStyle = color || COLORS.muted;
    ctx.font = `${size || 10}px ${FONT}`;
    ctx.textAlign = align || 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(text, x, y);
  }

  function db(v, fallback) {
    const n = Number(v);
    return Number.isFinite(n) ? n : fallback;
  }

  function history(ctx, w, h, p, frames, cursor) {
    const x0 = H.l, x1 = w - H.r, y0 = H.t, y1 = h - H.b;
    const pw = Math.max(1, x1 - x0), ph = Math.max(1, y1 - y0);
    const mapY = value => y1 - ((value + 60) / 60) * ph;

    label(ctx, 'HISTORY', x0, 16, COLORS.white, 11);
    label(ctx, p && p.external ? 'EXTERNAL DETECTOR' : 'INTERNAL DETECTOR', x1, 16, COLORS.blue, 10, 'right');
    label(ctx, 'Detector (dB)', x0, 31, COLORS.blue, 9);
    label(ctx, 'Gain reduction (dB)', x1, 31, COLORS.orange, 9, 'right');

    ctx.fillStyle = COLORS.panel;
    ctx.fillRect(x0, y0, pw, ph);
    ctx.font = `9px ${FONT}`;
    ctx.textAlign = 'right';
    ctx.textBaseline = 'middle';
    [-60, -40, -20, 0].forEach(v => {
      const y = mapY(v);
      ctx.strokeStyle = COLORS.grid;
      ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(x0, y + .5); ctx.lineTo(x1, y + .5); ctx.stroke();
      label(ctx, String(v), x0 - 7, y, COLORS.muted, 9, 'right');
    });
    [0, 1, 2, 3, 4].forEach(t => {
      const x = x0 + pw * t / 4;
      ctx.strokeStyle = COLORS.grid;
      ctx.beginPath(); ctx.moveTo(x + .5, y0); ctx.lineTo(x + .5, y1); ctx.stroke();
      label(ctx, t === 0 ? '4 s' : t === 4 ? 'now' : `${4 - t} s`, x, y1 + 16, COLORS.muted, 9, 'center');
    });

    const list = Array.isArray(frames) ? frames : [];
    const n = list.length;
    if (n) {
      const end = ((Math.trunc(Number(cursor) || 0) % n) + n) % n;
      const detector = [];
      const reductions = [];
      let maxGr = 1;
      for (let i = 0; i < n; i++) {
        const f = list[(end + 1 + i) % n] || {};
        const dx = x0 + (n === 1 ? 1 : i / (n - 1)) * pw;
        const det = Math.max(-60, Math.min(0, db(f.det, db(f.input, -60))));
        const gr = p && p.bypass ? 0 : Math.max(0, db(f.gr, 0));
        maxGr = Math.max(maxGr, gr);
        detector.push([dx, mapY(det)]);
        reductions.push([dx, gr]);
      }
      // The orange trace uses a distinct downward scale, anchored at 0 dB.
      const grScale = Math.min(60, Math.max(6, Math.ceil(maxGr / 3) * 3));
      ctx.save();
      ctx.beginPath(); ctx.rect(x0, y0, pw, ph); ctx.clip();
      ctx.strokeStyle = COLORS.blue; ctx.lineWidth = 1.65;
      ctx.beginPath(); detector.forEach((pt, i) => i ? ctx.lineTo(pt[0], pt[1]) : ctx.moveTo(pt[0], pt[1])); ctx.stroke();
      ctx.strokeStyle = COLORS.orange; ctx.lineWidth = 1.8;
      ctx.beginPath(); reductions.forEach((pt, i) => {
        const y = y0 + Math.min(1, pt[1] / grScale) * ph;
        i ? ctx.lineTo(pt[0], y) : ctx.moveTo(pt[0], y);
      }); ctx.stroke();
      ctx.restore();
      label(ctx, `0`, x1 + 23, y0 + 1, COLORS.orange, 10, 'right');
      label(ctx, `−${grScale}`, x1 + 23, y1 - 1, COLORS.orange, 10, 'right');
    }

    const threshold = Math.max(-60, Math.min(0, db(p && p.threshold, -18)));
    const ty = mapY(threshold);
    ctx.save();
    ctx.setLineDash([5, 4]);
    ctx.strokeStyle = COLORS.white;
    ctx.lineWidth = 1;
    ctx.beginPath(); ctx.moveTo(x0, ty); ctx.lineTo(x1, ty); ctx.stroke();
    ctx.restore();
    ctx.fillStyle = COLORS.white;
    ctx.beginPath(); ctx.moveTo(x0 - 1, ty); ctx.lineTo(x0 - 7, ty - 4); ctx.lineTo(x0 - 7, ty + 4); ctx.closePath(); ctx.fill();
    label(ctx, `THR ${threshold.toFixed(1)} dB`, x1 - 5, Math.max(y0 + 8, Math.min(y1 - 8, ty - 9)), COLORS.white, 9, 'right');
    if (p && p.bypass) {
      ctx.fillStyle = 'rgba(25,28,30,.76)';
      ctx.fillRect(x0, y0, pw, ph);
      label(ctx, 'BYPASS · 0 dB REDUCTION', x0 + pw / 2, y0 + ph / 2, COLORS.white, 11, 'center');
    }
  }

  function curve(ctx, w, h, p) {
    const x0 = C.l, x1 = w - C.r, y0 = C.t, y1 = h - C.b;
    const pw = Math.max(1, x1 - x0), ph = Math.max(1, y1 - y0);
    const x = v => x0 + ((v + 60) / 60) * pw;
    const y = v => y1 - ((v + 60) / 60) * ph;
    label(ctx, 'TRANSFER', x0, 16, COLORS.white, 11);
    label(ctx, 'Input → output (dB)', x1, 16, COLORS.muted, 9, 'right');
    label(ctx, 'OUT', x0, 31, COLORS.muted, 9);
    ctx.fillStyle = COLORS.panel;
    ctx.fillRect(x0, y0, pw, ph);
    [-60, -40, -20, 0].forEach(v => {
      ctx.strokeStyle = COLORS.grid; ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(x0, y(v) + .5); ctx.lineTo(x1, y(v) + .5); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(x(v) + .5, y0); ctx.lineTo(x(v) + .5, y1); ctx.stroke();
      label(ctx, String(v), x(v), y1 + 15, COLORS.muted, 8, 'center');
    });
    // Unity reference.
    ctx.save(); ctx.setLineDash([3, 4]); ctx.strokeStyle = COLORS.faint; ctx.lineWidth = 1;
    ctx.beginPath(); ctx.moveTo(x0, y1); ctx.lineTo(x1, y0); ctx.stroke(); ctx.restore();

    const t = Math.max(-60, Math.min(0, db(p && p.threshold, -18)));
    const thresholdY = y(t);
    ctx.save(); ctx.setLineDash([4, 4]); ctx.strokeStyle = COLORS.white; ctx.lineWidth = 1;
    ctx.beginPath(); ctx.moveTo(x(t), y0); ctx.lineTo(x(t), y1); ctx.stroke(); ctx.restore();

    ctx.save(); ctx.beginPath(); ctx.rect(x0, y0, pw, ph); ctx.clip();
    ctx.strokeStyle = COLORS.blue; ctx.lineWidth = 2;
    ctx.beginPath();
    for (let i = 0; i <= 240; i++) {
      const input = -60 + i * .25;
      const reduction = (!p.bypass && typeof root.transfer === 'function') ? Math.max(0, db(root.transfer(p, input), 0)) : 0;
      const output = Math.max(-60, Math.min(0, input - reduction));
      i ? ctx.lineTo(x(input), y(output)) : ctx.moveTo(x(input), y(output));
    }
    ctx.stroke(); ctx.restore();
    label(ctx, `T ${t.toFixed(0)}`, Math.max(x0 + 19, Math.min(x1 - 18, x(t))), y0 + 9, COLORS.white, 8, 'center');

  }

  function drawGraphs(p, frames, cursor) {
    const h = setup(document.getElementById('history'));
    const c = setup(document.getElementById('curve'));
    if (h) history(h.ctx, h.w, h.h, p || {}, frames, cursor);
    if (c) curve(c.ctx, c.w, c.h, p || {});
  }

  function thresholdAt(y) {
    const canvas = document.getElementById('history');
    const h = canvas ? (canvas.getBoundingClientRect().height || canvas.clientHeight || 245) : 245;
    const plotTop = H.t, plotBottom = h - H.b;
    const clamped = Math.max(plotTop, Math.min(plotBottom, Number(y) || 0));
    return -60 + 60 * (plotBottom - clamped) / Math.max(1, plotBottom - plotTop);
  }

  root.drawGraphs = drawGraphs;
  root.thresholdAt = thresholdAt;
})(typeof window !== 'undefined' ? window : globalThis);
