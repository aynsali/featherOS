# Tutorials and tests as files

Write tutorials and tests in a plain text file and add them on the parent dashboard with **Add from files**
(Curriculum, then Academic, Ilm or Build). Nothing is added until you have seen the preview and pressed **Add**.

You can give this page to an AI and ask it to write a file in this format. Read what it writes before you add it,
because it can get facts and answers wrong.

## Rules for every file

- The file is plain text, saved as `.md` or `.txt` in UTF-8. English and Bangla both work.
- It is at most 100 KB. Split a bigger one.
- It starts with a header between two lines of `---`.
- No HTML. What you write is shown as plain text.
- Uploading an item again **updates** it and keeps your child's progress. It never makes a second copy.

## Header

```
---
feather: tutorials        (or: test)
subject: physics
chapter: physics.force
---
```

- `subject` is the subject's id or its name. Curriculum subjects use the ids below. Your own curriculums are
  named by their title.
- `chapter` is the chapter's id, its English or Bangla title, or its number. A tutorials file can set it again
  further down, so one file can cover many chapters.

The quickest way to get the ids right: open a subject or a chapter on the dashboard and press **Empty file for
this chapter**. The file arrives with the ids filled in.

Subject ids of Class 9-10 Science: `bangla-1st-paper`, `bangla-2nd-paper`, `english-1st-paper`,
`english-2nd-paper`, `mathematics`, `bangladesh-and-global-studies`, `ict`, `islamic-education`, `physics`,
`chemistry`, `biology`, `higher-mathematics`, `physical-education`, `career-education`. Every chapter id is in
`data/curriculum/class-9-10-science.json`.

## A tutorials file

Each item starts with `## kind: title`. The kinds are `text`, `youtube`, `video`, `audio`, `todo` and `quiz`.

```
---
feather: tutorials
subject: physics
chapter: physics.force
---

## text: গতি ও বল
বল মানে ধাক্কা বা টান।
Newton's second law is $F = ma$.

## youtube: Newton's first law
https://youtu.be/XXXXXXXXXXX

## video: A ball on a slope
ball.mp4

## audio: The chapter read aloud
chapter.mp3

## todo: Time a rolling ball
- Mark one metre on the floor
- Roll a ball and time it
- Work out its speed
approve: yes

## quiz: Quick check
pass: 60

Q: What is the SI unit of force?
- joule
* newton
- watt
why: It is named after Isaac Newton.

Q: Mass times acceleration gives
= force

# chapter: physics.motion
# topic: Speed

## text: Speed and velocity {id: speed}
Speed has no direction. Velocity has one.
```

| Kind | What goes under it | When it counts as done |
|---|---|---|
| `text` | What the child reads, up to about 4,000 Bangla or 12,000 English letters | Read to the end |
| `youtube` | The address of one video | Watched to the end, after the child presses Download |
| `video` | The name of the video file | Watched to the end |
| `audio` | The name of the audio file | Listened to the end |
| `todo` | Up to 12 steps starting with `-`, and `approve: yes` or `no` | Every step ticked, and approved by you. With `approve: no` it is done at once and pays no XP |
| `quiz` | `pass:` (percent) and up to 20 questions | Passed at that score |

- `# chapter: ...` moves on to another chapter. `# topic: ...` puts what follows under a topic heading in it.
- An item is recognised again by its chapter and title. If you want to rename it later, give it an id from the
  start, as in `{id: speed}`.

## A test file

```
---
feather: test
title: Force test
subject: physics
chapter: physics.force
minutes: 20
tries: 1
---

Q: What is the SI unit of force? (marks: 2)
- joule
* newton
- watt
why: SI unit of force.

Q: The symbol for mass is
= m

W: Explain inertia in your own words. (marks: 5)
model: A body stays at rest or keeps moving
unless a force acts on it.
```

- `Q:` with `-` and `*` lines is a multiple choice question: 2 to 6 choices, one marked `*`.
- `Q:` with a `=` line is a typed answer. Capital letters don't matter.
- `W:` is a written answer. The child writes sentences and you give the marks on the dashboard.
- `(marks: 5)` sets what a question is worth. Without it, 1.
- `why:` and `model:` are for you. A test never shows them to the child. A quiz shows `why:` after the child
  has answered that question.
- A test holds up to 60 questions.

## Maths and chemistry

Write it between dollar signs and Feather turns it into ordinary signs, so it works with no internet:

| You write | It shows |
|---|---|
| `$x^2$`, `$10^{-3}$` | x², 10⁻³ |
| `$H_2O$` | H₂O |
| `$A -> B$`, `$A <=> B$` | A → B, A ⇌ B |
| `$<=$ $>=$ $!=$ $+-$` | ≤ ≥ ≠ ± |
| `$\times \div \sqrt \pi \theta \Delta \lambda \mu \Omega \degree \infty$` | × ÷ √ π θ Δ λ μ Ω ° ∞ |

Fractions are written on one line, as in `a/b`. You can also type the signs themselves.

## Videos and audio

Put the file's name, without folders, under `video` or `audio`. Then either choose the text file and the media
files together, or put them all in one `.zip` and choose that. A zip holds up to 500 files, and up to 1.5 GB
packed.

## Editing what is there

On a subject or a chapter, **Download these as a file** gives you the same format back. Change it and add it
again. A test can be downloaded the same way from its own menu.

## Answer files

Each time a test is handed in, Feather keeps a record that only the parent dashboard can read. Under
**Exams**, then **Answer files**, download one, or all at once, in either form:

- **Questions and answers:** each question, what your child answered, the right answer or your model answer, and
  the marks.
- **Answers only:** the answers and marks, numbered as in the test.

Both start with the child's account name, the test, the chapter, the date, the time taken and the score. Every
try has its own record. Written answers show as waiting until you mark them, and the test's XP is paid then.
