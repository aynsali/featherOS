"use strict";
/* The Study tab: subjects > chapters > topics (questions and a video class), and exams. */
const KINDS = [["academic","Academic"],["deeni","Deeni"],["extra","Extra-curricular"]];
const KIND_TILE = {academic:["study","#0a84ff"], deeni:["moon","#34c759"], extra:["feather","#af52de"]};
const kindName = k => (KINDS.find(x => x[0] === k) || KINDS[0])[1];
let ed = null;          // the topic or exam being written
let uploading = null;   // {topic, pct} while a class video is on its way

const mins = s => s >= 60 ? Math.floor(s / 60) + " min " + (s % 60) + " s" : s + " s";
const count = (n, word) => n + " " + word + (n === 1 ? "" : "s");
const blankCard = type => ({type, text:"", q:"", answer:"", options:""});
const toForm = c => ({type:c.type, text:c.text || "", q:c.q || "", answer:c.answer || "", options:(c.options || []).filter(o => o !== c.answer).join("\n")});
const fromForm = c => {
  if (c.type === "learn") return {type:"learn", text:c.text};
  if (c.type === "type") return {type:"type", q:c.q, answer:c.answer};
  return {type:"choice", q:c.q, answer:c.answer.trim(), options:[c.answer.trim()].concat(c.options.split("\n"))};
};
const findTopic = id => { for (const x of S.subjects) for (const c of x.chapters) for (const t of c.topics) if (t.id === id) return t; };
const examPath = e => {
  const x = S.subjects.find(v => v.id === e.subject), c = x && x.chapters.find(v => v.id === e.chapter), t = c && c.topics.find(v => v.id === e.topic);
  return [x && x.title, c && c.title, t && t.title].filter(Boolean).map(esc).join(" · ");
};
function classLine(t) {
  if (uploading && uploading.topic === t.id) return "Sending the video, " + uploading.pct + "%";
  if (!t.video) return t.link ? "YouTube class not downloaded yet" : "";
  const w = S.watch[t.id];
  return !w ? "Class not started" : w.done ? "Class watched in full" : "Class " + w.percent + "% watched";
}

function studyPage() {
  const top = seg("ssub", [["subjects","Curriculum"],["exams","Exams"]], sub.study);
  if (sub.study === "exams") return top + examsPage();
  if (!S.subjects.length) return top + group(cell({title:"New subject", attr:"data-subject", cls:"tint"})) + foot("Make a subject, add chapters to it, then topics with questions or a video class.");
  return top + S.subjects.map(x => head(esc(x.title), '<span class="tile" style="background:' + KIND_TILE[x.kind][1] + '" title="' + kindName(x.kind) + '">' + icon(KIND_TILE[x.kind][0]) + '</span><button class="pillbtn" data-subject-more="' + x.id + '" aria-label="More for ' + esc(x.title) + '">Edit</button>') +
    '<div class="muted" style="margin:-4px 4px 2px">' + kindName(x.kind) + '</div>' +
    x.chapters.map(c => label(esc(c.title)) + group(c.topics.map((t, i) => cell({title:(i + 1) + ". " + esc(t.title),
        sub:[count(t.cards.length, "card"), classLine(t), S.lessons.some(l => l.id === t.id && l.done) ? "finished" : ""].filter(Boolean).join(" · "), attr:'data-topic="' + t.id + '"', chev:true})).join("") +
      cell({title:"Add a topic", attr:'data-tnew="' + c.id + '"', cls:"tint"}) + cell({title:"Remove chapter", attr:'data-cdel="' + c.id + '"', cls:"red"}))).join("") +
    group(cell({title:"Add a chapter", attr:'data-cadd="' + x.id + '"', cls:"tint"}))).join("") + pastLinks();
}
// every YouTube class link ever sent, newest first
function pastLinks() {
  if (!(S.links || []).length) return "";
  return head("Past class links") + group(S.links.map(l => '<a class="cell" href="' + esc(l.url) + '" target="_blank" rel="noreferrer noopener"><span class="grow">' + esc(l.title) +
    '<small>' + esc(l.url) + ' · added ' + when(l.added) + ' · ' + (l.downloaded ? "downloaded " + when(l.downloaded) : "not downloaded") + '</small></span></a>').join(""));
}
function examsPage() {
  return (S.subjects.length ? (S.exam_papers.length ? label("Exams") + group(S.exam_papers.map(e => cell({icon:"pen", colour:"#ff9500", title:esc(e.title),
        sub:examPath(e) + " · " + count(e.questions.length, "question") + " · " + (e.minutes ? e.minutes + " min" : "no time limit") + " · " + (e.tries === 1 ? "1 try" : e.tries + " tries"), attr:'data-exam="' + e.id + '"', chev:true})).join("")) : "") +
      group(cell({title:"New exam", attr:"data-xnew", cls:"tint"})) : empty("Add a curriculum first.")) +
    head("Results") + (S.results.length ? group(S.results.map(r => '<details class="cellbox"><summary class="cell"><span class="grow">' + esc(r.title) + '<small>' + mins(r.seconds) + ' · ' + when(r.at) + '</small></span><span class="value">' + r.score + " of " + r.total + '</span>' + chev() + '</summary>' +
      r.answers.map((a, i) => '<div class="answer ' + (a.ok ? "ok" : "no") + '"><b>' + (i + 1) + ". " + esc(a.q) + '</b><span>' + (a.given ? "Answered: " + esc(a.given) : "Not answered") + (a.ok ? "" : ". Right answer: " + esc(a.right)) + '</span></div>').join("") + '</details>').join("")) : empty("No exam taken yet."));
}
const studyAdd = () => sub.study === "subjects" ? '<button class="barbtn" data-subject aria-label="New subject">' + icon("plus") + '</button>' : S.subjects.length ? '<button class="barbtn" data-xnew aria-label="New exam">' + icon("plus") + '</button>' : "";

const subjectSheet = () => formSheet("New subject", "Add", group(field("sn", "Subject name", 70)) + seg("sk", KINDS, "academic"),
  v => act("subject_save", {title:v("sn").value, kind:v("sk").dataset.value}, "Subject added"));
const newExam = () => openEditor("exam", {subject:S.subjects[0].id, cards:[blankCard("choice")]});
function wireStudyBar(el) { on(el, "[data-subject]", subjectSheet); on(el, "[data-xnew]", newExam); }
function wireStudyPage(el) {
  wireSegs(el, (id, v) => { sub.study = v; draw(true); });
  wireStudyBar(el);
  on(el, "[data-subject-more]", b => { const x = S.subjects.find(v => v.id === b.dataset.subjectMore); actions(esc(x.title), [{text:"Remove subject", red:true, run:() => sure("Its chapters, topics, classes and exams go with it.", "Remove subject", () => act("subject_delete", {id:x.id}, "Removed"))}]); });
  on(el, "[data-cadd]", b => textSheet("New chapter", "Add", "Chapter name", 70, title => act("chapter_save", {subject:b.dataset.cadd, title}, "Chapter added"), true));
  on(el, "[data-cdel]", b => sure("Everything in this chapter goes with it.", "Remove chapter", () => act("chapter_delete", {id:b.dataset.cdel}, "Removed")));
  on(el, "[data-tnew]", b => openEditor("topic", {chapter:b.dataset.tnew, cards:[blankCard("learn")]}));
  on(el, "[data-topic]", b => topicSheet(b.dataset.topic));
  on(el, "[data-exam]", b => {
    const e = S.exam_papers.find(v => v.id === b.dataset.exam);
    actions(esc(e.title), [{text:"Edit exam", run:() => openEditor("exam", Object.assign({}, e, {cards:e.questions.map(toForm)}))},
      {text:"Remove exam", red:true, run:() => sure("Its results are kept.", "Remove exam", () => act("exam_delete", {id:e.id}, "Removed"))}]);
  });
}

/* one topic: its questions and its class */
function topicSheet(id) {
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
        body:label("Questions") + group(cell({icon:"pen", colour:"#0a84ff", title:"Edit cards", value:count(t.cards.length, "card"), attr:"data-edit", chev:true})) +
          label("Video class") + klass + foot("Only the parts that are really played count as watched.") + group(cell({title:"Remove topic", attr:"data-tdel", cls:"center red"}))};
    },
    wire(el) {
      on(el, "[data-edit]", () => { const t = findTopic(id); closeSheet(); openEditor("topic", {id:t.id, title:t.title, cards:t.cards.map(toForm)}); });
      on(el, "[data-tdel]", () => sure("Its class video goes too.", "Remove topic", async () => { if (await act("topic_delete", {id}, "Removed")) closeSheet(); }));
      on(el, "[data-link]", () => formSheet("YouTube class", "Add", group(field("yl", "Link to one YouTube video", 200)) + foot("Your child gets a Download button on this topic. Only this video is fetched; they can't type or change the address. Use videos you are allowed to keep."),
        v => act("class_link", {topic:id, url:v("yl").value.trim()}, "Link added")));
      on(el, "[data-unlink]", async () => { if (await act("class_link", {topic:id, url:""}, "Removed")) drawSheet(true); });
      on(el, "[data-classoff]", () => sure("The video is deleted from the computer.", "Remove class", async () => { if (await act("class_remove", {topic:id}, "Removed")) drawSheet(true); }));
      on(el, "[data-pick]", () => picker("Videos on the computer", (S.class_files || []).map(f => [f, f]), "", async file => { if (await act("class_pick", {topic:id, file}, "Class added")) drawSheet(true); }));
      on(el, "[data-upload]", i => { if (i.files[0]) upload(id, i.files[0]); }, "change");
    }
  });
}

/* the editor for a topic's cards or an exam's questions */
function cardsEditor(list, allowRead) {
  const types = (allowRead ? [["learn","Read"]] : []).concat([["choice","Choose"],["type","Type"]]);
  return list.map((c, i) => '<div data-card="' + i + '">' + head((allowRead ? "Card " : "Question ") + (i + 1), '<button class="pillbtn" data-drop="' + i + '">Remove</button>') +
    '<div class="seg" style="margin:0 0 12px">' + types.map(t => '<button type="button" data-type="' + t[0] + '" class="' + (c.type === t[0] ? "on" : "") + '">' + t[1] + '</button>').join("") + '</div>' +
    group(c.type === "learn" ? '<textarea data-f="text" rows="4" maxlength="900" placeholder="What the child reads">' + esc(c.text) + '</textarea>'
      : '<textarea data-f="q" rows="2" maxlength="400" placeholder="Question">' + esc(c.q) + '</textarea><div class="cell"><input type="text" data-f="answer" maxlength="120" placeholder="Right answer" value="' + esc(c.answer) + '"></div>' +
        (c.type === "choice" ? '<textarea data-f="options" rows="3" placeholder="Wrong choices, one per line">' + esc(c.options) + '</textarea>' : "")) +
    (c.type === "choice" ? foot("The child sees the choices in a mixed order.") : c.type === "type" ? foot("Capital letters do not matter.") : "") + '</div>').join("");
}
function where() {
  const x = S.subjects.find(v => v.id === ed.subject) || {chapters:[]};
  const c = x.chapters.find(v => v.id === ed.chapter) || {topics:[]};
  const row = (name, key, value) => cell({title:name, value:esc(value), attr:'data-where="' + key + '"', chev:true});
  return group(row("Curriculum", "subject", x.title || "") + row("Chapter", "chapter", c.title || "Whole curriculum") + row("Topic", "topic", (c.topics.find(v => v.id === ed.topic) || {}).title || "Whole chapter"));
}
function pickWhere(key) {
  read();
  const x = S.subjects.find(v => v.id === ed.subject) || {chapters:[]};
  const c = x.chapters.find(v => v.id === ed.chapter) || {topics:[]};
  const options = key === "subject" ? S.subjects.map(v => [v.id, v.title]) : key === "chapter" ? [["", "Whole curriculum"]].concat(x.chapters.map(v => [v.id, v.title])) : [["", "Whole chapter"]].concat(c.topics.map(v => [v.id, v.title]));
  picker(key === "subject" ? "Curriculum" : key[0].toUpperCase() + key.slice(1), options, ed[key], v => {
    if (ed[key] === v) return;
    ed[key] = v;
    if (key === "subject") ed.chapter = "";
    if (key !== "topic") ed.topic = "";
    drawSheet(true);
  });
}
/* keep what is typed before the editor is drawn again */
function read() {
  if (!ed) return;
  const q = s => sheets.querySelector(s);
  if (!q("#etitle")) return;
  ed.title = q("#etitle").value;
  if (ed.what === "exam") { ed.minutes = +q("#emin").value; ed.tries = +q("#etries").value; }
  sheets.querySelectorAll("[data-card]").forEach(el => el.querySelectorAll("[data-f]").forEach(f => { ed.cards[+el.dataset.card][f.dataset.f] = f.value; }));
}
async function keep() {
  read();
  const exam = ed.what === "exam", cards = ed.cards.map(fromForm);
  const body = exam ? {id:ed.id, title:ed.title, subject:ed.subject, chapter:ed.chapter, topic:ed.topic, minutes:ed.minutes, tries:ed.tries, questions:cards}
    : {id:ed.id, chapter:ed.chapter, title:ed.title, cards};
  if (await act(exam ? "exam_save" : "topic_save", body, "Saved")) { ed = null; closeSheet(); }
}
function openEditor(what, v) {
  ed = Object.assign({what, id:"", title:"", cards:[], minutes:0, tries:1, subject:"", chapter:"", topic:""}, v);
  openSheet({
    draw() {
      const exam = ed.what === "exam";
      return {title:(ed.id ? "Edit " : "New ") + ed.what, left:'<button class="barbtn" data-cancel>Cancel</button>', right:'<button class="barbtn strong" data-keep>Save</button>',
        body:group('<div class="cell"><input type="text" id="etitle" maxlength="70" placeholder="' + (exam ? "Exam name" : "Topic name") + '" value="' + esc(ed.title) + '"></div>') +
          (exam ? where() + group(number("emin", "Time limit, minutes (0 is none)", ed.minutes, 0, 180) + number("etries", "Tries", ed.tries, 1, 10)) : "") +
          cardsEditor(ed.cards, !exam) + group(cell({title:"Add " + (exam ? "a question" : "a card"), attr:"data-more", cls:"tint"}))};
    },
    wire(el) {
      on(el, "[data-cancel]", () => sure("What you wrote here is not saved.", "Discard", () => { ed = null; closeSheet(); }));
      on(el, "[data-keep]", keep);
      on(el, "[data-where]", b => pickWhere(b.dataset.where));
      on(el, "[data-more]", () => { read(); if (ed.cards.length < 20) ed.cards.push(blankCard(ed.what === "exam" ? "choice" : "type")); drawSheet(true); });
      on(el, "[data-drop]", b => { read(); ed.cards.splice(+b.dataset.drop, 1); drawSheet(true); });
      on(el, "[data-type]", b => { read(); ed.cards[+b.closest("[data-card]").dataset.card].type = b.dataset.type; drawSheet(true); });
    }
  });
}

function upload(topic, file) {
  const req = new XMLHttpRequest(), mine = () => stack.length && stack[stack.length - 1].topic === topic;
  uploading = {topic, pct:0};
  drawSheet(true); draw(true);
  const stop = text => { uploading = null; toast(text); if (mine()) drawSheet(true); draw(true); };
  req.open("POST", "/upload");
  req.setRequestHeader("X-Feather", "1");
  req.setRequestHeader("X-Feather-Topic", topic);
  req.upload.onprogress = e => { if (e.lengthComputable) { uploading.pct = Math.round(e.loaded / e.total * 100); const meter = document.getElementById("up"); if (meter) meter.style.width = uploading.pct + "%"; } };
  req.onerror = () => stop("The upload failed. Is the computer on?");
  req.onload = async () => {
    let out;
    try { out = JSON.parse(req.responseText); } catch (e) { return stop("The upload failed."); }
    if (!out.ok) return stop(out.error === "signin" ? "Please sign in again." : out.error);
    uploading = null;
    await act("class_attach", {topic, spool:out.data, name:file.name}, "Class added");
    if (mine()) drawSheet(true);
    draw(true);
  };
  req.send(file);
}
