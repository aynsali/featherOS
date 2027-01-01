"use strict";
/* Prayers: what the child answered, what waits for a parent, the settings, and everything that is blocked now. */

const PSTATE = {ontime:"On time", qadha:"Qadha", missed:"Missed", excused:"Excused", "":"Not answered"};
const PCOLOUR = {ontime:"#34c759", qadha:"#ff9500", missed:"#ff3b30", excused:"#8e8e93", "":"#5856d6"};
const salah = () => S.salah || {on:false, today:[], review:[], news:[], history:[], missed:[], settings:null};
const prayerCount = () => { const p = salah(); return p.on ? (p.review || []).length : 0; };
const dayWords = d => d === S.day ? "Today" : new Date(d + "T12:00:00").toLocaleDateString("en-GB", {weekday:"short", day:"numeric", month:"short"});
const hhmm = at => new Date(at * 1000).toLocaleTimeString("en-GB", {hour:"2-digit", minute:"2-digit"});

// one prayer of one day; pressing it gives the parent's word
const skyOf = key => "sky-" + (["fajr", "dhuhr", "asr", "maghrib", "isha"].includes(key) ? key : "dhuhr");
function prayerCell(r) {
  const late = r.state && r.late ? ", chosen after its time" : "";
  const who = r.by === "parent" ? "set by you" : r.by === "child" ? "your child's answer" + late : r.running ? "its time is running" : "no answer yet";
  const waiting = r.review === "waiting";
  const press = '<button type="button" class="pillbtn" data-pset="' + r.date + " " + r.key + '">' + (r.state ? "Change" : "Mark") + '</button>';
  return cell({art:skyOf(r.key), cls:waiting ? "stack" : "", title:esc(r.name) + " · " + dayWords(r.date),
    sub:'<b class="said" style="color:' + PCOLOUR[r.state] + '">' + PSTATE[r.state] + '</b> · ' + esc(who) + (waiting ? " · waiting for you" : ""),
    right:waiting ? '<span class="acts">' + press + '<button type="button" class="pillbtn main" data-pok="' + r.date + " " + r.key + '">Agree</button></span>' : press});
}
function prayerSheet(date, key) {
  const name = (salah().today.find(r => r.key === key) || {name:key}).name;
  openSheet({
    draw:() => ({title:name + " · " + dayWords(date), left:'<button class="barbtn" data-close>Cancel</button>',
      body:group(["ontime", "qadha", "missed", "excused"].map(s => cell({title:'<b class="said" style="color:' + PCOLOUR[s] + '">' + PSTATE[s] + '</b>', attr:'data-is="' + s + '"'})).join("")) +
        foot("If your child's answer was better than what happened, coins are taken. Missed closes Build and games until it is made up.")}),
    wire:el => on(el, "[data-is]", async b => { if (await act("salah_set", {date, key, state:b.dataset.is}, "Saved")) closeSheet(); })
  });
}
function wirePrayerRows(el) {
  on(el, "[data-pset]", b => prayerSheet(...b.dataset.pset.split(" ")));
  on(el, "[data-pok]", b => { const [date, key] = b.dataset.pok.split(" "); act("salah_ok", {date, key}, "Agreed"); });
  on(el, "[data-seen]", () => act("salah_seen", {}, "Marked as seen"));
}
// on the Home page: what is new and what waits
function prayerBanner() {
  const p = salah(), news = p.news || [];
  if (!p.on || (!news.length && !prayerCount() && !(p.missed || []).length)) return "";
  const lines = news.slice(-3).reverse().map(n => cell({title:esc(n.text), sub:when(n.at)}));
  const missed = (p.missed || []).length;
  return head("Prayers", '<button type="button" class="pillbtn" data-go="prayers">Open</button>') +
    group((missed ? cell({art:skyOf(p.missed[0].key), title:missed + (missed === 1 ? " prayer is missed" : " prayers are missed"), sub:"Build and games are closed", attr:'data-go="prayers"', chev:true}) : "") +
      (prayerCount() ? cell({art:skyOf(p.review[0].key), title:prayerCount() + " waiting for you", attr:'data-go="prayers"', chev:true}) : "") + lines.join("") +
      (news.length ? cell({title:"Mark as seen", attr:"data-seen", cls:"tint"}) : ""));
}

const MODE_WORDS = {self:"Your child answers each prayer. You see everything and can change it.",
  partial:"Your child answers, and every answer waits for your check before it is paid.",
  full:"Only you mark prayers. Your child cannot tick them."};
const HMONTHS = ["Muharram","Safar","Rabi al-Awwal","Rabi al-Thani","Jumada al-Ula","Jumada al-Thani","Rajab","Shaban","Ramadan","Shawwal","Dhul Qadah","Dhul Hijjah"];
let pdraft = null;   // settings being edited
const psave = async (args, said) => { if (await act("salah_save", args, said || "Saved")) { pdraft = null; draw(true); } };

function prayerSettings() {
  const c = pdraft, num = (key, name, sub) => '<label class="cell"><span class="grow">' + name + (sub ? '<small>' + sub + '</small>' : "") + '</span><input type="number" data-pn="' + key + '" value="' + c[key] + '" step="' + (key === "lat" || key === "lng" ? "0.0001" : key.endsWith("angle") ? "0.5" : "1") + '"></label>';
  const toggle = (key, name, sub) => '<label class="cell"><span class="grow">' + name + '<small>' + sub + '</small></span><input type="checkbox" class="switch" data-pb="' + key + '"' + (c[key] ? " checked" : "") + '></label>';
  const h = salah().hijri || {}, month = h.year + "-" + h.month, shift = (c.hijri || {})[month] || 0;
  return label("How prayers are answered") + seg("pmode", [["self","Child"],["partial","Child, you check"],["full","Only you"]], c.mode) + foot(MODE_WORDS[c.mode]) +
    label("Place and method") + group('<label class="cell"><span class="grow">Place</span><input type="text" data-pt="place" value="' + esc(c.place) + '" maxlength="60"></label>' +
      num("lat", "Latitude") + num("lng", "Longitude") + num("fajr_angle", "Fajr angle", "18 is the University of Karachi method") + num("isha_angle", "Isha angle")) +
    seg("pasr", [["2","Asr: Hanafi"],["1","Asr: other schools"]], String(c.asr)) +
    label("Add or take away minutes") + group(["Fajr","Dhuhr","Asr","Maghrib","Isha"].map((n, i) => '<label class="cell"><span class="grow">' + n + '</span><input type="number" min="-30" max="30" data-shift="' + i + '" value="' + c.shift[i] + '"></label>').join("")) +
    foot("Compare with the timetable of your mosque, and add minutes where it differs.") +
    label("Hijri date") + group('<div class="cell"><span class="grow">' + (h.day || "") + " " + (h.name || "") + " " + (h.year || "") + '<small>Move ' + (HMONTHS[h.month - 1] || "this month") + ' for the moon sighting</small></span></div>') +
    seg("phij", [["-2","−2"],["-1","−1"],["0","As calculated"],["1","+1"],["2","+2"]], String(shift)) +
    group(toggle("hijri_at_maghrib", "New Hijri day at Maghrib", "Otherwise it changes at midnight") + toggle("browser", "A missed prayer also closes the browser", "Build and games are always closed")) +
    label("Rewards") + group(num("reward_xp", "XP for a prayer on time") + num("reward_coins", "Coins for a prayer on time", "In bronze: 10 is one silver") +
      num("day_xp", "XP for all five in a day") + num("day_coins", "Coins for all five in a day") + num("week_coins", "Coins for seven such days")) +
    label("Costs, in bronze coins") + group(num("qadha_cost", "Praying it as qadha") + num("decay_first", "Missed: taken at once") + num("decay_rate", "Missed: taken each minute", "Only while the desktop is in use") +
      num("false_cost", "An answer you had to correct")) +
    '<button class="primary" data-psave>Save prayer settings</button>';
}

PAGES.prayers = {title:"Prayers", sig:() => JSON.stringify([salah().today, salah().review, salah().news, salah().history, salah().settings, sub.prayers]), html() {
  const p = salah(), part = sub.prayers || "today";
  if (!p.on) return '<div class="take"><div class="grow"><b>Prayers are off</b>When on, the computer asks about each prayer, rewards prayers on time and closes Build and games after a missed one. Counting starts with the next prayer.</div>' +
    '<button type="button" class="btn main big-btn" data-pon>Switch on</button></div>';
  const top = seg("psec", [["today","Today"],["history","History"],["settings","Settings"]], part);
  if (part === "settings") {
    if (!pdraft) pdraft = JSON.parse(JSON.stringify(p.settings));
    return top + prayerSettings() + group(cell({title:"Switch prayers off", attr:"data-poff", cls:"center red"}));
  }
  if (part === "history") {
    const rows = p.history.flatMap(d => d.rows), month = S.day.slice(0, 7), of = (list, s) => list.filter(r => r.state === s).length;
    const mine = rows.filter(r => r.date.startsWith(month));
    return top + '<div class="stats" style="grid-template-columns:1fr 1fr 1fr">' + ["ontime","qadha","missed"].map(s => '<div><b>' + of(mine, s) + '</b><span>' + PSTATE[s] + ' this month</span></div>').join("") + '</div>' +
      (p.history.length ? p.history.map(d => head(dayWords(d.date)) + group(d.rows.map(prayerCell).join(""))).join("") : empty("Nothing yet."));
  }
  const review = p.review || [], news = p.news || [];
  return top +
    (review.length ? head("Waiting for you") + group(review.map(prayerCell).join("")) : "") +
    head("Today · " + esc(p.place) + " · " + p.hijri.day + " " + p.hijri.name + " " + p.hijri.year) +
    group(p.today.map(r => r.start * 1000 > Date.now() ? cell({art:skyOf(r.key), cls:"later", title:esc(r.name), sub:"At " + hhmm(r.start)}) : prayerCell(r)).join("")) +
    (p.missed.length ? head("Missed and not made up") + group(p.missed.map(prayerCell).join("")) : "") +
    (news.length ? head("New answers", '<button type="button" class="pillbtn" data-seen>Mark as seen</button>') + group(news.slice().reverse().map(n => cell({title:esc(n.text), sub:when(n.at)})).join("")) : "") +
    foot(MODE_WORDS[p.mode]);
}, wire(el) {
  wirePrayerRows(el);
  on(el, "[data-pon]", () => psave({on:true}, "Prayers are on"));
  on(el, "[data-poff]", () => sure("Nothing a prayer closed stays closed, and nothing is asked.", "Switch prayers off", () => psave({on:false}, "Prayers are off")));
  wireSegs(el, (id, v) => {
    if (id === "psec") { sub.prayers = v; pdraft = null; draw(true); }
    else if (id === "pmode") { pdraft.mode = v; draw(true); }
    else if (id === "pasr") pdraft.asr = +v;
    else if (id === "phij") { const h = salah().hijri, month = h.year + "-" + h.month; (pdraft.hijri = pdraft.hijri || {})[month] = +v; }
  });
  on(el, "[data-pn]", i => { pdraft[i.dataset.pn] = +i.value; }, "change");
  on(el, "[data-pt]", i => { pdraft[i.dataset.pt] = i.value; }, "change");
  on(el, "[data-pb]", i => { pdraft[i.dataset.pb] = i.checked; }, "change");
  on(el, "[data-shift]", i => { pdraft.shift[+i.dataset.shift] = Math.round(+i.value) || 0; }, "change");
  on(el, "[data-psave]", () => {
    const h = salah().hijri, month = h.year + "-" + h.month, args = Object.assign({}, pdraft, {hijri_month:month, hijri_shift:(pdraft.hijri || {})[month] || 0});
    delete args.hijri; delete args.since; delete args.on;
    psave(args);
  });
}};

/* ---------- Blocked now ---------- */
const GROUPS = [["group:play","All play apps"],["group:build","All build apps"],["group:study","All study apps"],["group:tool","All other apps"]];
const LONG = [["0","No end"],["30","30 min"],["60","1 hour"],["180","3 hours"],["1440","1 day"]];
function blockSheet() {
  let what = "group:play";
  const apps = (S.apps_list || []).map(a => ["app:" + a.id, a.title || a.name || a.id]);
  openSheet({
    draw:() => ({title:"Block", left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Block</button>',
      body:group('<label class="cell"><span class="grow">What</span><select id="bwhat">' + GROUPS.concat(apps).map(o => '<option value="' + esc(o[0]) + '"' + (o[0] === what ? " selected" : "") + '>' + esc(o[1]) + '</option>').join("") + '</select></label>') +
        label("For how long") + seg("blen", LONG, "0") + group(field("bwhy", "Reason your child sees (optional)", 120))}),
    wire:el => { wireSegs(el); on(el, "[data-ok]", async () => { if (await act("block", {what:el.querySelector("#bwhat").value, minutes:+el.querySelector("#blen").dataset.value, reason:el.querySelector("#bwhy").value}, "Blocked")) closeSheet(); }); }
  });
}
PAGES.blocked = {title:"Blocked now", sig:() => JSON.stringify([S.blocks, S.study]), html() {
  const rows = S.blocks || [], who = {parent:"Blocked by you", prayer:"From a prayer"};
  return (rows.length ? group(rows.map(b => cell({icon:"stop", colour:b.by === "prayer" ? "#5856d6" : "#ff3b30", title:esc(b.name),
      sub:esc((who[b.by] || "Blocked") + (b.reason ? ": " + b.reason : "")) + " · since " + when(b.since) + (b.until ? ", until " + when(b.until) : ", no end"),
      right:'<button type="button" class="pillbtn" data-unb="' + esc(b.id) + '">Unlock</button>'})).join("")) : empty("Nothing is blocked.")) +
    ((S.study || {}).on ? group(cell({icon:"cap", colour:"#4f7cff", title:"Study mode is on", sub:"Only study apps open", attr:'data-go="studymode"', chev:true})) : "") +
    group(cell({title:"Block an app or a group", attr:"data-block", cls:"tint"})) +
    foot("Apps you switched off are listed under Apps &amp; games.");
}, wire(el) {
  on(el, "[data-unb]", b => act("unblock", {id:b.dataset.unb}, "Unlocked"));
  on(el, "[data-block]", blockSheet);
  on(el, "[data-go]", b => open_(b.dataset.go));
}};
