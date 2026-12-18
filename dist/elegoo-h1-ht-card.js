// Elegoo H1 HT dryer card for Home Assistant. One file, no build step and no other cards needed.
// Install with HACS (Dashboard) or as a dashboard resource. Docs: docs/home-assistant.md#dryer-card
const VERSION = '1.0.0';

const TEXT = {
  en: {
    ready: 'Ready', warm: 'Warming up', drying: 'Drying', paused: 'Paused', waiting: 'Waiting', done: 'Finished',
    offline: 'Not connected', error: 'Error', target: 'Target', temperature: 'Temperature', humidity: 'Humidity',
    goal: 'goal', noData: 'No data from the dryer', noDataNote: 'The card wakes up as soon as it answers',
    fault: 'Needs a confirmation on the display', faultNote: 'Heating stays blocked', left: 'Left',
    endAt: 'Expected end', resumeOrStop: 'Resume or stop the cycle', interrupted: 'Cycle interrupted',
    interruptedNote: 'Confirm on the display whether to resume it', finished: 'Cycle finished',
    finishedNote: 'Press Stop to close the cycle', closeLid: 'Close the lid to start',
    allowRemote: 'Turn on "Allow remote start" on the display', startBlocked: 'Start unavailable: check the display',
    allReady: 'Ready to start', lastCommand: 'Last command', heater: 'Heater', fan: 'Fan', lid: 'Lid', off: 'Off',
    stopped: 'Stopped', rpm: 'rpm', open: 'Open', closed: 'Closed', start: 'Start', pause: 'Pause', resume: 'Resume',
    stop: 'Stop', mode: 'Mode', program: 'Program', material: 'Material', duration: 'Duration',
    humidityGoal: 'Humidity goal (0 = time only)', rotation: 'Spool rotation', printer: 'Connected printer',
    autoMaintenance: 'Automatic maintenance while printing', update: 'Dryer update', install: 'Install',
    confirmInstall: 'Install the new dryer firmware? It takes about 8 minutes.', updating: 'Updating the dryer firmware',
    updatingNote: 'About 8 minutes; the display goes dark for 15 seconds at the end', min: 'min', at: 'at',
    reasons: {
      'Busy': 'not possible in this phase', 'Invalid value': 'invalid value', 'Safety interlock': 'blocked by a protection',
      'Local confirmation required': 'needs a confirmation on the display', 'Failed': 'failed',
      'Command pending': 'another command is running', 'Timeout; outcome unknown': 'no answer, check the state',
      'Link lost; outcome unknown': 'link lost, check the state', 'Firmware update in progress': 'update in progress',
    },
    modes: {'Timed': 'Timed', 'Non-stop': 'Non-stop', 'Print maintenance': 'Print maintenance', 'Smart storage': 'Smart storage'},
  },
  it: {
    ready: 'Pronto', warm: 'Riscaldamento', drying: 'In essiccazione', paused: 'In pausa', waiting: 'In attesa',
    done: 'Completata', offline: 'Non collegato', error: 'Errore', target: 'Obiettivo', temperature: 'Temperatura',
    humidity: 'Umidità', goal: 'obiettivo', noData: "Nessun dato dall'asciugatore",
    noDataNote: 'La scheda si attiva appena risponde', fault: 'Serve una conferma sul display',
    faultNote: 'Il riscaldamento resta bloccato', left: 'Mancano', endAt: 'Fine prevista',
    resumeOrStop: 'Riprendi o ferma il ciclo', interrupted: 'Ciclo interrotto',
    interruptedNote: 'Conferma sul display se riprenderlo', finished: 'Ciclo terminato',
    finishedNote: 'Premi Ferma per chiudere il ciclo', closeLid: 'Chiudi il coperchio per avviare',
    allowRemote: 'Attiva "Allow remote start" sul display', startBlocked: 'Avvio non disponibile: controlla il display',
    allReady: 'Tutto pronto per avviare', lastCommand: 'Ultimo comando', heater: 'Riscaldatore', fan: 'Ventola',
    lid: 'Coperchio', off: 'Spento', stopped: 'Ferma', rpm: 'giri', open: 'Aperto', closed: 'Chiuso', start: 'Avvia',
    pause: 'Pausa', resume: 'Riprendi', stop: 'Ferma', mode: 'Modalità', program: 'Programma', material: 'Materiale',
    duration: 'Durata', humidityGoal: 'Umidità da raggiungere (0 = solo tempo)', rotation: 'Rotazione bobina',
    printer: 'Stampante collegata', autoMaintenance: 'Mantenimento automatico in stampa', update: 'Aggiornamento asciugatore',
    install: 'Installa', confirmInstall: 'Installare il nuovo firmware dell\'asciugatore? Servono circa 8 minuti.',
    updating: 'Aggiornamento del firmware in corso', updatingNote: 'Circa 8 minuti; alla fine il display resta spento 15 secondi',
    min: 'min', at: 'alle',
    reasons: {
      'Busy': 'non possibile in questa fase', 'Invalid value': 'valore non valido', 'Safety interlock': 'bloccato da una protezione',
      'Local confirmation required': 'serve un consenso sul display', 'Failed': 'non riuscito',
      'Command pending': 'un altro comando è in corso', 'Timeout; outcome unknown': 'nessuna risposta, controlla lo stato',
      'Link lost; outcome unknown': 'collegamento perso, controlla lo stato', 'Firmware update in progress': 'aggiornamento in corso',
    },
    modes: {'Timed': 'A tempo', 'Non-stop': 'Continua', 'Print maintenance': 'Mantenimento stampa', 'Smart storage': 'Smart storage'},
  },
};

const ROTATION = {it: {Off: 'Spenta', Interval: 'A intervalli', Continuous: 'Continua'}};
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({'&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'})[c]);

class ElegooH1HtCard extends HTMLElement {
  static getStubConfig() { return {prefix: 'elegoo_h1_ht'}; }

  setConfig(config) {
    if (config.prefix !== undefined && !/^[a-z0-9_]+$/.test(config.prefix)) throw new Error('prefix: lowercase letters, digits and _ only');
    const p = config.prefix || 'elegoo_h1_ht';
    this._config = {name: 'Elegoo H1 HT', climate: `climate.${p}_dryer`, controls: true, ...config, prefix: p};
    this._key = '';
    if (!this.shadowRoot) this.attachShadow({mode: 'open'});
    this._render();
  }

  set hass(hass) {
    this._hass = hass;
    // Redraw only when a state the card shows has changed, so an open dropdown keeps its focus.
    const key = this._ids().map(id => hass.states[id]?.last_updated).join() + hass.language;
    if (key === this._key) return;
    this._key = key;
    this._render();
  }

  getCardSize() { return this._config?.controls === false ? 5 : 12; }
  getGridOptions() { return {columns: 12, min_columns: 6}; }

  _id(domain, name) { return `${domain}.${this._config.prefix}_${name}`; }
  _ids() {
    const c = this._config;
    return [c.climate, c.printer, c.auto_maintenance, this._id('update', 'dryer_firmware'), this._id('select', 'filament_profile'),
      this._id('select', 'spool_rotation'), this._id('number', 'drying_duration'), this._id('number', 'humidity_target'),
      ...['dryer_uart_online', 'heater_active', 'lid_open', 'local_remote_start_permission', 'remote_start_ready'].map(n => this._id('binary_sensor', n)),
      ...['dryer_phase', 'fault_code', 'remaining_time', 'chamber_temperature', 'chamber_humidity', 'heater_temperature', 'fan_speed',
        'last_command_result'].map(n => this._id('sensor', n))].filter(Boolean);
  }

  _call(domain, service, data) { this._hass.callService(domain, service, data); }

  _render() {
    const hass = this._hass, c = this._config;
    if (!hass || !c) return;
    const lang = (hass.language || 'en').startsWith('it') ? 'it' : 'en';
    const t = TEXT[lang], locale = hass.locale?.language || hass.language || lang;
    const st = id => hass.states[id]?.state;
    const b = name => st(this._id('binary_sensor', name)) === 'on';
    const v = id => { const n = parseFloat(st(id)); return Number.isFinite(n) ? n : null; };
    const sensor = name => v(this._id('sensor', name));
    const fmt = (n, digits = 0) => n === null ? '—' : n.toLocaleString(locale, {minimumFractionDigits: digits, maximumFractionDigits: digits});
    const climate = hass.states[c.climate];

    const link = b('dryer_uart_online');
    const phase = st(this._id('sensor', 'dryer_phase'));
    const fault = link ? sensor('fault_code') || 0 : 0;
    const left = sensor('remaining_time') || 0;
    const total = (v(this._id('number', 'drying_duration')) || 0) * 60;
    const running = link && !fault && ['Warm start', 'Drying'].includes(phase);
    const open = running || (link && !fault && ['Paused', 'Recovery'].includes(phase));
    const updating = hass.states[this._id('update', 'dryer_firmware')]?.attributes?.in_progress;

    const looks = {
      'Idle': [t.ready, 'var(--blue-color, #2196f3)'], 'Warm start': [t.warm, 'var(--amber-color, #ffc107)'],
      'Drying': [t.drying, 'var(--deep-orange-color, #ff5722)'], 'Paused': [t.paused, 'var(--amber-color, #ffc107)'],
      'Recovery': [t.waiting, 'var(--amber-color, #ffc107)'], 'Finished': [t.done, 'var(--green-color, #4caf50)'],
    };
    const [label, accent] = !link ? [t.offline, 'var(--disabled-color, #9e9e9e)']
      : fault ? [`${t.error} ${fault}`, 'var(--red-color, #f44336)']
      : looks[phase] || [phase || '—', 'var(--disabled-color, #9e9e9e)'];

    const duration = s => `${Math.floor(s / 3600)} h ${String(Math.floor(s % 3600 / 60)).padStart(2, '0')} min`;
    const end = new Date(Date.now() + left * 1000);
    const clock = end.toLocaleTimeString(locale, {hour: '2-digit', minute: '2-digit'});
    const day = end.toDateString() === new Date().toDateString() ? '' : end.toLocaleDateString(locale, {weekday: 'long'}) + ' ';

    let title = '', note = '';
    if (!link) { title = t.noData; note = t.noDataNote; }
    else if (updating) { title = t.updating; note = t.updatingNote; }
    else if (fault) { title = t.fault; note = t.faultNote; }
    else if (running && left) { title = `${t.left} ${duration(left)}`; note = `${t.endAt} ${day}${t.at} ${clock}`; }
    else if (running) { title = t.drying; note = t.modes[climate?.attributes?.preset_mode] || ''; }
    else if (phase === 'Paused') { title = `${t.left} ${duration(left)}`; note = t.resumeOrStop; }
    else if (phase === 'Recovery') { title = t.interrupted; note = t.interruptedNote; }
    else if (phase === 'Finished') { title = t.finished; note = t.finishedNote; }
    else if (phase === 'Idle') {
      title = `${st(this._id('select', 'filament_profile')) || ''}, ${duration(total)}`;
      note = b('lid_open') ? t.closeLid : !b('local_remote_start_permission') ? t.allowRemote
        : !b('remote_start_ready') ? t.startBlocked : t.allReady;
    }
    const reason = link && t.reasons[st(this._id('sensor', 'last_command_result'))];

    const circle = 2 * Math.PI * 64;
    const done = phase === 'Finished' && link && !fault ? 1 : open && total ? Math.min(1, Math.max(0, 1 - left / total)) : 0;
    const spin = running && st(this._id('select', 'spool_rotation')) !== 'Off';
    const heat = link && b('heater_active');
    const target = climate?.attributes?.temperature;
    const wet = v(this._id('number', 'humidity_target'));

    // Controls: only what the dryer accepts in this phase.
    const editable = link && !fault && !updating && ['Idle', 'Paused'].includes(phase);
    const actions = !link || fault || updating ? [] : running ? ['pause', 'stop'] : ['Paused', 'Recovery'].includes(phase) ? ['resume', 'stop']
      : phase === 'Finished' || climate?.state === 'heat' ? ['stop'] : phase === 'Idle' ? ['start'] : [];
    const select = (id, options, current, names = {}) => `<select data-id="${esc(id)}">${options.map(o =>
      `<option value="${esc(o)}" ${o === current ? 'selected' : ''}>${esc(names[o] || o)}</option>`).join('')}</select>`;
    const stepper = (kind, id, value, unit, step) => `<div class="step"><button data-step="${kind}" data-id="${esc(id)}" data-delta="${-step}" aria-label="−">−</button>
      <b>${value === null ? '—' : fmt(value)} ${unit}</b><button data-step="${kind}" data-id="${esc(id)}" data-delta="${step}" aria-label="+">+</button></div>`;
    const row = (icon, name, body, value = '') => `<div class="row"><ha-icon icon="${icon}"></ha-icon><div class="label"><span>${esc(name)}</span>${value ? `<small>${esc(value)}</small>` : ''}</div>${body}</div>`;

    let controls = '';
    if (c.controls !== false) {
      controls += actions.length ? `<div class="actions">${actions.map(a => `<button class="act ${a}" data-act="${a}">${t[a]}</button>`).join('')}</div>` : '';
      const modes = climate?.attributes?.preset_modes || [];
      if (link && modes.length) controls += row('mdi:tune-variant', t.mode, select(c.climate, modes, climate.attributes.preset_mode, t.modes));
      const printer = c.printer && hass.states[c.printer];
      if (printer) controls += row('mdi:printer-3d', t.printer, select(c.printer, printer.attributes.options || [], printer.state));
      const auto = c.auto_maintenance && hass.states[c.auto_maintenance];
      if (auto) controls += row('mdi:printer-3d-nozzle-heat', t.autoMaintenance,
        `<label class="switch"><input type="checkbox" data-toggle="${esc(c.auto_maintenance)}" ${auto.state === 'on' ? 'checked' : ''} aria-label="${esc(t.autoMaintenance)}"><i></i></label>`);
      if (editable) {
        const profile = hass.states[this._id('select', 'filament_profile')];
        const rotation = hass.states[this._id('select', 'spool_rotation')];
        const hum = hass.states[this._id('number', 'humidity_target')];
        controls += `<div class="heading"><ha-icon icon="mdi:tune"></ha-icon>${t.program}</div>`;
        if (profile) controls += row('mdi:printer-3d-nozzle', t.material, select(profile.entity_id, profile.attributes.options || [], profile.state));
        if (climate) controls += row('mdi:thermometer', t.temperature, stepper('climate', c.climate, target ?? null, '°C', climate.attributes.target_temp_step || 5));
        if (hass.states[this._id('number', 'drying_duration')]) controls += row('mdi:timer-outline', t.duration,
          stepper('number', this._id('number', 'drying_duration'), total / 60, t.min, 30));
        if (hum) controls += row('mdi:water-percent', t.humidityGoal,
          `<input type="range" min="${hum.attributes.min ?? 0}" max="${hum.attributes.max ?? 99}" step="${hum.attributes.step ?? 1}" value="${wet ?? 0}" data-range="${esc(hum.entity_id)}" aria-label="${esc(t.humidityGoal)}">`,
          `${fmt(wet)}%`);
        if (rotation) controls += row('mdi:rotate-right', t.rotation, select(rotation.entity_id, rotation.attributes.options || [], rotation.state, ROTATION[lang] || {}));
      }
      const update = hass.states[this._id('update', 'dryer_firmware')];
      if (update?.state === 'on') controls += row('mdi:package-up', t.update,
        update.attributes.in_progress ? `<b>${fmt(update.attributes.update_percentage ?? 0)}%</b>`
          : `<button class="act" data-install="${esc(update.entity_id)}">${t.install}</button>`,
        `${update.attributes.installed_version} → ${update.attributes.latest_version}`);
    }

    this.shadowRoot.innerHTML = `<style>${STYLE}</style>
    <ha-card>
      <div class="h1 ${link ? '' : 'off'}" style="--accent:${accent}">
        <div class="top"><span class="name">${esc(c.name)}</span><span class="chip"><i></i>${esc(label)}</span></div>
        <div class="main">
          <svg class="spool" viewBox="0 0 144 144" role="img" aria-label="${esc(label)}${open ? `, ${Math.round(done * 100)}%` : ''}">
            <circle class="track" cx="72" cy="72" r="64"/>
            ${done ? `<circle class="progress" cx="72" cy="72" r="64" stroke-dasharray="${done * circle} ${circle}" transform="rotate(-90 72 72)"/>` : ''}
            <g class="${spin ? 'spin' : ''}">
              <circle class="flange" cx="72" cy="72" r="52"/><circle class="filament" cx="72" cy="72" r="38"/>
              <circle class="wind" cx="72" cy="72" r="44"/><circle class="wind" cx="72" cy="72" r="38"/><circle class="wind" cx="72" cy="72" r="32"/>
              <circle class="hub" cx="72" cy="72" r="25"/><circle class="hole" cx="72" cy="72" r="9"/>
              ${[0, 120, 240].map(a => `<circle class="hole" cx="72" cy="55" r="4" transform="rotate(${a} 72 72)"/>`).join('')}
            </g>
          </svg>
          <div class="read">
            <div class="temp">${fmt(sensor('chamber_temperature'), 1)}<small>°C</small></div>
            <div class="goal">${target ? `${t.target} ${fmt(target)} °C` : t.temperature}</div>
            <div class="hum">${fmt(sensor('chamber_humidity'))}<small>%</small></div>
            <div class="goal">${link && wet ? `${t.humidity}, ${t.goal} ${fmt(wet)}%` : t.humidity}</div>
          </div>
        </div>
        <div class="say"><b>${esc(title)}</b><span>${esc(note)}</span>${reason ? `<span class="warn">${t.lastCommand}: ${esc(reason)}</span>` : ''}</div>
        <div class="stats">
          <div><span>${t.heater}</span><b class="${heat ? 'hot' : ''}">${!link ? '—' : heat ? `${fmt(sensor('heater_temperature'))} °C` : t.off}</b></div>
          <div><span>${t.fan}</span><b>${!link ? '—' : sensor('fan_speed') ? `${fmt(sensor('fan_speed'))} ${t.rpm}` : t.stopped}</b></div>
          <div><span>${t.lid}</span><b>${!link ? '—' : b('lid_open') ? t.open : t.closed}</b></div>
        </div>
      </div>
      ${controls ? `<div class="controls">${controls}</div>` : ''}
    </ha-card>`;
    this._bind(t);
  }

  _bind(t) {
    const root = this.shadowRoot, c = this._config;
    root.querySelector('.h1').addEventListener('click', () => {
      this.dispatchEvent(new CustomEvent('hass-more-info', {detail: {entityId: c.climate}, bubbles: true, composed: true}));
    });
    root.querySelectorAll('[data-act]').forEach(el => el.addEventListener('click', () => {
      const act = el.dataset.act;
      if (act === 'pause') this._call('button', 'press', {entity_id: this._id('button', 'pause_drying')});
      else this._call('climate', 'set_hvac_mode', {entity_id: c.climate, hvac_mode: act === 'stop' ? 'off' : 'heat'});
    }));
    root.querySelectorAll('select[data-id]').forEach(el => el.addEventListener('change', () => {
      const id = el.dataset.id;
      if (id.startsWith('climate.')) this._call('climate', 'set_preset_mode', {entity_id: id, preset_mode: el.value});
      else this._call(id.split('.')[0], 'select_option', {entity_id: id, option: el.value});
    }));
    root.querySelectorAll('[data-step]').forEach(el => el.addEventListener('click', () => {
      const id = el.dataset.id, s = this._hass.states[id], a = s.attributes, delta = Number(el.dataset.delta);
      if (el.dataset.step === 'climate') {
        const next = Math.min(a.max_temp ?? 100, Math.max(a.min_temp ?? 45, (a.temperature ?? 0) + delta));
        this._call('climate', 'set_temperature', {entity_id: id, temperature: next});
      } else {
        const next = Math.min(a.max ?? Infinity, Math.max(a.min ?? 0, parseFloat(s.state) + delta));
        this._call('number', 'set_value', {entity_id: id, value: next});
      }
    }));
    root.querySelectorAll('[data-range]').forEach(el => {
      el.addEventListener('input', () => { el.closest('.row').querySelector('small').textContent = `${el.value}%`; });
      el.addEventListener('change', () => this._call('number', 'set_value', {entity_id: el.dataset.range, value: Number(el.value)}));
    });
    root.querySelectorAll('[data-toggle]').forEach(el => el.addEventListener('change', () => {
      this._call('homeassistant', el.checked ? 'turn_on' : 'turn_off', {entity_id: el.dataset.toggle});
    }));
    root.querySelectorAll('[data-install]').forEach(el => el.addEventListener('click', () => {
      if (confirm(t.confirmInstall)) this._call('update', 'install', {entity_id: el.dataset.install});
    }));
  }
}

const STYLE = `
ha-card { overflow: hidden; }
.h1 { padding: 16px; color: var(--primary-text-color); font-size: 14px; line-height: 20px; cursor: pointer;
  background: radial-gradient(circle at 88px 128px, color-mix(in srgb, var(--accent) 20%, transparent), transparent 210px); }
.h1.off { background: none; }
.top { display: flex; justify-content: space-between; align-items: center; gap: 8px; }
.name { font-size: 16px; font-weight: 500; }
.chip { display: inline-flex; align-items: center; gap: 8px; padding: 4px 12px; border-radius: 14px; font-weight: 500; white-space: nowrap;
  background: color-mix(in srgb, var(--accent) 18%, transparent); }
.chip i { width: 8px; height: 8px; border-radius: 50%; background: var(--accent); }
.main { display: flex; align-items: center; gap: 20px; margin: 16px 0; }
.spool { flex: 0 1 144px; min-width: 88px; height: auto; }
.track, .progress { fill: none; stroke-width: 8; }
.track { stroke: color-mix(in srgb, var(--accent) 20%, transparent); }
.progress { stroke: var(--accent); stroke-linecap: round; }
.flange { fill: color-mix(in srgb, var(--primary-text-color) 14%, var(--card-background-color, #fff)); }
.filament { fill: none; stroke: var(--accent); stroke-width: 20; }
.wind { fill: none; stroke: var(--card-background-color, #fff); stroke-opacity: .35; stroke-width: 1; }
.hub { fill: color-mix(in srgb, var(--primary-text-color) 26%, var(--card-background-color, #fff)); }
.hole { fill: var(--card-background-color, #fff); }
.spin { transform-origin: 72px 72px; animation: h1spin 12s linear infinite; }
@keyframes h1spin { to { transform: rotate(360deg); } }
@media (prefers-reduced-motion: reduce) { .spin { animation: none; } }
.read { flex: 1 0 132px; }
.temp { font-size: 44px; line-height: 48px; font-weight: 500; letter-spacing: -1px; white-space: nowrap; }
.hum { font-size: 28px; line-height: 32px; font-weight: 500; margin-top: 12px; }
small { font-size: 16px; font-weight: 400; letter-spacing: 0; margin-left: 4px; color: var(--secondary-text-color); }
.goal, .say span, .stats span { color: var(--secondary-text-color); }
.say { display: flex; flex-direction: column; }
.say b { font-size: 18px; line-height: 24px; font-weight: 500; }
.say .warn { color: var(--error-color); }
.stats { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; margin-top: 16px; padding-top: 12px; border-top: 1px solid var(--divider-color); }
.stats div { display: flex; flex-direction: column; min-width: 0; }
.stats b { font-size: 16px; font-weight: 500; white-space: nowrap; }
.stats .hot::before { content: ""; display: inline-block; width: 8px; height: 8px; margin-right: 6px; border-radius: 50%; background: var(--deep-orange-color, #ff5722); }
.controls { display: flex; flex-direction: column; gap: 4px; padding: 0 16px 16px; border-top: 1px solid var(--divider-color); }
.actions { display: flex; gap: 8px; padding-top: 16px; }
.act { flex: 1; min-height: 44px; border: 0; border-radius: 12px; font: inherit; font-weight: 500; cursor: pointer;
  color: var(--primary-text-color); background: color-mix(in srgb, var(--primary-text-color) 8%, transparent); }
.act.start, .act.resume { color: #fff; background: var(--green-color, #4caf50); }
.act.pause { color: #000; background: var(--amber-color, #ffc107); }
.act.stop { color: #fff; background: var(--red-color, #f44336); }
.heading { display: flex; align-items: center; gap: 8px; margin-top: 12px; color: var(--secondary-text-color); font-weight: 500; }
.heading ha-icon { --mdc-icon-size: 20px; }
.row { display: grid; grid-template-columns: 24px minmax(0, 1fr) minmax(0, 1.1fr); align-items: center; gap: 12px; min-height: 52px; }
.row ha-icon { color: var(--state-icon-color, var(--secondary-text-color)); }
.label { display: flex; flex-direction: column; min-width: 0; }
.label span { font-weight: 500; }
.label small { margin: 0; font-size: 13px; }
select, .step { min-height: 40px; border-radius: 10px; border: 0; color: var(--primary-text-color); font: inherit;
  background: color-mix(in srgb, var(--primary-text-color) 8%, transparent); }
select { width: 100%; padding: 0 10px; cursor: pointer; }
select option { color: var(--primary-text-color); background: var(--card-background-color, #fff); }
.step { display: flex; align-items: center; justify-content: space-between; }
.step b { font-weight: 500; white-space: nowrap; }
.step button { width: 44px; height: 40px; border: 0; background: none; color: var(--primary-text-color); font-size: 20px; cursor: pointer; }
input[type=range] { width: 100%; accent-color: var(--primary-color); }
.switch { justify-self: end; position: relative; width: 44px; height: 24px; }
.switch input { position: absolute; inset: 0; opacity: 0; margin: 0; cursor: pointer; }
.switch i { position: absolute; inset: 0; border-radius: 12px; background: var(--switch-unchecked-track-color, #9e9e9e); pointer-events: none; transition: background .2s; }
.switch i::after { content: ""; position: absolute; top: 3px; left: 3px; width: 18px; height: 18px; border-radius: 50%; background: #fff; transition: transform .2s; }
.switch input:checked + i { background: var(--primary-color); }
.switch input:checked + i::after { transform: translateX(20px); }
.switch input:focus-visible + i, button:focus-visible, select:focus-visible, input[type=range]:focus-visible { outline: 2px solid var(--primary-color); outline-offset: 2px; }
`;

customElements.define('elegoo-h1-ht-card', ElegooH1HtCard);
window.customCards = window.customCards || [];
window.customCards.push({type: 'elegoo-h1-ht-card', name: 'Elegoo H1 HT dryer', description: 'Status and controls of the Elegoo H1 HT dryer with the ESPHome gateway',
  documentationURL: 'https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/blob/feature/esphome-remote/docs/home-assistant.md#dryer-card'});
console.info(`%c ELEGOO-H1-HT-CARD %c ${VERSION} `, 'color:#fff;background:#ff5722;font-weight:700', 'color:#ff5722');
