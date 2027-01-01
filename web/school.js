"use strict";
/* The school curriculum, tutorials written as files, and the answer files of handed-in tests.
   Loaded after apps.js, it takes over the Academic list and adds to the other study pages. */
const TUTORIALS = {text:["Reading", "pen", "#ff9500"], youtube:["YouTube video", "film", "#ff2d55"], video:["Video file", "film", "#5856d6"], audio:["Audio file", "film", "#af52de"],
  todo:["To-do list", "flag", "#34c759"], quiz:["Quiz", "check", "#0a84ff"]};
const builtins = () => S.subjects.filter(x => x.builtin);
const chapterInfo = id => { for (const a of Object.values(S.learn || {})) for (const s of a.subjects || []) for (const c of s.chapters) if (c.id === id) return c; return null; };
const subjectInfo = id => { for (const a of Object.values(S.learn || {})) { const s = (a.subjects || []).find(v => v.id === id); if (s) return s; } return null; };
const studiedWaiting = () => ((S.learn || {}).academic || {subjects:[]}).subjects.flatMap(s => s.chapters.filter(c => c.studied === "waiting").map(c => ({s, c})));
const toMark = () => (S.results || []).filter(r => r.pending > 0);
const share = (done, all) => '<div class="meter thin"><i style="width:' + (all ? done / all * 100 : 0) + '%"></i></div>';

function download(name, text) {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([text], {type:"text/markdown;charset=utf-8"}));
  a.download = name;
  document.body.appendChild(a);
  a.click();
  setTimeout(() => { URL.revokeObjectURL(a.href); a.remove(); }, 1000);
}
async function fetchFile(op, args) { try { const f = await api(op, args); download(f.name, f.text); } catch (e) { toast(e.message); } }

/* ---------- the Academic list ---------- */
const bookRows = () => studiedWaiting().map(w => '<div class="pad">' + esc(w.c.title) + '<small class="muted" style="display:block">' + esc(w.s.title) + ' · says they studied it from the book</small>' +
  '<div class="chips"><button data-bno="' + w.c.id + '">Study it again</button><button data-bok="' + w.c.id + '">Approve</button></div></div>').join("");
/* things the child only clicked: a note read, a reading, a revision */
const claimRows = () => (S.claims || []).map(c => cell({icon:"checklist", colour:"#34c759", cls:"stack", title:esc(c.title), sub:esc(c.sub) + " · says it is done",
  right:'<span class="acts"><button type="button" class="pillbtn" data-clno="' + esc(c.id) + '">Send back</button><button type="button" class="pillbtn main" data-clok="' + esc(c.id) + '">Approve</button></span>'})).join("");
const markRows = () => toMark().map(r => cell({icon:"pen", colour:"#ff9500", title:esc(r.title), sub:count(r.pending, "written answer") + " to mark", attr:'data-mark="' + r.id + '"', chev:true})).join("");
const uploadCard = () => group('<label class="cell ic tint">' + tile("send", "#0a84ff") + '<span class="grow">Add from files<small>Tutorials and tests written as text, with their videos and audio, or all in one .zip</small></span>' +
  '<input type="file" multiple accept=".md,.txt,.zip,video/*,audio/*" class="hidden" data-files></label>');

const ownSubjects = appSubjects;
appSubjects = function () {
  const school = appNow === "academic" ? builtins() : [];
  if (!school.length) return uploadCard() + ownSubjects();
  const rules = (S.learn.academic.rules || {per_day:3});
  const rows = school.map(x => { const i = subjectInfo(x.id) || {chapters:[], complete:0}; const n = x.chapters.reduce((t, c) => t + c.topics.length, 0);
    return cell({title:esc(x.title) + share(i.complete, i.chapters.length), sub:i.complete + " of " + i.chapters.length + " chapters · " + count(n, "tutorial"), attr:'data-school="' + x.id + '"', chev:true}); }).join("");
  const mineOnly = S.subjects.some(x => x.kind === "academic" && !x.builtin);
  const all = S.subjects;
  S.subjects = all.filter(x => !x.builtin);
  const own = mineOnly ? head("Your own curriculums") + ownSubjects() : "";
  S.subjects = all;
  return uploadCard() + head("Class 9-10 Science") + group(rows) +
    head("Studied from the book") + group(cell({title:"Most chapters in a day", sub:"A chapter with no tutorial counts only after you approve it", value:rules.per_day, attr:"data-perday", chev:true})) +
    group(cell({title:"Load the curriculum again", sub:"Brings back removed subjects. Nothing is lost.", attr:"data-reload", cls:"tint"})) + own;
};

function schoolSheet(id) {
  openSheet({
    draw() {
      const x = S.subjects.find(v => v.id === id), i = subjectInfo(id);
      if (!x || !i) return {title:"Subject", body:empty("This subject is gone.")};
      let part = null, rows = "";
      const flush = name => { if (rows) out += (name ? head(esc(name)) : "") + group(rows); rows = ""; };
      let out = "", named = "";
      x.chapters.forEach(c => {
        if ((c.part || "") !== (part || "")) { flush(named); part = c.part; named = ((x.parts || []).find(p => p.id === part) || {}).title || ""; }
        const info = chapterInfo(c.id) || {};
        rows += cell({title:(c.number ? c.number + ". " : "") + esc(c.title), sub:esc(c.title_bn || "") + (c.topics.length ? " · " + count(c.topics.length, "tutorial") : ""),
          value:info.complete ? "Done" : "", attr:'data-ch="' + c.id + '"', chev:true});
      });
      flush(named);
      return {title:esc(x.title), body:out + group(cell({title:"Empty file for this subject", attr:'data-template="tutorials"', cls:"tint"}) + cell({title:"Download its tutorials as a file", attr:"data-export", cls:"tint"}) +
        cell({title:"Remove subject", attr:"data-remove", cls:"red"}))};
    },
    wire(el) {
      on(el, "[data-ch]", b => chapterSheet(id, b.dataset.ch));
      on(el, "[data-template]", () => fetchFile("file_template", {subject:id, kind:"tutorials"}));
      on(el, "[data-export]", () => fetchFile("file_export", {subject:id}));
      on(el, "[data-remove]", () => sure("Its tutorials go too. Loading the curriculum again brings the chapters back.", "Remove subject", async () => { if (await act("subject_delete", {id}, "Removed")) closeSheet(); }));
    }
  });
}
const topicSays = t => TUTORIALS[t.tut] ? TUTORIALS[t.tut][0] + (t.tut === "quiz" ? " · " + count(t.cards.length, "question") + " · pass at " + (t.pass || 60) + "%" :
  t.tut === "video" || t.tut === "audio" ? (t.video ? " · " + esc(t.video.name) : " · no file yet") : t.tut === "youtube" ? (t.video ? " · downloaded" : " · waiting for Download") : "") : holds(t);
function chapterSheet(sid, cid) {
  openSheet({
    draw() {
      const x = S.subjects.find(v => v.id === sid), c = x && x.chapters.find(v => v.id === cid);
      if (!c) return {title:"Chapter", body:empty("This chapter is gone.")};
      const rows = c.topics.map((t, i) => { const k = TUTORIALS[t.tut] || ["", "pen", "#8e8e93"];
        return cell({icon:k[1], colour:k[2], title:esc(t.title), sub:topicSays(t), attr:'data-tut="' + t.id + '"', chev:true}); }).join("");
      return {title:(c.number ? c.number + ". " : "") + esc(c.title), body:(c.title_bn ? foot(esc(c.title_bn)) : "") + (rows ? group(rows) : empty("Nothing on this chapter yet. Your child studies it from the book and marks it.")) +
        head("Add") + group(Object.entries(TUTORIALS).map(([k, v]) => k === "video" || k === "audio"
          ? '<label class="cell ic">' + tile(v[1], v[2]) + '<span class="grow">' + v[0] + '</span><input type="file" accept="' + k + '/*" class="hidden" data-media="' + k + '"></label>'
          : cell({icon:v[1], colour:v[2], title:v[0], attr:'data-add="' + k + '"', chev:true})).join("")) +
        group(cell({title:"Empty file for this chapter", attr:'data-template="tutorials"', cls:"tint"}) + cell({title:"Empty test file for this chapter", attr:'data-template="test"', cls:"tint"}) +
          (rows ? cell({title:"Download these as a file", attr:"data-export", cls:"tint"}) : ""))};
    },
    wire(el) {
      on(el, "[data-add]", b => tutorialSheet(cid, b.dataset.add));
      on(el, "[data-media]", i => { if (i.files[0]) addMedia(cid, i.dataset.media, i.files[0]); }, "change");
      on(el, "[data-template]", b => fetchFile("file_template", {chapter:cid, kind:b.dataset.template}));
      on(el, "[data-export]", () => fetchFile("file_export", {chapter:cid}));
      on(el, "[data-tut]", b => {
        const t = findTopic(b.dataset.tut);
        actions(esc(t.title), (t.tut && t.tut !== "video" && t.tut !== "audio" ? [{text:"Edit", run:() => tutorialSheet(cid, t.tut, t)}] : []).concat([
          {text:"Move up", run:() => act("tutorial_move", {id:t.id, by:-1})}, {text:"Move down", run:() => act("tutorial_move", {id:t.id, by:1})},
          {text:"Remove", red:true, run:() => sure("Its file and your child's progress on it go too.", "Remove", async () => { if (await act("topic_delete", {id:t.id}, "Removed")) drawSheet(true); })}]));
      });
    }
  });
}
// a video or audio file: the tutorial first, then its file into it
async function addMedia(chapter, tut, file) {
  if (!await act("tutorial_save", {chapter, tut, title:file.name.replace(/\.[^.]+$/, "")})) return;
  const id = S.made;
  toast("Sending " + file.name);
  try { await sendMedia(id, file, p => toast("Sending " + file.name + ": " + p + "%")); toast("Added"); }
  catch (e) { toast(e.message); await act("topic_delete", {id}); }
  draw(true); drawSheet(true);
}
function sendMedia(topic, file, progress) {
  return new Promise((done, fail) => {
    const req = new XMLHttpRequest();
    req.open("POST", "/upload");
    req.setRequestHeader("X-Feather", "1");
    req.setRequestHeader("X-Feather-Topic", topic);
    req.upload.onprogress = e => { if (e.lengthComputable) progress(Math.round(e.loaded / e.total * 100)); };
    req.onerror = () => fail(new Error("The upload failed. Is the computer on?"));
    req.onload = async () => {
      let out;
      try { out = JSON.parse(req.responseText); } catch (e) { return fail(new Error("The upload failed.")); }
      if (!out.ok) return fail(new Error(out.error === "signin" ? "Please sign in again." : out.error));
      try { const d = await api("class_attach", {topic, spool:out.data, name:file.name}); if (d && d.level !== undefined) S = d; done(); }
      catch (e) { fail(e); }
    };
    req.send(file);
  });
}
// adding or changing one tutorial by hand
function tutorialSheet(chapter, tut, t) {
  const cards = t && t.tut === "quiz" ? t.cards.map(q => "Q: " + q.q + "\n" + (q.type === "choice" ? q.options.map(o => (o === q.answer ? "* " : "- ") + o).join("\n") : "= " + q.answer) + (q.why ? "\nwhy: " + q.why : "")).join("\n\n") : "";
  const check = t && t.checks && t.checks[0];
  const draft = {title:t ? t.title : "", text:t && t.note || "", url:t && t.link ? t.link.url : "", steps:check ? check.steps.join("\n") : "", approve:check ? check.approve !== false : true, pass:t && t.pass || 60, cards};
  const area = (id, value, hint, rows) => group('<textarea id="' + id + '" rows="' + rows + '" placeholder="' + hint + '" aria-label="' + hint + '">' + esc(value) + '</textarea>');
  openSheet({
    draw() {
      let body = group('<div class="cell"><input type="text" id="tt" maxlength="200" placeholder="Title" value="' + esc(draft.title) + '"></div>');
      if (tut === "text") body += area("tx", draft.text, "What your child reads", 10) + foot("Maths goes between dollar signs in a file; here, type the signs themselves: x², H₂O, →");
      if (tut === "youtube") body += group('<div class="cell"><input type="url" id="tu" placeholder="Link to one YouTube video" value="' + esc(draft.url) + '"></div>') + foot("Your child gets a Download button. Only this video is fetched.");
      if (tut === "todo") body += area("ts", draft.steps, "Things to do, one per line", 6) + group(cell({title:"I check it before it counts", value:draft.approve ? "Yes" : "No", attr:"data-flip"}));
      if (tut === "quiz") body += area("tq", draft.cards, "Q: What is the unit of force?\n- joule\n* newton\n\nQ: Symbol for mass\n= m", 14) + group(number("tp", "Pass at, percent", draft.pass, 10, 100)) + foot("Start each question with Q:. Mark the right choice with *. A line starting = is a typed answer.");
      return {title:(t ? "Edit " : "New ") + TUTORIALS[tut][0].toLowerCase(), left:'<button class="barbtn" data-close>Cancel</button>', right:'<button class="barbtn strong" data-ok>Save</button>', body};
    },
    wire(el) {
      const read = () => { const v = id => el.querySelector("#" + id); if (v("tt")) draft.title = v("tt").value; if (v("tx")) draft.text = v("tx").value; if (v("tu")) draft.url = v("tu").value; if (v("ts")) draft.steps = v("ts").value; if (v("tq")) draft.cards = v("tq").value; if (v("tp")) draft.pass = +v("tp").value; };
      on(el, "input, textarea", read, "input");
      on(el, "[data-flip]", () => { read(); draft.approve = !draft.approve; drawSheet(true); });
      on(el, "[data-ok]", async () => {
        read();
        const args = {chapter, tut, title:draft.title.trim()};
        if (t) args.id = t.id;
        if (tut === "text") args.text = draft.text;
        if (tut === "youtube") args.url = draft.url.trim();
        if (tut === "todo") { args.steps = draft.steps.split("\n"); args.approve = draft.approve; }
        if (tut === "quiz") {
          // the pasted questions are read the same way a file is
          try {
            const r = await api("file_check", {text:"---\nfeather: tutorials\nchapter: " + chapter + "\n---\n## quiz: Questions\n" + draft.cards});
            if (r.problems.length) return toast("Line " + Math.max(1, r.problems[0].line - 5) + ": " + r.problems[0].message);
            args.cards = r.rows[0].cards;
          } catch (e) { return toast(e.message); }
          args.pass = draft.pass;
        }
        if (await act("tutorial_save", args, "Saved")) { closeSheet(); drawSheet(true); }
      });
    }
  });
}

/* ---------- files: look first, then add ---------- */
async function inflate(bytes) {
  return new Uint8Array(await new Response(new Blob([bytes]).stream().pipeThrough(new DecompressionStream("deflate-raw"))).arrayBuffer());
}
// the files inside a zip, by their own names only; folders are ignored and sizes are limited
async function unzip(file) {
  if (file.size > 1500 * 1024 * 1024) throw new Error("That zip is too big. Keep it under 1.5 GB.");
  const data = new Uint8Array(await file.arrayBuffer()), view = new DataView(data.buffer), out = [];
  let end = data.length - 22;
  while (end >= 0 && view.getUint32(end, true) !== 0x06054b50) --end;
  if (end < 0) throw new Error(file.name + " is not a zip file.");
  let at = view.getUint32(end + 16, true), total = 0;
  const n = view.getUint16(end + 10, true);
  if (n > 500) throw new Error("A zip can hold up to 500 files.");
  for (let i = 0; i < n; ++i) {
    if (view.getUint32(at, true) !== 0x02014b50) throw new Error("That zip is damaged.");
    const method = view.getUint16(at + 10, true), size = view.getUint32(at + 20, true), full = view.getUint32(at + 24, true), nameLength = view.getUint16(at + 28, true),
      extra = view.getUint16(at + 30, true), comment = view.getUint16(at + 32, true), local = view.getUint32(at + 42, true);
    const path = new TextDecoder().decode(data.subarray(at + 46, at + 46 + nameLength)), name = path.split("/").pop();
    at += 46 + nameLength + extra + comment;
    if (!name || name.startsWith(".") || path.startsWith("__MACOSX")) continue;
    total += full;
    if (total > 2000 * 1024 * 1024) throw new Error("That zip unpacks to more than 2 GB.");
    const start = local + 30 + view.getUint16(local + 26, true) + view.getUint16(local + 28, true);
    let bytes = data.subarray(start, start + size);
    if (method === 8) bytes = await inflate(bytes);
    else if (method !== 0) throw new Error(name + " is packed in a way this page cannot open.");
    out.push(new File([bytes], name));
  }
  return out;
}
const isText = f => /\.(md|txt)$/i.test(f.name);
async function addFiles(chosen) {
  let files = [];
  try { for (const f of chosen) files = files.concat(/\.zip$/i.test(f.name) ? await unzip(f) : [f]); }
  catch (e) { return toast(e.message); }
  const texts = files.filter(isText), media = new Map(files.filter(f => !isText(f)).map(f => [f.name, f]));
  if (!texts.length) return toast("Choose at least one .md or .txt file. Videos and audio go with the file that names them.");
  const looked = [];
  for (const f of texts) {
    if (f.size > 100000) { looked.push({name:f.name, problems:[{line:1, message:"A file can be up to 100 KB. Split it into two."}], rows:[], media:[]}); continue; }
    const text = await f.text();
    try { looked.push(Object.assign({name:f.name, text}, await api("file_check", {text}))); }
    catch (e) { looked.push({name:f.name, problems:[{line:1, message:e.message}], rows:[], media:[]}); }
  }
  previewSheet(looked, media);
}
function previewSheet(looked, media) {
  const missing = looked.flatMap(l => l.media.filter(m => !media.has(m.file)).map(m => m.file));
  const wrong = looked.reduce((n, l) => n + l.problems.length, 0), rows = looked.reduce((n, l) => n + l.rows.length, 0);
  let busy = "";
  openSheet({
    draw() {
      if (busy) return {title:"Adding", left:'<span></span>', body:group('<div class="pad">' + esc(busy) + '</div>')};
      const body = looked.map(l => head(esc(l.name)) +
        (l.problems.length ? group(l.problems.map(p => '<div class="cell red"><span class="grow">Line ' + p.line + '<small>' + esc(p.message) + '</small></span></div>').join("")) : "") +
        (l.rows.length ? group(l.rows.map(r => cell({title:esc(r.title), sub:esc(r.subject) + (r.chapter ? " · " + esc(r.chapter) : "") + " · " + (r.type === "test" ? "Test, " + count(r.questions, "question") : TUTORIALS[r.type][0]),
          value:r.change === "new" ? "New" : "Update"})).join("")) : "")).join("") +
        (missing.length ? head("Missing files") + group(missing.map(m => '<div class="cell red"><span class="grow">' + esc(m) + '<small>Choose it together with the text file, or put both in the zip</small></span></div>').join("")) : "") +
        foot(wrong || missing.length ? "Nothing is added while something is wrong. Fix the file and choose it again." : "Nothing is added until you press Add. Adding the same item again updates it and keeps your child's progress.");
      return {title:"Preview", left:'<button class="barbtn" data-close>Cancel</button>', right:wrong || missing.length || !rows ? "" : '<button class="barbtn strong" data-ok>Add</button>', body};
    },
    wire(el) {
      on(el, "[data-ok]", async () => {
        let added = 0;
        try {
          for (const l of looked) {
            busy = "Adding " + l.name; drawSheet(true);
            const r = await api("file_apply", {text:l.text});
            if (!r.applied) throw new Error(l.name + ": line " + r.problems[0].line + ": " + r.problems[0].message);
            added += r.rows.length;
            for (const m of r.media) await sendMedia(m.topic, media.get(m.file), p => { busy = "Sending " + m.file + ": " + p + "%"; drawSheet(true); });
          }
          closeSheet();
          await refresh();
          toast("Added " + count(added, "item"));
        } catch (e) { closeSheet(); await refresh(); toast(e.message); }
      });
    }
  });
}

/* ---------- answers to tests ---------- */
let ANSWERS = null, answersAt = "";
function loadAnswers() {
  const now = JSON.stringify((S.results || []).map(r => [r.id, r.pending]));
  if (now === answersAt) return;
  answersAt = now;
  api("answers_list").then(rows => { ANSWERS = rows; draw(true); }).catch(() => { answersAt = ""; });
}
function answerSheet(file) {
  const a = ANSWERS.find(v => v.file === file);
  actions(esc(a.title) + " · " + when(a.at), [{text:"Download questions and answers", run:() => fetchFile("answers_file", {files:[file], full:true})},
    {text:"Download answers only", run:() => fetchFile("answers_file", {files:[file], full:false})}].concat(a.pending ? [{text:"Mark the written answers", run:() => markSheet(a.id)}] : []));
}
function markSheet(id) {
  openSheet({
    draw() {
      const r = (S.results || []).find(v => v.id === id);
      if (!r || !r.pending) return {title:"Marked", body:empty(r ? "All marked: " + r.score + " of " + r.total + "." : "This result is no longer listed.")};
      return {title:esc(r.title), body:r.answers.map((a, n) => a.type === "written" && a.earned === null
        ? head("Question " + (n + 1) + " · " + count(a.marks, "mark")) + group('<div class="pad"><b>' + esc(a.q) + '</b><p style="white-space:pre-wrap">' + esc(a.given) + '</p>' + (a.right ? '<small class="muted" style="white-space:pre-wrap">A good answer: ' + esc(a.right) + '</small>' : "") + '</div>' +
            number("m" + n, "Marks, out of " + a.marks, a.marks, 0, a.marks) + cell({title:"Save these marks", attr:'data-give="' + n + '"', cls:"tint"})) : "").join("")};
    },
    wire(el) {
      on(el, "[data-give]", async b => { const n = +b.dataset.give; if (await act("exam_mark", {result:id, n, marks:+el.querySelector("#m" + n).value})) { await refresh(); toast("Marked"); drawSheet(true); } });
    }
  });
}
const ownExams = appExams;
appExams = function () {
  loadAnswers();
  const list = (ANSWERS || []).filter(a => mine().some(x => x.title === a.subject));
  return uploadCard() + ownExams().replace(/<div class="head"><span class="grow">Results<\/span>[\s\S]*$/, "") +
    head("Answer files") + (list.length ? group(list.map(a => cell({icon:"file", colour:a.pending ? "#ff9500" : "#34c759", title:esc(a.title),
      sub:esc(a.subject) + " · " + when(a.at) + " · " + mins(a.seconds) + (a.pending ? " · " + count(a.pending, "written answer") + " to mark" : ""), value:a.pending ? "Mark" : a.score + " of " + a.total, attr:'data-answer="' + a.file + '"', chev:true})).join("")) +
      group(cell({title:"Download all, questions and answers", attr:'data-all="1"', cls:"tint"}) + cell({title:"Download all, answers only", attr:'data-all="0"', cls:"tint"}))
      : empty("A file is made here each time your child hands in a test."));
};

/* ---------- wiring ---------- */
const oldWire = wireStudyPage;
wireStudyPage = function (el) {
  oldWire(el);
  on(el, "[data-files]", i => { if (i.files.length) addFiles([...i.files]); i.value = ""; }, "change");
  on(el, "[data-school]", b => schoolSheet(b.dataset.school));
  on(el, "[data-perday]", () => picker("Most chapters marked in a day", [0, 1, 2, 3, 5, 8, 10, 20].map(n => [n, String(n)]), S.learn.academic.rules.per_day, n => act("academic_save", {per_day:n}, "Saved")));
  on(el, "[data-reload]", () => act("curriculum_add", {}, "Loaded"));
  on(el, "[data-answer]", b => answerSheet(b.dataset.answer));
  on(el, "[data-all]", b => fetchFile("answers_file", {files:ANSWERS.filter(a => mine().some(x => x.title === a.subject)).map(a => a.file), full:b.dataset.all === "1"}));
};
const offlineWaiting = waitingRows;
waitingRows = () => offlineWaiting() + bookRows() + claimRows() + markRows();
document.addEventListener("click", e => {
  const yes = e.target.closest("[data-bok]"), no = e.target.closest("[data-bno]"), mark = e.target.closest("[data-mark]");
  const ok = e.target.closest("[data-clok]"), back = e.target.closest("[data-clno]");
  if (ok || back) act("claim_review", {id:(ok || back).dataset[ok ? "clok" : "clno"], approve:!!ok}, ok ? "Approved" : "Sent back");
  if (yes) act("studied_review", {chapter:yes.dataset.bok, approve:true}, "Approved");
  if (no) act("studied_review", {chapter:no.dataset.bno, approve:false}, "Sent back");
  if (mark) markSheet(mark.dataset.mark);
});
