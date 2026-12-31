/* The monitor: internet activity, the computer right now, and the programs that have run. */
const NET = {day:"", user:"child", part:"alerts", q:"", from:0, to:24, data:null, rows:[], total:0, pages:1};
const PERF = {part:"now", sort:"cpu", user:"child", all:false, hist:[], data:null, day:"", q:"", from:0, to:24, log:null, pages:1, small:true};
const WHOLE = [["0-24","All day"],["6-12","Morning"],["12-18","Afternoon"],["18-24","Evening"],["0-6","Night"]];

const size = b => b >= 1073741824 ? (b / 1073741824).toFixed(2) + " GB" : b >= 1048576 ? (b / 1048576).toFixed(1) + " MB" : b >= 1024 ? Math.round(b / 1024) + " KB" : Math.round(b) + " B";
const clock = at => new Date(at * 1000).toLocaleTimeString("en-GB", {hour:"2-digit", minute:"2-digit", second:"2-digit"});
const span = s => s < 1 ? "under a second" : s < 60 ? Math.round(s) + " s" : s < 3600 ? Math.floor(s / 60) + " min " + Math.round(s % 60) + " s" : s < 86400 ? Math.floor(s / 3600) + " h " + Math.floor(s % 3600 / 60) + " min" : Math.floor(s / 86400) + " d " + Math.floor(s % 86400 / 3600) + " h";
const today = () => new Date().toLocaleDateString("en-CA");
const dayName = d => !d || d === today() ? "Today" : new Date(d + "T12:00").toLocaleDateString("en-GB", {weekday:"short", day:"numeric", month:"short"});
const who = u => u === "child" ? "Your child" : u === "system" ? "The system" : u === "unknown" ? "Not known" : u;
const TAGS = {vpn:["VPN","bad"], wireguard:["WireGuard","bad"], openvpn:["OpenVPN","bad"], tor:["Tor","bad"], proxy:["Proxy","bad"], ssh:["SSH","bad"], "own-program":["Child's own program","bad"],
  "private-dns":["Encrypted lookups","warn"], "other-dns":["Other name server","warn"], "no-name":["No site name","warn"], incoming:["Came from outside","warn"], "in-vpn":["Inside VPN",""], "ipsec-gre":["Tunnel","bad"], unlisted:["Not on your list",""]};
const tags = list => list.filter(f => TAGS[f]).map(f => '<span class="tag ' + TAGS[f][1] + '">' + TAGS[f][0] + '</span>').join("");
const listed = host => { const h = host.replace(/^www\./, ""); return (S.settings.allowed_sites || []).some(s => h === s || h.endsWith("." + s)); };
const siteTags = (host, flags) => tags(/[a-z]/.test(host) && !/^[0-9a-f:.]+$/.test(host) && !listed(host) && NET.user === "child" ? flags.concat("unlisted") : flags);
const bars = (values, title) => { const max = Math.max(1, ...values); return '<div class="chart hours">' + values.map((v, i) => '<div title="' + i + ':00, ' + title(v) + '"><i style="height:' + (v / max * 80) + 'px;' + (v ? "" : "opacity:.25") + '"></i>' + (i % 6 === 0 ? i : "&nbsp;") + '</div>').join("") + '</div>'; };
const dayRow = d => group(cell({icon:"calendar", colour:"#ff3b30", title:"Day", value:dayName(d), attr:"data-day", chev:true}));
function pickDay(current, days, run) {
  const list = [today()].concat((days || []).filter(d => d !== today()));
  picker("Day", list.map(d => [d, dayName(d)]), current || today(), run);
}
const searchBox = (value, hint) => '<div class="group"><div class="cell"><input type="search" id="find" autocapitalize="none" autocorrect="off" placeholder="' + hint + '" value="' + esc(value) + '"></div></div>';
let typing;
function wireSearch(el, state, reload, render) {
  on(el, "#find", i => { clearTimeout(typing); typing = setTimeout(async () => { state.q = i.value; state.pages = 1; await reload(); const list = root.querySelector("#list"); if (list) { list.innerHTML = render(); wireList(list); } }, 350); }, "input");
}
function wireList(el) {
  on(el, "[data-more]", async () => { if (tab === "network") { NET.pages++; await loadNet(); } else if (tab === "files") { FILES.pages++; await loadFiles(); } else { PERF.pages++; await loadPerf(); } draw(true); });
  on(el, "[data-export]", exportLog);
  on(el, "[data-seen]", async () => { await act("net_seen", {}, "Marked as seen"); await loadNet(); await refresh(); draw(true); });
}

/* ---------- internet activity ---------- */
async function loadNet() {
  const args = {day:NET.day || today(), user:NET.user, q:NET.part === "log" || NET.part === "apps" || NET.part === "sites" ? NET.q : ""};
  NET.data = await api("net", args);
  if (NET.part === "log") {
    let rows = [], total = 0;
    for (let p = 0; p < NET.pages; p++) {
      const got = await api("net_log", Object.assign({offset:p * 100, from:NET.from, to:NET.to}, args));
      rows = rows.concat(got.rows);
      total = got.total;
      if (rows.length >= total) break;
    }
    NET.rows = rows;
    NET.total = total;
  }
}
const netRow = r => '<div class="cell"><span class="grow">' + (r.kind === "q" ? "Looked up " : "") + esc(r.host || r.ip) + '<small>' + esc(r.app) + (r.detail ? " · " + esc(r.detail) : "") + ' · ' + who(r.user) +
  (r.kind === "c" ? '<br>' + clock(r.start) + (r.end - r.start > 1 ? " to " + clock(r.end) : "") + ' · ' + esc(r.proto) + ' ' + r.port + (r.host ? " · " + esc(r.ip) : "") + (r.iface.startsWith("tun") || r.iface.startsWith("wg") ? " · inside " + esc(r.iface) : "") : '<br>' + clock(r.start)) +
  '</small>' + (r.flags ? '<span class="tags">' + tags(r.flags.split(",")) + '</span>' : "") + '</span>' + (r.kind === "c" ? '<span class="value small">↓ ' + size(r.down) + '<br>↑ ' + size(r.up) + '</span>' : "") + '</div>';
function netList() {
  const d = NET.data;
  if (NET.part === "alerts") {
    const list = d.alerts.list;
    if (!list.length) return empty("No alerts. VPNs, proxies, Tor, encrypted lookups and other ways round the rules show up here.");
    return (d.alerts.unseen ? group(cell({title:"Mark all as seen", attr:"data-seen", cls:"tint"})) : "") + group(list.slice(0, 80).map(a =>
      cell({icon:a.level === "high" ? "stop" : a.level === "warn" ? "flag" : "globe", colour:a.level === "high" ? "#ff3b30" : a.level === "warn" ? "#ff9500" : "#8e8e93",
        title:esc(a.text), sub:when(a.at) + (a.new ? ' · <b class="fresh">New</b>' : "")})).join(""));
  }
  if (NET.part === "now") {
    const live = d.live ? d.live.list : [];
    return live.length ? group(live.map(c => '<div class="cell"><span class="grow">' + esc(c.host) + '<small>' + esc(c.app) + ' · ' + who(c.user) + ' · port ' + c.port + ' · since ' + clock(c.since) + '</small></span><span class="value small">↓ ' + size(c.down) + '<br>↑ ' + size(c.up) + '</span></div>').join("")) + foot("Open connections from the last half minute.")
      : empty("Nothing is connected right now.");
  }
  if (NET.part === "apps")
    return d.apps.length ? group(d.apps.map(a => '<div class="cell"><span class="grow">' + esc(a.app) + '<small>' + who(a.user) + ' · ' + a.conns + (a.conns === 1 ? " connection" : " connections") + ' · last ' + clock(a.last) + '</small>' +
      (a.flags.length ? '<span class="tags">' + tags(a.flags) + '</span>' : "") + '</span><span class="value">' + size(a.up + a.down) + '</span></div>').join("")) : empty("Nothing recorded.");
  if (NET.part === "sites")
    return d.sites.length ? group(d.sites.map(s => '<div class="cell"><span class="grow">' + esc(s.host) + '<small>' + esc(s.apps.join(", ")) + ' · ' + s.conns + '× · last ' + clock(s.last) + '</small>' +
      '<span class="tags">' + siteTags(s.host, s.flags) + '</span></span><span class="value">' + size(s.up + s.down) + '</span></div>').join("")) + (d.site_count > d.sites.length ? foot("The " + d.sites.length + " busiest of " + d.site_count + ". Search to find another.") : "") : empty("Nothing recorded.");
  return (NET.rows.length ? group(NET.rows.map(netRow).join("")) + (NET.total > NET.rows.length ? group(cell({title:"Show more (" + (NET.total - NET.rows.length) + " left)", attr:"data-more", cls:"tint"})) : "") +
    group(cell({title:"Save as a spreadsheet (CSV)", attr:"data-export", cls:"tint"})) : empty("Nothing recorded for these choices."));
}
async function exportLog() {
  toast("Preparing the file…");
  const args = {day:NET.day || today(), user:NET.user, q:NET.q, from:NET.from, to:NET.to};
  let rows = [], total = 1;
  for (let offset = 0; offset < total && offset < 20000; offset += 100) { const got = await api("net_log", Object.assign({offset}, args)); rows = rows.concat(got.rows); total = got.total; }
  const safe = v => { let s = String(v); if (/^[=+\-@\t\r]/.test(s)) s = "'" + s; return '"' + s.replace(/"/g, '""') + '"'; };
  const csv = ["date,start,end,account,program,detail,site,address,port,protocol,bytes up,bytes down,network,notes"].concat(rows.map(r =>
    [args.day, clock(r.start), clock(r.end), r.user, r.app, r.detail, r.host, r.ip, r.port, r.proto, r.up, r.down, r.iface, r.flags].map(safe).join(","))).join("\r\n");
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([csv], {type:"text/csv"}));
  a.download = "feather-network-" + args.day + ".csv";
  document.body.appendChild(a);
  a.click();
  a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 10000);
}
PAGES.network = {title:"Network", back:"now", load:loadNet, sig:() => JSON.stringify(NET.data && [NET.data.up, NET.data.down, NET.data.conns, NET.data.alerts.list.length, NET.data.alerts.unseen, NET.data.live && NET.data.live.list.length, NET.total]),
  html() {
    const d = NET.data;
    if (!d) return empty("Loading…");
    const m = S.monitor || {};
    return '<div class="sub"><span class="dot ' + (m.recording ? "on" : "bad") + '"></span>' + (m.recording ? "Recording" : "Not recording. Check the computer is on.") + (d.live && d.live.tunnels.length ? " · VPN link on: " + esc(d.live.tunnels.join(", ")) : "") + '</div>' +
      seg("nuser", [["child","Your child"],["all","Everything"]], NET.user).replace('class="seg"', 'class="seg" style="margin:0"') +
      dayRow(NET.day) +
      '<div class="group pad"><div class="muted">Data used</div><div class="big">' + size(d.up + d.down) + '</div><div class="muted">↓ ' + size(d.down) + ' · ↑ ' + size(d.up) + ' · ' + d.conns + ' connections · ' + d.lookups + ' name lookups</div>' + bars(d.hours, size) + '</div>' +
      seg("npart", [["alerts","Alerts" + (d.alerts.unseen ? " (" + d.alerts.unseen + ")" : "")],["now","Now"],["apps","Apps"],["sites","Sites"],["log","Log"]], NET.part) +
      (NET.part === "log" ? seg("ntime", WHOLE, NET.from + "-" + NET.to) : "") +
      (["apps","sites","log"].includes(NET.part) ? searchBox(NET.q, "Search a site, program or address") : "") +
      '<div id="list">' + netList() + '</div>' +
      foot("You see the site's name, never the page, search or message: encrypted traffic is not opened. Not seen: what a website does for you on its own servers (a web proxy shows only as that website), other phones and computers, and anything done after starting this computer from another disk. History is kept " + d.keep + " days.");
  },
  wire(el) {
    wireSegs(el, async (id, v) => {
      if (id === "nuser") NET.user = v;
      if (id === "npart") { NET.part = v; NET.q = ""; }
      if (id === "ntime") { [NET.from, NET.to] = v.split("-").map(Number); }
      NET.pages = 1;
      draw(true);
      await loadNet();
      draw(true);
    });
    on(el, "[data-day]", () => pickDay(NET.day, NET.data.days, async d => { NET.day = d === today() ? "" : d; NET.pages = 1; await loadNet(); draw(true); }));
    wireSearch(el, NET, loadNet, netList);
    wireList(el);
  }};

/* ---------- the computer ---------- */
async function loadPerf() {
  if (PERF.part === "now") {
    const d = await api("system");
    if (d.warm) { PERF.hist.push([d.cpu, d.mem_used / Math.max(1, d.mem_total) * 100]); if (PERF.hist.length > 60) PERF.hist.shift(); }
    PERF.data = d;
    return;
  }
  const args = {day:PERF.day || today(), user:PERF.user, q:PERF.q, from:PERF.from, to:PERF.to};
  let rows = [], first = null;
  for (let p = 0; p < PERF.pages; p++) {
    const got = await api("procs", Object.assign({offset:p * 100}, args));
    first = first || got;
    rows = rows.concat(got.rows);
    if (rows.length >= got.total) break;
  }
  PERF.log = Object.assign(first, {rows});
}
const line = (values, colour) => values.length < 2 ? "" : '<polyline fill="none" stroke="' + colour + '" stroke-width="2" points="' + values.map((v, i) => (i * 300 / 59).toFixed(1) + "," + (78 - Math.min(100, v) * .76).toFixed(1)).join(" ") + '"/>';
const meter = p => '<div class="meter thin"><i style="width:' + Math.min(100, p) + '%"></i></div>';
function perfNow() {
  const d = PERF.data;
  if (!d) return empty("Looking at the computer…");
  const mine = d.procs.filter(p => PERF.user === "all" || p.user === "child");
  const by = {cpu:p => p.cpu, mem:p => p.mem, ran:p => p.ran}[PERF.sort];
  const sorted = mine.slice().sort((a, b) => by(b) - by(a)), shownRows = PERF.all ? sorted : sorted.slice(0, 25);
  return '<div class="stats"><div><b>' + (d.warm ? d.cpu.toFixed(0) + "%" : "…") + '</b><span>Processor' + (d.temp ? " · " + d.temp + " °C" : "") + '</span></div><div><b>' + size(d.mem_used) + '</b><span>Memory of ' + size(d.mem_total) + '</span></div>' +
      '<div><b>' + size(d.disk_free) + '</b><span>Free disk of ' + size(d.disk_total) + '</span></div><div><b>' + hm(d.up) + '</b><span>On for</span></div></div>' +
    '<div class="group pad"><div class="legend"><span><i style="background:var(--tint)"></i>Processor</span><span><i style="background:#0a84ff"></i>Memory</span><span class="muted">last 3 minutes</span></div><svg class="spark" viewBox="0 0 300 80" preserveAspectRatio="none">' +
      line(PERF.hist.map(h => h[0]), "var(--tint)") + line(PERF.hist.map(h => h[1]), "#0a84ff") + '</svg>' +
      '<div class="cores">' + d.cores.map((c, i) => '<div><span>Core ' + (i + 1) + ' · ' + c + '%</span>' + meter(c) + '</div>').join("") + '</div></div>' +
    group(cell({title:"Swap", value:d.swap_total ? size(d.swap_used) + " of " + size(d.swap_total) : "None"}) +
      (d.home.total && d.home.total !== d.disk_total ? cell({title:"Home disk free", value:size(d.home.free) + " of " + size(d.home.total)}) : "") +
      cell({title:"Disk reading · writing", value:size(d.read_rate) + "/s · " + size(d.write_rate) + "/s"}) +
      cell({title:"Network down · up", value:size(d.rx_rate) + "/s · " + size(d.tx_rate) + "/s"}) +
      cell({title:"Load (1, 5, 15 min)", value:d.load.map(x => x.toFixed(2)).join(" · ")})) +
    head("Running now") + seg("psort", [["cpu","Processor"],["mem","Memory"],["ran","Running time"]], PERF.sort).replace('class="seg"', 'class="seg" style="margin-top:0"') +
    seg("puser", [["child","Your child"],["all","Everything"]], PERF.user) +
    (sorted.length ? group(shownRows.map(p => '<div class="cell"><span class="grow">' + esc(p.name) + '<small>' + (p.detail ? esc(p.detail) + " · " : "") + who(p.user) + ' · running ' + span(p.ran) + (p.state === "T" ? " · paused" : "") + '</small></span><span class="value small">' + p.cpu.toFixed(1) + '%<br>' + size(p.mem) + '</span></div>').join("")) +
      (sorted.length > 25 ? group(cell({title:PERF.all ? "Show the top 25" : "Show all " + sorted.length, attr:"data-all", cls:"tint"})) : "") : empty("Your child is running nothing right now.")) +
    foot("Looked at only while this page is open, every three seconds. Memory shared between programs is counted in each of them.");
}
function perfRows() {
  const d = PERF.log;
  if (!d) return empty("Loading…");
  const rows = d.rows.filter(r => PERF.small || r.count === 1);
  return (d.top.length && !PERF.q ? head("Most running time") + group(d.top.slice(0, 6).map(t => '<div class="cell"><span class="grow">' + esc(t.name) + meter(t.dur / Math.max(1, d.top[0].dur) * 100) + '</span><span class="value">' + hm(t.dur) + '</span></div>').join("")) : "") +
    head("Ended programs") + group('<label class="cell"><span class="grow">Show short programs<small>Under 5 seconds, one line a minute for each</small></span><input type="checkbox" class="switch" id="small"' + (PERF.small ? " checked" : "") + '></label>') +
    (rows.length ? group(rows.map(r => '<div class="cell"><span class="grow">' + esc(r.name) + (r.count > 1 ? " × " + r.count : "") + '<small>' + (r.detail ? esc(r.detail) + " · " : "") + who(r.user) + '<br>' + clock(r.start) + " to " + clock(r.end) + '</small></span><span class="value small">' + span(r.count > 1 ? r.dur : r.end - r.start >= 1 ? r.end - r.start : r.dur) + (r.cpu >= 1 ? '<br>' + span(r.cpu) + ' CPU' : "") + '</span></div>').join(""))
      : empty("Nothing to show for these choices.")) +
    (d.total > d.rows.length ? group(cell({title:"Show older (" + (d.total - d.rows.length) + " left)", attr:"data-more", cls:"tint"})) : "");
}
PAGES.computer = {title:"Computer", back:"now", load:loadPerf, sig:() => PERF.part === "now" ? String(PERF.data && PERF.data.at) : JSON.stringify(PERF.log && PERF.log.total),
  html() {
    const top = seg("ppart", [["now","Now"],["past","History"]], PERF.part).replace('class="seg"', 'class="seg" style="margin:0 0 4px"');
    if (PERF.part === "now") return top + perfNow();
    return top + dayRow(PERF.day) + seg("huser", [["child","Your child"],["all","Everything"]], PERF.user) + seg("htime", WHOLE, PERF.from + "-" + PERF.to) + searchBox(PERF.q, "Search a program") +
      '<div id="list">' + perfRows() + '</div>' +
      foot("The system itself notes each program as it ends, so very short ones are counted too. Programs still open are under Now. History is kept " + (PERF.log ? PERF.log.keep : 30) + " days.");
  },
  wire(el) {
    wireSegs(el, async (id, v) => {
      if (id === "ppart") PERF.part = v;
      if (id === "psort") { PERF.sort = v; draw(true); return; }
      if (id === "puser" || id === "huser") PERF.user = v;
      if (id === "htime") { [PERF.from, PERF.to] = v.split("-").map(Number); }
      PERF.pages = 1;
      draw(true);
      await loadPerf();
      draw(true);
    });
    on(el, "[data-all]", () => { PERF.all = !PERF.all; draw(true); });
    on(el, "[data-day]", () => pickDay(PERF.day, PERF.log.days, async d => { PERF.day = d === today() ? "" : d; PERF.pages = 1; await loadPerf(); draw(true); }));
    on(el, "#small", i => { PERF.small = i.checked; draw(true); }, "change");
    wireSearch(el, PERF, loadPerf, perfRows);
    wireList(el);
  }};
/* ---------- the child's files ---------- */
const FILES = {part:"log", day:"", q:"", from:0, to:24, rows:[], total:0, pages:1, path:"Home", list:null, days:[], keep:30};
async function loadFiles() {
  if (FILES.part === "browse") { FILES.list = await api("files_list", {path:FILES.path}); return; }
  let rows = [], total = 0;
  for (let p = 0; p < FILES.pages; p++) {
    const got = await api("files_log", {day:FILES.day || today(), q:FILES.q, from:FILES.from, to:FILES.to, offset:p * 100});
    rows = rows.concat(got.rows);
    total = got.total;
    FILES.days = got.days;
    FILES.keep = got.keep;
    if (rows.length >= total) break;
  }
  FILES.rows = rows;
  FILES.total = total;
}
const ACTIONS = {opened:["globe","#8e8e93"], created:["plus","#34c759"], changed:["pen","#0a84ff"], saved:["pen","#0a84ff"], renamed:["pen","#5856d6"], moved:["send","#af52de"], copied:["rules","#ff9500"],
  "deleted":["trash","#ff3b30"], "moved to the bin":["trash","#ff9500"], "restored from the bin":["restart","#34c759"], drive:["update","#5856d6"]};
function fileRow(r) {
  const key = r.action.replace(" (folder)", ""), look = ACTIONS[key] || (key.startsWith("copied") ? ACTIONS.copied : key.startsWith("created") ? ACTIONS.created : key.startsWith("deleted") ? ACTIONS.deleted : ACTIONS.drive);
  return '<div class="cell ic">' + tile(look[0], look[1]) + '<span class="grow">' + esc(r.path) + '<small>' + esc(r.action.charAt(0).toUpperCase() + r.action.slice(1)) + (r.other ? (r.action.startsWith("renamed") ? " was " : " from ") + esc(r.other) : "") +
    '<br>' + clock(r.at) + ' · ' + esc(r.app) + (r.user === "child" ? "" : " · " + who(r.user)) + (r.size >= 0 ? " · " + size(r.size) : "") + '</small></span></div>';
}
const filesLogList = () => (FILES.rows.length ? group(FILES.rows.map(fileRow).join("")) + (FILES.total > FILES.rows.length ? group(cell({title:"Show older (" + (FILES.total - FILES.rows.length) + " left)", attr:"data-more", cls:"tint"})) : "") : empty("No file activity for these choices."));
function browse() {
  const l = FILES.list;
  if (!l) return empty("Loading…");
  const up = FILES.path.includes("/") && FILES.path !== "Home/.local/share/Trash/files";
  const now = FILES.path === "Home/.local/share/Trash/files" ? "Bin" : FILES.path.split("/")[0];
  return group(cell({icon:"folder", colour:"#0a84ff", title:"Looking in", value:esc(now === "Home" ? "Home folder" : now), attr:"data-root", chev:true})) +
    head(esc(FILES.path === "Home/.local/share/Trash/files" ? "Bin" : FILES.path.split("/").pop() === "Home" ? "Home folder" : FILES.path.split("/").pop()), up ? '<button type="button" class="barbtn" data-up>Up</button>' : "") +
    (l.missing ? empty("This folder is not there now.") : l.rows.length ? group(l.rows.slice().sort((a, b) => b.dir - a.dir || a.name.localeCompare(b.name)).map(f =>
      cell({icon:f.dir ? "folder" : "file", colour:f.dir ? "#3ea6ff" : "#8e8e93", title:esc(f.name), sub:(f.dir ? "Folder" : size(f.size)) + " · " + when(f.at), attr:'data-f="' + esc(f.name) + '" data-dir="' + (f.dir ? 1 : "") + '"', chev:true})).join("")) +
      (l.total > l.rows.length ? foot("The first " + l.rows.length + " of " + l.total + " are shown.") : "") : empty("Empty."));
}
function showFile(name) {
  const path = FILES.path + "/" + name;
  api("files_get", {path}).then(f => {
    const ext = name.toLowerCase().split(".").pop();
    const images = {jpg:"image/jpeg", jpeg:"image/jpeg", png:"image/png", gif:"image/gif", webp:"image/webp", bmp:"image/bmp"};
    const bytes = () => Uint8Array.from(atob(f.data), c => c.charCodeAt(0));
    const text = ["txt","md","log","csv","json","xml","ini","conf","py","sh","js","html","css","c","cpp","h","java","yml","yaml"].includes(ext);
    // shown only as a picture or as plain text, never run as a page
    const body = images[ext] ? '<img class="preview" alt="" src="data:' + images[ext] + ';base64,' + f.data + '">' : text ? '<pre class="preview">' + esc(new TextDecoder().decode(bytes())) + '</pre>' : empty("This kind of file is not shown here. You can save a copy to look at it.");
    openSheet({draw:() => ({title:esc(name), right:'<button class="barbtn strong" data-save-file>Save a copy</button>', body:body + foot(size(f.size))}),
      wire:el => on(el, "[data-save-file]", () => { const a = document.createElement("a"); a.href = URL.createObjectURL(new Blob([bytes()], {type:"application/octet-stream"})); a.download = name; document.body.appendChild(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 10000); })});
  }).catch(e => toast(e.message));
}
PAGES.files = {title:"Files", back:"now", load:loadFiles, sig:() => FILES.part === "log" ? "log" + FILES.total : JSON.stringify(FILES.list),
  html() {
    const top = seg("fpart", [["log","Activity"],["browse","Browse"]], FILES.part).replace('class="seg"', 'class="seg" style="margin:0 0 4px"');
    if (FILES.part === "browse") return top + browse() + foot("You see names, sizes and dates, and can open pictures and text up to 8 MB.");
    return top + dayRow(FILES.day) + seg("ftime", WHOLE, FILES.from + "-" + FILES.to) + searchBox(FILES.q, "Search a file, folder or program") + '<div id="list">' + filesLogList() + '</div>' +
      foot("Covers your child's folders and drives, whichever program did it. Not covered: hidden settings and cache folders, a program's own temporary files, changes while the computer runs from another disk, and what was read inside an already open file. Kept " + FILES.keep + " days.");
  },
  wire(el) {
    wireSegs(el, async (id, v) => {
      if (id === "fpart") FILES.part = v;
      if (id === "ftime") { [FILES.from, FILES.to] = v.split("-").map(Number); }
      FILES.pages = 1;
      draw(true);
      await loadFiles();
      draw(true);
    });
    const go = async path => { FILES.path = path; await loadFiles(); draw(true); };
    on(el, "[data-root]", () => picker("Looking in", FILES.list.roots.map(r => [r, r === "Home" ? "Home folder" : r]).concat([["Home/.local/share/Trash/files", "Bin"]]), FILES.path.split("/")[0], go));
    on(el, "[data-up]", () => go(FILES.path.slice(0, FILES.path.lastIndexOf("/"))));
    on(el, "[data-f]", b => b.dataset.dir ? go(FILES.path + "/" + b.dataset.f) : showFile(b.dataset.f));
    on(el, "[data-day]", () => pickDay(FILES.day, FILES.days, async d => { FILES.day = d === today() ? "" : d; FILES.pages = 1; await loadFiles(); draw(true); }));
    wireSearch(el, FILES, loadFiles, filesLogList);
    wireList(el);
  }};
setInterval(async () => {
  if (!S || document.hidden || tab !== "computer" || PERF.part !== "now" || stack.length) return;
  try { await loadPerf(); draw(true); } catch (e) { toast(e.message); }
}, 3000);
