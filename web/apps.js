"use strict";
/* The Study tab, split by app: Academic, Ilm and Build. Loaded after app.js, it takes over that tab. */
const APPS = [["academic","Academic"],["ilm","Ilm"],["build","Build"]];
const APP_KIND = {academic:"academic", ilm:"deeni", build:"extra"};
let appNow = "academic";

const tree = () => (S.learn || {})[appNow] || {subjects:[], xp:0, level:1, count:0};
const mine = () => S.subjects.filter(x => x.kind === APP_KIND[appNow]);
const topicsOf = list => list.flatMap(x => x.chapters.flatMap(c => c.topics.map(t => ({x, c, t}))));
const waitingChecks = app => ((S.learn || {})[app] || {subjects:[]}).subjects.flatMap(s => s.chapters.flatMap(c => c.topics.flatMap(t =>
  t.checks.filter(k => k.state === "waiting").map(k => ({k, t, s})))));
const allWaiting = () => APPS.flatMap(a => waitingChecks(a[0]).map(w => Object.assign({app:a[1]}, w)));
const checkRows = list => list.map(w => '<div class="pad">' + esc(w.k.title) + '<small class="muted" style="display:block">' + (w.app ? w.app + " · " : "") + esc(w.s.title) + " · " + esc(w.t.title) + " · ticked: " + w.k.steps.map(esc).join("; ") + '</small>' +
  '<div class="chips"><button data-cno="' + w.k.id + '">Send back</button><button data-cok="' + w.k.id + '">Approve, give ' + w.k.xp + ' XP</button></div></div>').join("");

/* ---------- pages ---------- */
// curriculum > module > chapter > topic. Progress and locks come from S.curriculum, the material itself from S.subjects.
const node = id => { for (const x of S.curriculum || []) { if (x.id === id) return x; for (const m of x.modules) { if (m.id === id) return m; for (const c of m.chapters) if (c.id === id) return c; } } return {done:0, total:0, locked:false}; };
const pbar = n => '<div class="meter thin"><i style="width:' + (n.total ? n.done / n.total * 100 : 0) + '%"></i></div>';
const lockButton = n => '<button type="button" class="lockbtn' + (n.locked ? " on" : "") + '" data-lockid="' + n.id + '" data-on="' + (n.locked ? "0" : "1") + '" aria-pressed="' + !!n.locked + '" title="' + (n.locked ? "Unlock" : "Lock") + '">' + icon(n.locked ? "lock" : "unlock") + '<span>' + (n.locked ? "Locked" : "Lock") + '</span></button>';
function chapterBlock(x, c) {
  const n = node(c.id), own = c.topics.find(t => t.direct), topics = c.topics.filter(t => !t.direct);
  return '<div class="group chapter' + (n.locked ? " shut" : "") + '"><div class="cell chead"><span class="grow"><b>' + esc(c.title) + '</b><small>' + n.done + " of " + n.total + ' done</small>' + pbar(n) + '</span>' + lockButton(Object.assign({id:c.id}, n)) +
      '<button type="button" class="iconbtn" data-cmore="' + c.id + '" data-x="' + x.id + '" aria-label="More for ' + esc(c.title) + '">' + icon("pen") + '</button></div>' +
    cell({icon:"film", colour:"#5856d6", title:"Chapter lessons", sub:own ? holds(own) : "Class, note or questions for the chapter itself", attr:'data-direct="' + c.id + '"', chev:true}) +
    topics.map((t, i) => cell({title:(i + 1) + ". " + esc(t.title), sub:holds(t), attr:'data-topic="' + t.id + '"', chev:true})).join("") +
    cell({title:"Add a topic", attr:'data-tnew="' + c.id + '"', cls:"tint"}) + '</div>';
}
function appSubjects() {
  const list = mine();
  if (!list.length) return group(cell({title:"Add a curriculum", attr:"data-asubject", cls:"tint"})) + foot("A curriculum holds modules, a module holds chapters, and a chapter can hold topics. Classes, notes, questions and checklists go on a topic or straight on a chapter.");
  return list.map(x => head(esc(x.title), '<button class="pillbtn" data-ahead="' + x.id + '">Lock what is next</button><button class="pillbtn" data-subject-more="' + x.id + '" aria-label="More for ' + esc(x.title) + '">Edit</button>') +
    (x.modules || []).map(m => { const n = node(m.id), chapters = x.chapters.filter(c => c.module === m.id);
      return '<div class="module"><div class="mhead"><span class="grow">' + esc(m.title) + '<small>' + (chapters.length ? n.done + " of " + n.total + " done" : "No chapters yet") + '</small></span>' +
        (chapters.length ? lockButton(Object.assign({id:m.id}, n)) : "") + '<button type="button" class="iconbtn" data-mmore="' + m.id + '" data-x="' + x.id + '" aria-label="More for ' + esc(m.title) + '">' + icon("pen") + '</button></div>' +
        '<div class="cards">' + chapters.map(c => chapterBlock(x, c)).join("") + '</div>' +
        '<button type="button" class="pillbtn add" data-cadd="' + m.id + '">Add a chapter</button></div>'; }).join("") +
    '<button type="button" class="pillbtn add" data-madd="' + x.id + '">Add a module</button>').join("") +
    group(cell({title:"Add a curriculum", attr:"data-asubject", cls:"tint"})) + pastLinks();
}
// English, Arabic and Typing: their lessons come with their packages; here they are followed and locked
function packagedApps() {
  const list = (S.curriculum || []).filter(x => !APPS.some(a => a[0] === x.app) || x.id.startsWith("path-"));
  if (!list.length) return empty("No learning app is installed.");
  return list.map(x => head(esc(x.title) + ' <span class="muted">' + x.done + " of " + x.total + '</span>', '<button class="pillbtn" data-ahead="' + x.id + '">Lock what is next</button>') +
    x.modules.map(m => '<div class="module"><div class="mhead"><span class="grow">' + esc(m.title) + '<small>' + m.done + " of " + m.total + ' done</small></span>' + lockButton(m) + '</div><div class="cards">' +
      m.chapters.map(c => '<div class="group chapter' + (c.locked || m.locked ? " shut" : "") + '"><div class="cell chead"><span class="grow"><b>' + esc(c.title) + '</b>' + pbar(c) + '</span>' + lockButton(c) + '</div>' +
        c.topics.map(t => cell({title:esc(t.title), value:t.done >= t.total ? "Done" : ""})).join("") + '</div>').join("") + '</div></div>').join("")).join("");
}
const holds = t => [t.video ? "video" : t.link ? "YouTube class waiting" : "", t.note ? "note" : "", t.cards.length ? count(t.cards.length, "question card") : "", (t.checks || []).length ? count(t.checks.length, "checklist") : ""].filter(Boolean).join(" · ") || "Empty";
function appPractice() {
  const sets = topicsOf(mine()).filter(o => o.t.cards.length);
  return (sets.length ? group(sets.map(o => cell({icon:"pen", colour:"#0a84ff", title:esc(o.t.title), sub:esc(o.x.title) + " · " + esc(o.c.title) + " · " + count(o.t.cards.length, "card"), attr:'data-pedit="' + o.t.id + '"', chev:true})).join("")) : empty("No practice yet.")) +
    group(cell({title:"Add practice to a topic", attr:"data-pnew", cls:"tint"}));
}
function appExams() {
  const ids = new Set(mine().map(x => x.id));
  const papers = S.exam_papers.filter(e => ids.has(e.subject));
  const results = S.results.filter(r => { const p = S.exam_papers.find(e => e.id === r.exam); return p && ids.has(p.subject); });
  return (ids.size ? (papers.length ? group(papers.map(e => cell({icon:"pen", colour:"#ff9500", title:esc(e.title),
      sub:examPath(e) + " · " + count(e.questions.length, "question") + " · " + (e.minutes ? e.minutes + " min" : "no time limit"), attr:'data-exam="' + e.id + '"', chev:true})).join("")) : "") +
      group(cell({title:"New exam", attr:"data-anew", cls:"tint"})) : empty("Add a curriculum first.")) +
    head("Results") + (results.length ? group(results.map(r => '<details class="cellbox"><summary class="cell"><span class="grow">' + esc(r.title) + '<small>' + mins(r.seconds) + ' · ' + when(r.at) + '</small></span><span class="value">' + r.score + " of " + r.total + '</span>' + chev() + '</summary>' +
      r.answers.map((a, i) => '<div class="answer ' + (a.ok ? "ok" : "no") + '"><b>' + (i + 1) + ". " + esc(a.q) + '</b><span>' + (a.given ? "Answered: " + esc(a.given) : "Not answered") + (a.ok ? "" : ". Right answer: " + esc(a.right)) + '</span></div>').join("") + '</details>').join("")) : empty("No exam taken yet."));
}
function appProgress() {
  const t = tree(), topics = t.subjects.flatMap(s => s.chapters.flatMap(c => c.topics));
  const classes = topics.filter(x => x.video);
  return '<div class="stats"><div><b>' + t.level + '</b><span>Level · ' + t.xp + ' XP</span></div><div><b>' + t.count + '</b><span>Things finished</span></div></div>' +
    head("Curriculum") + (t.subjects.length ? group(t.subjects.map(s => { const d = s.chapters.reduce((n, c) => n + c.done, 0), all = s.chapters.reduce((n, c) => n + c.total, 0);
      return cell({title:esc(s.title), value:d + " of " + all}); }).join("")) : empty("Nothing yet.")) +
    head("Classes") + (classes.length ? group(classes.map(x => cell({title:esc(x.title), sub:(x.video.done ? "Watched in full" : "Watched " + x.video.percent + "%") + " · time taken " + mins(x.video.spent)})).join("")) : empty("No class videos yet."));
}
studyPage = function () {
  const w = waitingChecks(appNow);
  const top = seg("app", APPS.map(a => [a[0], a[1] + (waitingChecks(a[0]).length ? " (" + waitingChecks(a[0]).length + ")" : "")]).concat([["packs", "Apps"]]), appNow);
  if (appNow === "packs") return top + packagedApps();
  return top + (w.length ? head("Waiting for you") + group(checkRows(w)) : "") +
    seg("ssub", [["subjects","Curriculum"],["practice","Practice"],["exams","Exams"],["progress","Progress"]], sub.study) +
    ({subjects:appSubjects, practice:appPractice, exams:appExams, progress:appProgress})[sub.study]();
};

/* ---------- sheets ---------- */
const appSubjectSheet = () => formSheet("New " + APPS.find(a => a[0] === appNow)[1] + " curriculum", "Add", group(field("sn", "Name, for example Science", 70)) + group(field("sm", "First module, for example Living things", 70)),
  async v => { const title = v("sn").value, first = v("sm").value.trim() || "Module 1";
    if (!await act("subject_save", {title, kind:APP_KIND[appNow]})) return false;
    return act("module_save", {subject:S.made, title:first}, "Curriculum added"); });
const appNewExam = () => openEditor("exam", {subject:mine()[0].id, cards:[blankCard("choice")]});
function editCards(id) { const t = findTopic(id); openEditor("topic", {id:t.id, title:t.title, cards:t.cards.length ? t.cards.map(toForm) : [blankCard("choice")]}); }
function pickTopic() {
  const list = topicsOf(mine());
  if (!list.length) return toast("Add a curriculum, a chapter and a topic first.");
  picker("Which topic", list.map(o => [o.t.id, o.x.title + ": " + o.t.title]), "", id => setTimeout(() => editCards(id), 0));
}
function noteSheet(id) {
  let text = findTopic(id).note || "";
  openSheet({
    draw:() => ({title:"Note", left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Save</button>',
      body:group('<textarea id="note-text" rows="10" maxlength="4000" placeholder="What the child reads" aria-label="Note">' + esc(text) + '</textarea>') + foot("Leave it empty to remove the note.")}),
    wire(el) {
      on(el, "#note-text", t => { text = t.value; }, "input");
      on(el, "[data-ok]", async () => { if (await act("note_save", {topic:id, text}, "Saved")) { closeSheet(); drawSheet(true); } });
    }
  });
}
function checkSheet(topicId, checkId) {
  const k = (findTopic(topicId).checks || []).find(x => x.id === checkId) || {id:"", title:"", steps:[], xp:20};
  const draft = {title:k.title, steps:k.steps.join("\n"), xp:k.xp};   // kept while the sheet is drawn again
  openSheet({
    draw:() => ({title:k.id ? "Edit checklist" : "New checklist", left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Save</button>',
      body:group('<div class="cell"><input type="text" id="kt" maxlength="70" placeholder="Name, for example Draw ten boxes" value="' + esc(draft.title) + '"></div><textarea id="ks" rows="6" placeholder="Steps, one per line" aria-label="Steps, one per line">' + esc(draft.steps) + '</textarea>') +
        group(number("kx", "XP after you approve", draft.xp, 5, 50)) + (k.id ? group(cell({title:"Remove checklist", attr:"data-kdel", cls:"center red"})) : "")}),
    wire(el) {
      on(el, "#kt, #ks, #kx", () => { draft.title = el.querySelector("#kt").value; draft.steps = el.querySelector("#ks").value; draft.xp = +el.querySelector("#kx").value; }, "input");
      on(el, "[data-ok]", async () => { if (await act("check_save", {topic:topicId, id:k.id, title:el.querySelector("#kt").value, steps:el.querySelector("#ks").value.split("\n"), xp:+el.querySelector("#kx").value}, "Saved")) { closeSheet(); drawSheet(true); } });
      on(el, "[data-kdel]", () => sure("The child's ticks go with it.", "Remove checklist", async () => { if (await act("check_delete", {id:k.id}, "Removed")) { closeSheet(); drawSheet(true); } }));
    }
  });
}

/* one topic: class video, note, practice questions and checklists */
topicSheet = function (id) {
  openSheet({
    topic:id,
    draw() {
      const t = findTopic(id);
      if (!t) return {title:"Topic", body:empty("This topic is gone.")};
      const w = S.watch[id], files = S.class_files || [];
      let klass;
      if (uploading && uploading.topic === id) klass = group('<div class="pad">Sending the video. Keep this page open.<div class="meter"><i id="up" style="width:' + uploading.pct + '%"></i></div></div>');
      else if (t.video) klass = group(cell({icon:"film", colour:"#ff2d55", title:esc(t.video.name), sub:!w ? "Not started" : w.done ? "Watched in full. It took " + mins(w.took) + "." : "Watched " + w.percent + "% so far, " + mins(w.spent) + " with it open."}) +
        cell({title:"Remove class", attr:"data-classoff", cls:"red"}));
      else if (t.link) klass = group(cell({icon:"film", colour:"#ff2d55", title:"YouTube class", sub:"Waiting for your child to press Download. " + esc(t.link.url)}) + cell({title:"Remove link", attr:"data-unlink", cls:"red"}));
      else klass = group('<label class="cell tint">Choose a video to send<input type="file" accept="video/*" class="hidden" data-upload></label>' + cell({title:"Add a YouTube link", attr:"data-link", cls:"tint"}) + (files.length ? cell({title:"Use one already on the computer", attr:"data-pick", chev:true}) : ""));
      return {title:esc(t.title), right:'<button class="barbtn strong" data-close>Done</button>', left:'<span></span>',
        body:label("Video class") + klass + foot("Only the parts that are really played count as watched.") +
          label("Note") + group(cell({icon:"pen", colour:"#ff9500", title:t.note ? "Edit the note" : "Write a note", sub:t.note ? esc(t.note.slice(0, 60)) + (t.note.length > 60 ? "…" : "") : "", attr:"data-note", chev:true})) +
          label("Practice") + group(cell({icon:"pen", colour:"#0a84ff", title:"Questions", value:count(t.cards.length, "card"), attr:"data-edit", chev:true})) +
          label("Offline study checklists") + group((t.checks || []).map(k => cell({icon:"flag", colour:"#34c759", title:esc(k.title), sub:count(k.steps.length, "step") + " · " + k.xp + " XP after you approve", attr:'data-kedit="' + k.id + '"', chev:true})).join("") + cell({title:"Add a checklist", attr:"data-knew", cls:"tint"})) +
          group(cell({title:"Remove topic", attr:"data-tdel", cls:"center red"}))};
    },
    wire(el) {
      on(el, "[data-edit]", () => { closeSheet(); editCards(id); });
      on(el, "[data-note]", () => noteSheet(id));
      on(el, "[data-knew]", () => checkSheet(id, ""));
      on(el, "[data-kedit]", b => checkSheet(id, b.dataset.kedit));
      on(el, "[data-tdel]", () => sure("Its class video, note and checklists go too.", "Remove topic", async () => { if (await act("topic_delete", {id}, "Removed")) closeSheet(); }));
      on(el, "[data-classoff]", () => sure("The video is deleted from the computer.", "Remove class", async () => { if (await act("class_remove", {topic:id}, "Removed")) drawSheet(true); }));
      on(el, "[data-link]", () => formSheet("YouTube class", "Add", group(field("yl", "Link to one YouTube video", 200)) + foot("Your child gets a Download button here. Only this video is fetched; they can't type or change the address. Use videos you are allowed to keep."),
        v => act("class_link", {topic:id, url:v("yl").value.trim()}, "Link added")));
      on(el, "[data-unlink]", async () => { if (await act("class_link", {topic:id, url:""}, "Removed")) drawSheet(true); });
      on(el, "[data-pick]", () => picker("Videos on the computer", (S.class_files || []).map(f => [f, f]), "", async file => { if (await act("class_pick", {topic:id, file}, "Class added")) drawSheet(true); }));
      on(el, "[data-upload]", i => { if (i.files[0]) upload(id, i.files[0]); }, "change");
    }
  });
};

/* ---------- wiring ---------- */
wireStudyPage = function (el) {
  wireSegs(el, (id, v) => { if (id === "app") appNow = v; else sub.study = v; draw(true); });
  on(el, "[data-asubject]", appSubjectSheet);
  on(el, "[data-anew]", appNewExam);
  on(el, "[data-pnew]", pickTopic);
  on(el, "[data-pedit]", b => editCards(b.dataset.pedit));
  on(el, "[data-subject-more]", b => { const x = S.subjects.find(v => v.id === b.dataset.subjectMore); actions(esc(x.title), [
    {text:"Rename", run:() => textSheet("Rename curriculum", "Save", "Name", 70, title => act("subject_save", {id:x.id, title, kind:x.kind}, "Saved"), true)},
    {text:"Remove curriculum", red:true, run:() => sure("Its modules, chapters, topics, classes, checklists and exams go with it.", "Remove curriculum", () => act("subject_delete", {id:x.id}, "Removed"))}]); });
  on(el, "[data-madd]", b => textSheet("New module", "Add", "Module name", 70, title => act("module_save", {subject:b.dataset.madd, title}, "Module added"), true));
  on(el, "[data-cadd]", b => textSheet("New chapter", "Add", "Chapter name", 70, title => act("chapter_save", {module:b.dataset.cadd, title}, "Chapter added"), true));
  on(el, "[data-mmore]", b => { const x = S.subjects.find(v => v.id === b.dataset.x), m = x.modules.find(v => v.id === b.dataset.mmore); actions(esc(m.title), [
    {text:"Rename", run:() => textSheet("Rename module", "Save", "Name", 70, title => act("module_save", {id:m.id, title}, "Saved"), true)},
    {text:"Remove module", red:true, run:() => sure("Only an empty module can be removed.", "Remove module", () => act("module_delete", {id:m.id}, "Removed"))}]); });
  on(el, "[data-cmore]", b => { const x = S.subjects.find(v => v.id === b.dataset.x), c = x.chapters.find(v => v.id === b.dataset.cmore); actions(esc(c.title), [
    {text:"Rename", run:() => textSheet("Rename chapter", "Save", "Name", 70, title => act("chapter_save", {id:c.id, title}, "Saved"), true)},
    {text:"Move to another module", run:() => picker("Move to", x.modules.map(m => [m.id, m.title]), c.module, id => act("chapter_save", {id:c.id, title:c.title, module:id}, "Moved"))},
    {text:"Remove chapter", red:true, run:() => sure("Everything in this chapter goes with it.", "Remove chapter", () => act("chapter_delete", {id:c.id}, "Removed"))}]); });
  on(el, "[data-direct]", async b => { if (await act("chapter_direct", {chapter:b.dataset.direct})) topicSheet(S.made); });
  on(el, "[data-lockid]", (b, e) => { e.stopPropagation(); act("content_lock", {ids:[b.dataset.lockid], on:b.dataset.on === "1"}, b.dataset.on === "1" ? "Locked" : "Unlocked"); });
  on(el, "[data-ahead]", b => sure("Every chapter after the one your child is on gets locked. You can unlock them one by one.", "Lock what is next", () => act("content_lock_ahead", {curriculum:b.dataset.ahead}, "Locked")));
  on(el, "[data-tnew]", b => openEditor("topic", {chapter:b.dataset.tnew, cards:[]}));
  on(el, "[data-topic]", b => topicSheet(b.dataset.topic));
  on(el, "[data-exam]", b => {
    const e = S.exam_papers.find(v => v.id === b.dataset.exam);
    // the form cannot hold written questions, marks or explanations: those are changed in the file
    const plain = e.questions.every(q => q.type !== "written" && !q.why && (q.marks || 1) === 1);
    actions(esc(e.title), (plain ? [{text:"Edit exam", run:() => openEditor("exam", Object.assign({}, e, {cards:e.questions.map(toForm)}))}] : []).concat([
      {text:"Download as a file", run:() => fetchFile("file_export", {exam:e.id})},
      {text:"Remove exam", red:true, run:() => sure("Its results are kept.", "Remove exam", () => act("exam_delete", {id:e.id}, "Removed"))}]));
  });
};
PAGES.study.title = "Curriculum";
PAGES.study.right = () => appNow !== "packs" && sub.study === "subjects" ? '<button class="barbtn" data-asubject aria-label="New curriculum">' + icon("plus") + '</button>'
  : appNow !== "packs" && sub.study === "exams" && mine().length ? '<button class="barbtn" data-anew aria-label="New exam">' + icon("plus") + '</button>' : "";
wireStudyBar = function (el) { on(el, "[data-asubject]", appSubjectSheet); on(el, "[data-anew]", appNewExam); };

/* offline study also waits on the Now and Rewards pages, and is counted on the Study tab */
const oldWaiting = waitingRows;
waitingRows = () => oldWaiting() + checkRows(allWaiting());
const oldDraw = draw;
let studyShown = "";
draw = function (force) {
  if (!S) return;
  const now = JSON.stringify([appNow, S.learn]);
  const changed = now !== studyShown;
  const focused = document.activeElement && /INPUT|TEXTAREA/.test(document.activeElement.tagName) && root.contains(document.activeElement);
  if (!force && focused) return;
  studyShown = now;
  oldDraw(force || changed);
};
document.addEventListener("click", e => {
  const yes = e.target.closest("[data-cok]"), no = e.target.closest("[data-cno]");
  if (yes) act("check_review", {id:yes.dataset.cok, approve:true}, "Approved");
  if (no) act("check_review", {id:no.dataset.cno, approve:false}, "Sent back");
});
