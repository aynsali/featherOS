"use strict";
/* My day: what is on for today, how the habits and the week are going, and what a parent adds. */

const yawmi = () => S.yawmi || {items:[], habits:[], blocks:[], week:[], items_all:[], auto:[]};
const HABIT_ARTS = ["book", "water", "bed", "run", "tooth", "tidy", "plant", "pencil", "heart", "star"];
const BLOCKS = [["any", "Any time"], ["fajr", "Fajr"], ["dhuhr", "Dhuhr"], ["asr", "Asr"], ["maghrib", "Maghrib"], ["isha", "Isha"]];
const blockName = k => (BLOCKS.find(b => b[0] === k) || BLOCKS[0])[1];
const emptyBox = (picture, title, line, button) => '<div class="emptybox"><img src="/empty-' + picture + '.svg" alt="" width="96" height="96"><b>' + title + '</b><span>' + line + '</span>' + (button || "") + '</div>';

function daySheet(id) {
  const it = yawmi().items_all.find(x => x.id === id) || {kind:"task", title:"", block:"any", icon:"star", days:[true,true,true,true,true,true,true], priority:0};
  const days = ["Mon","Tue","Wed","Thu","Fri","Sat","Sun"];
  formSheet(id ? "Change it" : "Add to their day", "Save",
    (id ? "" : seg("yk", [["task","To-do"],["habit","Habit"],["routine","Routine"]], it.kind)) +
    group(field("yt", "Water the plants", 60).replace('type="text"', 'type="text" value="' + esc(it.title) + '"')) +
    label("When in the day") + seg("yb", BLOCKS, it.block) +
    label("Days (habits and routines)") + group(days.map((d, i) => '<label class="cell"><span class="grow">' + d + '</span><input type="checkbox" class="switch" id="yd' + i + '"' + (it.days[i] ? " checked" : "") + '></label>').join("")) +
    label("Steps (routines), one a line") + group('<textarea id="ys" rows="3" aria-label="Steps">' + esc((it.steps || []).join("\n")) + '</textarea>') +
    label("Day (to-dos)") + group('<label class="cell"><span class="grow">Due</span><input type="date" id="yw" value="' + esc(it.due || S.day) + '"></label><label class="cell"><span class="grow">Important</span><input type="checkbox" class="switch" id="yp"' + (it.priority === 2 ? " checked" : "") + '></label>') +
    group('<label class="cell"><span class="grow">Pays after your yes<small>Off: your child can tick it, and it pays nothing</small></span><input type="checkbox" class="switch" id="ya"' + (it.approve === false ? "" : " checked") + '></label>') +
    foot("What you add only you can change or remove. It pays more than what your child adds."),
    v => {
      const a = {title:v("yt").value, block:v("yb").dataset.value, days:days.map((d, i) => v("yd" + i).checked),
        steps:v("ys").value.split("\n").map(x => x.trim()).filter(Boolean), priority:v("yp").checked ? 2 : 0, approve:v("ya").checked};
      if (id) a.id = id; else a.kind = v("yk").dataset.value;
      if ((id ? it.kind : a.kind) === "task") a.due = v("yw").value;
      return act("day_save", a, "Saved");
    });
}
const itemCell = (x, done) => cell({art:x.kind === "task" ? undefined : "habit-" + x.icon, icon:x.kind === "task" ? "checklist" : undefined, colour:"#5856d6",
  title:esc(x.title), sub:[done === undefined ? "" : x.waiting ? '<b class="said" style="color:#ff9500">Waiting for you</b>' : done ? '<b class="said" style="color:#34c759">Done</b>' : x.back ? "Sent back" : "Not done yet", blockName(x.block), x.streak > 1 ? x.streak + " days in a row" : "",
    x.by === "parent" ? "added by you" : "your child added it"].filter(Boolean).join(" · "),
  attr:'data-day="' + x.id + '"', chev:true});

PAGES.day = {title:"My day", sig:() => JSON.stringify(yawmi()), html() {
  const y = yawmi(), today = y.items || [], auto = y.auto || [];
  const week = (y.week || []).map(w => '<div class="weekbar"><i style="height:' + (w.all ? Math.round(w.done / w.all * 100) : 0) + '%"></i><span>' + new Date(w.date + "T12:00:00").toLocaleDateString("en-GB", {weekday:"narrow"}) + '</span><small>' + w.done + "/" + w.all + '</small></div>').join("");
  const fin = today.filter(x => x.done).length + auto.filter(x => x.done).length, all = today.length + auto.length;
  const later = (y.items_all || []).filter(x => !today.some(t => t.id === x.id));
  return '<div class="card"><div class="ctitle">' + tile("sun", "#ff9500") + 'Today</div><div class="big">' + fin + '<small> of ' + all + ' done</small></div><div class="weekbars">' + week + '</div></div>' +
    head("Today", '<button type="button" class="pillbtn main" data-dayadd>Add</button>') +
    (today.length ? group(today.map(x => itemCell(x, x.done)).join("")) : emptyBox("tasks", "Nothing added for today", "Add a habit or a to-do and it shows on the laptop at once.", '<button type="button" class="pillbtn main" data-dayadd>Add one</button>')) +
    (auto.length ? label("From their learning") + group(auto.map(x => cell({icon:"cap", colour:"#0a84ff", title:esc(x.title), sub:(x.done ? "Done" : "Not done yet") + (x.note ? " · " + esc(x.note) : "")})).join("")) : "") +
    (later.length ? label("Other days") + group(later.map(x => itemCell(x)).join("")) : "");
}, wire(el) {
  on(el, "[data-dayadd]", () => daySheet(""));
  on(el, "[data-day]", b => {
    const it = yawmi().items_all.find(x => x.id === b.dataset.day);
    if (!it) return;
    actions(esc(it.title), [{text:"Change", run:() => daySheet(it.id)}, {text:"Remove", red:true, run:() => act("day_delete", {id:it.id}, "Removed")}]);
  });
}};

/* ---------- what waits for a yes: a tick is only a click, so it pays nothing until a parent agrees ---------- */
const dayWaitingRows = () => (yawmi().review || []).map(w => cell({icon:"checklist", colour:"#5856d6", cls:"stack", title:esc(w.title),
  sub:"Says it is done · " + (w.date === S.day ? "today" : new Date(w.date + "T12:00:00").toLocaleDateString("en-GB", {weekday:"short", day:"numeric", month:"short"})) + (w.by === "parent" ? "" : " · added by your child"),
  right:'<span class="acts"><button type="button" class="pillbtn" data-dno="' + w.date + " " + w.id + '">Send back</button><button type="button" class="pillbtn main" data-dok="' + w.date + " " + w.id + '">Approve</button></span>'})).join("");
const beforeDay = waitingRows;
waitingRows = () => {
  const rows = beforeDay() + dayWaitingRows(), many = waitingCount() - held().length - S.requests.filter(r => r.status === "waiting").length - (updateWaits() ? 1 : 0);
  return rows + (many > 1 ? cell({title:"Approve all " + many + " that say done", cls:"tint", attr:"data-allok"}) : "");
};
document.addEventListener("click", e => {
  const yes = e.target.closest("[data-dok]"), no = e.target.closest("[data-dno]");
  if (yes || no) { const [date, id] = (yes || no).dataset[yes ? "dok" : "dno"].split(" "); act("day_review", {date, id, approve:!!yes}, yes ? "Approved" : "Sent back"); }
  else if (e.target.closest("[data-allok]")) act("approve_all", {}, "Approved");
});
