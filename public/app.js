const $ = s => document.querySelector(s), SUBJ = 5, TOT = 60;
let S = [], M = {}, view = 'dash', subj = 0, marks = [];

const api = async (u, b) => {
  const r = await fetch(u, b ? { method: 'POST', body: JSON.stringify(b) } : undefined);
  const j = await r.json();
  if (!r.ok) throw j.error || 'Something went wrong.';
  return j;
};
const toast = (m, err) => { const t = $('#toast'); t.textContent = m; t.className = 'show' + (err ? ' err' : ''); clearTimeout(t.t); t.t = setTimeout(() => t.className = '', 2600); };
const cls = p => p >= 75 ? 'safe' : p >= 65 ? 'warning' : 'danger';
const bar = p => `<div class="bar"><i class="${cls(p)}" data-w="${p}"></i></div>`;
const empty = `<div class="card empty"><h2>No students yet</h2><p>Add your first student to see attendance insights.</p><button class="cta" onclick="openModal()">+ Add student</button></div>`;

async function load() { [S, M] = await Promise.all([api('/api/students'), api('/api/summary')]); render(); }

function render() {
  const el = $('#' + view);
  const r = { dash, students, mark, advisor, rank }[view]();
  el.innerHTML = r;
  requestAnimationFrame(() => requestAnimationFrame(() => {
    el.querySelectorAll('[data-w]').forEach(e => e.style.width = e.dataset.w + '%');
    el.querySelectorAll('[data-n]').forEach(e => {
      const to = +e.dataset.n, d = e.dataset.d | 0, t0 = performance.now();
      (function tick(t) { const k = Math.min((t - t0) / 1000, 1), v = to * (1 - Math.pow(1 - k, 3)); e.textContent = v.toFixed(d) + (e.dataset.s || ''); if (k < 1) requestAnimationFrame(tick); })(t0);
    });
  }));
}

const stat = (l, n, d, s, sm) => `<div class="card stat"><span>${l}</span><b data-n="${n}" data-d="${d}" data-s="${s}">0</b><small>${sm || '&nbsp;'}</small></div>`;

function dash() {
  if (!S.length) return empty;
  return `<h2>Class overview</h2><p class="sub">Live numbers calculated by the C backend.</p>
  <div class="stats">${stat('Students', M.count, 0, '')}${stat('Class average', M.avg, 1, '%')}${stat('Highest overall', M.top.p, 1, '%', M.top.name)}${stat('Lowest overall', M.low.p, 1, '%', M.low.name)}${stat('Below 75%', M.danger, 0, '', 'need attention')}</div>
  <div class="card"><h3>Subject averages</h3>${M.subAvg.map((a, i) => `<div class="line"><span>Subject ${i + 1}</span>${bar(a)}<em>${a.toFixed(1)}%</em></div>`).join('')}</div>`;
}

function students() {
  if (!S.length) return empty;
  return `<h2>All students</h2><p class="sub">Overall attendance with a subject-wise breakdown.</p><div class="list">${S.map((s, i) => `
  <div class="card st" style="animation-delay:${i * 60}ms">
    <div class="st-top"><h3>${s.name}</h3><span class="badge ${s.status}">${s.status}</span><span class="pct">${s.overall.toFixed(2)}%</span><small>${s.total}/${TOT * SUBJ}</small><button class="del" onclick="del(${i},'${s.name}')">Remove</button></div>
    ${bar(s.overall)}
    <div class="chips">${s.subjects.map((x, j) => `<div class="chip"><b>${x.p.toFixed(1)}%</b>${bar(x.p)}<span>Sub ${j + 1}</span></div>`).join('')}</div>
  </div>`).join('')}</div>`;
}

function mark() {
  if (!S.length) return empty;
  if (marks.length !== S.length) marks = S.map(() => 1);
  return `<h2>Mark today's attendance</h2><p class="sub">Pick a subject, then set each student to present or absent.</p>
  <div class="pills">${[...Array(SUBJ)].map((_, i) => `<button class="${i === subj ? 'on' : ''}" onclick="subj=${i};render()">Subject ${i + 1}</button>`).join('')}</div>
  ${S.map((s, i) => `<div class="card mk"><div><b>${s.name}</b><br><small style="color:var(--mu)">${s.subjects[subj].a}/${TOT} attended</small></div>
  <button class="sw ${marks[i] ? 'p' : ''}" onclick="marks[${i}]^=1;render()"><span>${marks[i] ? 'Present' : 'Absent'}</span></button></div>`).join('')}
  <div class="row"><button class="cta" onclick="submitMarks()">Save attendance for Subject ${subj + 1}</button></div>`;
}

function advisor() {
  if (!S.length) return empty;
  return `<h2>Smart advisor</h2><p class="sub">How many classes each student can skip, or must attend, to stay at 75% in every subject.</p><div class="list">${S.map((s, i) => `
  <div class="card st" style="animation-delay:${i * 60}ms"><div class="st-top"><h3>${s.name}</h3><span class="badge ${s.status}">${s.overall.toFixed(2)}% overall</span></div>
  ${s.subjects.map((x, j) => `<div class="adv"><b>Subject ${j + 1}</b><span>${x.p.toFixed(1)}%</span>
  <span>${x.k === 'safe' ? `<span class="badge SAFE">SAFE</span> Can skip up to ${x.n} more class${x.n == 1 ? '' : 'es'}.` : `<span class="badge DANGER">LOW</span> Needs ${x.n} more class${x.n == 1 ? '' : 'es'} to reach 75%.`}</span></div>`).join('')}</div>`).join('')}</div>`;
}

function rank() {
  if (!S.length) return empty;
  const m = ['🥇', '🥈', '🥉'];
  return `<h2>Ranking</h2><p class="sub">Sorted by overall attendance.</p>${[...S].sort((a, b) => b.overall - a.overall).map((s, i) => `
  <div class="card rk" style="animation-delay:${i * 70}ms"><span class="n">${m[i] || i + 1}</span><b>${s.name}</b>${bar(s.overall)}<b>${s.overall.toFixed(1)}%</b></div>`).join('')}`;
}

async function submitMarks() {
  try { await api('/api/mark', { subject: subj + 1, present: marks }); marks = []; toast(`Subject ${subj + 1} attendance saved`); await load(); } catch (e) { toast(e, 1); }
}
async function del(i, n) {
  if (!confirm(`Remove ${n}?`)) return;
  try { await api('/api/delete', { index: i }); marks = []; toast(`${n} removed`); await load(); } catch (e) { toast(e, 1); }
}

const openModal = () => { $('#modal').classList.add('open'); $('#fname').focus(); };
const closeModal = () => $('#modal').classList.remove('open');
$('#fsubs').innerHTML = [...Array(SUBJ)].map((_, i) => `<label>Subject ${i + 1}<input type="number" min="0" max="${TOT}" value="0"></label>`).join('');
$('#addBtn').onclick = openModal; $('#cancel').onclick = closeModal;
$('#modal').onclick = e => e.target.id === 'modal' && closeModal();
document.onkeydown = e => e.key === 'Escape' && closeModal();
$('#save').onclick = async () => {
  const attended = [...document.querySelectorAll('#fsubs input')].map(i => +i.value);
  try { await api('/api/students', { name: $('#fname').value.trim(), attended }); closeModal(); $('#fname').value = ''; marks = []; toast('Student added'); await load(); } catch (e) { toast(e, 1); }
};
$('#nav').onclick = e => {
  const v = e.target.dataset.v; if (!v) return;
  document.querySelectorAll('nav button').forEach(b => b.classList.toggle('on', b === e.target));
  document.querySelectorAll('main section').forEach(s => s.hidden = s.id !== v);
  view = v; render();
};
load().catch(() => toast('Cannot reach the C server. Is it running?', 1));
