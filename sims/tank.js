// SmartWaterTank.ino: started by hand, stops at 95%, after 3 lost readings, or after 10 minutes.
import { clamp } from '../kit.js';
const STOP_PCT = 95, MAX_RUN_MS = 600000, MAX_MISSES = 3;

export default {
  speed: 30,
  note: 'Time runs 30 times faster here. Start the pump on the page, then make something go wrong.',
  controls: [
    { type: 'range', id: 'use', label: 'Water being used', min: 0, max: 12, step: 0.5, value: 3, unit: '% a minute' },
    { type: 'switch', id: 'sensor', label: 'Level sensor connected', value: true },
    { type: 'switch', id: 'well', label: 'Water in the well', value: true },
  ],
  create: () => ({ water: 46, level: NaN, pump: false, reason: 'Ready.', startedAt: 0, misses: 0, nextCheck: 0, now: 0 }),
  step(s, c, dt, now) {
    s.now = now;
    s.water = clamp(s.water + dt / 60 * ((s.pump && c.well ? 18 : 0) - c.use), 0, 100);
    if (now < s.nextCheck) return;
    s.nextCheck = now + 500;
    if (c.sensor) { s.misses = 0; s.level = s.water; }
    else if (++s.misses >= MAX_MISSES) { s.misses = MAX_MISSES; s.level = NaN; }
    if (!s.pump) return;
    if (Number.isNaN(s.level)) setPump(s, false, 'Stopped: the level sensor is not answering.');
    else if (s.level >= STOP_PCT) setPump(s, false, 'Stopped: the tank is full.');
    else if (now - s.startedAt >= MAX_RUN_MS) setPump(s, false, 'Stopped: it ran for 10 minutes without filling the tank.');
  },
  get: { '/api/state': (s) => ({ level: s.level, pump: s.pump, reason: s.reason }) },
  post: {
    '/api/pump': (s, c, { state }) => {
      if (state === 'off') { setPump(s, false, 'Stopped from the page.'); return 'Stopping the pump.'; }
      if (state !== 'on') return [400, 'Send state=on or state=off.'];
      if (Number.isNaN(s.level)) return [409, 'The level sensor is not answering, so the pump stays off.'];
      if (s.level >= STOP_PCT) return [409, 'The tank is already full.'];
      setPump(s, true, 'Started from the page.');
      return 'Starting the pump.';
    },
  },
  outputs: (s) => [['Pump relay', s.pump]],
};

function setPump(s, on, reason) {
  if (on && !s.pump) s.startedAt = s.now;
  s.pump = on;
  s.reason = reason;
}
