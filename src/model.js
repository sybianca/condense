/* Deterministic, audio-free signal model for the Condense mockup. */
(function (root) {
  'use strict';

  const N = 400;
  const DT = 10; // ms; 400 points cover exactly four seconds
  const clamp = (x, lo, hi) => Math.max(lo, Math.min(hi, x));
  const dbamp = db => Math.pow(10, db / 20);
  const ampdb = a => 20 * Math.log10(Math.max(a, 1e-8));
  const num = (x, fallback) => Number.isFinite(Number(x)) ? Number(x) : fallback;

  // Repeatable musical envelopes. Values are peak-like dBFS levels; below -90
  // is silence. Broad pulses include a short transient and a decaying body.
  function source(scene, t) {
    const pulses = [
      [[.24,-9,.24],[.74,-12,.18],[1.24,-8,.26],[1.74,-11,.18],[2.24,-9,.24],[2.74,-12,.18],[3.24,-8,.26],[3.74,-11,.18]],
      [[.30,-3,.36],[.80,-6,.30],[1.30,-4,.34],[1.80,-7,.28],[2.30,-3,.38],[2.80,-5,.30],[3.30,-4,.34],[3.80,-7,.28]],
      [[.22,-12,.24],[.50,-8,.32],[.96,-6,.40],[1.52,-13,.20],[1.86,-7,.34],[2.34,-5,.44],[2.92,-11,.25],[3.24,-7,.38],[3.70,-10,.24]],
      [[.25,-8,.28],[.75,-10,.28],[1.25,-7,.32],[1.75,-11,.26],[2.25,-8,.3],[2.75,-10,.28],[3.25,-7,.32],[3.75,-11,.26]],
      [[.28,-7,.20],[.78,-90,.01],[1.28,-5,.22],[1.78,-90,.01],[2.28,-8,.20],[2.78,-90,.01],[3.28,-6,.22],[3.78,-90,.01]]
    ];
    const events = pulses[clamp(Math.round(num(scene, 0)), 0, 4)];
    let a = 1e-5;
    for (const [at, peak, width] of events) {
      const age = t - at;
      if (age >= 0 && age < width) {
        const transient = age < .025 ? 1.15 : 1;
        a = Math.max(a, dbamp(peak) * transient * Math.exp(-age / (width * .53)));
      }
    }
    return a < 0.00003 ? -100 : ampdb(a);
  }

  function transfer(p, db) {
    p = p || {};
    const threshold = num(p.threshold, -18), ratio = Math.max(1, num(p.ratio, 4));
    const knee = Math.max(0, num(p.knee, 6)), range = Math.max(0, num(p.range, 24));
    const style = p.style || 'VCA';
    let over = db - threshold, slopeRatio = ratio;
    if (style === 'Vari-Mu') {
      // Displayed ratio is the ratio reached at +12 dB above threshold.
      const strength = clamp(over / 12, 0, 1);
      slopeRatio = 1 + (ratio - 1) * strength;
    }
    let reduction;
    if (knee > 0 && over > -knee / 2 && over < knee / 2) {
      const x = over + knee / 2;
      reduction = (1 - 1 / slopeRatio) * x * x / (2 * knee);
    } else if (over >= knee / 2 || knee === 0) {
      reduction = Math.max(0, over) * (1 - 1 / slopeRatio);
    } else reduction = 0;
    return clamp(reduction, 0, range);
  }

  function simulate(p) {
    p = p || {};
    const style = p.style || 'VCA';
    const attack = Math.max(0.1, num(p.attack, 10));
    const release = Math.max(1, num(p.release, 120));
    const mix = clamp(num(p.mix, 100), 0, 100) / 100;
    const makeup = num(p.makeup, 0), output = num(p.output, 0);
    const bypass = !!p.bypass;
    const connected = p.connected !== false;
    const external = !!p.external;
    const listen = !!p.listen && !bypass;
    const auto = !!p.auto && !bypass;
    const styleTimes = {
      VCA: [1, 1], FET: [.48, .62], Optical: [1.8, 1.65], 'Vari-Mu': [1.35, 1.35]
    }[style] || [1, 1];
    const atkMs = attack * styleTimes[0], relMs = release * styleTimes[1];
    let env = 0, memory = 0, autoDb = 0;
    const raw = [];
    for (let i = 0; i < N; i++) {
      const t = i * DT / 1000;
      const input = p.scene === 4 ? -12 + 3 * Math.sin(t * 12) : source(p.scene, t);
      let detector = input;
      if (external) detector = connected ? (p.scene === 4 ? source(4, (t + .22) % 4) : source(p.scene, (t + .12) % 4)) : -100;
      // Fixed-pitch high/low-pass controls are represented by deterministic
      // spectral weighting. They affect detector level only.
      if (detector > -90) {
        const hp = num(p.hp, 0), lp = num(p.lp, 0);
        if (hp > 0) detector -= clamp(7 * Math.log10(hp / 80), 0, 18);
        if (lp > 0) detector -= clamp(5 * Math.log10(12000 / lp), 0, 15);
      }
      const target = transfer(p, detector);
      memory += (target - memory) * (1 - Math.exp(-DT / 450));
      const tail = style === 'Optical' ? 1 + Math.min(3, memory / 3) : 1;
      const duration = target > env ? atkMs : relMs * tail;
      env += (target - env) * (1 - Math.exp(-DT / duration));
      const gr = bypass ? 0 : env;
      raw.push({ input, det: detector, gr });
    }

    // Auto gain is a slow bounded estimate from active, compressed samples only;
    // it holds over silence and is applied on the treated branch before Mix.
    if (auto) {
      let sum = 0, count = 0;
      for (const s of raw) if (s.input > -70 && s.gr > .2) { sum += s.gr; count++; }
      const estimate = count ? clamp(sum / count * .48, 0, 12) : 0;
      autoDb = estimate;
    }
    return raw.map(s => {
      const dry = dbamp(s.input);
      const wet = dbamp(s.input - s.gr + (bypass ? 0 : makeup + autoDb));
      const mixed = bypass ? dry : dry * (1 - mix) + wet * mix;
      const out = bypass ? s.input : ampdb(mixed) + output;
      return { input: s.input, det: s.det, gr: s.gr, out: listen ? s.det : out, auto: bypass ? 0 : autoDb };
    });
  }

  root.transfer = transfer;
  root.simulate = simulate;
})(typeof window !== 'undefined' ? window : globalThis);
