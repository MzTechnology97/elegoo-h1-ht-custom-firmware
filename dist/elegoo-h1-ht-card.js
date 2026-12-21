// Elegoo H1 HT dryer card for Home Assistant. One file, no build step and no other cards needed.
// Install with HACS (Dashboard) or as a dashboard resource. Docs: docs/home-assistant.md#dryer-card
const VERSION = '1.2.3';
// Retain the previous embedded illustration as an optional static variant.
const DRYER = 'data:image/webp;base64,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';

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
    this._config = {name: 'Elegoo H1 HT', climate: `climate.${p}_dryer`, controls: true, illustration: 'vector', ...config, prefix: p};
    this._key = '';
    if (!this.shadowRoot) {
      this.attachShadow({mode: 'open'});
      // A redraw postponed while a menu or slider was in use happens once it is left.
      this.shadowRoot.addEventListener('focusout', () => { if (this._pending) { this._pending = false; this._render(); } });
    }
    this._render();
  }

  set hass(hass) {
    this._hass = hass;
    // Redraw only when a state the card shows has changed.
    const key = this._ids().map(id => hass.states[id]?.last_updated).join() + hass.language;
    if (key === this._key) return;
    this._key = key;
    // Temperature and humidity change every few seconds: a redraw then would close an open menu.
    if (this.shadowRoot.activeElement?.matches('select, input[type=range]')) { this._pending = true; return; }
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

    const done = phase === 'Finished' && link && !fault ? 1 : open && total ? Math.min(1, Math.max(0, 1 - left / total)) : 0;
    const rotationMode = st(this._id('select', 'spool_rotation'));
    // Rotation is a configured mode, not live motor feedback.
    const showProgress = (phase === 'Finished' && link && !fault) || (open && total > 0 && left > 0);
    const spin = running && !updating && !b('lid_open') && ['Interval', 'Continuous'].includes(rotationMode);
    // The card re-renders whenever telemetry changes; keep the animation phase continuous.
    const delay = spin ? -(performance.now() % 12000) : 0;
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
          <div class="visual">${c.illustration === 'static' ? `<img class="dryer-static${heat ? ' heating' : ''}" src="${DRYER}" alt="" draggable="false">` : `<svg class="dryer-illustration${heat ? ' heating' : ''}" viewBox="0 0 144 168" role="img" aria-label="${esc(c.name)}">
            <!-- Smoked lid and the removable spool, front elevation of the H1 HT. -->
            <path class="dryer-lid" d="M37 78V26L45 8Q46 5 51 5H93Q98 5 99 8L107 26V78Z"/>
            <path class="dryer-lid-inner" d="M42 77V26L49 11H95L102 26V77Z"/>
            <path class="dryer-lid-rim" d="M37 78V26L45 8Q46 5 51 5H93Q98 5 99 8L107 26V78M42 77V26L49 11H95L102 26V77"/>
            <path class="dryer-lid-glint" d="M49 10H95M42 27V72"/>
            <g class="dryer-spool${spin ? ' spin' : ''}" style="animation-delay:${delay}ms">
              <circle class="dryer-flange" cx="72" cy="47" r="28"/>
              <circle class="dryer-filament" cx="72" cy="47" r="23"/>
              ${[20, 23, 26].map(r => `<circle class="dryer-wind" cx="72" cy="47" r="${r}"/>`).join('')}
              <circle class="dryer-hub" cx="72" cy="47" r="15"/>
              <circle class="dryer-hole" cx="72" cy="47" r="5"/>
              ${[0, 120, 240].map(a => `<circle class="dryer-hole" cx="72" cy="37" r="2.6" transform="rotate(${a} 72 47)"/>`).join('')}
            </g>
            <path class="dryer-glass" d="M42 27L49 11H95L102 27V78H42Z"/>
            <path class="dryer-glass-line" d="M42 59H102"/>
            <path class="dryer-cradle" d="M42 78V71Q42 69 44 69H55L60 74H84L89 69H100Q102 69 102 71V78Z"/>
            <!-- Wider body, recessed shoulder and dark display of the real dryer. -->
            <path class="dryer-body" d="M24 78H120Q124 78 124 82V153L117 160H27L20 153V82Q20 78 24 78Z"/>
            <path class="dryer-body-side" d="M24 78H28V155L31 160H27L20 153V82Q20 78 24 78ZM116 78H120Q124 78 124 82V153L117 160H113L116 155Z"/>
            <path class="dryer-shoulder" d="M20 79H39L50 90Q52 92 56 92H88Q92 92 94 90L105 79H124"/>
            <rect class="dryer-screen" x="30" y="103" width="84" height="38" rx="6"/>
            <g class="dryer-heat">
              <path class="dryer-heat-wave" d="M62 128q-4-4 0-8t0-8M72 128q-4-4 0-8t0-8M82 128q-4-4 0-8t0-8"/>
              <path class="dryer-heat-rim" d="M39 79H105"/>
            </g>
            <path class="dryer-feet" d="M30 160H47V163H30ZM97 160H114V163H97Z"/>
          </svg>`}</div>
          <div class="read">
            <div class="metric">
              <div class="metric-label"><ha-icon icon="mdi:thermometer"></ha-icon>${t.temperature}</div>
              <div class="temp">${fmt(sensor('chamber_temperature'), 1)}<small>°C</small></div>
              ${target ? `<div class="goal">${t.target} ${fmt(target)} °C</div>` : ''}
            </div>
            <div class="metric">
              <div class="metric-label"><ha-icon icon="mdi:water-percent"></ha-icon>${t.humidity}</div>
              <div class="hum">${fmt(sensor('chamber_humidity'))}<small>%</small></div>
              ${link && wet ? `<div class="goal">${t.goal} ${fmt(wet)}%</div>` : ''}
            </div>
          </div>
        </div>
        <div class="say">
          <div class="say-head"><b>${esc(title)}</b>${showProgress ? `<strong class="percent">${Math.round(done * 100)}%</strong>` : ''}</div>
          <span>${esc(note)}</span>
          ${showProgress ? `<div class="cycle-progress" role="progressbar" aria-label="${esc(t.program)}" aria-valuemin="0" aria-valuemax="100" aria-valuenow="${Math.round(done * 100)}"><i style="width:${done * 100}%"></i></div>` : ''}
          ${reason ? `<span class="warn">${t.lastCommand}: ${esc(reason)}</span>` : ''}
        </div>
        <div class="stats">
          <div class="stat ${heat ? 'active-heat' : ''}"><ha-icon icon="mdi:radiator"></ha-icon><span>${t.heater}</span><b>${!link ? '—' : heat ? `${fmt(sensor('heater_temperature'))} °C` : t.off}</b></div>
          <div class="stat ${link && sensor('fan_speed') ? 'active-fan' : ''}"><ha-icon icon="mdi:fan"></ha-icon><span>${t.fan}</span><b>${!link ? '—' : sensor('fan_speed') ? `${fmt(sensor('fan_speed'))} ${t.rpm}` : t.stopped}</b></div>
          <div class="stat ${link && b('lid_open') ? 'lid-open' : ''}"><ha-icon icon="${link && b('lid_open') ? 'mdi:door-open' : 'mdi:door-closed'}"></ha-icon><span>${t.lid}</span><b>${!link ? '—' : b('lid_open') ? t.open : t.closed}</b></div>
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
      el.blur();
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
      el.addEventListener('change', () => { this._call('number', 'set_value', {entity_id: el.dataset.range, value: Number(el.value)}); el.blur(); });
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
ha-card { overflow: hidden; border-radius: var(--ha-card-border-radius, 16px); }
.h1 { padding: 16px; color: var(--primary-text-color); font-size: 14px; line-height: 20px; cursor: pointer; container-type: inline-size;
  background: radial-gradient(ellipse at 18% 25%, color-mix(in srgb, var(--accent) 15%, transparent), transparent 68%); }
.h1.off { background: none; }
.top { display: flex; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 8px; }
.name { font-size: 17px; font-weight: 650; letter-spacing: -.3px; }
.chip { display: inline-flex; align-items: center; gap: 7px; padding: 5px 11px; border-radius: 999px; font-size: 13px; font-weight: 600; white-space: normal;
  background: color-mix(in srgb, var(--accent) 14%, transparent); border: 1px solid color-mix(in srgb, var(--accent) 24%, transparent); }
.chip i { flex: 0 0 8px; width: 8px; height: 8px; border-radius: 50%; background: var(--accent); }
.main { display: grid; grid-template-columns: minmax(0, .92fr) minmax(0, 1fr); align-items: center; gap: 14px; margin: 16px 0; }
.visual { display: grid; place-items: center; min-width: 0; padding: 4px; border-radius: 18px;
  background: radial-gradient(ellipse at 50% 42%, color-mix(in srgb, var(--accent) 13%, transparent), transparent 72%); }
.dryer-illustration { display: block; width: 100%; max-width: 160px; height: auto; overflow: visible; }
.dryer-static { display: block; width: 100%; max-width: 130px; height: auto; }
.dryer-static.heating { filter: drop-shadow(0 0 9px #ff8a40); }
.off .dryer-illustration, .off .dryer-static { opacity: .48; filter: grayscale(1); }
.dryer-lid { fill: #26333e; stroke: #546372; stroke-width: 1.4; stroke-linejoin: round; }
.dryer-lid-inner { fill: #162631; }
.dryer-lid-rim { fill: none; stroke: #708191; stroke-width: 1; stroke-linejoin: round; }
.dryer-lid-glint { fill: none; stroke: #a4b8c5; stroke-width: 1.2; stroke-linecap: round; opacity: .5; }
.dryer-flange { fill: #20394c; stroke: #40596c; stroke-width: 1.5; }
.dryer-filament { fill: none; stroke: #2196f3; stroke-width: 10; }
.dryer-wind { fill: none; stroke: #123954; stroke-opacity: .65; stroke-width: .8; }
.dryer-hub { fill: #52616b; stroke: #26343f; stroke-width: 1.5; }
.dryer-hole { fill: #152430; }
.dryer-glass { fill: #122335; opacity: .16; }
.dryer-glass-line { fill: none; stroke: #9fafbc; stroke-width: 1.2; opacity: .16; }
.dryer-cradle { fill: #233039; stroke: #10191f; stroke-width: 1; stroke-linejoin: round; }
.dryer-body { fill: #46515c; stroke: #667785; stroke-width: 1.4; stroke-linejoin: round; }
.dryer-body-side { fill: #38434d; }
.dryer-shoulder { fill: #26313b; stroke: #1d2730; stroke-width: 1.3; stroke-linejoin: round; }
.dryer-screen { fill: #11191f; stroke: #64788a; stroke-width: 1.2; }
.dryer-feet { fill: #1c252d; }
.dryer-heat { opacity: 0; }
.heating .dryer-heat { opacity: 1; }
.heating .dryer-screen { stroke: #f08a40; }
.dryer-heat-wave { fill: none; stroke: #ff9a42; stroke-width: 2; stroke-linecap: round; }
.dryer-heat-rim { fill: none; stroke: #ff9a42; stroke-width: 2; stroke-linecap: round; }
.spin { transform-origin: 72px 47px; animation: h1spin 12s linear infinite; }
@keyframes h1spin { to { transform: rotate(360deg); } }
@media (prefers-reduced-motion: reduce) { .spin { animation: none; } }
.read { min-width: 0; display: flex; flex-direction: column; gap: 14px; }
.metric { min-width: 0; }
.metric-label { color: var(--secondary-text-color); font-size: 12px; font-weight: 500; display: flex; align-items: center; gap: 4px; }
.metric-label ha-icon { --mdc-icon-size: 15px; color: var(--state-icon-color, var(--secondary-text-color)); }
.temp, .hum { font-variant-numeric: tabular-nums; font-weight: 650; letter-spacing: -1.6px; white-space: nowrap; line-height: 1.15; }
.temp { font-size: 40px; font-size: clamp(29px, 12cqw, 46px); }
.hum { font-size: 29px; font-size: clamp(24px, 8.5cqw, 34px); }
small { font-size: 16px; font-weight: 400; letter-spacing: 0; margin-left: 4px; color: var(--secondary-text-color); }
.metric small { font-size: 13px; white-space: nowrap; }
.goal, .say span, .stats span { color: var(--secondary-text-color); }
.goal { font-size: 13px; line-height: 17px; margin-top: 3px; overflow-wrap: anywhere; }
.say { display: flex; flex-direction: column; gap: 3px; border-radius: 12px; padding: 11px 13px;
  background: color-mix(in srgb, var(--primary-text-color) 4%, transparent); border: 1px solid color-mix(in srgb, var(--primary-text-color) 6%, transparent); }
.say-head { display: flex; align-items: baseline; justify-content: space-between; gap: 8px; }
.say b { font-size: 17px; line-height: 23px; font-weight: 600; overflow-wrap: anywhere; }
.say span { font-size: 13px; line-height: 18px; }
.say .warn { color: var(--error-color); }
.percent { white-space: nowrap; font-size: 13px; color: var(--secondary-text-color); font-variant-numeric: tabular-nums; }
.cycle-progress { height: 5px; background: color-mix(in srgb, var(--accent) 18%, transparent); border-radius: 999px; overflow: hidden; margin-top: 7px; }
.cycle-progress i { display: block; height: 100%; background: var(--accent); border-radius: inherit; }
.stats { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 7px; margin-top: 12px; }
.stat { display: flex; flex-direction: column; min-width: 0; padding: 9px 10px; gap: 2px; border-radius: 11px;
  background: color-mix(in srgb, var(--primary-text-color) 5%, transparent); }
.stat ha-icon { --mdc-icon-size: 18px; color: var(--state-icon-color, var(--secondary-text-color)); margin-bottom: 2px; }
.stat span { font-size: 11px; line-height: 15px; overflow-wrap: anywhere; }
.stat b { font-size: 15px; line-height: 20px; font-weight: 600; overflow-wrap: anywhere; }
.stat.active-heat ha-icon { color: var(--deep-orange-color, #ff5722); }
.stat.active-fan ha-icon { color: var(--blue-color, #2196f3); }
.stat.lid-open ha-icon { color: var(--amber-color, #ffc107); }
@container (max-width: 260px) {
  .main { gap: 8px; }
  .metric-label ha-icon { display: none; }
  .temp { font-size: 29px; }
  .hum { font-size: 25px; }
  .metric small { font-size: 11px; margin-left: 2px; }
  .stat { padding: 7px; }
  .stat b { font-size: 13px; }
}
@container (max-width: 205px) {
  .main { grid-template-columns: 1fr; }
  .visual { max-width: 120px; justify-self: center; width: 100%; }
  .read { flex-direction: row; flex-wrap: wrap; gap: 8px; justify-content: space-between; }
  .stats { grid-template-columns: 1fr; }
  .stat { display: grid; grid-template-columns: 18px minmax(0,1fr) auto; align-items: center; }
}
.controls { container-type: inline-size; display: flex; flex-direction: column; gap: 6px; padding: 0 16px 16px; border-top: 1px solid var(--divider-color); }
.actions { display: flex; gap: 8px; padding-top: 16px; }
.act { flex: 1; min-width: 0; min-height: 44px; border: 0; border-radius: 12px; font: inherit; font-weight: 600; cursor: pointer;
  color: var(--primary-text-color); background: color-mix(in srgb, var(--primary-text-color) 8%, transparent); }
.act.start, .act.resume { color: #fff; background: color-mix(in srgb, var(--green-color, #4caf50) 72%, #154c2a); }
.act.pause { color: #000; background: var(--amber-color, #ffc107); }
.act.stop { color: #fff; background: color-mix(in srgb, var(--red-color, #f44336) 70%, #821d18); }
.act:hover { filter: brightness(1.08); }
.heading { display: flex; align-items: center; gap: 8px; margin-top: 12px; color: var(--secondary-text-color); font-weight: 500; }
.heading ha-icon { --mdc-icon-size: 20px; }
.row { display: grid; grid-template-columns: 24px minmax(0, 1fr) minmax(0, 1.1fr); align-items: center; gap: 10px; min-height: 52px; }
.row > :last-child { min-width: 0; }
.label { overflow-wrap: anywhere; }
.row ha-icon { color: var(--state-icon-color, var(--secondary-text-color)); }
.label { display: flex; flex-direction: column; min-width: 0; }
.label span { font-weight: 500; }
.label small { margin: 0; font-size: 13px; }
select, .step { min-height: 40px; border-radius: 10px; border: 1px solid color-mix(in srgb, var(--primary-text-color) 8%, transparent); box-sizing: border-box; color: var(--primary-text-color); font: inherit;
  background: color-mix(in srgb, var(--primary-text-color) 8%, transparent); }
select { width: 100%; padding: 0 10px; cursor: pointer; }
select option { color: var(--primary-text-color); background: var(--card-background-color, #fff); }
.step { display: flex; align-items: center; justify-content: space-between; }
.step b { font-weight: 500; white-space: nowrap; }
.step button { min-width: 28px; width: 36px; height: 40px; border: 0; background: none; color: var(--primary-text-color); font-size: 20px; cursor: pointer; }
input[type=range] { width: 100%; accent-color: var(--primary-color); }
.switch { justify-self: end; position: relative; width: 44px; height: 24px; }
.switch input { position: absolute; inset: 0; opacity: 0; margin: 0; cursor: pointer; }
.switch i { position: absolute; inset: 0; border-radius: 12px; background: var(--switch-unchecked-track-color, #9e9e9e); pointer-events: none; transition: background .2s; }
.switch i::after { content: ""; position: absolute; top: 3px; left: 3px; width: 18px; height: 18px; border-radius: 50%; background: #fff; transition: transform .2s; }
.switch input:checked + i { background: var(--primary-color); }
.switch input:checked + i::after { transform: translateX(20px); }
@container (max-width: 240px) {
  .row { grid-template-columns: 20px minmax(0, 1fr); gap: 5px 8px; padding: 4px 0; }
  .row > :last-child { grid-column: 2; }
  .row > .switch { justify-self: start; }
}
.switch input:focus-visible + i, button:focus-visible, select:focus-visible, input[type=range]:focus-visible { outline: 2px solid var(--primary-color); outline-offset: 2px; }
`;

if (!customElements.get('elegoo-h1-ht-card')) customElements.define('elegoo-h1-ht-card', ElegooH1HtCard);
window.customCards = window.customCards || [];
if (!window.customCards.some(c => c.type === 'elegoo-h1-ht-card')) window.customCards.push({type: 'elegoo-h1-ht-card', name: 'Elegoo H1 HT dryer', description: 'Status and controls of the Elegoo H1 HT dryer with the ESPHome gateway',
  documentationURL: 'https://github.com/MzTechnology97/elegoo-h1-ht-custom-firmware/blob/feature/esphome-remote/docs/home-assistant.md#dryer-card'});
console.info(`%c ELEGOO-H1-HT-CARD %c ${VERSION} `, 'color:#fff;background:#ff5722;font-weight:700', 'color:#ff5722');
