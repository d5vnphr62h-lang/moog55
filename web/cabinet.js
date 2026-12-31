/* Interactive cabinet patching preview. Uses the same M55MODEL patch graph that feeds the LCD and DSP. */
'use strict';
(() => {
  const Mo = M55MODEL;
  const $ = (s, r = document) => r.querySelector(s);
  const esc = (s) => String(s).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
  const typeNames = Object.keys(Mo.TYPE_MAP);
  let pending = null, view = 'cabinet', status = 'Kies een uitgang om een patchkabel te starten.';
  let panel, svg, body, restoreMidiMonitor = false;

  function active() { return window.M55APP && window.M55APP.S && window.M55APP.S.patch; }
  function jackList(map, direction) {
    return Object.keys(map).map(id => ({ id, module: id.split('.')[0], port: id.split('.')[1], direction }));
  }
  const outputs = jackList(Mo.SRC_MAP, 'out');
  const inputs = jackList(Mo.DST_MAP, 'in');

  function compatible(from, to) {
    const src = Mo.SRC_MAP[from], dst = Mo.DST_MAP[to];
    return typeNames.filter(t => M55.cableCompatible(src, dst, Mo.TYPE_MAP[t]));
  }
  function cableColor(type) { return ({AUDIO:'#e87d1e',CV:'#e5a93c',GATE:'#c7b8a1',TRIGGER:'#b87324'})[type] || '#aaa'; }

  function build() {
    const btn = $('#btn-cabinet');
    if (!btn || $('#cabinet-panel')) return;
    panel = document.createElement('section');
    panel.id = 'cabinet-panel';
    panel.hidden = true;
    panel.setAttribute('aria-label', 'System 55 virtuele patchkast');
    panel.innerHTML = '<header class="cabinet-head"><div><strong>SYSTEM 55 · CABINET PATCH</strong><small>1974 brochurelayout · fysieke posities en DSP-mapping gescheiden</small></div><div class="cabinet-head-actions"><button id="cabinet-view" type="button" aria-pressed="false">MATRIX VIEW</button><button id="cabinet-close" type="button" aria-label="Sluiten">SLUIT</button></div></header><div class="cabinet-help" id="cabinet-status" aria-live="polite"></div><div class="cabinet-scroll"><div class="cabinet-grid" id="cabinet-grid"></div><svg class="cabinet-wires" id="cabinet-wires" aria-hidden="true"></svg><section id="cabinet-matrix" class="cabinet-matrix" hidden aria-label="Patch matrix"></section></div><footer class="cabinet-foot"><span>Audio · CV · Gate · Trigger</span><button id="cabinet-cancel" type="button">ANNULEREN</button></footer>';
    document.body.appendChild(panel);
    body = $('#cabinet-grid', panel); svg = $('#cabinet-wires', panel);
    btn.addEventListener('click', open);
    $('#cabinet-close', panel).addEventListener('click', close);
    $('#cabinet-view', panel).addEventListener('click', () => { view = view === 'cabinet' ? 'matrix' : 'cabinet'; render(); });
    $('#cabinet-cancel', panel).addEventListener('click', () => { pending = null; status = 'Kabelselectie geannuleerd.'; render(); });
    panel.addEventListener('click', onPanelClick);
    window.addEventListener('resize', drawWires);
  }
  function open() {
    const mon = $('#mon');
    restoreMidiMonitor = !!mon && window.getComputedStyle(mon).display !== 'none';
    if (restoreMidiMonitor) mon.style.display = 'none';
    panel.hidden = false;
    render();
  }
  function close() {
    panel.hidden = true; pending = null;
    const mon = $('#mon');
    if (mon && restoreMidiMonitor) mon.style.display = 'block';
    restoreMidiMonitor = false;
  }
  function onPanelClick(ev) {
    const matrix = ev.target.closest('[data-matrix-from][data-matrix-to]');
    const jack = ev.target.closest('[data-jack]');
    const remove = ev.target.closest('[data-remove]');
    const select = ev.target.closest('[data-select-cable]');
    const adjust = ev.target.closest('[data-adjust-cable]');
    const edit = ev.target.closest('[data-edit-module]');
    if (edit) {
      const moduleId = edit.dataset.editModule;
      if (window.M55APP.focusModule(moduleId)) close();
      else { status = 'Module is not available in the current patch.'; renderStatus(); }
      return;
    }
    if (matrix) { toggleMatrixCable(matrix.dataset.matrixFrom, matrix.dataset.matrixTo); return; }
    if (remove) { removeCable(Number(remove.dataset.remove)); return; }
    if (select) { selectCable(Number(select.dataset.selectCable)); return; }
    if (adjust) { adjustCable(Number(adjust.dataset.adjustCable), Number(adjust.dataset.delta)); return; }
    if (!jack) return;
    const id = jack.dataset.jack, dir = jack.dataset.direction;
    if (dir === 'out') {
      pending = id; status = 'Uitgang ' + id + ' gekozen. Kies nu een compatibele ingang.';
      render(); return;
    }
    if (!pending) { status = 'Kies eerst een module-uitgang.'; renderStatus(); return; }
    const types = compatible(pending, id);
    if (!types.length) { status = 'Niet compatibel: ' + pending + ' → ' + id + '. Kies een ander aansluitpunt.'; renderStatus(); return; }
    addCable(pending, id, types[0]);
  }
  function addCable(from, to, type) {
    const live = active(); if (!live) return;
    const base = JSON.parse(JSON.stringify(live));
    if (base.cables.some(c => c.from === from && c.to === to)) { status = 'Deze verbinding bestaat al.'; pending = null; render(); return; }
    const candidate = JSON.parse(JSON.stringify(base));
    const result = Mo.addCable(candidate, from, to, 0.5);
    if (!result.ok || !type || result.cable.type !== type) { status = 'Verbinding geweigerd: ' + (result.reason || 'incompatible'); pending = null; render(); return; }
    const oldErrors = new Set(Mo.validate(base));
    const newErrors = Mo.validate(candidate).filter(e => !oldErrors.has(e));
    if (newErrors.length) { status = 'Verbinding geweigerd: ' + newErrors.join(' · '); pending = null; render(); return; }
    window.M55APP.S.patch = candidate;
    window.M55APP.commit();
    pending = null; status = 'Verbonden: ' + from + ' → ' + to + ' (' + type + '). ' + (A.ready ? 'De actieve engine is bijgewerkt.' : 'De engine ontvangt deze patch bij audio-start.');
    render();
  }
  function toggleMatrixCable(from, to) {
    const live = active(); if (!live) return;
    const index = live.cables.findIndex(c => c.from === from && c.to === to);
    if (index >= 0) { removeCable(index); return; }
    const types = compatible(from, to);
    if (!types.length) return;
    addCable(from, to, types[0]);
  }
  function renderMatrix(patch, outputsNow) {
    const target = $('#cabinet-matrix', panel);
    const destinations = inputs.slice();
    const activeRoutes = new Map(patch.cables.map((c, i) => [c.from + '>' + c.to, { cable: c, index: i }]));
    const header = '<thead><tr><th scope="col">SOURCE ↓ / DEST →</th>' + destinations.map(d => '<th scope="col" title="' + esc(d.id) + '">' + esc(d.module) + '<br>' + esc(d.port) + '</th>').join('') + '</tr></thead>';
    const rows = outputsNow.map(source => '<tr><th scope="row">' + esc(source.id) + '</th>' + destinations.map(destination => {
      const route = activeRoutes.get(source.id + '>' + destination.id);
      const types = compatible(source.id, destination.id);
      if (!types.length && !route) return '<td><span class="matrix-na" aria-label="Niet compatibel">—</span></td>';
      const type = route ? route.cable.type : types[0];
      return '<td><button type="button" class="matrix-cell ' + (route ? 'active' : '') + '" data-matrix-from="' + esc(source.id) + '" data-matrix-to="' + esc(destination.id) + '" aria-pressed="' + !!route + '" aria-label="' + esc(source.id + ' naar ' + destination.id + (route ? ', actief ' + type : ', toevoegen ' + type)) + '">' + (route ? '●' : '+') + '</button></td>';
    }).join('') + '</tr>').join('');
    target.innerHTML = '<div class="matrix-intro"><strong>PATCH MATRIX</strong><small>Rijen = bronnen · kolommen = bestemmingen · + maakt een verbinding, ● verwijdert die.</small></div><div class="matrix-table-wrap"><table><caption>Alleen DSP-ondersteunde aansluitingen zijn beschikbaar.</caption>' + header + '<tbody>' + rows + '</tbody></table></div>';
  }
  function removeCable(index) {
    const live = active(); if (!live || !live.cables[index]) return;
    const candidate = JSON.parse(JSON.stringify(live));
    const removed = candidate.cables.splice(index, 1)[0];
    const oldErrors = new Set(Mo.validate(live));
    const newErrors = Mo.validate(candidate).filter(e => !oldErrors.has(e));
    if (newErrors.length) { status = 'Verwijderen kon niet worden gevalideerd: ' + newErrors.join(' · '); render(); return; }
    window.M55APP.S.patch = candidate; window.M55APP.commit();
    pending = null; status = 'Kabel verwijderd: ' + removed.from + ' → ' + removed.to; render();
  }
  function selectCable(index) {
    const live = active(); if (!live || !live.cables[index]) return;
    pending = null;
    const c = live.cables[index];
    status = 'Geselecteerde kabel: ' + c.from + ' → ' + c.to + ' · ' + c.type + ' · hoeveelheid ' + Math.round(c.amount * 100) + '%. Gebruik − / + om de hoeveelheid aan te passen.';
    render();
    const item = panel.querySelector('[data-cable-index="' + index + '"]');
    if (item) item.setAttribute('aria-current', 'true');
  }
  function adjustCable(index, delta) {
    const live = active(); if (!live || !live.cables[index] || !Number.isFinite(delta)) return;
    const candidate = JSON.parse(JSON.stringify(live));
    const cable = candidate.cables[index];
    cable.amount = Math.max(-1, Math.min(1, Math.round((cable.amount + delta) * 100) / 100));
    const errors = Mo.validate(candidate);
    if (errors.length) { status = 'Hoeveelheid geweigerd: ' + errors.join(' · '); render(); return; }
    window.M55APP.S.patch = candidate; window.M55APP.commit();
    pending = null;
    status = 'Kabelhoeveelheid aangepast: ' + cable.from + ' → ' + cable.to + ' · ' + Math.round(cable.amount * 100) + '%.';
    render();
  }
  function renderStatus() { $('#cabinet-status', panel).textContent = status; }
  function render() {
    const patch = active(); if (!patch) return;
    const outputsNow = outputs.filter(p => !p.id.startsWith('S960.') || window.M55APP.S.seqKind === '960');
    renderStatus();
    const activeModules = new Set(Mo.activeModules(patch, { ...window.M55APP.S.ctl, seqKind: window.M55APP.S.seqKind }));
    const physical = window.M55_SYSTEM55_1974_LAYOUT || [];
    const mappedIds = new Set(physical.map(m => m.engineId).filter(Boolean));
    const grid = physical.map(m => {
      const id = m.engineId;
      const outs = id ? outputsNow.filter(p => p.module === id) : [];
      const ins = id ? inputs.filter(p => p.module === id) : [];
      const cls = m.blank ? 'cabinet-blank' : id ? 'cabinet-mapped' : 'cabinet-unmapped';
      const note = m.engineNote ? '<small class="cabinet-engine-note">'+esc(m.engineNote)+'</small>' : '';
      const engine = id ? '<em class="cabinet-engine">DSP · '+esc(id)+'</em>' : '<em class="cabinet-no-engine">INFO ONLY · NO DSP ROUTE</em>';
      const edit = id && activeModules.has(id) && Mo.pagesFor(patch, id).length ? '<button type="button" class="cabinet-edit-module" data-edit-module="'+esc(id)+'">EDIT MODULE</button>' : '';
      return '<article class="cabinet-module '+cls+'" style="--col:'+m.col+';--row:'+m.row+';--span:'+(m.span||1)+'"><h3><span>'+esc(m.slot)+'</span> '+esc(m.model)+'</h3><small>'+esc(m.name)+'</small>'+engine+note+'<div class="cabinet-ports">'+
        '<div class="cabinet-port-group">'+outs.map(p => '<button class="cabinet-jack out '+(pending === p.id ? 'selected' : '')+'" data-jack="'+esc(p.id)+'" data-direction="out" title="Uitgang '+esc(p.id)+'">'+esc(p.port)+' <i>OUT</i></button>').join('')+'</div>'+
        '<div class="cabinet-port-group">'+ins.map(p => '<button class="cabinet-jack in" data-jack="'+esc(p.id)+'" data-direction="in" title="Ingang '+esc(p.id)+'">'+esc(p.port)+' <i>IN</i></button>').join('')+'</div></div>' + ((!outs.length && !ins.length) ? '<small class="cabinet-no-ports">'+(m.blank ? 'LEEG' : id ? 'Geen actieve poorten' : 'Nog niet in DSP gemodelleerd')+'</small>' : '') + edit + '</article>';
    }).join('');
    body.innerHTML = grid;
    const softwareIds = Object.keys(Mo.MODULES).filter(id => !mappedIds.has(id) && ['KBD','SEQ','ARP','MIX','FX','OUT'].includes(id));
    const software = softwareIds.map(id => {
      const m = Mo.MODULES[id], outs = outputsNow.filter(p => p.module === id), ins = inputs.filter(p => p.module === id);
      const edit = activeModules.has(id) && Mo.pagesFor(patch, id).length ? '<button type="button" class="cabinet-edit-module" data-edit-module="'+esc(id)+'">EDIT MODULE</button>' : '';
      return '<article class="cabinet-software-module"><h4>'+esc(id)+' · '+esc(m.type)+'</h4><small>'+esc(m.name)+'</small><em>SOFTWARE / FM-1</em><div class="cabinet-ports">'+
        '<div class="cabinet-port-group">'+outs.map(p => '<button class="cabinet-jack out '+(pending === p.id ? 'selected' : '')+'" data-jack="'+esc(p.id)+'" data-direction="out">'+esc(p.port)+' <i>OUT</i></button>').join('')+'</div>'+
        '<div class="cabinet-port-group">'+ins.map(p => '<button class="cabinet-jack in" data-jack="'+esc(p.id)+'" data-direction="in">'+esc(p.port)+' <i>IN</i></button>').join('')+'</div></div>'+edit+'</article>';
    }).join('');
    let softwarePanel = $('#cabinet-software', panel);
    if (!softwarePanel) {
      softwarePanel = document.createElement('section');
      softwarePanel.id = 'cabinet-software'; softwarePanel.className = 'cabinet-software';
      panel.querySelector('.cabinet-scroll').appendChild(softwarePanel);
    }
    softwarePanel.innerHTML = '<h3>SOFTWARE / FM-1 EXTENSIONS · NOT PART OF THE 1974 CABINET INVENTORY</h3><div class="cabinet-software-grid">'+software+'</div>';
    renderMatrix(patch, outputsNow);
    const matrixView = view === 'matrix';
    body.hidden = matrixView; svg.hidden = matrixView; softwarePanel.hidden = matrixView; $('#cabinet-matrix', panel).hidden = !matrixView;
    const viewButton = $('#cabinet-view', panel); viewButton.textContent = matrixView ? 'CABINET VIEW' : 'MATRIX VIEW'; viewButton.setAttribute('aria-pressed', String(matrixView));
    const existing = patch.cables.map((c, i) => '<li data-cable-index="'+i+'"><span class="wire-chip" style="--wire:'+cableColor(c.type)+'"></span><span>'+esc(c.from)+' → '+esc(c.to)+' <small>'+esc(c.type)+' · '+Math.round(c.amount*100)+'%</small></span><button type="button" data-select-cable="'+i+'" aria-label="Inspecteer kabel '+esc(c.from)+' naar '+esc(c.to)+'">INFO</button><button type="button" data-adjust-cable="'+i+'" data-delta="-0.05" aria-label="Verlaag kabelhoeveelheid">−</button><button type="button" data-adjust-cable="'+i+'" data-delta="0.05" aria-label="Verhoog kabelhoeveelheid">+</button><button type="button" data-remove="'+i+'" aria-label="Verwijder kabel '+esc(c.from)+' naar '+esc(c.to)+'">×</button></li>').join('');
    let list = $('#cabinet-cables', panel);
    if (!list) { list = document.createElement('aside'); list.id='cabinet-cables'; list.className='cabinet-cables'; panel.querySelector('.cabinet-scroll').appendChild(list); }
    list.innerHTML = '<h3>PATCHKABELS · '+patch.cables.length+'</h3><ul>'+(existing || '<li class="empty">Nog geen patchkabels.</li>')+'</ul>';
    drawWires();
    const cancel = $('#cabinet-cancel', panel); cancel.disabled = !pending;
  }
  function drawWires() {
    if (!svg || panel.hidden) return;
    const rect = svg.getBoundingClientRect();
    svg.setAttribute('viewBox', '0 0 '+rect.width+' '+rect.height);
    svg.innerHTML = '';
    const patch = active(); if (!patch) return;
    patch.cables.forEach(c => {
      const a = [...panel.querySelectorAll('[data-jack]')].find(e => e.dataset.jack === c.from);
      const b = [...panel.querySelectorAll('[data-jack]')].find(e => e.dataset.jack === c.to);
      if (!a || !b) return;
      const ar = a.getBoundingClientRect(), br = b.getBoundingClientRect();
      const x1 = ar.left + ar.width/2 - rect.left, y1 = ar.top + ar.height/2 - rect.top;
      const x2 = br.left + br.width/2 - rect.left, y2 = br.top + br.height/2 - rect.top;
      const mid = (x1+x2)/2;
      const path = document.createElementNS('http://www.w3.org/2000/svg','path');
      path.setAttribute('d','M '+x1+' '+y1+' C '+mid+' '+y1+', '+mid+' '+y2+', '+x2+' '+y2);
      path.setAttribute('stroke',cableColor(c.type)); path.setAttribute('stroke-width','3'); path.setAttribute('fill','none'); path.setAttribute('opacity','.78');
      svg.appendChild(path);
    });
  }
  build();
  window.M55CABINET = { render, addCable, removeCable, compatible };
})();
