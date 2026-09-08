/* =====================================================================
   SMART ROUTE PLANNER -- FRONTEND LOGIC
   Talks to the C++ backend at API_BASE for every graph/route
   calculation. This file never computes a shortest path itself --
   it only renders whatever the backend returns.
   ===================================================================== */

const API_BASE = 'http://localhost:8080';

/* Approximate schematic positions for the built-in Dhaka locations,
   laid out north -> south the way the areas actually sit relative to
   each other. This is a stylised network diagram, not a GPS map --
   see the project README. Anything not listed here (e.g. a location
   added later through "Manage map") is placed automatically on a
   circle so the app keeps working. */
const KNOWN_POSITIONS = {
  'Uttara':        { x: 530, y: 42  },
  'Airport':       { x: 660, y: 66  },
  'Mirpur 10':     { x: 340, y: 165 },
  'Mirpur 1':      { x: 205, y: 200 },
  'Agargaon':      { x: 420, y: 235 },
  'Mohakhali':     { x: 630, y: 255 },
  'Banani':        { x: 705, y: 175 },
  'Gulshan 1':     { x: 745, y: 215 },
  'Farmgate':      { x: 480, y: 325 },
  'Panthapath':    { x: 440, y: 355 },
  'Shahbagh':      { x: 545, y: 385 },
  'Dhanmondi 32':  { x: 375, y: 425 },
  'Kalabagan':     { x: 430, y: 405 },
  'New Market':    { x: 460, y: 465 },
  'Paltan':        { x: 595, y: 445 },
  'Motijheel':     { x: 655, y: 465 },
  'Jatrabari':     { x: 705, y: 565 },
  'Sadarghat':     { x: 560, y: 605 },
};

/* =====================================================================
   STATE
   ===================================================================== */

const state = {
  nodes: [],          // [{id, name, x, y}]
  edges: [],          // [{from, to, distance, time}]
  nameToId: new Map(),
  online: false,
  multiStopCount: 0,
};

/* =====================================================================
   SMALL HELPERS
   ===================================================================== */

function $(id) { return document.getElementById(id); }

async function api(path, options) {
  const res = await fetch(API_BASE + path, options);
  let data;
  try { data = await res.json(); } catch { data = { success: false, error: 'Bad response from backend.' }; }
  return data;
}

function apiGet(path) { return api(path); }
function apiPost(path, body) {
  return api(path, { method: 'POST', body: JSON.stringify(body) });
}

function escapeHtml(str) {
  return String(str).replace(/[&<>"']/g, c => ({
    '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
  }[c]));
}

function highlightMatch(name, query) {
  if (!query) return escapeHtml(name);
  const idx = name.toLowerCase().indexOf(query.toLowerCase());
  if (idx === -1) return escapeHtml(name);
  return escapeHtml(name.slice(0, idx)) + '<mark>' + escapeHtml(name.slice(idx, idx + query.length)) + '</mark>' + escapeHtml(name.slice(idx + query.length));
}

/* =====================================================================
   CONNECTION STATUS + GRAPH LOADING
   ===================================================================== */

async function checkHealth() {
  try {
    const data = await apiGet('/api/health');
    setOnline(!!data.success);
  } catch {
    setOnline(false);
  }
}

function setOnline(isOnline) {
  const wasOnline = state.online;
  state.online = isOnline;
  $('statusDot').className = 'status-dot ' + (isOnline ? 'online' : 'offline');
  $('statusLabel').textContent = isOnline ? 'API connected' : 'Backend offline';

  const err = $('mapError');
  if (!isOnline) {
    err.classList.remove('hidden');
    $('mapLoading').classList.add('hidden');
  } else {
    err.classList.add('hidden');
    if (!wasOnline) loadGraph();
  }
}

function layoutPosition(name, index, total) {
  if (KNOWN_POSITIONS[name]) return KNOWN_POSITIONS[name];
  // Fallback: place unknown / newly-added locations on a ring so the
  // app still renders something sensible.
  const angle = (index / Math.max(total, 1)) * Math.PI * 2;
  return { x: 500 + Math.cos(angle) * 300, y: 350 + Math.sin(angle) * 230 };
}

async function loadGraph() {
  $('mapLoading').classList.remove('hidden');
  try {
    const data = await apiGet('/api/graph');
    if (!data.success) throw new Error(data.error || 'Failed to load graph.');

    state.nodes = data.nodes.map((n, i) => {
      const pos = layoutPosition(n.name, i, data.nodes.length);
      return { id: n.id, name: n.name, x: pos.x, y: pos.y };
    });
    state.edges = data.edges;
    state.nameToId = new Map(state.nodes.map(n => [n.name, n.id]));

    renderMap();
    $('mapLoading').classList.add('hidden');
    setOnline(true);
  } catch (e) {
    $('mapLoading').classList.add('hidden');
    setOnline(false);
  }
}

/* =====================================================================
   SVG MAP RENDERING
   ===================================================================== */

const SVG_NS = 'http://www.w3.org/2000/svg';
function svgEl(tag, attrs) {
  const el = document.createElementNS(SVG_NS, tag);
  for (const k in attrs) el.setAttribute(k, attrs[k]);
  return el;
}

// key used so a<->b renders as a single line instead of two overlapping ones
function edgeKey(a, b) { return a < b ? a + ':' + b : b + ':' + a; }

function renderMap() {
  const svg = $('mapSvg');
  svg.innerHTML = '';

  const decor = svgEl('g', { class: 'map-skyline' });
  decor.appendChild(svgEl('path', {
    d: 'M0 640 C 200 600, 350 660, 520 620 C 680 585, 820 645, 1000 610 L1000 700 L0 700 Z',
    fill: '#0d1730'
  }));
  svg.appendChild(decor);

  const edgeLayer = svgEl('g', { class: 'edge-layer' });
  const routeLayer = svgEl('g', { class: 'route-layer' });
  const nodeLayer = svgEl('g', { class: 'node-layer' });
  svg.appendChild(edgeLayer);
  svg.appendChild(routeLayer);
  svg.appendChild(nodeLayer);

  const nodeById = new Map(state.nodes.map(n => [n.id, n]));
  const seen = new Set();

  for (const e of state.edges) {
    const key = edgeKey(e.from, e.to);
    if (seen.has(key)) continue;
    seen.add(key);
    const a = nodeById.get(e.from), b = nodeById.get(e.to);
    if (!a || !b) continue;
    const line = svgEl('line', {
      class: 'map-edge',
      x1: a.x, y1: a.y, x2: b.x, y2: b.y,
      'data-key': key,
    });
    edgeLayer.appendChild(line);
  }

  for (const n of state.nodes) {
    const g = svgEl('g', { class: 'map-node-group', 'data-id': n.id, 'data-name': n.name });

    const halo = svgEl('circle', { class: 'map-node-halo', cx: n.x, cy: n.y, r: 13 });
    const pulse = svgEl('circle', { class: 'map-node-pulse', cx: n.x, cy: n.y, r: 8 });
    const dot = svgEl('circle', { class: 'map-node', cx: n.x, cy: n.y, r: 6.5 });
    const label = svgEl('text', {
      class: 'map-node-label',
      x: n.x, y: n.y - 12,
      'text-anchor': 'middle',
    });
    label.textContent = n.name;

    g.appendChild(halo);
    g.appendChild(pulse);
    g.appendChild(dot);
    g.appendChild(label);
    g.addEventListener('click', () => onNodeClick(n.name));
    nodeLayer.appendChild(g);
  }

  applyRouteHighlight(currentHighlight);
}

/* currentHighlight: { pathIds: [...], mode: 'distance'|'time', stops: Set<id> } | null */
let currentHighlight = null;

function onNodeClick(name) {
  // Convenience: clicking a node in "Route" tab fills From (if empty) then To.
  const activeTab = document.querySelector('.tab.active').dataset.tab;
  if (activeTab === 'route') {
    if (!$('fromInput').value.trim()) {
      $('fromInput').value = name;
    } else if (!$('toInput').value.trim()) {
      $('toInput').value = name;
    } else {
      $('toInput').value = name;
    }
    hideEmptyHint();
  }
}

function applyRouteHighlight(highlight) {
  currentHighlight = highlight;
  const svg = $('mapSvg');
  if (!svg) return;

  // reset edges
  svg.querySelectorAll('.map-edge').forEach(el => el.classList.remove('dimmed'));
  svg.querySelector('.route-layer').innerHTML = '';

  // reset node roles
  svg.querySelectorAll('.map-node-group').forEach(g => {
    g.classList.remove('active', 'role-start', 'role-end', 'role-mid', 'role-stop');
  });

  if (!highlight || !highlight.pathIds || highlight.pathIds.length < 2) return;

  const { pathIds, mode } = highlight;
  const nodeById = new Map(state.nodes.map(n => [n.id, n]));
  const routeLayer = svg.querySelector('.route-layer');
  const midWaySet = highlight.stops || new Set();

  svg.querySelectorAll('.map-edge').forEach(el => el.classList.add('dimmed'));

  for (let i = 0; i + 1 < pathIds.length; i++) {
    const a = nodeById.get(pathIds[i]), b = nodeById.get(pathIds[i + 1]);
    if (!a || !b) continue;
    const line = svgEl('line', {
      class: 'map-route-edge' + (mode === 'time' ? ' mode-time' : ''),
      x1: a.x, y1: a.y, x2: b.x, y2: b.y,
    });
    routeLayer.appendChild(line);

    const key = edgeKey(pathIds[i], pathIds[i + 1]);
    const dimmedEdge = svg.querySelector('.map-edge[data-key="' + key + '"]');
    if (dimmedEdge) dimmedEdge.classList.remove('dimmed');
  }

  pathIds.forEach((id, i) => {
    const g = svg.querySelector('.map-node-group[data-id="' + id + '"]');
    if (!g) return;
    g.classList.add('active');
    if (i === 0) g.classList.add('role-start');
    else if (i === pathIds.length - 1) g.classList.add('role-end');
    else if (midWaySet.has(id)) g.classList.add('role-stop');
    else g.classList.add('role-mid');
  });
}

function hideEmptyHint() { $('mapEmptyHint').classList.add('hidden'); }
function showEmptyHint() { $('mapEmptyHint').classList.remove('hidden'); }

/* =====================================================================
   AUTOCOMPLETE
   ===================================================================== */

function attachAutocomplete(input, suggestionsEl, onSelect) {
  let items = [];
  let highlightedIndex = -1;
  let debounceTimer = null;

  function render() {
    suggestionsEl.innerHTML = '';
    items.forEach((item, i) => {
      const div = document.createElement('div');
      div.className = 'suggestion-item' + (i === highlightedIndex ? ' highlighted' : '');
      div.innerHTML = highlightMatch(item.name, input.value.trim());
      div.addEventListener('mousedown', (e) => {
        e.preventDefault();
        select(item);
      });
      suggestionsEl.appendChild(div);
    });
  }

  function select(item) {
    input.value = item.name;
    items = [];
    render();
    if (onSelect) onSelect(item);
  }

  async function search(query) {
    if (!query) { items = []; render(); return; }
    const data = await apiGet('/api/search?q=' + encodeURIComponent(query));
    items = (data.matches || []).slice(0, 8);
    highlightedIndex = -1;
    render();
  }

  input.addEventListener('input', () => {
    clearTimeout(debounceTimer);
    const q = input.value.trim();
    debounceTimer = setTimeout(() => search(q), 120);
  });

  input.addEventListener('keydown', (e) => {
    if (!items.length) return;
    if (e.key === 'ArrowDown') { e.preventDefault(); highlightedIndex = Math.min(highlightedIndex + 1, items.length - 1); render(); }
    else if (e.key === 'ArrowUp') { e.preventDefault(); highlightedIndex = Math.max(highlightedIndex - 1, 0); render(); }
    else if (e.key === 'Enter') { e.preventDefault(); if (highlightedIndex >= 0) select(items[highlightedIndex]); else if (items.length) select(items[0]); }
    else if (e.key === 'Escape') { items = []; render(); }
  });

  input.addEventListener('blur', () => setTimeout(() => { items = []; render(); }, 150));
}

/* =====================================================================
   TABS
   ===================================================================== */

document.querySelectorAll('.tab').forEach(tab => {
  tab.addEventListener('click', () => {
    document.querySelectorAll('.tab').forEach(t => { t.classList.remove('active'); t.setAttribute('aria-selected', 'false'); });
    tab.classList.add('active'); tab.setAttribute('aria-selected', 'true');
    document.querySelectorAll('[data-panel]').forEach(p => p.classList.add('hidden'));
    $('panel-' + tab.dataset.tab).classList.remove('hidden');
  });
});

/* =====================================================================
   ROUTE PANEL
   ===================================================================== */

attachAutocomplete($('fromInput'), $('fromSuggestions'));
attachAutocomplete($('toInput'), $('toSuggestions'));

let routeMode = 'distance';
$('modeToggle').addEventListener('click', (e) => {
  const btn = e.target.closest('.mode-btn');
  if (!btn) return;
  document.querySelectorAll('#modeToggle .mode-btn').forEach(b => b.classList.remove('active'));
  btn.classList.add('active');
  routeMode = btn.dataset.mode;
});

$('swapBtn').addEventListener('click', () => {
  const a = $('fromInput').value;
  $('fromInput').value = $('toInput').value;
  $('toInput').value = a;
});

$('findRouteBtn').addEventListener('click', findRoute);

async function findRoute() {
  const from = $('fromInput').value.trim();
  const to = $('toInput').value.trim();
  const resultsEl = $('routeResults');

  if (!from || !to) {
    resultsEl.innerHTML = errorHtml('Pick both a starting location and a destination.');
    return;
  }

  setBusy($('findRouteBtn'), true);
  const data = await apiPost('/api/route', { from, to, mode: routeMode });
  setBusy($('findRouteBtn'), false);

  if (!data.success) {
    resultsEl.innerHTML = errorHtml(data.error || 'No route could be found.');
    applyRouteHighlight(null);
    showEmptyHint();
    return;
  }

  hideEmptyHint();
  applyRouteHighlight({ pathIds: data.path.ids, mode: routeMode });
  resultsEl.innerHTML = routeResultHtml(data);
}

function routeResultHtml(data) {
  const names = data.path.names;
  const steps = names.map((name, i) => {
    let meta = '';
    if (i === 0) meta = 'Start';
    else if (i === names.length - 1) meta = 'Destination';
    return `<div class="route-step">
      <div class="route-step-rail">
        <div class="route-step-dot"></div>
        ${i < names.length - 1 ? '<div class="route-step-line"></div>' : ''}
      </div>
      <div class="route-step-body">
        <div class="route-step-name">${escapeHtml(name)}</div>
        ${meta ? `<div class="route-step-meta">${meta}</div>` : ''}
      </div>
    </div>`;
  }).join('');

  return `
    <div class="result-card">
      <div class="stat-row">
        <div class="stat">
          <div class="stat-value">${data.distance}<span class="unit">km</span></div>
          <div class="stat-label">Distance</div>
        </div>
        <div class="stat">
          <div class="stat-value">${data.time}<span class="unit">min</span></div>
          <div class="stat-label">Est. travel time</div>
        </div>
      </div>
      <div class="route-steps">${steps}</div>
    </div>
  `;
}

function errorHtml(message) {
  return `<div class="result-error"><span>&#9888;</span><span>${escapeHtml(message)}</span></div>`;
}

function setBusy(btn, busy) {
  btn.disabled = busy;
  btn.style.opacity = busy ? '0.7' : '';
}

/* =====================================================================
   MULTI-STOP PANEL
   ===================================================================== */

function makeStopRow(role, placeholder) {
  const id = 'stop_' + (state.multiStopCount++);
  const row = document.createElement('div');
  row.className = 'stop-row role-' + role;
  row.dataset.role = role;
  row.innerHTML = `
    <div class="stop-index">${role === 'start' ? 'A' : role === 'end' ? 'B' : '&middot;'}</div>
    <div class="autocomplete">
      <input type="text" class="field-input stop-input" placeholder="${placeholder}" autocomplete="off" id="${id}">
      <div class="suggestions" id="${id}_sug"></div>
    </div>
    <div class="stop-actions">
      <button class="stop-action-btn move-up" title="Move up">
        <svg viewBox="0 0 12 12" fill="none"><path d="M6 2v8M2.5 5.5 6 2l3.5 3.5" stroke="currentColor" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/></svg>
      </button>
      <button class="stop-action-btn move-down" title="Move down">
        <svg viewBox="0 0 12 12" fill="none"><path d="M6 10V2M2.5 6.5 6 10l3.5-3.5" stroke="currentColor" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/></svg>
      </button>
      <button class="stop-action-btn remove" title="Remove stop">
        <svg viewBox="0 0 12 12" fill="none"><path d="M2 2l8 8M10 2l-8 8" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/></svg>
      </button>
    </div>
  `;
  attachAutocomplete(row.querySelector('.stop-input'), row.querySelector('.suggestions'));

  row.querySelector('.remove').addEventListener('click', () => {
    if ($('stopList').children.length <= 2) return;
    row.remove();
    refreshStopRoles();
  });
  row.querySelector('.move-up').addEventListener('click', () => {
    const prev = row.previousElementSibling;
    if (prev) { row.parentNode.insertBefore(row, prev); refreshStopRoles(); }
  });
  row.querySelector('.move-down').addEventListener('click', () => {
    const next = row.nextElementSibling;
    if (next) { row.parentNode.insertBefore(next, row); refreshStopRoles(); }
  });

  return row;
}

function refreshStopRoles() {
  const rows = Array.from($('stopList').children);
  rows.forEach((row, i) => {
    const isFirst = i === 0, isLast = i === rows.length - 1;
    row.className = 'stop-row role-' + (isFirst ? 'start' : isLast ? 'end' : 'mid');
    row.querySelector('.stop-index').innerHTML = isFirst ? 'A' : isLast ? String.fromCharCode(65 + rows.length - 1) : '&middot;';
    row.querySelector('.stop-input').placeholder = isFirst ? 'Start location' : isLast ? 'Final destination' : 'Stop';
    row.querySelector('.move-up').disabled = isFirst;
    row.querySelector('.move-down').disabled = isLast;
  });
}

function initMultiStop() {
  const list = $('stopList');
  list.innerHTML = '';
  list.appendChild(makeStopRow('start', 'Start location'));
  list.appendChild(makeStopRow('end', 'Final destination'));
  refreshStopRoles();
}
initMultiStop();

$('addStopBtn').addEventListener('click', () => {
  const list = $('stopList');
  if (list.children.length >= 9) return; // 7 waypoints + start + end
  const row = makeStopRow('mid', 'Stop');
  list.insertBefore(row, list.lastElementChild);
  refreshStopRoles();
});

let multiMode = 'distance';
$('multiModeToggle').addEventListener('click', (e) => {
  const btn = e.target.closest('.mode-btn');
  if (!btn) return;
  document.querySelectorAll('#multiModeToggle .mode-btn').forEach(b => b.classList.remove('active'));
  btn.classList.add('active');
  multiMode = btn.dataset.mode;
});

$('findMultiBtn').addEventListener('click', findMultiStop);

async function findMultiStop() {
  const inputs = Array.from($('stopList').querySelectorAll('.stop-input'));
  const stops = inputs.map(i => i.value.trim());
  const resultsEl = $('multiResults');

  if (stops.some(s => !s)) {
    resultsEl.innerHTML = errorHtml('Fill in every stop before planning the trip.');
    return;
  }

  setBusy($('findMultiBtn'), true);
  const data = await apiPost('/api/multistop', { stops, mode: multiMode });
  setBusy($('findMultiBtn'), false);

  if (!data.success) {
    resultsEl.innerHTML = errorHtml(data.error || 'Could not plan this trip.');
    return;
  }

  hideEmptyHint();
  const stopIdSet = new Set(data.fullPath.ids.filter((id, i) => i !== 0 && i !== data.fullPath.ids.length - 1));
  applyRouteHighlight({ pathIds: data.fullPath.ids, mode: multiMode, stops: stopIdSet });
  resultsEl.innerHTML = multiResultHtml(data);
}

function multiResultHtml(data) {
  const legs = data.legs.map((leg, i) => {
    if (!leg.success) {
      return `<div class="leg-card">
        <div class="leg-title"><span>Leg ${i + 1}: ${escapeHtml(leg.from)} &rarr; ${escapeHtml(leg.to)}</span></div>
        <div class="leg-broken">No route exists between these two stops.</div>
      </div>`;
    }
    const unit = multiMode === 'time' ? 'min' : 'km';
    const metric = multiMode === 'time' ? leg.time : leg.distance;
    return `<div class="leg-card">
      <div class="leg-title">
        <span>Leg ${i + 1}: ${escapeHtml(leg.from)} &rarr; ${escapeHtml(leg.to)}</span>
        <span class="leg-metric">${metric} ${unit}</span>
      </div>
    </div>`;
  }).join('');

  const brokenNote = data.brokenLeg
    ? `<div class="result-error"><span>&#9888;</span><span>One or more legs had no route -- totals below are incomplete.</span></div>`
    : '';

  return `
    <div class="result-card">
      <div class="stat-row">
        <div class="stat">
          <div class="stat-value">${data.totalDistance}<span class="unit">km</span></div>
          <div class="stat-label">Total distance</div>
        </div>
        <div class="stat">
          <div class="stat-value">${data.totalTime}<span class="unit">min</span></div>
          <div class="stat-label">Total time</div>
        </div>
      </div>
      ${legs}
    </div>
    ${brokenNote}
  `;
}

/* =====================================================================
   MANAGE MAP PANEL
   ===================================================================== */

function manageMessage(success, text) {
  $('manageResults').innerHTML = success
    ? `<div class="result-success-banner">${escapeHtml(text)}</div>`
    : errorHtml(text);
}

$('addLocationBtn').addEventListener('click', async () => {
  const name = $('newLocationName').value.trim();
  if (!name) return manageMessage(false, 'Enter a location name first.');
  const data = await apiPost('/api/locations/add', { name });
  if (data.success) { $('newLocationName').value = ''; manageMessage(true, `"${name}" was added to the map.`); loadGraph(); }
  else manageMessage(false, data.error || 'Could not add that location.');
});

$('removeLocationBtn').addEventListener('click', async () => {
  const name = $('removeLocationName').value.trim();
  if (!name) return manageMessage(false, 'Enter a location name first.');
  const data = await apiPost('/api/locations/delete', { name });
  if (data.success) { $('removeLocationName').value = ''; manageMessage(true, `"${name}" and its roads were removed.`); loadGraph(); }
  else manageMessage(false, data.error || 'Could not remove that location.');
});

$('addRoadBtn').addEventListener('click', async () => {
  const from = $('roadFrom').value.trim();
  const to = $('roadTo').value.trim();
  const distance = parseInt($('roadDist').value, 10);
  const time = parseInt($('roadTime').value, 10);
  const twoWay = $('roadTwoWay').checked;
  if (!from || !to || !distance || !time) return manageMessage(false, 'Fill in from, to, distance, and time.');
  const data = await apiPost('/api/roads/add', { from, to, distance, time, twoWay });
  if (data.success) {
    ['roadFrom', 'roadTo', 'roadDist', 'roadTime'].forEach(id => $(id).value = '');
    manageMessage(true, `Road added: ${from} \u2192 ${to}${twoWay ? ' (two-way)' : ' (one-way)'}.`);
    loadGraph();
  } else manageMessage(false, data.error || 'Could not add that road.');
});

$('removeRoadBtn').addEventListener('click', async () => {
  const from = $('delRoadFrom').value.trim();
  const to = $('delRoadTo').value.trim();
  const bothDirections = $('delRoadBoth').checked;
  if (!from || !to) return manageMessage(false, 'Fill in both from and to.');
  const data = await apiPost('/api/roads/delete', { from, to, bothDirections });
  if (data.success) {
    ['delRoadFrom', 'delRoadTo'].forEach(id => $(id).value = '');
    manageMessage(true, `Road removed: ${from} \u2192 ${to}${bothDirections ? ' (both directions)' : ''}.`);
    loadGraph();
  } else manageMessage(false, data.error || 'Could not remove that road.');
});

/* =====================================================================
   BOOT
   ===================================================================== */

checkHealth();
setInterval(checkHealth, 5000);
