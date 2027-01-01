/* ---------- Feather: the child's profile and season, gifts, the token market and the rules of the long game ---------- */
const J = () => S.journey || {season:{}, rules:{}, market:[], tokens:[], gifts:[], cards:[]};
const tokenTitle = t => t.kind === "game" ? t.minutes + " minute game pass" : t.minutes + " minutes of screen time";
const coinText = c => [["g","gold"],["s","silver"],["b","bronze"]].filter(k => c[k[0]]).map(k => c[k[0]] + " " + k[1]).join(" and ");

function seasonSheet() {
  const goal = J().season.goal || {}, kind = goal.kind === "percent" ? "percent" : "steps";
  formSheet("This season's goal", "Save",
    label("Finish") + seg("gk", [["steps","A number of steps"],["percent","Part of a curriculum"]], kind) +
    group(number("gn", "Steps this season", goal.count || 90, 1, 2000)) +
    label("Or a share of") + group('<label class="cell"><span class="grow">Curriculum</span><select id="gs"><option value="">All curriculums and paths</option>' +
      (S.subjects || []).map(x => '<option value="' + x.id + '"' + (goal.subject === x.id ? " selected" : "") + '>' + esc(x.title) + '</option>').join("") + '</select></label>' + number("gp", "Percent finished", goal.percent || 80, 1, 100)) +
    foot("A step is a class watched, a note read, a practice finished or an offline task you approved. A season is three months."),
    v => act("season_save", {kind:v("gk").dataset.value, count:+v("gn").value, subject:v("gs").value, percent:+v("gp").value}, "Season goal saved"));
}
function giftSheet() {
  const caps = J().caps || {screen:30, game:30};
  formSheet("Send a gift", "Send",
    seg("gk", [["screen","Screen time"],["game","Game pass"],["coins","Coins"],["card","Card"],["own","Your own"]], "screen") +
    label("Minutes, for screen time or a game pass") + group(number("gm", "Minutes", 15, 5, 120)) + foot("Daily limits: " + caps.screen + " screen minutes and " + caps.game + " game minutes. A longer pass cannot be given.") +
    label("Coins") + group(number("ga", "How many", 5, 1, 500)) + seg("gc", COIN, "s") +
    label("Profile card") + group('<label class="cell"><span class="grow">Card</span><select id="gd">' + J().cards.filter(c => !c.open).map(c => '<option value="' + c.id + '">' + esc(c.name) + '</option>').join("") + '</select></label>') +
    label("Your own reward") + group(field("gt", "Ice cream on Friday", 60)) +
    label("A few words to go with it") + group(field("gw", "Well done this week", 120)),
    v => act("gift", {kind:v("gk").dataset.value, minutes:+v("gm").value, coin:v("gc").dataset.value, amount:+v("ga").value, card:v("gd").value, title:v("gt").value, note:v("gw").value}, "Gift sent"));
}
function priceSheet(id) {
  const t = J().market.find(m => m.id === id);
  formSheet(tokenTitle(t), "Save",
    seg("on", [["1","For sale"],["0","Not sold"]], t.on ? "1" : "0") + label("Price") +
    group(number("pg", "Gold", t.cost.g || 0, 0, 999) + number("ps", "Silver", t.cost.s || 0, 0, 999) + number("pb", "Bronze", t.cost.b || 0, 0, 999)) +
    foot("A lesson finished with three stars earns about 12 bronze. 10 bronze make a silver, 10 silver make a gold."),
    v => act("market_save", {id, on:v("on").dataset.value === "1", g:+v("pg").value, s:+v("ps").value, b:+v("pb").value}, "Saved"));
}
const RULES = [
  ["Study boost", [["boost","Double XP and coins after study"],["boost_first","Minutes of study for the first boost",5,60],["boost_step","Extra minutes for each next one",0,30],["boost_minutes","How long it lasts, minutes",1,30],["boost_per_day","Most boosts a day",0,6]]],
  ["Seasons", [["deduct","Percent taken off the next season's level",0,100],["bonus_over","Ultimate finish: percent past the goal",1,100]]],
  ["Leagues and growth", [["league","Weekly leagues"],["week_target","Weekly XP to move up (0 is automatic)",0,20000],["growth_rewards","Coins for the growth curve"],["growth_hours","Hours a day that count",1,8]]],
  ["Tokens", [["screen_cap","Screen minutes a day from tokens",0,240],["game_cap","Game minutes a day from tokens",0,240],["token_days","Tokens last this many days (0: no end)",0,365],["token_approval","Ask me before a token is used"]]]
];
function rulesSheet(at) {
  const [title, rows] = RULES[at], now = J().rules;
  formSheet(title, "Save",
    rows.map(r => r.length === 2 ? label(r[1]) + seg("r_" + r[0], [["1","On"],["0","Off"]], now[r[0]] ? "1" : "0") : group(number("r_" + r[0], r[1], now[r[0]], r[2], r[3]))).join(""),
    v => act("journey_save", Object.fromEntries(rows.map(r => [r[0], r.length === 2 ? v("r_" + r[0]).dataset.value === "1" : +v("r_" + r[0]).value])), "Saved"));
}
const ruleLine = at => RULES[at][1].map(r => r.length === 2 ? r[1] + ": " + (J().rules[r[0]] ? "on" : "off") : r[1] + ": " + J().rules[r[0]]).join(" · ");

const CHESTS = {wood:["Wooden chest", "all of today's quests"], silver:["Silver chest", "all of the week's quests"],
  gold:["Gold chest", "moving up a league"], gem:["Gem chest", "reaching the season's goal"]};
const chestLine = c => [c.g && c.g + " gold", c.s && c.s + " silver", c.b && c.b + " bronze", c.xp && c.xp + " XP", c.pass && c.pass + " minute game pass"].filter(Boolean).join(" · ") || "Empty";
function chestSheet(tier) {
  const c = S.chest_inside[tier];
  formSheet(CHESTS[tier][0], "Save",
    foot("Earned for " + CHESTS[tier][1] + ". Choose what is inside.") +
    group(number("cg", "Gold coins", c.g, 0, 500) + number("cs", "Silver coins", c.s, 0, 999) + number("cb", "Bronze coins", c.b, 0, 999) +
      number("cx", "XP", c.xp, 0, 5000) + number("cp", "Game pass minutes (0: none)", c.pass, 0, 60)) +
    foot("Chests are never sold. One already waiting keeps what it had."),
    v => act("chests_save", {tier, g:+v("cg").value, s:+v("cs").value, b:+v("cb").value, xp:+v("cx").value, pass:+v("cp").value}, "Saved"));
}

// The child's growth curve, as they see it: this week over last week, and the study of the last thirty days.
function growthCard() {
  const g = J().growth, w = 340, h = 130;
  const top = Math.ceil(Math.max(10, ...g.week, ...g.last, g.base) * 1.1);
  const x = i => (8 + i * (w - 16) / 6).toFixed(1), y = v => (h - 8 - v / top * (h - 16)).toFixed(1);
  const line = (list, colour, width) => list.length ? '<polyline fill="none" stroke="' + colour + '" stroke-width="' + width + '" stroke-linecap="round" stroke-linejoin="round" points="' +
    (list.length === 1 ? [list[0], list[0]] : list).map((v, i) => x(i) + "," + y(v)).join(" ") + '"/>' : "";
  const month = g.days.slice(-30), most = Math.max(30, ...month.map(d => d[1]));
  const bars = month.map((d, i) => '<rect x="' + (i * w / 30 + 2).toFixed(1) + '" y="' + (44 - d[1] / most * 42).toFixed(1) + '" width="' + (w / 30 - 4).toFixed(1) +
    '" height="' + Math.max(1, d[1] / most * 42).toFixed(1) + '" rx="2" fill="' + (d[0] ? "#0a84ff" : "#8e8e93") + '"/>').join("");
  const now = g.week.length ? g.week[g.week.length - 1] : 0, before = g.last.length ? g.last[Math.max(0, g.week.length - 1)] || 0 : 0;
  return head("Growth") + '<div class="card"><div class="ctitle"><span class="grow">' + now + ' points this week</span><span class="when">' + before + ' by this day last week</span></div>' +
    '<svg class="chart" viewBox="0 0 ' + w + ' ' + h + '" width="100%" role="img" aria-label="Growth this week and last week">' +
    '<line x1="8" x2="' + (w - 8) + '" y1="' + y(g.base) + '" y2="' + y(g.base) + '" stroke="#8e8e93" stroke-dasharray="4 5"/>' +
    line(g.last, "#8e8e9366", 3) + line(g.week, "#0a84ff", 4) + '</svg>' +
    '<div class="muted">Blue is this week, grey is last week, the dashed line is an ordinary week (' + g.base + ' points). Finished lessons count most, then hours studied.</div>' +
    '<svg class="chart" viewBox="0 0 ' + w + ' 46" width="100%" role="img" aria-label="Minutes studied in the last thirty days">' + bars + '</svg>' +
    '<div class="muted">Minutes studied, last 30 days. Blue days also finished a lesson.</div></div>';
}
function featherBlock() {
  const j = J(), sea = j.season;
  return head("Season " + sea.n) +
    '<div class="card"><div class="ctitle"><span class="grow">Level ' + S.level + ' · ' + esc(S.rank) + '</span><span class="when">' + sea.days_left + ' days left</span></div>' +
    '<div class="meter"><i style="width:' + Math.min(100, sea.percent) + '%"></i></div><div class="muted">' + sea.done + ' of ' + sea.need + ' steps (' + sea.percent + '% of the goal). If the season ended today, the next would start at level ' + sea.next_level + ': the goal counts up to 100%, then ' + sea.deduct + '% comes off (your rule under Seasons).</div></div>' +
    group(cell({icon:"flag", colour:"#34c759", title:"Season goal", sub:sea.goal.set ? "Set by you" : "Not set yet: 90 steps is used until you choose", attr:"data-goal", chev:true})) +
    growthCard() +
    (sea.history.length ? head("Past seasons") + group(sea.history.map(h => cell({title:"Season " + h.n + ": level " + h.level + ", " + esc(h.rank), sub:h.percent + "% of the goal" + (h.ultimate ? " · ultimate finish" : "") + " · next began at level " + h.next})).join("")) : "") +
    head("Gifts and tokens") + group(cell({icon:"gift", colour:"#ff2d55", title:"Send a gift", sub:"Screen time, a game pass, coins, a card or your own reward", attr:"data-gift", chev:true}) +
      j.tokens.map(t => cell({icon:t.kind === "game" ? "game" : "clock", colour:"#1462c2", title:tokenTitle(t), sub:(t.gift ? "Your gift, " : "Bought, ") + (t.state === "asked" ? "waiting for your yes" : "not used yet") + (t.until ? " · until " + t.until : "")})).join("")) +
    head("Game chests") + group(Object.keys(CHESTS).map(k => cell({cls:"ic chest", right:'<img class="chest-art" src="/chest-' + k + '.svg" alt="">', title:CHESTS[k][0] + ": " + CHESTS[k][1], sub:chestLine(S.chest_inside[k]) + (S.chests.filter(c => c.tier === k).length ? " · " + S.chests.filter(c => c.tier === k).length + " waiting" : ""), attr:'data-chest="' + k + '"', chev:true})).join("")) +
    head("Token market") + group(j.market.map(m => cell({icon:m.kind === "game" ? "game" : "clock", colour:m.on ? "#1f7a68" : "#8e8e93", title:tokenTitle(m), sub:!m.on ? "Not sold" : m.minutes > (m.kind === "game" ? j.caps.game : j.caps.screen) ? "Not sold: longer than the daily limit" : coinText(m.cost), attr:'data-price="' + m.id + '"', chev:true})).join("")) +
    head("Rules") + group(RULES.map((r, i) => cell({icon:["spark","history","chart","gift"][i], colour:"#4a6078", title:r[0], sub:ruleLine(i), attr:'data-rules="' + i + '"', chev:true})).join(""));
}
function wireFeather(el) {
  on(el, "[data-goal]", seasonSheet);
  on(el, "[data-gift]", giftSheet);
  on(el, "[data-price]", b => priceSheet(b.dataset.price));
  on(el, "[data-chest]", b => chestSheet(b.dataset.chest));
  on(el, "[data-rules]", b => rulesSheet(+b.dataset.rules));
}
