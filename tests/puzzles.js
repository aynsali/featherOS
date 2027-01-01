// Every day's puzzle must have exactly one answer, follow step by step without guessing, and be quick to make;
// and following the hints alone must always finish it, from an empty board and from a board with mistakes.
//   node tests/puzzles.js [DAYS] [FIRST DAY]
const fs = require("fs"), path = require("path");
const source = fs.readFileSync(path.join(__dirname, "..", "apps", "games", "puzzles", "logic.js"), "utf8").replace(/^\.pragma library.*$/m, "");
const L = new Function(source + "; return {nests, nestsSolved, nestSolutions, nestsReasoned, nestsHint, daynight, daynightSolved, daynightHint, dnCount, dnReasoned, lines, flight, flightSolved, flightCanGo, flightLines, flightHint, walled, rng, packed, unpacked};")();
const days = Number(process.argv[2] || 120), from = Date.parse((process.argv[3] || "2027-01-01") + "T00:00:00Z");
let bad = 0, slowest = {nests: 0, daynight: 0, flight: 0}, hintsNeeded = {nests: 0, daynight: 0, flight: 0}, filled = 0, clouds = 0;
const check = (name, ok) => { if (!ok) { bad++; console.log("BAD", name); } };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
for (let d = 0; d < days; d++) {
  const day = new Date(from + d * 86400000).toISOString().slice(0, 10), random = L.rng("test " + day);
  const timed = (kind) => { const t = Date.now(), p = L[kind](day); slowest[kind] = Math.max(slowest[kind], Date.now() - t); return p; };

  const n = timed("nests"), N = n.n * n.n;
  check("nests has one answer " + day, L.nestSolutions(n.n, n.region, 5) === 1);
  check("nests follows by reasoning " + day, L.nestsReasoned(n));
  check("nests same all day " + day, same(n, L.nests(day)));
  const eggs = Array(N).fill(0);
  n.answer.forEach(i => eggs[i] = 2);
  check("nests checker takes the answer " + day, L.nestsSolved(n, eggs));
  eggs[eggs.indexOf(2)] = 0;
  check("nests checker refuses a short one " + day, !L.nestsSolved(n, eggs));
  for (const messy of [false, true]) {
    const cells = Array(N).fill(0);
    if (messy) for (let k = 0; k < 9; k++) cells[Math.floor(random() * N)] = 1 + Math.floor(random() * 2);
    let steps = 0;
    while (!L.nestsSolved(n, cells) && steps++ < 200) {
      const h = L.nestsHint(n, cells);
      if (!h || !h.cells.length || !h.text) { check("nests hint " + day, false); break; }
      const egg = /egg of/.test(h.text) && !/rule out/i.test(h.text);
      h.cells.forEach(i => cells[i] = h.wrong ? 0 : egg ? 2 : 1);
    }
    check("nests hints finish it " + day + (messy ? " with mistakes" : ""), L.nestsSolved(n, cells));
    if (!messy) hintsNeeded.nests += steps;
  }

  const dn = timed("daynight"), all = L.lines(dn.n);
  check("day and night has one answer " + day, L.dnCount(dn.n, dn.given.slice(), dn.links, all, 3) === 1);
  check("day and night follows by reasoning " + day, L.dnReasoned(dn.n, dn.given.slice(), dn.links, all));
  check("day and night checker takes the answer " + day, L.daynightSolved(dn, dn.answer));
  const clues = dn.given.filter(v => v).length;
  filled += clues;
  check("day and night leaves work to do " + day, clues <= 16);
  for (const messy of [false, true]) {
    const cells = dn.given.slice();
    if (messy) for (let k = 0; k < 9; k++) { const i = Math.floor(random() * 36); if (!dn.given[i]) cells[i] = 1 + Math.floor(random() * 2); }
    let steps = 0;
    while (!L.daynightSolved(dn, cells) && steps++ < 200) {
      const h = L.daynightHint(dn, cells);
      if (!h || !h.cells.length || !h.text) { check("day and night hint " + day, false); break; }
      check("day and night hint is right " + day, h.wrong || h.cells.every(i => dn.answer[i] === h.value));
      h.cells.forEach(i => cells[i] = h.wrong ? 0 : h.value);
    }
    check("day and night hints finish it " + day, L.daynightSolved(dn, cells));
    if (!messy) hintsNeeded.daynight += steps;
  }

  const f = timed("flight");
  clouds += f.walls.length;
  check("flight path has one answer " + day, L.flightLines(f, 3).length === 1 && same(L.flightLines(f, 3)[0], f.answer));
  check("flight path answer passes " + day, L.flightSolved(f, f.answer));
  check("flight path refuses a half path " + day, !L.flightSolved(f, f.answer.slice(0, 20)));
  check("flight path cannot pass a cloud " + day, f.walls.every(w => f.answer.every((x, i) => !i || !L.walled({walls: [w]}, x, f.answer[i - 1]))));
  for (const messy of [false, true]) {
    let line = [];
    if (messy) for (let k = 0; k < 15; k++) { const go = [...Array(36).keys()].filter(i => L.flightCanGo(f, line, i)); if (go.length) line.push(go[Math.floor(random() * go.length)]); }
    let steps = 0;
    while (!L.flightSolved(f, line) && steps++ < 100) { const h = L.flightHint(f, line); line = h.wrong ? line.slice(0, h.back) : line.concat(h.cells); }
    check("flight path hints finish it " + day, L.flightSolved(f, line));
    if (!messy) hintsNeeded.flight += steps;
  }

  // what is kept of a half done board comes back the same
  const some = dn.given.slice(); some[some.indexOf(0)] = 2;
  check("a kept board comes back " + day, same(L.unpacked("daynight", dn, L.packed("daynight", some, 75, 2)), {cells: some, trail: [], seconds: 75, hints: 2}) &&
    same(L.unpacked("flight", f, L.packed("flight", f.answer.slice(0, 11), 9, 0)).trail, f.answer.slice(0, 11)));
  check("a kept board from another puzzle is refused " + day, L.unpacked("nests", n, L.packed("daynight", some, 75, 2)) === null && L.unpacked("flight", f, "garbage") === null &&
    L.unpacked("flight", f, L.packed("flight", [f.answer[5], f.answer[9]], 9, 0)) === null);
}
console.log("slowest ms", JSON.stringify(slowest), " hints to finish, on average", JSON.stringify(Object.fromEntries(Object.entries(hintsNeeded).map(([k, v]) => [k, +(v / days).toFixed(1)]))),
  " suns and moons given", (filled / days).toFixed(1), " clouds", (clouds / days).toFixed(1));
console.log("puzzles:", bad ? bad + " wrong" : days + " days all as expected");
process.exit(bad ? 1 : 0);
