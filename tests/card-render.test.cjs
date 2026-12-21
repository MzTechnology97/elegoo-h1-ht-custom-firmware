// Run with: node --test tests/card-render.test.cjs
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const { test } = require('node:test');

let Card;
class HTMLElement {
  attachShadow() {
    this.shadowRoot = {innerHTML: '', activeElement: null, listeners: {},
      addEventListener(type, fn) { this.listeners[type] = fn; }};
  }
}
const context = {
  HTMLElement, customElements: { get: () => Card, define: (_, value) => { Card = value; } },
  window: {}, console: {info() {}}, performance,
};
vm.runInNewContext(fs.readFileSync(path.join(__dirname, '../dist/elegoo-h1-ht-card.js'), 'utf8'), context);

function render(phase, rotation, heat = false, options = {}) {
  const prefix = 'elegoo_h1_ht', states = {};
  const put = (domain, name, state, attributes = {}) => {
    const entity_id = `${domain}.${prefix}_${name}`;
    states[entity_id] = {entity_id, state: String(state), attributes, last_updated: 'now'};
  };
  put('climate', 'dryer', phase === 'Idle' ? 'off' : 'heat', {
    temperature: 65, preset_mode: 'Timed', preset_modes: ['Timed', 'Non-stop', 'Smart storage'],
  });
  const sensors = {dryer_uart_online: options.offline ? 'off' : 'on', heater_active: heat ? 'on' : 'off',
    lid_open: options.lid ? 'on' : 'off', local_remote_start_permission: 'on', remote_start_ready: 'on'};
  Object.entries(sensors).forEach(([name, state]) => put('binary_sensor', name, state));
  Object.entries({dryer_phase: phase, fault_code: options.fault || 0,
    remaining_time: 14400, chamber_temperature: 36.3, chamber_humidity: 15,
    heater_temperature: 65, fan_speed: heat ? 1500 : 0})
    .forEach(([name, state]) => put('sensor', name, state));
  put('select', 'filament_profile', 'PETG-CF', {options: ['PLA', 'PETG-CF']});
  if (rotation !== undefined) put('select', 'spool_rotation', rotation, {options: ['Off', 'Interval', 'Continuous']});
  put('number', 'drying_duration', 480);
  put('number', 'humidity_target', 0, {min: 0, max: 99});
  put('update', 'dryer_firmware', 'off', {in_progress: !!options.updating});
  const el = new Card();
  // Rendering only: no DOM or Home Assistant service calls.
  el._bind = () => {};
  el.setConfig(options.config || {});
  el.hass = {states, language: 'it', callService() {}};
  return el.shadowRoot.innerHTML;
}

const cases = [
  ['idle', 'Idle', 'Off', false, {}, false, false, false],
  ['heating', 'Drying', 'Continuous', true, {}, true, true, true],
  ['interval', 'Drying', 'Interval', false, {}, true, false, true],
  ['paused', 'Paused', 'Continuous', false, {}, false, false, true],
  ['off', 'Drying', 'Off', false, {}, false, false, true],
  ['unknown rotation', 'Drying', undefined, false, {}, false, false, true],
  ['unavailable rotation', 'Drying', 'unavailable', false, {}, false, false, true],
  ['offline', 'Drying', 'Continuous', true, {offline: true}, false, false, false],
  ['updating', 'Drying', 'Continuous', false, {updating: true}, false, false, true],
  ['lid open', 'Drying', 'Continuous', false, {lid: true}, false, false, true],
  ['fault', 'Drying', 'Continuous', false, {fault: 1}, false, false, false],
  ['finished', 'Finished', 'Off', false, {}, false, false, true],
];
for (const [name, phase, rotation, heat, options, spin, heating, progress] of cases) {
  test(name, () => {
    const markup = render(phase, rotation, heat, options);
    assert.ok(markup.includes('class="dryer-illustration'));
    assert.equal(markup.includes('class="dryer-spool spin"'), spin);
    assert.equal(markup.includes('class="dryer-illustration heating"'), heating);
    assert.equal(markup.includes('class="cycle-progress"'), progress);
    if (spin) assert.match(markup, /animation-delay:-\d+(?:\.\d+)?ms/);
    assert.match(markup, /@media \(prefers-reduced-motion: reduce\)/);
  });
}
test('legacy static illustration, heat and progress', () => {
  const markup = render('Drying', 'Continuous', true, {config: {illustration: 'static'}});
  assert.match(markup, /<img class="dryer-static heating" src="data:image\/webp;base64,/);
  assert.ok(!markup.includes('<svg class="dryer-illustration'));
  assert.match(markup, /aria-valuenow="50"/);
});
test('existing controls and status-only configuration', () => {
  const markup = render('Idle', 'Off');
  assert.match(markup, /data-act="start"/);
  assert.match(markup, /data-id="select\.elegoo_h1_ht_spool_rotation"/);
  assert.ok(!render('Idle', 'Off', false, {config: {controls: false}}).includes('data-act='));
});
test('an open menu is not redrawn until it is left', () => {
  const states = {'climate.elegoo_h1_ht_dryer': {state: 'off', attributes: {}, last_updated: '1'}};
  const el = new Card();
  el._bind = () => {};
  el.setConfig({controls: false});
  let renders = 0;
  const draw = el._render.bind(el);
  el._render = () => { renders++; draw(); };
  el.hass = {states, language: 'it'};
  el.shadowRoot.activeElement = {matches: sel => sel.includes('select')};
  states['climate.elegoo_h1_ht_dryer'] = {state: 'off', attributes: {}, last_updated: '2'};
  el.hass = {states, language: 'it'};
  assert.equal(renders, 1);
  el.shadowRoot.activeElement = null;
  el.shadowRoot.listeners.focusout();
  assert.equal(renders, 2);
  el.shadowRoot.listeners.focusout();
  assert.equal(renders, 2);
});
