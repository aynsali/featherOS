"use strict";
/* Home, Monitor, Approvals, Apps, Study mode, Activity, Settings and More. Loaded last. */

const held = () => S.held || [];
const appList = () => S.apps_list || [];
const bytesOf = data => Uint8Array.from(atob(data), c => c.charCodeAt(0));
function saveFile(name, data, type) {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([bytesOf(data)], {type:type || "application/octet-stream"}));
  a.download = name;
  document.body.appendChild(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 10000);
}
const clockShort = at => new Date(at * 1000).toLocaleTimeString("en-GB", {hour:"2-digit", minute:"2-digit"});
const nowDoing = () => S.game_running ? "Playing " + esc(S.game_running) : !S.online ? "Not logged in" : S.on_break ? "On a break" : "In use: " + esc(!S.app || S.app === "Desktop" ? "home screen" : S.app);
const laptopOn = () => S.online || !!S.game_running;
const waitingCount = () => S.requests.filter(r => r.status === "waiting").length + S.quests.filter(q => q.status === "waiting").length + allWaiting().length + held().length + ((S.yawmi || {}).review || []).length + (S.claims || []).length + studiedWaiting().length + (updateWaits() ? 1 : 0);

/* ---------- the laptop's app icons ---------- */
// Feather's apps use the laptop's own drawings; an antiX app uses its launcher's picture, fetched once.
let SYSTEM_ICONS = null;
function systemIcon(id) {
  if (SYSTEM_ICONS === null && S) { SYSTEM_ICONS = {}; api("app_icons").then(d => { SYSTEM_ICONS = d || {}; if (Object.keys(SYSTEM_ICONS).length) draw(true); }).catch(() => { SYSTEM_ICONS = null; }); }
  return (SYSTEM_ICONS || {})[id];
}
const markSrc = id => !APP_MARKS[id] && systemIcon(id) ? systemIcon(id) : "data:image/svg+xml," + encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><circle cx="50" cy="50" r="50" fill="#fff"/>' + (APP_MARKS[id] || APP_MARKS.program) + '</svg>');
const mark = (id, cls) => '<img class="mark' + (cls ? " " + cls : "") + '" alt="" src="' + markSrc(id) + '">';
const idOfName = name => (appList().find(a => a.name === name) || {}).id;
const markFor = (name, cls) => name === "Desktop" || name === "Home screen" ? mark("home", cls) : mark(idOfName(name) || "program", cls);

/* ---------- screenshots: only ever taken by the button here ---------- */
const SHOTS = {};          // id -> picture, once fetched
let picked = "", taking = false;
const shotsNewest = () => (S.screens || []).slice().reverse();
function loadShot(id) {
  if (!id || SHOTS[id] !== undefined) return;
  SHOTS[id] = "";
  api("screen_view", {id}).then(d => { SHOTS[id] = "data:image/jpeg;base64," + d.data; draw(true); }).catch(() => { delete SHOTS[id]; });
}
async function takeShot() {
  if (taking) return;
  taking = true;
  draw(true);
  try {
    S = await api("screenshot").then(made => api("overview").then(o => { picked = made.id; return o; }));
    toast("Screenshot taken");
  } catch (e) { toast(e.message); }
  taking = false;
  draw(true);
}
function zoom(src) {
  const el = document.createElement("div");
  el.className = "zoom";
  el.innerHTML = '<img alt="The screen" src="' + src + '">';
  el.onclick = () => el.remove();
  document.body.appendChild(el);
}
const noShot = text => '<div class="shot-empty">' + icon("screen") + '<span>' + text + '</span></div>';

PAGES.monitor = {title:"Monitor", sig:() => JSON.stringify([S.screens, S.launches.length, taking, picked]), html() {
  const list = shotsNewest(), shot = list.find(x => x.id === picked) || list[0];
  if (shot) loadShot(shot.id);
  list.slice(0, 8).forEach(x => loadShot(x.id));
  const on = laptopOn();
  return '<div class="take"><div class="grow"><b><span class="dot ' + (on ? "on" : "") + '" style="display:inline-block;margin-right:9px"></span>' + nowDoing() + '</b>' +
      (on ? "A picture is taken only when you press. The computer shows your child a short notice, never the picture." : "The laptop is off, asleep or no one is logged in, so there is nothing to picture.") + '</div>' +
      '<button type="button" class="btn main big-btn" data-take' + (taking || !on ? " disabled" : "") + '>' + icon("camera") + (taking ? "Taking…" : "Take screenshot") + '</button></div>' +
    '<div class="viewer">' + (shot ? (SHOTS[shot.id] ? '<img alt="Screenshot of the computer" src="' + SHOTS[shot.id] + '" data-zoom>' : noShot("Loading the picture…")) +
        '<div class="meta"><span class="grow">' + when(shot.at) + '<small>' + (shot.keep ? "Kept until you delete it" : "Deleted by itself after 7 days") + ' · ' + size(shot.size) + '</small></span>' +
        '<button type="button" class="pillbtn' + (shot.keep ? " main" : "") + '" data-keep="' + shot.id + '" data-on="' + (shot.keep ? "" : "1") + '">' + (shot.keep ? "Kept" : "Keep") + '</button>' +
        '<button type="button" class="pillbtn" data-savepic="' + shot.id + '">Save a copy</button><button type="button" class="pillbtn" data-droppic="' + shot.id + '">Delete</button></div>'
      : noShot("No screenshot yet.")) + '</div>' +
    (list.length > 1 ? head("Earlier") + '<div class="gallery">' + list.map(x => '<button type="button" data-pick="' + x.id + '" class="' + (shot && x.id === shot.id ? "on" : "") + '">' +
      (SHOTS[x.id] ? '<img class="shot-thumb" alt="" src="' + SHOTS[x.id] + '">' : noShot("")) + '<span>' + clockShort(x.at) + '<small>' + dayName(new Date(x.at * 1000).toLocaleDateString("en-CA")) + (x.keep ? " · kept" : "") + '</small></span></button>').join("") + '</div>' : "") +
    head("Opened today") + (S.launches.length ? group(S.launches.slice(0, 8).map(l => '<div class="cell">' + markFor(l.app) + '<span class="grow">' + esc(l.app) + '</span><span class="value">' + when(l.at).split(", ").pop() + '</span></div>').join("") +
      (S.launches.length > 8 ? cell({title:"See all " + S.launches.length, attr:"data-opened", cls:"tint"}) : "")) : empty("Nothing yet."));
}, wire(el) {
  on(el, "[data-take]", takeShot);
  on(el, "[data-zoom]", i => zoom(i.src));
  on(el, "[data-pick]", b => { picked = b.dataset.pick; loadShot(picked); draw(true); scrollTo(0, 0); });
  on(el, "[data-keep]", b => act("screen_keep", {id:b.dataset.keep, on:!!b.dataset.on}, b.dataset.on ? "Kept" : "No longer kept"));
  on(el, "[data-savepic]", b => { const src = SHOTS[b.dataset.savepic]; if (src) saveFile("feather-screen-" + b.dataset.savepic.split("-")[0] + ".jpg", src.split(",")[1], "image/jpeg"); });
  on(el, "[data-droppic]", b => sure("The picture is removed for good.", "Delete screenshot", () => { delete SHOTS[b.dataset.droppic]; picked = ""; act("screen_delete", {id:b.dataset.droppic}, "Deleted"); }));
  on(el, "[data-opened]", openedSheet);
}};

/* ---------- Home ---------- */
const DIAL = 2 * Math.PI * 70;
const short = s => { const m = Math.max(0, Math.round(s / 60)), h = Math.floor(m / 60); return h ? h + "h" + (m % 60 ? " " + (m % 60) + "m" : "") : m + " min"; };
function dial(left, limit) {
  const part = limit > 0 ? Math.max(0, Math.min(1, left / limit)) : 0;
  return '<div class="dial"><svg viewBox="0 0 160 160" aria-hidden="true"><circle cx="80" cy="80" r="70"/><circle class="go" cx="80" cy="80" r="70" stroke-dasharray="' + DIAL.toFixed(1) + '" stroke-dashoffset="' + (DIAL * (1 - part)).toFixed(1) + '"' + (part ? "" : ' style="opacity:0"') + '/></svg>' +
    '<div><b>' + short(left) + '</b><span>left of ' + short(limit) + '</span></div></div>';
}
// what kind of line the sign-in record holds
function signKind(r) {
  if (/^Wrong parent password|wrong parent passwords/i.test(r.text)) return {icon:"block", colour:"#ff3b30", word:"Wrong password"};
  if (/^Tried to open the parent dashboard/.test(r.text)) return {icon:"block", colour:"#ff9500", word:"Refused"};
  if (/^Signed in/.test(r.text)) return {icon:"user", colour:"", word:"Sign-in"};
  return {icon:"pencil", colour:"#22b8a6", word:"Change"};
}
function laptopBanner() {
  const rows = S.laptop_alerts || [];
  if (!rows.length) return "";
  const kinds = rows.map(r => signKind(r).word);
  const title = kinds.some(k => k === "Sign-in" || k === "Change") ? "Parent password used on the laptop" : kinds.includes("Wrong password") ? "Wrong parent password tried on the laptop" : "Someone tried to open this dashboard on the laptop";
  return '<div class="banner"><div class="ctitle">' + tile("shield", "") + '<span class="grow">' + title + '</span></div>' +
    rows.slice(0, 4).map(r => '<p>' + esc(r.text) + '<small>' + when(r.at) + ' · ' + esc(r.device) + '</small></p>').join("") + (rows.length > 4 ? '<p><small>and ' + (rows.length - 4) + ' more</small></p>' : "") +
    '<div class="row"><button type="button" class="btn main" data-ack>I have seen this</button><button type="button" class="btn" data-parentlog>See every sign-in</button></div></div>';
}
function warnings() {
  return (S.net_service === false ? group(cell({icon:"stop", colour:"#ff9500", title:"Network service is off", sub:"Your child's computer can't list or join Wi-Fi until ConnMan or NetworkManager is running."})) : "") +
    (S.content && S.content.missing.length ? group(cell({icon:"stop", colour:"#ff9500", title:"Lesson disk not connected", sub:"Set up for " + esc(S.content.missing.join(", ")) + ". Uploads wait until it is back."})) : "") +
    (S.monitor && S.monitor.unseen ? group(cell({icon:"globe", colour:"#ff3b30", title:S.monitor.unseen + (S.monitor.unseen === 1 ? " network alert" : " network alerts"), sub:esc(S.monitor.last), attr:'data-go="network"', chev:true})) : "");
}
function studyWords() {
  const st = S.study || {};
  if (st.on) return "On now" + (st.ends ? " until " + st.ends : "");
  if (st.starts) return "Starts in " + st.starts + " seconds";
  const n = (st.plan || []).length;
  return n ? "Off. " + n + (n === 1 ? " time" : " times") + " planned" : "Off";
}
PAGES.now = {title:"Home", sig:() => JSON.stringify([S.laptop_alerts, S.held, S.screens, S.study, taking, (S.salah || {}).news, (S.salah || {}).today]), html() {
  const used = Object.entries(S.apps).sort((a, b) => b[1] - a[1]).slice(0, 5), top = used.length ? used[0][1] : 1;
  const waiting = waitingRows(), files = held().length, last = shotsNewest()[0];
  if (last) loadShot(last.id);
  const st = S.study || {};
  return laptopBanner() + prayerBanner() +
    '<section class="hero">' + dial(Math.max(0, S.limit - S.used), S.limit) + '<div><h2>' + nowDoing() + '</h2>' +
      '<div class="state"><span class="dot ' + (S.lock ? "bad" : laptopOn() ? "on" : "") + '"></span>' + (S.lock ? lockWords[S.lock] : hm(S.used) + " of screen time used today" + (S.day_max > S.limit ? ", up to " + hm(S.day_max) + " with passes" : "") + ((S.maxima || {}).screen_week_left >= 0 ? " · " + hm(S.maxima.screen_week_left) + " left this week" : "")) + '</div>' +
      '<div class="row">' + (S.lock === "parent" ? '<button type="button" class="btn main" data-unlock>' + icon("unlock") + 'Unlock</button>' : '<button type="button" class="btn main" data-lock>' + icon("lock") + 'Lock now</button>') +
        '<button type="button" class="btn" data-msg>' + icon("send") + 'Message</button><button type="button" class="btn" data-take' + (taking || !laptopOn() ? " disabled" : "") + '>' + icon("camera") + 'Screenshot</button></div>' +
      '<div class="quick">Screen time<button type="button" class="pillbtn" data-adj="screen:-15">−15</button><button type="button" class="pillbtn" data-adj="screen:15">+15</button><button type="button" class="pillbtn" data-adj="screen:30">+30</button><button type="button" class="pillbtn" data-adjx="screen" aria-label="Another amount of screen time">' + icon("pen") + '</button></div>' +
    '</div></section>' +
    warnings() +
    (waiting || files ? head("Waiting for you", '<button type="button" class="pillbtn" data-go="approvals">See all</button>') +
      group((files ? cell({icon:"file", colour:"#ffb547", title:files + (files === 1 ? " file to check" : " files to check"), sub:esc(held().slice(0, 3).map(h => h.name).join(", ")), attr:'data-go="approvals"', chev:true}) : "") + waiting) : "") +
    '<div class="tiles">' +
      '<div class="card"><div class="ctitle">' + tile("study", "#4f7cff") + '<span class="grow">Study mode</span></div><div class="big">' + (st.on ? "On" : st.starts ? "Soon" : "Off") + '</div><div class="muted">' + studyWords() + '</div>' +
        '<div class="row"><button type="button" class="btn' + (st.on || st.starts ? "" : " main") + '" data-study="' + (st.on || st.starts ? "" : "1") + '">' + (st.on || st.starts ? "Stop" : "Start now") + '</button><button type="button" class="btn" data-go="studymode">Plan</button></div></div>' +
      '<div class="card"><div class="ctitle">' + tile("screen", "#22b8a6") + '<span class="grow">Last screenshot</span>' + (last ? '<span class="when">' + clockShort(last.at) + '</span>' : "") + '</div>' +
        (last && SHOTS[last.id] ? '<img class="shot-thumb" alt="Last screenshot" src="' + SHOTS[last.id] + '" data-go="monitor">' : noShot(last ? "Loading…" : "None yet. You take one with the button above.")) + '<div class="row"><button type="button" class="btn" data-go="monitor">Open Monitor</button></div></div>' +
      '<div class="card"><div class="ctitle">' + tile("apps", "#af52de") + '<span class="grow">Apps today</span></div>' + (used.length ? '<div class="usage">' + used.map(a => '<div><span class="name">' + markFor(a[0], "small") + esc(a[0] === "Desktop" ? "Home screen" : a[0]) + '</span><span>' + hm(a[1]) + '</span><div class="meter thin"><i style="width:' + Math.max(3, a[1] / top * 100) + '%"></i></div></div>').join("") + '</div>' : '<div class="muted">Nothing yet.</div>') +
        '<div class="row"><button type="button" class="btn" data-go="apps">Choose apps</button></div></div>' +
      gameCard() + coinCard() + streakCard() +
    '</div>';
}, wire(el) {
  wireAdjust(el);
  wirePrayerRows(el);
  on(el, "[data-go]", b => open_(b.dataset.go));
  on(el, "[data-unlock]", () => act("lock", {on:false, note:""}, "Unlocked"));
  on(el, "[data-lock]", () => textSheet("Lock now", "Lock", "Note shown on the lock screen (optional)", 200, note => act("lock", {on:true, note}, "Locked")));
  on(el, "[data-msg]", () => textSheet("Message", "Send", "Dinner in ten minutes", 300, text => act("message", {text}, "Sent")));
  on(el, "[data-take]", () => { picked = ""; open_("monitor"); takeShot(); });
  on(el, "[data-study]", b => act("study", {on:!!b.dataset.study}, b.dataset.study ? "Study mode is starting" : "Study mode stopped"));
  on(el, "[data-ack]", () => act("audit_ack", {}, "Put away"));
  on(el, "[data-parentlog]", () => { ACT.part = "parents"; open_("activity"); });
}};

/* ---------- Approvals ---------- */
const TYPES = [".pdf", ".docx", ".pptx", ".xlsx", ".odt", ".txt", ".epub", ".png", ".jpg", ".mp3", ".mp4", ".zip"];
function seeHeld(id) {
  api("file_preview", {id}).then(f => {
    const picture = f.kind.startsWith("image/"), text = f.kind === "text/plain";
    const body = picture ? '<img class="preview" alt="" src="data:' + f.kind + ';base64,' + f.data + '">' : text ? '<pre class="preview">' + esc(new TextDecoder().decode(bytesOf(f.data))) + '</pre>'
      : empty("This kind of file is not shown here. Save a copy to look at it.");
    openSheet({draw:() => ({title:esc(f.name), right:'<button class="barbtn strong" data-save-file>Save a copy</button>', body}), wire:el => on(el, "[data-save-file]", () => saveFile(f.name, f.data))});
  }).catch(e => toast(e.message));
}
const THUMBS = {};
const isPhoto = h => /\.(jpe?g|png|gif|webp)$/i.test(h.name) && h.size <= 8 << 20;
function loadThumb(h) {
  if (THUMBS[h.id] !== undefined || !isPhoto(h)) return;
  THUMBS[h.id] = "";
  api("file_preview", {id:h.id}).then(f => { if (f.kind.startsWith("image/")) { THUMBS[h.id] = "data:" + f.kind + ";base64," + f.data; draw(true); } }).catch(() => {});
}
PAGES.approvals = {title:"Approvals", sig:() => JSON.stringify([S.held, S.audio, S.file_types, S.learn, S.update]), html() {
  const files = held(), waiting = waitingRows(), types = S.file_types || [], audio = S.audio || [];
  files.slice(0, 24).forEach(loadThumb);
  return (files.length || waiting ? "" : group(cell({icon:"check", colour:"#34c759", title:"Nothing is waiting", sub:"Downloads, coin requests and finished chores show up here."}))) +
    (files.length ? head("Files to check", files.length > 1 ? '<button type="button" class="pillbtn main" data-allowall>Allow all ' + files.length + '</button>' : "") +
      '<div class="filecards">' + files.map(h => '<div class="card">' + (THUMBS[h.id] ? '<img class="thumb" alt="" src="' + THUMBS[h.id] + '" data-fsee="' + h.id + '">' : '<button type="button" class="thumb" data-fsee="' + h.id + '" aria-label="Look at ' + esc(h.name) + '">' + icon(isPhoto(h) ? "pic" : "file") + '</button>') +
        '<b style="overflow-wrap:anywhere">' + esc(h.name) + '</b><div class="muted">' + esc(h.from) + ' · ' + size(h.size) + ' · ' + when(h.at) + '</div>' +
        '<div class="row"><button type="button" class="btn main" data-fallow="' + h.id + '">Allow</button><button type="button" class="btn" data-fsee="' + h.id + '">Look</button><button type="button" class="btn" data-fdel="' + h.id + '">Delete</button></div></div>').join("") + '</div>' : "") +
    '<div class="split"><div>' + (waiting ? head("From your child") + group(waiting) : "") +
      head("Audio your child can play") + (audio.length ? group(audio.map(a => cell({icon:"audio", title:esc(a.name), sub:a.from === "parent" ? "Put there by a parent" : "A download you allowed", right:'<button type="button" class="pillbtn" data-adel="' + esc(a.path) + '">Remove</button>'})).join("")) : empty("No audio is allowed yet.")) + '</div><div>' +
    head("Open without asking") + '<div class="group pad"><div class="choice">' + TYPES.map(t => '<button type="button" data-type="' + t + '" class="' + (types.includes(t) ? "on" : "") + '" aria-pressed="' + types.includes(t) + '">' + (types.includes(t) ? "✓ " : "") + t + '</button>').join("") + '</div></div>' +
    foot("A kind you pick here opens without your check, whatever is inside it. Programs and scripts are always checked.") + '</div></div>';
}, wire(el) {
  on(el, "[data-fallow]", b => act("file_allow", {id:b.dataset.fallow}, "Allowed"));
  on(el, "[data-fsee]", b => seeHeld(b.dataset.fsee));
  on(el, "[data-fdel]", b => sure("The file is removed from the computer.", "Delete file", () => act("file_delete", {id:b.dataset.fdel}, "Deleted")));
  on(el, "[data-allowall]", () => sure("Every waiting file opens for your child, without you looking at it first.", "Allow all", () => act("file_allow_all", {}, "Allowed")));
  on(el, "[data-type]", b => { const t = b.dataset.type, types = (S.file_types || []).filter(x => x !== t); if (types.length === (S.file_types || []).length) types.push(t); act("file_types", {types}, "Saved"); });
  on(el, "[data-adel]", b => sure("The audio app no longer plays it.", "Remove", () => act("audio_remove", {path:b.dataset.adel}, "Removed")));
}};

/* ---------- Apps and games ---------- */
const APPS_VIEW = {q:"", system:false};
function appRow(a) {
  const tag = a.game ? (S.games.find(g => g.id === a.id) || {}).tag : null;
  return '<label class="cell">' + mark(a.id, a.on ? "" : "off") + '<span class="grow">' + esc(a.name) +
    '<small>' + (a.fixed ? "Always on" : !a.on ? "Hidden and blocked" : a.game ? (tag === "puzzle" || a.group === "feather" ? "Puzzle game" : tag === "action" ? "Action game" : "On, but not sorted: see Game types") : "Allowed") + '</small></span>' +
    '<input type="checkbox" class="switch" data-app="' + esc(a.id) + '"' + (a.on ? " checked" : "") + (a.fixed ? " disabled" : "") + ' aria-label="Allow ' + esc(a.name) + '"></label>';
}
function appsBody() {
  const q = APPS_VIEW.q.trim().toLowerCase(), list = appList().filter(a => !q || a.name.toLowerCase().includes(q));
  const part = (name, rows, right) => rows.length ? head(name + ' <span class="muted">' + rows.filter(a => a.on).length + " of " + rows.length + ' on</span>', right || "") + '<div class="group grid2">' + rows.map(appRow).join("") + '</div>' : "";
  const games = list.filter(a => a.game), system = list.filter(a => !a.game && a.group === "system"), show = APPS_VIEW.system || !!q;
  return part("Feather apps", list.filter(a => !a.game && a.group === "feather")) +
    part("Games", games, '<button type="button" class="pillbtn" data-games>Game types</button>') +
    part("Added apps", list.filter(a => !a.game && a.group === "added")) +
    (system.length ? (show ? part("System apps", system, q ? "" : '<button type="button" class="pillbtn" data-system>Hide</button>')
      : head("System apps") + group(cell({icon:"sliders", title:"Show " + system.length + " system apps", sub:"They came with the computer and are off unless you switch one on", attr:"data-system", chev:true}))) : "") +
    (list.length ? "" : empty("No app has that name."));
}
function wireApps(el) {
  on(el, "[data-app]", i => act("app_switch", {id:i.dataset.app, on:i.checked}, i.checked ? "Allowed" : "Blocked"), "change");
  on(el, "[data-system]", () => { APPS_VIEW.system = !APPS_VIEW.system; draw(true); });
  on(el, "[data-games]", gamesSheet);
}
PAGES.apps = {title:"Apps & games", sig:() => JSON.stringify([S.apps_list, S.games]), html() {
  return '<div class="group"><div class="cell">' + icon("search") + '<input type="search" id="appfind" autocapitalize="none" autocorrect="off" placeholder="Search apps" value="' + esc(APPS_VIEW.q) + '"></div></div>' +
    '<div id="applist">' + appsBody() + '</div>' +
    foot("A switched-off app is gone from the computer's menu and will not open, from the terminal either. Every blocked try is listed under Activity.");
}, wire(el) {
  wireApps(el);
  on(el, "#appfind", i => { APPS_VIEW.q = i.value; const list = el.querySelector("#applist"); list.innerHTML = appsBody(); wireApps(list); }, "input");
}};

/* ---------- Study mode ---------- */
const DAY = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"];
const dayList = days => days.length === 7 ? "Every day" : days.slice().sort((a, b) => a - b).map(d => DAY[d]).join(", ");
function planSheet(index) {
  const plan = (S.study.plan || []).map(p => ({days:p.days.slice(), from:p.from, to:p.to}));
  const row = index >= 0 ? plan[index] : {days:[0, 1, 2, 3, 4], from:"16:00", to:"18:00"};
  openSheet({
    draw:() => ({title:index >= 0 ? "Study time" : "New study time", left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Save</button>',
      body:label("Days") + '<div class="group pad"><div class="choice">' + DAY.map((d, i) => '<button type="button" data-day="' + i + '" class="' + (row.days.includes(i) ? "on" : "") + '" aria-pressed="' + row.days.includes(i) + '">' + d + '</button>').join("") + '</div></div>' +
        group('<label class="cell"><span class="grow">From</span><input type="time" id="pfrom" value="' + row.from + '"></label><label class="cell"><span class="grow">Until</span><input type="time" id="pto" value="' + row.to + '"></label>') +
        (index >= 0 ? group(cell({title:"Remove this time", attr:"data-gone", cls:"center red"})) : "")}),
    wire(el) {
      const keep = () => { row.from = el.querySelector("#pfrom").value || row.from; row.to = el.querySelector("#pto").value || row.to; };
      on(el, "[data-day]", b => { keep(); const d = +b.dataset.day, at = row.days.indexOf(d); if (at < 0) row.days.push(d); else row.days.splice(at, 1); drawSheet(true); });
      on(el, "[data-ok]", async () => { keep(); if (index < 0) plan.push(row); if (await act("study_plan", {plan}, "Saved")) closeSheet(); else if (index < 0) plan.pop(); });
      on(el, "[data-gone]", async () => { plan.splice(index, 1); if (await act("study_plan", {plan}, "Removed")) closeSheet(); });
    }
  });
}
PAGES.studymode = {title:"Study mode", sig:() => JSON.stringify([S.study, S.apps_list]), html() {
  const st = S.study || {}, running = st.on || st.starts, plan = st.plan || [];
  return '<div class="take"><div class="grow"><b>' + studyWords() + '</b>Only the study apps below open. Your child is warned a minute before and sees that it is on.</div>' +
      '<button type="button" class="btn big-btn' + (running ? "" : " main") + '" data-study="' + (running ? "" : "1") + '">' + icon(running ? "pause" : "play") + (running ? "Stop" : "Start now") + '</button></div>' +
    head("Planned times") + group(plan.map((p, i) => cell({icon:"clock", title:p.from + " to " + p.to, sub:dayList(p.days), attr:'data-plan="' + i + '"', chev:true})).join("") + cell({title:"Add a time", attr:'data-plan="-1"', cls:"tint"})) +
    head("Study apps") + '<div class="group grid2">' + (appList().filter(a => !a.game).filter(a => a.on || a.study).map(a => '<label class="cell">' + mark(a.id, a.study ? "" : "off") + '<span class="grow">' + esc(a.name) +
      (a.on ? "" : '<small>Switched off under Apps, so it stays closed</small>') + '</span><input type="checkbox" class="switch" data-sapp="' + esc(a.id) + '"' + (a.study ? " checked" : "") + (a.fixed ? " disabled" : "") + '></label>').join("")) + '</div>';
}, wire(el) {
  on(el, "[data-study]", b => act("study", {on:!!b.dataset.study}, b.dataset.study ? "Study mode is starting" : "Study mode stopped"));
  on(el, "[data-plan]", b => planSheet(+b.dataset.plan));
  on(el, "[data-sapp]", () => act("study_apps", {apps:[...el.querySelectorAll("[data-sapp]")].filter(i => i.checked).map(i => i.dataset.sapp)}, "Saved"), "change");
}};

/* ---------- Activity ---------- */
const ACT = {part:"timeline", day:"", only:"all", data:null, pages:1};
const KIND = {blocked:["block", "#ff3b30"], open:["window", ""], lock:["lock", "#ff9500"], file:["file", "#ffb547"], event:["info", "#8e8e93"]};
async function loadActivity() {
  if (ACT.part === "parents") {
    let rows = [], total = 0;
    for (let p = 0; p < ACT.pages; p++) { const got = await api("parent_log", {offset:p * 100}); rows = rows.concat(got.rows); total = got.total; if (rows.length >= total) break; }
    ACT.data = {part:"parents", rows, total};
    return;
  }
  let rows = [], first = null;
  for (let p = 0; p < ACT.pages; p++) {
    const got = await api("activity", {day:ACT.day || today(), blocked:ACT.only === "blocked", offset:p * 100});
    first = first || got;
    rows = rows.concat(got.rows);
    if (rows.length >= got.total) break;
  }
  ACT.data = Object.assign({}, first, {part:"timeline", rows});
}
// the record is written for the child's screen too: say it to the parent
const forParent = text => text.replace(/, blocked: /, ". Blocked: ").replace("your parent has it switched off", "you have it switched off")
  .replace("games open from Games, where their time is counted", "games open only from Games, so their time is counted").replace(/your parent/g, "you");
const appIn = text => { const m = /^(?:Tried to open|Opened) (.*?)(?:, blocked: .*)?$/.exec(text); return m && idOfName(m[1]); };
const blockedApp = text => { const m = /^Tried to open (.*), blocked: /.exec(text); return m && appList().find(a => a.name === m[1] && !a.on); };
function activityList() {
  const d = ACT.data;
  if (!d || d.part !== ACT.part) return empty("Loading…");
  if (!d.rows.length) return empty(ACT.part === "parents" ? "No sign-in has been written down yet." : ACT.only === "blocked" ? "Nothing was blocked that day." : "Nothing happened that day.");
  const more = d.total > d.rows.length ? group(cell({title:"Show older (" + (d.total - d.rows.length) + " left)", attr:"data-older", cls:"tint"})) : "";
  if (ACT.part === "parents")
    return group(d.rows.map(r => { const k = signKind(r); return '<div class="cell' + (r.local ? " bad" : "") + '">' + tile(k.icon, k.colour) + '<span class="grow">' + esc(r.text) + '<small>' + when(r.at) + ' · ' + esc(r.device) + '</small>' +
      '<span class="tags"><span class="tag' + (k.word === "Wrong password" ? " bad" : "") + '">' + k.word + '</span>' + (r.local ? '<span class="tag bad">On the laptop</span>' : "") + '</span></span></div>'; }).join("")) + more;
  let html = "", hour = "", rows = [];
  const flush = () => { if (rows.length) html += '<div class="hour">' + hour + '</div>' + group(rows.join("")); rows = []; };
  d.rows.forEach(r => {
    const h = String(new Date(r.at * 1000).getHours()).padStart(2, "0") + ":00";
    if (h !== hour) { flush(); hour = h; }
    const look = KIND[r.kind] || KIND.event, app = r.kind === "blocked" && blockedApp(r.text);
    const id = r.kind === "open" || r.kind === "blocked" ? appIn(r.text) : "";
    rows.push('<div class="cell' + (r.kind === "blocked" ? " bad" : "") + '">' + (id ? mark(id) : tile(look[0], look[1])) + '<span class="grow">' + esc(forParent(r.text)) + (r.times > 1 ? ' <span class="tag">' + r.times + ' times</span>' : "") + '<small>' + clockShort(r.at) + '</small></span>' +
      (app ? '<button type="button" class="pillbtn" data-allowapp="' + esc(app.id) + '">Allow</button>' : "") + '</div>');
  });
  flush();
  return html + more;
}
PAGES.activity = {title:"Activity", load:loadActivity, sig:() => JSON.stringify(ACT.data && [ACT.data.part, ACT.data.total, ACT.data.rows[0]]), html() {
  const d = ACT.data && ACT.data.part === ACT.part ? ACT.data : null;
  return '<div class="split side"><div class="filters">' + seg("apart", [["timeline","What happened"],["parents","Parent sign-ins"]], ACT.part).replace('class="seg"', 'class="seg" style="margin:0"') +
    (ACT.part === "timeline" ? dayRow(ACT.day) + seg("aonly", [["all","Everything"],["blocked","Only blocked"]], ACT.only) +
        (d ? '<div class="stats" style="grid-template-columns:1fr"><div><b>' + d.total + '</b><span>' + (ACT.only === "blocked" ? "blocked tries" : "things happened") + ' that day</span></div></div>' : "")
      : foot("Every use of the parent password. It cannot be erased, not from here and not from the laptop.")) + '</div><div>' +
    activityList() + '</div></div>';
}, wire(el) {
  wireSegs(el, async (id, v) => { if (id === "apart") ACT.part = v; else ACT.only = v; ACT.pages = 1; draw(true); await loadActivity(); draw(true); });
  on(el, "[data-day]", () => pickDay(ACT.day, ACT.data.days, async d => { ACT.day = d === today() ? "" : d; ACT.pages = 1; await loadActivity(); draw(true); }));
  on(el, "[data-older]", async () => { ACT.pages++; await loadActivity(); draw(true); });
  on(el, "[data-allowapp]", async b => { if (await act("app_switch", {id:b.dataset.allowapp, on:true}, "Allowed")) { await loadActivity(); draw(true); } });
}};

/* ---------- Settings, and the rest of the pages on a phone ---------- */
PAGES.settings = {title:"Settings", sig:() => JSON.stringify([S.update, S.backups, appearance()]), html() {
  return label("Appearance") + '<div class="group pad">' + seg("look", [["auto","Automatic"],["light","Light"],["dark","Dark"]], appearance()).replace('class="seg"', 'class="seg" style="margin:0"') + '</div>' +
    foot("The colours follow the wallpaper on your child's computer.") +
    label("The computer") + group(cell({icon:"update", title:"Software update", value:esc(updateWords()), attr:"data-update", chev:true}) +
      cell({icon:"history", title:"Backups", value:S.backups.length, attr:"data-backups", chev:true}) +
      cell({icon:"restart", colour:"#ff9500", title:"Restart", attr:'data-power="reboot"'}) + cell({icon:"power", colour:"#ff3b30", title:"Shut down", attr:'data-power="off"'})) +
    foot("A computer that is off or asleep cannot be reached or woken from here.") +
    label("Parent account") + group(cell({icon:"key", title:"Change parent password", attr:"data-pass", chev:true}) + cell({icon:"exit", colour:"#ff3b30", title:"Sign out", attr:"data-out"}));
}, wire(el) {
  wireSegs(el, (id, v) => { localStorage.setItem("feather-look", v); paint(); });
  on(el, "[data-update]", updateSheet);
  on(el, "[data-backups]", backupSheet);
  on(el, "[data-power]", b => sure(b.dataset.power === "off" ? "You cannot turn it on again from here." : "Unsaved work on it is lost.", b.dataset.power === "off" ? "Shut down" : "Restart", () => act("power", {action:b.dataset.power}, "Asked the computer")));
  on(el, "[data-pass]", passwordSheet);
  on(el, "[data-out]", async () => { await api("logout").catch(() => {}); S = null; login(); });
}};
PAGES.more = {title:"More", html() {
  return NAV.map(g => { const rows = g[1].filter(n => !PHONE.includes(n)); return rows.length ? (g[0] ? label(g[0]) : "") + group(rows.map(n => cell({icon:ITEMS[n][1], title:ITEMS[n][0], attr:'data-go="' + n + '"', chev:true})).join("")) : ""; }).join("");
}, wire(el) { on(el, "[data-go]", b => open_(b.dataset.go)); }};
