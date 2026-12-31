// Every day's puzzle must be solvable, have one answer where that is promised, and be quick to make.
//   node tests/puzzles.js
const fs = require("fs"), path = require("path");
const source = fs.readFileSync(path.join(__dirname, "..", "apps", "games", "puzzles", "logic.js"), "utf8").replace(/^\.pragma library.*$/m, "");
const L = new Function(source + "; return {nests, nestsSolved, nestSolutions, daynight, daynightSolved, dnCount, lines, flight, flightSolved, flightCanGo};")();
let bad = 0, slowest = {nests: 0, daynight: 0, flight: 0};
const check = (name, ok) => { if (!ok) { bad++; console.log("BAD", name); } };
for (let d = 0; d < 120; d++) {
  const day = new Date(Date.UTC(2027, 0, 1) + d * 86400000).toISOString().slice(0, 10);
  const timed = (kind) => { const t = Date.now(), p = L[kind](day); slowest[kind] = Math.max(slowest[kind], Date.now() - t); return p; };
  const n = timed("nests");
  check("nests has one answer " + day, L.nestSolutions(n.n, n.region, 5) === 1);
  check("nests same all day " + day, JSON.stringify(n) === JSON.stringify(L.nests(day)));
  // solve it and hand the answer to the checker
  const cols = [], used = [], eggs = [];
  (function place(row) {
    if (row === n.n) return true;
    for (let c = 0; c < n.n; c++) {
      const patch = n.region[row * n.n + c];
      if (cols[c] || used[patch] || (row && Math.abs(c - eggs[row - 1]) < 2)) continue;
      cols[c] = used[patch] = true; eggs[row] = c;
      if (place(row + 1)) return true;
      cols[c] = used[patch] = false;
    }
    return false;
  })(0);
  const cells = Array(n.n * n.n).fill(0);
  eggs.forEach((c, r) => cells[r * n.n + c] = 2);
  check("nests checker takes the answer " + day, L.nestsSolved(n, cells));
  cells[cells.indexOf(2)] = 0;
  check("nests checker refuses a short one " + day, !L.nestsSolved(n, cells));

  const dn = timed("daynight");
  check("day and night has one answer " + day, L.dnCount(dn.n, dn.given.slice(), dn.links, L.lines(dn.n), 3) === 1);
  check("day and night leaves work to do " + day, dn.given.filter(v => !v).length >= 18);

  const f = timed("flight");
  check("flight path answer passes " + day, L.flightSolved(f, f.answer));
  check("flight path refuses a half path " + day, !L.flightSolved(f, f.answer.slice(0, 20)));
}
console.log("slowest ms", JSON.stringify(slowest));
console.log("puzzles:", bad ? bad + " wrong" : "120 days all as expected");
process.exit(bad ? 1 : 0);
