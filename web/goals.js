"use strict";
/* Time and coin controls, goals with rewards, and the quests a parent can change. Loaded after apps.js. */

/* ---------- raise or lower screen time, game time and coins ---------- */
const COIN_NAME = {g:"gold", s:"silver", b:"bronze"};
// time added by hand past a maximum is asked about first, and is for that day or that week only
function askPast(minutes, run) {
  const at = Math.max(S.limit, S.used);
  if (at + minutes * 60 <= S.day_max) return run(false);
  const room = Math.max(0, Math.floor((S.day_max - at) / 60)), week = (S.maxima || {}).screen_week_binds;
  actions(week ? "That goes past this week's maximum of " + hm(S.settings.week_max * 60) + ". The extra is for this week only."
               : "That goes past today's maximum of " + hm(S.day_max) + ". The extra is for today only.",
    [{text:"Add all " + minutes + " minutes", run:() => run(true)}].concat(room ? [{text:"Add " + room + " minutes, up to the maximum", run:() => run(false)}] : []));
  return Promise.resolve(true);
}
function askPastGame(minutes, run) {
  const m = S.maxima || {};
  if (S.game_left + minutes * 60 <= m.game_room) return run({});
  actions("That goes past the most game time " + (m.game_week_binds ? "for this week." : "for today."),
    [{text:"Allow all " + minutes + " minutes " + (m.game_week_binds ? "this week" : "today"), run:() => run({over:true})}, {text:"Keep it for another day", run:() => run({keep:true})}]);
  return Promise.resolve(true);
}
const adjust = (what, amount) => {
  const said = (amount > 0 ? "Added " : "Took away ") + Math.abs(amount) + (what === "screen" || what === "game" ? " minutes" : " " + COIN_NAME[what]);
  if (what === "game" && amount > 0) return askPastGame(amount, how => act("adjust", Object.assign({what, amount}, how), said));
  return what === "screen" && amount > 0 ? askPast(amount, over => act("adjust", {what, amount, over}, said)) : act("adjust", {what, amount}, said);
};
const stepRow = (what, steps) => '<div class="steps">' + steps.map(n => '<button type="button" data-adj="' + what + ':' + n + '" class="' + (n < 0 ? "less" : "more") + '">' + (n > 0 ? "+" : "−") + Math.abs(n) + '</button>').join("") +
  '<button type="button" data-adjx="' + what + '" aria-label="Another amount">' + icon("pen") + '</button></div>';
function amountSheet(what) {
  const minutes = what === "screen" || what === "game", name = what === "screen" ? "Screen time" : what === "game" ? "Game time" : COIN_NAME[what][0].toUpperCase() + COIN_NAME[what].slice(1) + " coins";
  formSheet(name, "Apply", seg("dir", [["1","Add"],["-1","Take away"]], "1") + group(number("am", minutes ? "Minutes" : "How many", minutes ? 20 : 5, 1, 999)) +
    foot("It counts at once. Your child sees a short note."), v => { const n = Math.round(+v("am").value); return n > 0 ? adjust(what, n * +v("dir").dataset.value) : Promise.resolve(false); });
}
function wireAdjust(el) {
  on(el, "[data-adj]", b => { const [what, n] = b.dataset.adj.split(":"); adjust(what, +n); });
  on(el, "[data-adjx]", b => amountSheet(b.dataset.adjx));
}
const gauge = (part, all) => '<div class="meter"><i style="width:' + (all > 0 ? Math.min(100, part / all * 100) : 0) + '%"></i></div>';
const APP_NAME = {academic:"Academic", ilm:"Ilm", build:"Build", english:"English", arabic:"Arabic", typing:"Typing"};
const gameCard = () => '<div class="card"><div class="ctitle">' + tile("game", "#af52de") + 'Game time</div><div class="big">' + hm(S.game_left) + '</div><div class="muted">' + (S.game_running ? "Playing " + esc(S.game_running) : "left to play, counted only while a game is open") + ((S.maxima || {}).game_week_left >= 0 ? " · " + hm(S.maxima.game_week_left) + " left this week" : "") + '</div>' + stepRow("game", [-10, 10, 30]) + '</div>';
const coinCard = () => '<div class="card"><div class="ctitle">' + tile("coin", "#ff9500") + 'Coins</div>' + ["g", "s", "b"].map(c => '<div class="coinrow"><span class="coin ' + c + '"></span><span class="grow">' + COIN_NAME[c] + '</span><b>' + S.wallet[c] + '</b>' +
  '<button type="button" data-adj="' + c + ':-1" aria-label="Take one ' + COIN_NAME[c] + '">−</button><button type="button" data-adj="' + c + ':1" aria-label="Give one ' + COIN_NAME[c] + '">+</button><button type="button" data-adjx="' + c + '" aria-label="Another amount of ' + COIN_NAME[c] + '">' + icon("pen") + '</button></div>').join("") + '</div>';
function streakCard() {
  const by = S.by_app || {};
  return '<div class="card"><div class="ctitle">' + tile("flame", "#ff6b35") + 'Streaks</div><div class="big">' + S.streak + '<small> day' + (S.streak === 1 ? "" : "s") + ' in a row</small></div><div class="pills">' +
    Object.keys(APP_NAME).filter(a => by[a]).map(a => '<span class="' + (by[a].streak ? "lit" : "") + '">' + mark(a, "tiny") + APP_NAME[a] + ' <b>' + by[a].streak + '</b></span>').join("") + '</div></div>';
}

/* ---------- goals ---------- */
const scopeOptions = () => {
  const out = [], apps = [...new Set((S.curriculum || []).map(x => x.app))];
  apps.forEach(a => out.push(["app:" + a, "All of " + (APP_NAME[a] || a)]));
  (S.curriculum || []).forEach(x => { out.push([x.id, APP_NAME[x.app] + " › " + x.title]);
    x.modules.forEach(m => { out.push([m.id, x.title + " › " + m.title]); m.chapters.forEach(c => out.push([c.id, x.title + " › " + m.title + " › " + c.title])); }); });
  return out;
};
const moduleOptions = () => (S.curriculum || []).flatMap(x => x.modules.map(m => [m.id, x.title + " › " + m.title]));
const lessonOptions = () => (S.curriculum || []).flatMap(x => x.modules.flatMap(m => m.chapters.flatMap(c => c.topics.filter(t => t.total && t.done < t.total).map(t => [t.id, x.title + " › " + c.title + " › " + t.title]))));
let goal = null;   // the goal being written
function goalSheet() {
  const d = new Date(); d.setDate(d.getDate() + 7);
  goal = {title:"", kind:"percent", scope:"", percent:80, topics:[], due:d.toLocaleDateString("en-CA"), type:"coins", g:1, s:0, b:0, xp:50, minutes:30, text:""};
  const keep = () => { const q = s => sheets.querySelector(s); ["title", "percent", "due", "g", "s", "b", "xp", "minutes", "text"].forEach(k => { const f = q("#g-" + k); if (f) goal[k] = f.value; }); };
  const input = (k, type, hint, extra) => '<div class="cell"><input type="' + type + '" id="g-' + k + '" placeholder="' + hint + '" value="' + esc(goal[k]) + '"' + (extra || "") + '></div>';
  const num = (k, name, min, max) => '<label class="cell"><span class="grow">' + name + '</span><input type="number" inputmode="numeric" id="g-' + k + '" min="' + min + '" max="' + max + '" value="' + goal[k] + '"></label>';
  const chosen = (list, id) => (list.find(o => o[0] === id) || [0, "Choose"])[1];
  openSheet({
    draw() {
      const what = goal.kind === "lessons" ? cell({title:"Lessons", value:goal.topics.length ? goal.topics.length + " chosen" : "Choose", attr:"data-lessons", chev:true})
        : cell({title:goal.kind === "module" ? "Module" : "Of what", value:esc(chosen(goal.kind === "module" ? moduleOptions() : scopeOptions(), goal.scope)), attr:"data-scope", chev:true}) +
          (goal.kind === "percent" ? num("percent", "Reach this percent", 1, 100) : "");
      const reward = goal.type === "coins" ? num("g", "Gold", 0, 20) + num("s", "Silver", 0, 50) + num("b", "Bronze", 0, 200) : goal.type === "xp" ? num("xp", "XP", 5, 1000)
        : goal.type === "text" ? input("text", "text", "For example, pick Friday dinner", ' maxlength="120"') : num("minutes", "Minutes", 5, 240);
      return {title:"New goal", left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Set</button>',
        body:group(input("title", "text", "Name, for example Finish plants", ' maxlength="80"')) +
          label("Your child has to") + seg("kind", [["percent","Reach a percent"],["module","Finish a module"],["lessons","Finish lessons"]], goal.kind) + group(what) +
          label("By") + group(input("due", "date", "", ' min="' + today() + '"')) +
          label("Reward") + seg("type", [["coins","Coins"],["xp","XP"],["screen","Screen"],["game","Game"],["text","Other"]], goal.type) + group(reward) +
          foot("Feather gives the reward itself, once. If the day passes first, the goal just ends; nothing is taken away. Screen time waits for an hour when it can be used.")};
    },
    seg:(id, v) => { keep(); goal[id] = v; if (id === "kind") goal.scope = ""; drawSheet(true); },
    wire(el) {
      on(el, "[data-scope]", () => { keep(); picker(goal.kind === "module" ? "Module" : "Of what", goal.kind === "module" ? moduleOptions() : scopeOptions(), goal.scope, v => { goal.scope = v; drawSheet(true); }); });
      on(el, "[data-lessons]", () => { keep(); tickSheet("Lessons", lessonOptions(), goal.topics); });
      on(el, "[data-ok]", async () => {
        keep();
        const reward = {type:goal.type, g:+goal.g, s:+goal.s, b:+goal.b, xp:+goal.xp, minutes:+goal.minutes, text:goal.text};
        if (await act("goal_save", {title:goal.title, kind:goal.kind, scope:goal.scope, percent:+goal.percent, topics:goal.topics, due:goal.due, reward}, "Goal set")) closeSheet();
      });
    }
  });
}
// tick several; the list is changed in place
function tickSheet(title, options, chosen) {
  openSheet({
    draw:() => ({title, left:'<span></span>', right:'<button class="barbtn strong" data-close>Done</button>',
      body:options.length ? group(options.map((o, i) => cell({title:esc(o[1]), attr:'data-t="' + i + '"', right:chosen.includes(o[0]) ? icon("check") : ""})).join("")) : empty("Every lesson is finished already.")}),
    wire:el => on(el, "[data-t]", b => { const id = options[+b.dataset.t][0], at = chosen.indexOf(id); if (at < 0) chosen.push(id); else chosen.splice(at, 1); drawSheet(true); })
  });
}
function goalCard(g) {
  const left = g.status === "done" ? "Reached" : g.status === "ended" ? "Ended" : g.days_left === 0 ? "Last day" : g.days_left + (g.days_left === 1 ? " day left" : " days left");
  return '<div class="card goal ' + g.status + '"><div class="ctitle"><span class="grow">' + esc(g.title) + '</span><span class="when">' + left + '</span></div><div class="muted">' + esc(g.what) + ' · by ' + g.due + '</div>' +
    gauge(g.have, g.need) + '<div class="muted">' + (g.counts_lessons ? g.have + " of " + g.need + " lessons" : g.have + "% of " + g.need + "%") + ' · Reward: ' + esc(g.reward) + '</div>' +
    (g.blocked ? '<p class="warn">Part of this is locked, so your child cannot finish it. Unlock it under Curriculum.</p>' : "") +
    (g.owed ? '<button type="button" class="primary" data-given="' + g.id + '">I have given it</button>' : "") +
    '<button type="button" class="pillbtn" data-gdel="' + g.id + '">Remove</button></div>';
}
PAGES.goals = {title:"Goals", right:() => '<button class="barbtn" data-gnew aria-label="New goal">' + icon("plus") + '</button>', html() {
  const list = S.goals || [];
  return (list.length ? '<div class="tiles">' + list.map(goalCard).join("") + '</div>' : empty("No goals yet. A goal has a last day, something to reach in the curriculum, and a reward you choose.")) +
    '<button type="button" class="primary" data-gnew>New goal</button>' + (S.screen_owed ? foot(S.screen_owed + " minutes of screen time from a goal are waiting until they can be used.") : "");
}, wire(el) {
  on(el, "[data-gnew]", goalSheet);
  on(el, "[data-given]", b => act("goal_given", {id:b.dataset.given}, "Marked as given"));
  on(el, "[data-gdel]", b => sure("The goal and its reward go away.", "Remove goal", () => act("goal_delete", {id:b.dataset.gdel}, "Removed")));
}};

/* ---------- quests ---------- */
const METRICS = [["lessons","Lessons finished"],["stars3","Three-star lessons"],["correct","Right answers"],["xp","XP earned"],["days","Days studied"],["balanced","Days in each of Academic, Ilm, Build"],["apps","Different apps studied"],
  ["notes","Notes read"],["classes","Classes watched"],["checks","Offline tasks approved"],["exams","Exams passed"],["trials","Code trials passed"],["programs","Days with a working program"],["reading","Days of reading"],["beat","Beat last week's XP"]];
const ANY_APP = [["any","Any app"]].concat(Object.entries(APP_NAME));
const nameOf = (list, v) => (list.find(o => o[0] === v) || [v, v])[1];
let questPart = "daily";
function questsBlock() {
  if (!S.plan) return "";
  const list = S.plan[questPart], running = new Set(((S.board || {})[questPart] || {quests:[]}).quests.map(q => q.id));
  return head("Quests") + seg("qpart", [["daily","Daily"],["weekly","Weekly"],["monthly","Monthly"]], questPart) +
    group(list.map(q => cell({icon:"flag", colour:q.on ? "#34c759" : "#8e8e93", title:esc(q.title), sub:nameOf(METRICS, q.metric) + " · " + nameOf(ANY_APP, q.app) + (q.pin ? " · always" : "") + (running.has(q.id) ? " · running now" : "") + (q.on ? "" : " · off"),
      attr:'data-quest-edit="' + q.id + '"', chev:true})).join("") + cell({title:"Add a " + questPart + " quest", attr:'data-quest-edit=""', cls:"tint"})) +
    group(cell({title:"Put the default quests back", attr:"data-quest-reset", cls:"tint"})) +
    foot("Three daily, three weekly and two monthly quests run at a time, picked fresh each period from the ones that are on and can be done. Ones marked always run every time.");
}
function questEditor(id) {
  const old = S.plan[questPart].find(q => q.id === id);
  const q = old ? JSON.parse(JSON.stringify(old)) : {id:"", title:"", metric:"lessons", app:"any", target:1, xp:10, coins:{g:0, s:0, b:3}, on:true, pin:true};
  const keep = () => { const f = s => sheets.querySelector(s); if (!f("#qtitle")) return; q.title = f("#qtitle").value; q.target = +f("#qtarget").value; q.xp = +f("#qxp").value;
    ["g", "s", "b"].forEach(c => q.coins[c] = +f("#q" + c).value); q.on = f("#qon").checked; q.pin = f("#qpin").checked; };
  openSheet({
    draw:() => ({title:(old ? "Edit " : "New ") + questPart + " quest", left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Save</button>',
      body:group('<div class="cell"><input type="text" id="qtitle" maxlength="80" placeholder="What the child reads" value="' + esc(q.title) + '"></div>') +
        group(cell({title:"Counts", value:nameOf(METRICS, q.metric), attr:"data-metric", chev:true}) + cell({title:"In", value:nameOf(ANY_APP, q.app), attr:"data-app", chev:true}) + number("qtarget", "Target", q.target, 1, 5000)) +
        (q.metric === "beat" ? foot("The target is worked out from last week's XP.") : "") +
        label("Pays") + group(number("qxp", "XP", q.xp, 0, 500) + number("qg", "Gold coins", q.coins.g || 0, 0, 5) + number("qs", "Silver coins", q.coins.s || 0, 0, 20) + number("qb", "Bronze coins", q.coins.b || 0, 0, 50)) +
        group('<label class="cell"><span class="grow">On</span><input type="checkbox" class="switch" id="qon"' + (q.on ? " checked" : "") + '></label><label class="cell"><span class="grow">Always running<small>Otherwise it takes its turn</small></span><input type="checkbox" class="switch" id="qpin"' + (q.pin ? " checked" : "") + '></label>') +
        (old ? group(cell({title:"Remove quest", attr:"data-gone", cls:"center red"})) : "")}),
    wire(el) {
      on(el, "[data-metric]", () => { keep(); picker("Counts", METRICS, q.metric, v => { q.metric = v; drawSheet(true); }); });
      on(el, "[data-app]", () => { keep(); picker("In which app", ANY_APP, q.app, v => { q.app = v; drawSheet(true); }); });
      on(el, "[data-ok]", async () => { keep(); if (await act("quest_plan", {period:questPart, id:q.id, title:q.title, metric:q.metric, app:q.app, target:q.target, xp:q.xp, g:q.coins.g, s:q.coins.s, b:q.coins.b, on:q.on, pin:q.pin}, "Saved")) closeSheet(); });
      on(el, "[data-gone]", () => sure("It stops being offered.", "Remove quest", async () => { if (await act("quest_plan_delete", {period:questPart, id:q.id}, "Removed")) closeSheet(); }));
    }
  });
}
function wireQuests(el) {
  wireSegs(el, (seg, v) => { if (seg === "qpart") { questPart = v; draw(true); } });
  on(el, "[data-quest-edit]", b => questEditor(b.dataset.questEdit));
  on(el, "[data-quest-reset]", () => sure("Your changes to the quests are undone.", "Put defaults back", () => act("quest_plan_reset", {}, "Defaults are back")));
}

/* ---------- streaks, rank and curriculum progress on the Progress page ---------- */
// Every path the child walks, and how much of it has turned gold.
function goldBlock() {
  const rows = [];
  for (const app of Object.keys(S.learn || {})) for (const x of (S.learn[app].subjects || [])) {
    let total = 0, done = 0, gold = 0, some = 0;
    for (const c of x.chapters) for (const t of c.topics) {
      const steps = [t.video, t.note, t.practice].filter(Boolean).map(p => ({done: !!(p.done || p.read), level: p.revised || 0}))
        .concat((t.checks || []).map(k => ({done: k.state === "approved", level: 3})));
      for (const s of steps) { total++; if (s.done) { done++; if (s.level >= 3) gold++; else if (s.level) some++; } }
    }
    if (done) rows.push('<div class="cell">' + mark(app) + '<span class="grow">' + esc(x.title) + '<small>' + APP_NAME[app] + ' · ' + done + ' of ' + total + ' steps done · ' +
      gold + ' fully gold · ' + some + ' being revised</small><div class="goldbar" role="img" aria-label="' + gold + ' of ' + total + ' steps fully gold"><i class="full" style="width:' +
      (gold / total * 100) + '%"></i><i class="some" style="width:' + (some / total * 100) + '%"></i><i class="plain" style="width:' + ((done - gold - some) / total * 100) + '%"></i></div></span></div>');
  }
  return head("Gold on the path") + (rows.length ? group(rows.join("")) : empty("Nothing finished yet.")) +
    foot("A finished step turns fully gold after it is done again on three later days. Offline study you have approved is gold at once.");
}
function appProgressBlock() {
  const by = S.by_app || {}, league = S.league || {};
  return head("Each app") + '<div class="tiles">' + Object.keys(APP_NAME).filter(a => by[a]).map(a => '<div class="card"><div class="ctitle">' + mark(a, "small") + '<span class="grow">' + APP_NAME[a] + '</span><span class="when">' + by[a].streak + ' day streak</span></div>' +
    gauge(by[a].into, by[a].need) + '<div class="muted">Level ' + by[a].level + ' · ' + by[a].week_xp + ' XP this week on ' + by[a].week_days + ' days</div></div>').join("") + '</div>' +
    (league.name ? group(cell({icon:"chart", colour:"#4a6078", title:"Weekly league: " + league.name, sub:league.xp + " of " + league.target + " XP this week to reach " + league.next})) : "") +
    head("Curriculum") + ((S.curriculum || []).length ? group((S.curriculum || []).map(x => '<div class="cell">' + mark(x.app) + '<span class="grow">' + esc(x.title) + '<small>' + APP_NAME[x.app] + ' · ' + x.done + " of " + x.total + ' done</small>' + pbar(x) + '</span></div>').join("")) : empty("Nothing yet."));
}
