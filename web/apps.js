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
function appSubjects() {
  const list = mine();
  if (!list.length) return group(cell({title:"Add a subject", attr:"data-asubject", cls:"tint"})) + foot("Add a subject, then chapters and topics. A topic holds a class video, a note, practice questions and checklists.");
  return list.map(x => head(esc(x.title), '<button class="pillbtn" data-subject-more="' + x.id + '" aria-label="More for ' + esc(x.title) + '">Edit</button>') +
    x.chapters.map(c => label(esc(c.title)) + group(c.topics.map((t, i) => cell({title:(i + 1) + ". " + esc(t.title), sub:holds(t), attr:'data-topic="' + t.id + '"', chev:true})).join("") +
      cell({title:"Add a topic", attr:'data-tnew="' + c.id + '"', cls:"tint"}) + cell({title:"Remove chapter", attr:'data-cdel="' + c.id + '"', cls:"red"}))).join("") +
    group(cell({title:"Add a chapter", attr:'data-cadd="' + x.id + '"', cls:"tint"}))).join("") + group(cell({title:"Add a subject", attr:"data-asubject", cls:"tint"}));
}
const holds = t => [t.video ? "video" : "", t.note ? "note" : "", t.cards.length ? count(t.cards.length, "question card") : "", (t.checks || []).length ? count(t.checks.length, "checklist") : ""].filter(Boolean).join(" · ") || "Empty";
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
      group(cell({title:"New exam", attr:"data-anew", cls:"tint"})) : empty("Add a subject first.")) +
    head("Results") + (results.length ? group(results.map(r => '<details class="cellbox"><summary class="cell"><span class="grow">' + esc(r.title) + '<small>' + mins(r.seconds) + ' · ' + when(r.at) + '</small></span><span class="value">' + r.score + " of " + r.total + '</span>' + chev() + '</summary>' +
      r.answers.map((a, i) => '<div class="answer ' + (a.ok ? "ok" : "no") + '"><b>' + (i + 1) + ". " + esc(a.q) + '</b><span>' + (a.given ? "Answered: " + esc(a.given) : "Not answered") + (a.ok ? "" : ". Right answer: " + esc(a.right)) + '</span></div>').join("") + '</details>').join("")) : empty("No exam taken yet."));
}
function appProgress() {
  const t = tree(), topics = t.subjects.flatMap(s => s.chapters.flatMap(c => c.topics));
  const classes = topics.filter(x => x.video);
  return '<div class="stats"><div><b>' + t.level + '</b><span>Level · ' + t.xp + ' XP</span></div><div><b>' + t.count + '</b><span>Things finished</span></div></div>' +
    head("Subjects") + (t.subjects.length ? group(t.subjects.map(s => { const d = s.chapters.reduce((n, c) => n + c.done, 0), all = s.chapters.reduce((n, c) => n + c.total, 0);
      return cell({title:esc(s.title), value:d + " of " + all}); }).join("")) : empty("Nothing yet.")) +
    head("Classes") + (classes.length ? group(classes.map(x => cell({title:esc(x.title), sub:(x.video.done ? "Watched in full" : "Watched " + x.video.percent + "%") + " · time taken " + mins(x.video.spent)})).join("")) : empty("No class videos yet."));
}
studyPage = function () {
  const w = waitingChecks(appNow);
  const top = seg("app", APPS.map(a => [a[0], a[1] + (waitingChecks(a[0]).length ? " (" + waitingChecks(a[0]).length + ")" : "")]), appNow) +
    (w.length ? head("Waiting for you") + group(checkRows(w)) : "") +
    seg("ssub", [["subjects","Subjects"],["practice","Practice"],["exams","Exams"],["progress","Progress"]], sub.study);
  return top + ({subjects:appSubjects, practice:appPractice, exams:appExams, progress:appProgress})[sub.study]();
};

/* ---------- sheets ---------- */
const appSubjectSheet = () => formSheet("New " + APPS.find(a => a[0] === appNow)[1] + " subject", "Add", group(field("sn", "Subject name", 70)),
  v => act("subject_save", {title:v("sn").value, kind:APP_KIND[appNow]}, "Subject added"));
const appNewExam = () => openEditor("exam", {subject:mine()[0].id, cards:[blankCard("choice")]});
function editCards(id) { const t = findTopic(id); openEditor("topic", {id:t.id, title:t.title, cards:t.cards.length ? t.cards.map(toForm) : [blankCard("choice")]}); }
function pickTopic() {
  const list = topicsOf(mine());
  if (!list.length) return toast("Add a subject, chapter and topic first.");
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
      else klass = group('<label class="cell tint">Choose a video to send<input type="file" accept="video/*" class="hidden" data-upload></label>' + (files.length ? cell({title:"Use one already on the computer", attr:"data-pick", chev:true}) : ""));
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
  on(el, "[data-subject-more]", b => { const x = S.subjects.find(v => v.id === b.dataset.subjectMore); actions(esc(x.title), [{text:"Remove subject", red:true, run:() => sure("Its chapters, topics, classes, checklists and exams go with it.", "Remove subject", () => act("subject_delete", {id:x.id}, "Removed"))}]); });
  on(el, "[data-cadd]", b => textSheet("New chapter", "Add", "Chapter name", 70, title => act("chapter_save", {subject:b.dataset.cadd, title}, "Chapter added"), true));
  on(el, "[data-cdel]", b => sure("Everything in this chapter goes with it.", "Remove chapter", () => act("chapter_delete", {id:b.dataset.cdel}, "Removed")));
  on(el, "[data-tnew]", b => openEditor("topic", {chapter:b.dataset.tnew, cards:[]}));
  on(el, "[data-topic]", b => topicSheet(b.dataset.topic));
  on(el, "[data-exam]", b => {
    const e = S.exam_papers.find(v => v.id === b.dataset.exam);
    actions(esc(e.title), [{text:"Edit exam", run:() => openEditor("exam", Object.assign({}, e, {cards:e.questions.map(toForm)}))},
      {text:"Remove exam", red:true, run:() => sure("Its results are kept.", "Remove exam", () => act("exam_delete", {id:e.id}, "Removed"))}]);
  });
};
PAGES.study.right = () => sub.study === "subjects" ? '<button class="barbtn" data-asubject aria-label="New subject">' + icon("plus") + '</button>'
  : sub.study === "exams" && mine().length ? '<button class="barbtn" data-anew aria-label="New exam">' + icon("plus") + '</button>' : "";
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
  const n = allWaiting().length, tabButton = tabbar.querySelector('[data-tab="study"]');
  if (tabButton && !tabButton.querySelector(".count") && n) tabButton.insertAdjacentHTML("beforeend", '<span class="count">' + n + '</span>');
};
document.addEventListener("click", e => {
  const yes = e.target.closest("[data-cok]"), no = e.target.closest("[data-cno]");
  if (yes) act("check_review", {id:yes.dataset.cok, approve:true}, "Approved");
  if (no) act("check_review", {id:no.dataset.cno, approve:false}, "Sent back");
});
