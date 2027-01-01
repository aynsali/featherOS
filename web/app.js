"use strict";
const root = document.getElementById("root"), bar = document.getElementById("bar"), tabbar = document.getElementById("tabs"), sheets = document.getElementById("sheets");
const esc = s => String(s).replace(/[&<>"']/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
const on = (el, sel, fn, type) => el.querySelectorAll(sel).forEach(x => x.addEventListener(type || "click", e => fn(x, e)));
const hm = s => { const m = Math.max(0, Math.round(s / 60)); return m >= 60 ? Math.floor(m / 60) + " h " + (m % 60) + " min" : m + " min"; };
const when = at => new Date(at * 1000).toLocaleString("en-GB", {day:"numeric", month:"short", hour:"2-digit", minute:"2-digit"});
let S = null, tab = "now", toastTimer;

/* ---------- small pictures, drawn here ---------- */
const PATHS = {
  home:'<path d="M4 11 12 4l8 7v8a1.500 1.500 0 0 1-1.500 1.500H15v-6H9v6H5.500A1.500 1.500 0 0 1 4 19Z"/>', flame:'<path d="M12 3c1 4 6 6 6 11a6 6 0 0 1-12 0c0-2 1-3.500 2-4.500 0 2 1 3 2 3 0-4 1-7 2-9.500Z"/>',
  now:'<circle cx="12" cy="12" r="8.5"/><path d="M12 7.5V12l3 2"/>', rules:'<path d="M4 7h9m4 0h3M4 17h3m4 0h9"/><circle cx="15" cy="7" r="2"/><circle cx="9" cy="17" r="2"/>',
  study:'<path d="M12 6.5C10 5 7 4.5 3.5 5v13c3.5-.5 6.500 0 8.500 1.500 2-1.500 5-2 8.500-1.500V5C17 4.500 14 5 12 6.500Zm0 0v13"/>',
  gift:'<path d="M4 10h16v10H4zM3 7h18v3H3zM12 7v13M12 7C9 7 7.500 6 7.500 4.800S8.600 3 9.600 3.500 12 7 12 7Zm0 0c3 0 4.500-1 4.500-2.200S15.400 3 14.400 3.500 12 7 12 7Z"/>',
  chart:'<path d="M5 20v-7M12 20V5M19 20v-10"/>', feather:'<path d="M19.500 4.500c-6-1-11.500 3-12.500 9.500L4 20m3-6c5 .500 9-1 10.500-4.500M7 14c2.500-3 5-4.500 8.500-5.500M17.500 9.500c1.800-1.300 2.500-3 2-5"/>',
  chev:'<path d="m9 5 7 7-7 7"/>', back:'<path d="m15 5-7 7 7 7"/>', plus:'<path d="M12 5v14M5 12h14"/>', person:'<circle cx="12" cy="8" r="4"/><path d="M4.500 20c1.500-4 4-5.500 7.500-5.500s6 1.500 7.500 5.500"/>',
  lock:'<rect x="5" y="11" width="14" height="9" rx="2"/><path d="M8 11V8a4 4 0 0 1 8 0v3"/>', unlock:'<rect x="5" y="11" width="14" height="9" rx="2"/><path d="M8 11V8a4 4 0 0 1 7.500-1.900"/>',
  send:'<path d="M20 4 3.500 11l6.500 2.500L12.500 20 20 4ZM10 13.500 20 4"/>', restart:'<path d="M5 12a7 7 0 1 0 2.300-5.200M5 3.500v4h4"/>', power:'<path d="M12 3.500v8M7 6.500a7.500 7.500 0 1 0 10 0"/>',
  moon:'<path d="M19 14.500A8 8 0 0 1 9.500 5 8 8 0 1 0 19 14.500Z"/>', sun:'<circle cx="12" cy="12" r="4"/><path d="M12 2.500v2.500M12 19v2.500M2.500 12H5M19 12h2.500M5.300 5.300 7 7M17 17l1.700 1.700M5.300 18.700 7 17M17 7l1.700-1.700"/>',
  globe:'<circle cx="12" cy="12" r="8.500"/><path d="M3.500 12h17M12 3.500c2.500 2.500 3.500 5 3.500 8.500s-1 6-3.500 8.500c-2.500-2.500-3.500-5-3.500-8.500s1-6 3.500-8.500Z"/>',
  stop:'<circle cx="12" cy="12" r="8.500"/><path d="m6 6 12 12"/>', game:'<path d="M7 8h10a5 5 0 0 1 4 8c-1 1.300-3 1-4-1H7c-1 2-3 2.300-4 1A5 5 0 0 1 7 8Zm1 2.500v3m-1.500-1.500h3M16 11.500h.010M18 13h.010"/>',
  calendar:'<rect x="4" y="5.500" width="16" height="15" rx="2.500"/><path d="M4 10h16M8 3.500v4M16 3.500v4"/>', key:'<circle cx="8" cy="15" r="4"/><path d="m11 12 8-8m-3 3 2.500 2.500"/>',
  coin:'<circle cx="12" cy="12" r="8.500"/><path d="M12 7.500v9M9.500 10c0-1 1-1.500 2.500-1.500s2.500.500 2.500 1.500-1 1.500-2.500 2-2.500 1-2.500 2 1 1.500 2.500 1.500 2.500-.500 2.500-1.500"/>',
  flag:'<path d="M6 21V4m0 1h11l-2.500 4L17 13H6"/>', film:'<rect x="3.500" y="5" width="17" height="14" rx="2.500"/><path d="m10 9 5 3-5 3z"/>', check:'<path d="m5 12.500 4.500 4.500L19 7"/>', pen:'<path d="M4 20l1-4L16 5l3 3L8 19l-4 1Z"/>',
  update:'<path d="M12 4v11m-4.500-4.500L12 15l4.500-4.500M5 19.500h14"/>',
  folder:'<path d="M3.500 7A2 2 0 0 1 5.500 5H9l2 2.500h7.500a2 2 0 0 1 2 2V17a2 2 0 0 1-2 2h-13a2 2 0 0 1-2-2Z"/>', file:'<path d="M7 3.500h7l4.500 4.500v12.500H7zM14 3.500V8h4.500"/>',
  trash:'<path d="M5 7h14M9.500 7V4.500h5V7M7 7l1 13h8l1-13"/>', exit:'<path d="M14 5H6v14h8M10 12h11m-3-3 3 3-3 3"/>'
};
// the laptop's own line icons (icons.js) first, so both look alike
const ALIAS = {now:"clock", rules:"sliders", study:"book", game:"gamepad", chev:"chevr", pen:"pencil", stop:"block", film:"video", flag:"checklist", update:"download", person:"user"};
const icon = (n, cls) => '<svg viewBox="0 0 24 24" aria-hidden="true"' + (cls ? ' class="' + cls + '"' : "") + '>' + (LINE_ICONS[ALIAS[n] || n] || PATHS[n]) + '</svg>';
const chev = () => icon("chev", "chev");
const tile = (n, colour) => '<span class="tile"' + (colour ? ' style="--c:' + colour + '"' : "") + '>' + icon(n) + '</span>';

/* ---------- lists and controls ---------- */
// one row: {icon or art, colour, title, sub, value, attr, chev, cls, right}. art is a drawn picture, used whole
function cell(o) {
  const tag = o.attr ? "button" : "div";
  return '<' + tag + (o.attr ? ' type="button" ' + o.attr : "") + ' class="cell' + (o.icon || o.art ? " ic" : "") + (o.cls ? " " + o.cls : "") + '">' + (o.art ? '<img class="art" src="/' + o.art + '.svg" alt="" width="40" height="40">' : o.icon ? tile(o.icon, o.colour) : "") +
    '<span class="grow">' + o.title + (o.sub ? '<small>' + o.sub + '</small>' : "") + '</span>' + (o.value !== undefined ? '<span class="value">' + o.value + '</span>' : "") + (o.right || "") + (o.chev ? chev() : "") + '</' + tag + '>';
}
const group = rows => '<div class="group">' + rows + '</div>';
const empty = text => group('<div class="cell"><span class="muted">' + text + '</span></div>');
const label = text => '<div class="label">' + text + '</div>';
const foot = text => '<div class="foot">' + text + '</div>';
const head = (text, right) => '<div class="head"><span class="grow">' + text + '</span>' + (right || "") + '</div>';
const seg = (id, opts, value) => '<div class="seg" id="' + id + '" data-value="' + value + '">' + opts.map(o => '<button type="button" data-v="' + o[0] + '" class="' + (o[0] === value ? "on" : "") + '">' + o[1] + '</button>').join("") + '</div>';
function wireSegs(el, changed) {
  on(el, ".seg[data-value] button", b => { const s = b.parentElement; s.dataset.value = b.dataset.v; s.querySelectorAll("button").forEach(x => x.classList.toggle("on", x === b)); if (changed) changed(s.id, b.dataset.v); });
}
function toast(t) { const el = document.getElementById("toast"); el.textContent = t; el.classList.add("on"); clearTimeout(toastTimer); toastTimer = setTimeout(() => el.classList.remove("on"), 2600); }

/* ---------- appearance: follows the phone unless chosen, in the colours of the laptop's wallpaper ---------- */
const WALLS = {dusk:[289, 1], forest:[165, .7], alpine:[255, .85], meadow:[100, .6], dunes:[48, .65]};
const ACCENTS = {aurora:[192, 1], ember:[32, 1.1], amethyst:[305, 1.1], royal:[85, 1]};
const phoneLight = matchMedia("(prefers-color-scheme: light)");
const appearance = () => localStorage.getItem("feather-look") || "auto";
function paint() {
  const look = appearance(), light = look === "light" || (look === "auto" && phoneLight.matches);
  document.documentElement.dataset.theme = light ? "light" : "dark";
  const wall = (S && WALLS[S.wall]) || WALLS[localStorage.getItem("feather-wall")] || WALLS.dusk;
  if (S && WALLS[S.wall]) localStorage.setItem("feather-wall", S.wall);
  document.documentElement.style.setProperty("--h", wall[0]);
  document.documentElement.style.setProperty("--r", wall[1]);
  const accent = (S && ACCENTS[S.accent]) || wall;
  document.documentElement.style.setProperty("--ph", accent[0]);
  document.documentElement.style.setProperty("--pr", accent[1]);
  document.querySelector('meta[name="theme-color"]').content = getComputedStyle(document.body || document.documentElement).backgroundColor || "#1a1530";
}
phoneLight.addEventListener("change", paint);
paint();

/* ---------- sheets ---------- */
let stack = [];   // [{draw() -> {title, left, right, body}, wire(el), closed()}]
function drawSheet(still) {
  const s = stack[stack.length - 1];
  document.body.style.overflow = s ? "hidden" : "";
  if (!s) { sheets.innerHTML = ""; return; }
  const at = sheets.querySelector(".body"), scrolled = still && at ? at.scrollTop : 0, v = s.draw();
  sheets.innerHTML = '<div class="veil' + (still ? " still" : "") + '"><section class="sheet' + (still ? " still" : "") + '" role="dialog" aria-modal="true"><header><span class="side">' +
    (v.left || '<button class="barbtn" data-close>Close</button>') + '</span><h2>' + v.title + '</h2><span class="side">' + (v.right || "") + '</span></header><div class="body">' + v.body + '</div></section></div>';
  sheets.querySelector(".body").scrollTop = scrolled;
  on(sheets, "[data-close]", closeSheet);
  wireSegs(sheets, s.seg);
  if (s.wire) s.wire(sheets);
}
function openSheet(s) { stack.push(s); drawSheet(false); }
function closeSheet() { const s = stack.pop(); if (s && s.closed) s.closed(); drawSheet(true); }
function closeAll() { stack = []; drawSheet(); draw(true); }
// a short list of answers rising from the bottom
function actions(message, list) {
  const veil = document.createElement("div");
  veil.className = "veil";
  veil.style.zIndex = 15;
  veil.innerHTML = '<div class="actions">' + group((message ? '<p>' + message + '</p>' : "") + list.map((a, i) => '<button type="button" class="cell center' + (a.red ? " red" : "") + '" data-i="' + i + '">' + a.text + '</button>').join("")) +
    '<div class="cancel">' + group('<button type="button" class="cell center" data-no>Cancel</button>') + '</div></div>';
  document.body.appendChild(veil);
  veil.addEventListener("click", e => {
    const b = e.target.closest("button");
    if (!b && e.target !== veil) return;
    veil.remove();
    if (b && b.dataset.i !== undefined) list[+b.dataset.i].run();
  });
}
const sure = (message, text, run) => actions(message, [{text, red:true, run}]);
// pick one of several, in place of a drop-down
function picker(title, options, current, run) {
  openSheet({draw:() => ({title, body:group(options.map((o, i) => cell({title:esc(o[1]), attr:'data-o="' + i + '"', right:o[0] === current ? icon("check") : ""})).join(""))}),
    wire:el => on(el, "[data-o]", b => { closeSheet(); run(options[+b.dataset.o][0]); })});
}

/* ---------- talking to the computer ---------- */
async function api(op, args) {
  let out;
  try {
    const r = await fetch("/api", {method:"POST", headers:{"Content-Type":"application/json", "X-Feather":"1"}, body:JSON.stringify({op, args:args || {}})});
    out = await r.json();
  } catch (e) { throw new Error("Cannot reach the computer. Is it on and connected to Tailscale?"); }
  if (!out.ok) { if (out.error === "signin") { S = null; login(); } throw new Error(out.error === "signin" ? "Please sign in again." : out.error); }
  return out.data;
}
async function act(op, args, done) {
  try { const d = await api(op, args); if (d && d.level !== undefined) S = d; if (done || (d && d.said)) toast((d && d.said) || done); draw(true); return true; }
  catch (e) { toast(e.message); return false; }
}
function login(err) {
  stack = []; drawSheet(); bar.innerHTML = ""; tabbar.innerHTML = "";
  root.innerHTML = '<form class="login"><div class="mark">' + icon("feather") + '</div><h1>Feather Parent</h1><p class="muted">Sign in with the parent password you chose during setup.</p>' +
    group('<div class="cell"><input type="password" id="pw" autocomplete="current-password" placeholder="Parent password" required></div>') + '<button class="primary">Sign in</button><p class="error">' + esc(err || "") + '</p></form>';
  root.querySelector("form").onsubmit = async e => {
    e.preventDefault();
    try { await api("login", {password:root.querySelector("#pw").value}); await refresh(); } catch (x) { login(x.message); }
  };
}
function passwordSheet() {
  openSheet({
    draw:() => ({title:"Password", left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Change</button>',
      body:group('<div class="cell"><input type="password" id="old" placeholder="Current password" autocomplete="current-password"></div><div class="cell"><input type="password" id="new" placeholder="New, 10 characters or more" autocomplete="new-password"></div>')}),
    wire:el => on(el, "[data-ok]", async () => { if (await act("password", {old:el.querySelector("#old").value, new:el.querySelector("#new").value}, "Password changed, sign in again")) { S = null; login(); } })
  });
}

/* ---------- the computer: games, updates, backups ---------- */
const gb = b => (b / 1073741824).toFixed(1) + " GB";
const installedAt = () => S.update || {};
function updateWords() {
  const u = installedAt();
  if (u.state === "building") return u.progress >= 0 ? "Building " + u.progress + "%" : "Building…";
  return u.busy ? "Working…" : u.ready && u.available ? "New version ready" : u.current || "";
}
function gamesSheet() {
  openSheet({
    live:true,
    draw() {
      const i = S.install || {};
      return {title:"Games", left:'<span></span>', right:'<button class="barbtn strong" data-close>Done</button>',
        body:(S.games.length ? S.games.map(g => label(esc(g.name)) + '<div class="seg" data-value="' + (g.tag || "off") + '" data-game="' + esc(g.id) + '" style="margin:0">' +
              [["off","Not allowed"],["puzzle","Puzzle"],["action","Action"]].map(o => '<button type="button" data-v="' + o[0] + '" class="' + ((g.tag || "off") === o[0] ? "on" : "") + '">' + o[1] + '</button>').join("") + '</div>').join("")
            : empty("No games are installed yet.")) +
          foot("A puzzle game opens in a window. An action game closes Feather to free the computer, warns two minutes before the time ends, then brings Feather back.") +
          label("Add a game") + group('<div class="cell"><input type="text" id="pkg" autocapitalize="none" autocorrect="off" placeholder="Package name, like supertux"></div>' +
            cell({title:i.state === "installing" ? "Installing " + esc(i.name) + "…" : "Install on the computer", attr:"data-install", cls:"tint"})) +
          (i.state === "failed" ? foot(esc(i.error)) : i.state === "done" ? foot(esc(i.name) + " is installed. Choose how to allow it above.") : foot("Only packages that are games can be installed from here."))};
    },
    seg:() => {},
    wire(el) {
      on(el, "[data-game] button", b => act("game_tag", {id:b.parentElement.dataset.game, tag:b.dataset.v}, "Saved").then(() => drawSheet(true)));
      on(el, "[data-install]", () => { const name = el.querySelector("#pkg").value.trim(); if (name) act("game_install", {name}).then(() => drawSheet(true)); });
    }
  });
}
function updateSheet() {
  openSheet({
    live:true,
    draw() {
      const u = installedAt(), h = S.health || {};
      const state = !u.configured ? "No address for updates yet. Add your repository below."
        : u.state === "installing" ? "Installing. The dashboard may drop out for a moment."
        : u.state === "downloading" ? "Downloading the new version…" : u.state === "checking" ? "Checking…"
        : u.state === "building" ? "Building on the computer" + (u.progress >= 0 ? ", " + u.progress + "% done" : "") + ". The old version keeps working."
        : u.state === "waiting" ? (u.waiting || "Waiting") + (u.progress >= 0 && u.progress < 100 ? " (" + u.progress + "% built)." : ".")
        : u.state === "failed" || u.state === "rolled_back" ? u.error : u.waiting ? u.waiting : u.ready ? "" : u.checked_at ? "Up to date." : "Not checked yet.";
      const parts = (u.parts || []).map(p => cell({title:esc(p.name), value:(p.from ? esc(p.from) + " → " : "new, ") + esc(p.to)})).join("");
      const toggle = (id, name, sub, value) => '<label class="cell"><span class="grow">' + name + '<small>' + sub + '</small></span><input type="checkbox" class="switch" id="' + id + '"' + (value ? " checked" : "") + '></label>';
      return {title:"Software Update", left:'<span></span>', right:'<button class="barbtn strong" data-close>Done</button>',
        body:group(cell({title:"Installed version", value:esc(u.current || "unknown")}) + (u.checked_at ? cell({title:"Last checked", value:when(u.checked_at)}) : "")) +
          (u.ready && u.available ? label("New version") + group(parts + (u.notes ? '<div class="pad"><div class="muted" style="white-space:pre-wrap">' + esc(u.notes) + '</div></div>' : "") +
              (u.busy ? "" : cell({title:"Update now", attr:"data-go", cls:"tint"}))) : "") +
          (state ? foot(esc(state)) : "") +
          (u.configured ? group(cell({title:"Check for an update", attr:"data-check", cls:"tint"})) : "") +
          label("Where updates come from") + group(cell({title:"Repository", sub:u.repo ? esc(u.repo) + (u.branch ? ", branch " + esc(u.branch) : "") : "Not set", attr:"data-addr", chev:true})) +
          foot("A public repository on GitHub needs nothing else. A private one also needs a token, set on the computer with: sudo feather-update setup") +
          label("How updates happen") + group(toggle("uauto", "Install by itself", "Builds in the background and switches over when nothing is open", u.auto) + toggle("uchild", "Child can update", "The button in Settings, Update", u.child_may)) +
          (u.previous ? group(cell({title:"Go back to version " + esc(u.previous), attr:"data-back", cls:"red"})) : "") +
          (u.log && u.log.length ? label("Update history") + group(u.log.slice(0, 12).map(e => '<div class="cell"><span class="grow">' + esc(e.text) + '<small>' + when(e.at) + '</small></span></div>').join("")) : "") +
          (u.apps && u.apps.length ? label("Apps") + group(u.apps.map(a => cell({title:esc(a.name), value:esc(a.version || "")})).join("")) : "") +
          label("This computer") + group(cell({title:"Free disk space", value:h.disk_total ? gb(h.disk_free) + " of " + gb(h.disk_total) : "unknown"}) +
            (S.content && S.content.total ? cell({title:"Room for lessons", value:gb(S.content.free) + " of " + gb(S.content.total)}) : "") +
            cell({title:"Free memory", value:h.mem_total ? gb(h.mem_free) + " of " + gb(h.mem_total) : "unknown"}) + cell({title:"On for", value:hm(h.up || 0)}))};
    },
    wire(el) {
      const again = () => drawSheet(true);
      on(el, "[data-check]", () => act("update_check", {}, "Checking").then(again));
      on(el, "[data-go]", () => sure("The screen on the computer blinks while it changes over. Progress is backed up first.", "Update now", () => act("update_install", {}, "Updating").then(again)));
      on(el, "[data-back]", () => sure("The computer goes back to the version it had before. Progress stays.", "Go back", () => act("update_rollback", {}, "Going back").then(again)));
      on(el, "[data-addr]", addressSheet);
      on(el, "#uauto, #uchild", () => act("update_options", {auto:el.querySelector("#uauto").checked, child:el.querySelector("#uchild").checked}, "Saved").then(again), "change");
    }
  });
}
// changing where updates come from asks for the password again
const addressSheet = () => formSheet("Update address", "Save", group(field("ur", "owner/name, or its GitHub address", 200) + field("ub", "Branch (leave empty for the main one)", 100)) +
    group('<div class="cell"><input type="password" id="up" placeholder="Parent password" autocomplete="current-password"></div>') +
    foot("The computer installs whatever this repository holds, so give only one that you trust. An empty address stops updates."),
  v => act("update_address", {repo:v("ur").value.trim(), branch:v("ub").value.trim(), password:v("up").value}, "Saved"));
const backupKind = n => n.startsWith("day-") ? "Daily" : n.startsWith("manual-") ? "Made by you" : "Before an update or restore";
function backupSheet() {
  openSheet({
    live:true,
    draw:() => ({title:"Backups", left:'<span></span>', right:'<button class="barbtn strong" data-close>Done</button>',
      body:group(cell({title:"Back up now", attr:"data-now", cls:"tint"})) +
        (S.backups.length ? label("Restore") + group(S.backups.map(b => cell({title:when(b.at), sub:backupKind(b.name), attr:'data-name="' + esc(b.name) + '"', chev:true})).join("")) : empty("No backup yet.")) +
        foot("A backup holds progress, coins, curriculum, exams and rules. Class videos and the child's own files are not in it. One is made every day.")}),
    wire(el) {
      on(el, "[data-now]", () => act("backup_now", {}, "Backed up").then(() => drawSheet(true)));
      on(el, "[data-name]", b => sure("Progress, curriculum, exams and rules go back to how they were then. Today's screen time stays as it is.", "Restore", () => act("backup_restore", {name:b.dataset.name}, "Restored").then(() => drawSheet(true))));
    }
  });
}
function openedSheet() {
  openSheet({
    live:true,
    draw:() => ({title:"Opened today", left:'<span></span>', right:'<button class="barbtn strong" data-close>Done</button>',
      body:S.launches.length ? group(S.launches.map(l => cell({title:esc(l.app), value:when(l.at).split(", ").pop()})).join("")) : empty("Nothing yet.")})
  });
}

/* ---------- the pages ---------- */
const lockWords = {parent:"Locked by you", bedtime:"Locked for bedtime", time:"Locked, screen time used up", "":"Unlocked"};
const price = c => Object.entries(c).map(([k, v]) => v + " " + ({g:"gold", s:"silver", b:"bronze"})[k]).join(" + ");
const COIN = [["g","Gold"],["s","Silver"],["b","Bronze"]];
// an update that waits for the parent's yes
const updateWaits = () => { const u = S.update || {}; return !!(u.ready && u.available && !u.auto && !u.busy && !u.skipped); };
function waitingRows() {
  const u = S.update || {}, news = String(u.notes || "").replace(/\s+/g, " ").trim();
  return (updateWaits() ? cell({icon:"update", colour:"#0a84ff", title:"Update " + esc(u.available) + (u.asked ? " (your child asked)" : ""), sub:esc(news ? news.slice(0, 220) + (news.length > 220 ? "…" : "") : "Installs only after your yes. The laptop's screen blinks once."),
      cls:"stack", right:'<span class="acts"><button class="pillbtn" data-uno>Not this one</button><button class="pillbtn main" data-uok>Install</button></span>'}) : "") + S.requests.filter(r => r.status === "waiting").map(r => cell({icon:"gift", colour:"#ff9500", title:esc(r.title), sub:price(r.cost) + " · " + when(r.at),
      right:'<button class="pillbtn" data-rno="' + r.id + '">No</button><button class="pillbtn main" data-rok="' + r.id + '">Yes</button>'})).join("") +
    S.quests.filter(q => q.status === "waiting").map(q => cell({icon:"flag", colour:"#34c759", title:esc(q.title), sub:"Says it is done · " + q.xp + " XP",
      right:'<button class="pillbtn" data-qno="' + q.id + '">Not yet</button><button class="pillbtn main" data-qok="' + q.id + '">Approve</button>'})).join("");
}
let draft = null;   // rules being edited, until Save
const rulesNow = () => { const s = S.settings; return {daily_minutes:s.daily_minutes, weekend_minutes:s.weekend_minutes, day_max:s.day_max, week_max:s.week_max, game_day_max:s.game_day_max, game_week_max:s.game_week_max, weekend:s.weekend === "fri-sat" ? "fri-sat" : "sat-sun",
  bed_enabled:!!s.bed_enabled, only_installed:!!s.only_installed, capture:s.capture !== false, game_minutes:s.game_minutes, bed_on:s.bed_on, bed_off:s.bed_off, allowed_sites:s.allowed_sites.slice(), blocked:s.blocked.slice(), games:s.games.slice()}; };
const changed = () => draft && JSON.stringify(draft) !== JSON.stringify(rulesNow());

const PAGES = {
  rules:{title:"Screen time", right:() => changed() ? '<button class="barbtn strong" data-save>Save</button>' : "", html() {
    if (!changed()) draft = rulesNow();
    const minutes = (key, name, ic, colour, said) => { const week = key.endsWith("week_max");
      return '<div class="cell ic">' + tile(ic, colour) + '<span class="grow">' + name + '<small>' + (said || hm(draft[key] * 60) + " a day") + '</small></span><input type="number" inputmode="numeric" min="0" max="' + (week ? 10080 : 1440) + '" data-num="' + key + '" value="' + draft[key] + '" aria-label="' + name + ', minutes"><span class="stepper"><button type="button" data-step="' + key + '" data-by="' + (week ? -60 : -15) + '" aria-label="Less">−</button><button type="button" data-step="' + key + '" data-by="' + (week ? 60 : 15) + '" aria-label="More">+</button></span></div>'; };
    // a week's maximum says so when ordinary days alone would reach past it
    const weekly = (max, normal, what) => !max ? "0: no limit" : hm(max * 60) + " a week" + (normal > max ? "<br>" + what + " " + hm(normal * 60) : "");
    const list = (key, name, ic, colour) => cell({icon:ic, colour, title:name, value:draft[key].length || "None", attr:'data-list="' + key + '"', chev:true});
    const time = (key, name) => '<label class="cell"><span class="grow">' + name + '</span><input type="time" data-time="' + key + '" value="' + draft[key] + '"></label>';
    return label("Screen time, in minutes") + group(minutes("daily_minutes", "School days", "study", "#0a84ff") + minutes("weekend_minutes", "Weekend", "sun", "#ff9500")) +
      label("Never more than, in minutes") + group(minutes("day_max", "Screen time in a day", "shield", "#ff3b30", hm(draft.day_max * 60)) +
        minutes("week_max", "Screen time in a week", "calendar", "#ff3b30", weekly(draft.week_max, 5 * draft.daily_minutes + 2 * draft.weekend_minutes, "Normal days:")) +
        minutes("game_day_max", "Games in a day", "game", "#af52de") +
        minutes("game_week_max", "Games in a week", "calendar", "#af52de", weekly(draft.game_week_max, 7 * draft.game_minutes, "Free play:"))) +
      foot("Passes, saved time, prizes and gifts never go past these, and what does not fit is kept. The lowest one wins. A week starts on Monday. Games count as screen time too.") +
      seg("wk", [["sat-sun","Sat and Sun"],["fri-sat","Fri and Sat"]], draft.weekend) +
      label("Downtime") + group('<label class="cell ic">' + tile("moon", "#5856d6") + '<span class="grow">Lock at bedtime</span><input type="checkbox" class="switch" id="bed"' + (draft.bed_enabled ? " checked" : "") + '></label>' + (draft.bed_enabled ? time("bed_on", "From") + time("bed_off", "Until") : "")) +
      label("Games") + group(minutes("game_minutes", "Free play", "game", "#af52de")) + foot("On top of what your child buys with coins. Choose which games are allowed under Apps &amp; games.") +
      label("Content") + group(list("allowed_sites", "Allowed sites", "globe", "#34c759") + list("blocked", "Stopped apps", "stop", "#ff3b30") + list("games", "Other games to stop", "game", "#8e8e93") +
        '<label class="cell ic">' + tile("lock", "#0a84ff") + '<span class="grow">Only installed programs<small>Stops programs copied, downloaded or built by the child</small></span><input type="checkbox" class="switch" id="only"' + (draft.only_installed ? " checked" : "") + '></label>' +
        '<label class="cell ic">' + tile("camera", "#5856d6") + '<span class="grow">Screenshots and recording<small>Your child can picture or record their own screen. Your own screenshots of it are not affected</small></span><input type="checkbox" class="switch" id="capture"' + (draft.capture ? " checked" : "") + '></label>') +
      foot("The child is told when rules change.") +
      (changed() ? '<button class="primary" data-save>Save rules</button>' : "");
  }, wire(el) {
    on(el, "[data-step]", b => { draft[b.dataset.step] = Math.max(0, Math.min(b.dataset.step.endsWith("week_max") ? 10080 : 1440, draft[b.dataset.step] + +b.dataset.by)); draw(true); });
    on(el, "[data-num]", i => { draft[i.dataset.num] = Math.max(0, Math.min(i.dataset.num.endsWith("week_max") ? 10080 : 1440, Math.round(+i.value) || 0)); draw(true); }, "change");
    on(el, "[data-time]", i => { if (i.value) draft[i.dataset.time] = i.value; showSave(); }, "change");
    on(el, "#only", i => { draft.only_installed = i.checked; draw(true); }, "change");
    on(el, "#capture", i => { draft.capture = i.checked; draw(true); }, "change");
    on(el, "#bed", i => { draft.bed_enabled = i.checked; draw(true); }, "change");
    wireSegs(el, (id, v) => { draft.weekend = v; draw(true); });
    on(el, "[data-list]", b => listSheet(b.dataset.list));
    on(el, "[data-save]", saveRules);
  }},
  study:{title:"Study", right:() => studyAdd(), html:() => studyPage(), wire:el => wireStudyPage(el)},
  rewards:{title:"Feather", html() {
    const waiting = waitingRows(), custom = S.items.filter(i => i.kind === "custom"), quests = S.quests.filter(q => q.status !== "waiting");
    return (waiting ? head("Waiting for you") + group(waiting) : "") +
      '<div class="cols"><div>' + featherBlock() + questsBlock() + '</div><div>' +
      head("Coins") + '<div class="stats" style="grid-template-columns:1fr 1fr 1fr;margin-top:0">' + COIN.map(c => '<div><b>' + S.wallet[c[0]] + '</b><span>' + c[1] + '</span></div>').join("") + '</div>' +
      group(cell({icon:"coin", colour:"#ff9500", title:"Add or take away coins", attr:"data-give", chev:true})) +
      head("Your rewards") + group(custom.map(i => cell({icon:"gift", colour:"#ff2d55", title:esc(i.title), sub:price(i.cost), attr:'data-idel="' + i.id + '"', chev:true})).join("") + cell({title:"Add a reward", attr:"data-item", cls:"tint"})) +
      head("Chores you set") + group(quests.map(q => cell({icon:"flag", colour:q.status === "done" ? "#8e8e93" : "#34c759", title:esc(q.title), sub:q.xp + " XP · " + (q.status === "done" ? "approved" : "not done yet"), attr:'data-qdel="' + q.id + '"', chev:true})).join("") + cell({title:"New chore", attr:"data-quest", cls:"tint"})) + '</div></div>';
  }, wire(el) {
    wireQuests(el);
    wireFeather(el);
    on(el, "[data-give]", () => picker("Which coins", [["g","Gold"],["s","Silver"],["b","Bronze"]], "", c => setTimeout(() => amountSheet(c), 0)));
    on(el, "[data-item]", rewardSheet);
    on(el, "[data-quest]", questSheet);
    on(el, "[data-idel]", b => sure("This reward leaves the market.", "Remove reward", () => act("item_delete", {id:b.dataset.idel}, "Removed")));
    on(el, "[data-qdel]", b => sure("", "Remove quest", () => act("quest_delete", {id:b.dataset.qdel}, "Removed")));
  }},
  progress:{title:"Progress", html() {
    const part = sub.progress;
    const top = seg("psub", [["progress","Progress"],["log","Log"]], part);
    if (part === "log") return top + (S.events.length ? group(S.events.map(e => '<div class="cell"><span class="grow">' + esc(e.text) + '<small>' + when(e.at) + '</small></span></div>').join("")) : empty("Nothing yet.")) +
      foot("Your child sees this same list. The screen is pictured only when you press the button under Monitor, and your child is told. Keys are never recorded.");
    const done = S.lessons.filter(l => l.done);
    const days = Object.entries(S.days).sort().slice(-13).map(d => [d[0], d[1].used]).concat([["today", S.used]]);
    const max = Math.max(3600, ...days.map(d => d[1]));
    return top + '<div class="stats"><div><b>' + S.level + '</b><span>Level · ' + S.xp + ' XP</span></div><div><b>' + S.streak + '</b><span>Day streak</span></div><div><b>' + done.length + '/' + S.lessons.length + '</b><span>Lessons finished</span></div><div><b>' + S.arena.bosses.filter(b => b.beaten).length + '/' + S.arena.bosses.length + '</b><span>Bosses · ' + S.arena.trials.filter(t => t.done).length + ' of ' + S.arena.trials.length + ' code trials</span></div></div>' +
      appProgressBlock() + goldBlock() + head("Screen time, two weeks") + '<div class="group pad"><div class="chart">' + days.map(d => '<div title="' + hm(d[1]) + '"><i style="height:' + (d[1] / max * 96) + 'px"></i>' + (d[0] === "today" ? "now" : d[0].slice(8)) + '</div>').join("") + '</div></div>' +
      head("Finished lessons") + (done.length ? group(done.map(l => cell({title:esc(l.title), value:l.stars + " of 3 stars"})).join("")) : empty("None yet."));
  }, wire(el) { wireSegs(el, (id, v) => { sub.progress = v; draw(true); }); }}
};
const sub = {study:"subjects", progress:"progress"};
/* ---------- where everything is: a side list on a computer, five buttons on a phone ---------- */
const ITEMS = {now:["Home","home"], monitor:["Monitor","screen"], activity:["Activity","history"], network:["Network","globe"], computer:["Computer","cpu"], files:["Files","folder"],
  approvals:["Approvals","check"], study:["Curriculum","study"], goals:["Goals","target"], rewards:["Feather","gift"], progress:["Progress","chart"],
  rules:["Screen time","clock"], studymode:["Study mode","cap"], apps:["Apps & games","apps"], day:["My day","sun"], blocked:["Blocked now","stop"], prayers:["Prayers","moon"], settings:["Settings","gear"], more:["More","more"]};
const NAV = [["", ["now"]], ["Watch", ["monitor","activity","network","computer","files"]], ["Approve", ["approvals","prayers"]], ["Learn", ["study","day","goals","rewards","progress"]],
  ["Limits", ["rules","studymode","apps","blocked"]], ["Account", ["settings"]]];
const PHONE = ["now","approvals","prayers","monitor","study"];
const wide = matchMedia("(min-width:900px)");
wide.addEventListener("change", () => { if (tab === "more" && wide.matches) tab = "now"; draw(true); });

function saveRules() { act("settings", draft, "Rules saved").then(ok => { if (ok) { draft = null; draw(true); } }); }
function showSave() { bar.querySelector(".right").innerHTML = PAGES.rules.right(); on(bar, "[data-save]", saveRules); }
function listSheet(key) {
  const names = {allowed_sites:["Allowed sites", "One site per line. A site includes its subdomains."], blocked:["Stopped apps", "Program names, one per line. Other browsers are listed so the site list cannot be skipped."], games:["Games", "Program names, one per line. They need game time from the market."]}[key];
  openSheet({
    draw:() => ({title:names[0], left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Done</button>', body:group('<textarea id="list" rows="10" aria-label="' + names[0] + '">' + esc(draft[key].join("\n")) + '</textarea>') + foot(names[1])}),
    wire:el => on(el, "[data-ok]", () => { draft[key] = el.querySelector("#list").value.split("\n").map(x => x.trim()).filter(Boolean); closeSheet(); draw(true); })
  });
}
// one box of words and a button, for locking, messages and names
function textSheet(title, ok, hint, max, run, short) {
  openSheet({
    draw:() => ({title, left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>' + ok + '</button>',
      body:group(short ? '<div class="cell"><input type="text" id="words" maxlength="' + max + '" placeholder="' + hint + '"></div>' : '<textarea id="words" rows="4" maxlength="' + max + '" placeholder="' + hint + '"></textarea>')}),
    wire:el => { el.querySelector("#words").focus(); on(el, "[data-ok]", async () => { if (await run(el.querySelector("#words").value)) closeSheet(); }); }
  });
}
const field = (id, hint, max) => '<div class="cell"><input type="text" id="' + id + '" maxlength="' + max + '" placeholder="' + hint + '"></div>';
const number = (id, name, value, min, max) => '<label class="cell"><span class="grow">' + name + '</span><input type="number" inputmode="numeric" id="' + id + '" min="' + min + '" max="' + max + '" value="' + value + '"></label>';
function formSheet(title, ok, body, run) {
  openSheet({
    draw:() => ({title, left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>' + ok + '</button>', body}),
    wire:el => on(el, "[data-ok]", async () => { if (await run(id => el.querySelector("#" + id))) closeSheet(); })
  });
}
const rewardSheet = () => formSheet("New reward", "Add", group(field("it", "Trip to the park", 50)) + seg("ic", COIN, "g") + group(number("in", "Price in coins", 3, 1, 500)), v => act("item_add", {title:v("it").value, coin:v("ic").dataset.value, n:+v("in").value}, "Reward added"));
const questSheet = () => formSheet("New chore", "Add", group(field("qt", "Tidy your desk", 80) + field("qd", "Details (optional)", 300)) + group(number("qx", "XP", 20, 5, 100)), v => act("quest_add", {title:v("qt").value, detail:v("qd").value, xp:+v("qx").value}, "Chore added"));

/* ---------- drawing ---------- */
let shown = "";
function open_(name) { tab = name; draw(true); scrollTo(0, 0); const p = PAGES[name]; if (p.load) p.load().then(() => draw(true)).catch(e => toast(e.message)); }
function draw(force) {
  if (!S) return;
  document.documentElement.classList.toggle("play", tab === "rewards");
  const page = PAGES[tab], back = !wide.matches && tab !== "more" && !PHONE.includes(tab) ? "more" : "";
  const focused = document.activeElement && /INPUT|TEXTAREA/.test(document.activeElement.tagName) && root.contains(document.activeElement) && document.activeElement.type !== "checkbox";
  const waiting = waitingCount();
  const sig = JSON.stringify([tab, sub, S.wall, S.watch, S.results.length, S.subjects, S.exam_papers, S.arena, S.online, S.on_break, S.app, S.lock, Math.floor(S.used / 60), S.content && S.content.missing, S.net_service, S.limit, S.xp, S.wallet, S.quests, S.requests, S.events.length, S.items.length, S.settings, S.update, S.games, Math.floor(S.game_left / 60), S.game_running, S.launches.length, S.backups.length, S.monitor, S.goals, S.board, S.plan, S.curriculum, S.blocks, prayerCount(), S.by_app, S.streak, S.links, waiting, page.sig && page.sig()]);
  if (!force && (focused || sig === shown)) return;
  shown = sig;
  paint();
  const y = scrollY;
  root.innerHTML = '<h1>' + page.title + '</h1>' + page.html();
  root.className = "page-" + tab;
  bar.innerHTML = '<span class="left">' + (back ? '<button type="button" class="barbtn" data-back>' + icon("chevl") + 'More</button>' : "") + '</span><h2>' + page.title + '</h2><span class="right" style="margin-left:auto">' + (page.right ? page.right() : "") + '</span>';
  const button = (name, cls) => { const lit = tab === name || (name === "more" && !wide.matches && !PHONE.includes(tab));
    return '<button type="button" data-tab="' + name + '" class="' + cls + (lit ? " on" : "") + '"' + (lit ? ' aria-current="page"' : "") + '><span class="ic">' + icon(ITEMS[name][1]) + '</span>' + ITEMS[name][0] +
      (name === "approvals" && waiting ? '<span class="count">' + waiting + '</span>' : "") + (name === "prayers" && prayerCount() ? '<span class="count">' + prayerCount() + '</span>' : "") + '</button>'; };
  const scrolled = tabbar.scrollTop;
  tabbar.innerHTML = '<div class="brand">' + icon("feather") + '<span>Feather Parent</span></div>' +
    NAV.map(g => (g[0] ? '<div class="navhead">' + g[0] + '</div>' : "") + g[1].map(n => button(n, PHONE.includes(n) ? "" : "wide")).join("")).join("") + button("more", "phone");
  tabbar.scrollTop = scrolled;
  scrollTo(0, y);
  on(tabbar, "[data-tab]", b => open_(b.dataset.tab));
  on(bar, "[data-back]", () => open_(back));
  on(bar, "[data-save]", saveRules);
  if (tab === "study") wireStudyBar(bar);
  on(bar, "[data-gnew]", goalSheet);
  // answers to what is waiting, wherever it is listed
  on(root, "[data-uok]", () => act("update_install", {}, "Updating"));
  on(root, "[data-uno]", () => act("update_skip", {}, "Left out"));
  on(root, "[data-qok]", b => act("quest_review", {id:b.dataset.qok, approve:true}, "Approved"));
  on(root, "[data-qno]", b => act("quest_review", {id:b.dataset.qno, approve:false}, "Sent back"));
  on(root, "[data-rok]", b => {
    const send = over => act("request", {id:b.dataset.rok, approve:true, over}, "Approved");
    return (S.requests.find(r => r.id === b.dataset.rok) || {}).kind === "time" ? askPast(15, send) : send(false);
  });
  on(root, "[data-rno]", b => act("request", {id:b.dataset.rno, approve:false}, "Declined, coins returned"));
  page.wire(root);
}
addEventListener("scroll", () => document.body.classList.toggle("scrolled", scrollY > 30), {passive:true});
async function refresh() {
  try {
    const first = !S, was = JSON.stringify(S && [S.update, S.install, S.backups, S.games, S.launches]);
    S = await api("overview");
    const page = PAGES[tab];  // the internet page follows along; the computer page has its own quicker clock
    if (page.load && tab === "network" && !NET.day) await page.load();
    draw(first);
    const top = stack[stack.length - 1];  // a sheet that shows what the computer is doing follows along
    if (top && top.live && !first && was !== JSON.stringify([S.update, S.install, S.backups, S.games, S.launches]) && !(document.activeElement && document.activeElement.tagName === "INPUT" && document.activeElement.type === "text")) drawSheet(true);
  }
  catch (e) { if (S) toast(e.message); else if (!root.querySelector("form")) login(); }
}
setInterval(() => { if (S && !document.hidden) refresh(); }, 5000);
addEventListener("DOMContentLoaded", refresh);
