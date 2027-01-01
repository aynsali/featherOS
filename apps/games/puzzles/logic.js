.pragma library
// Three daily logic puzzles. Each day's puzzle is made from the date, so it is the same all day.
//   Nests        one egg in every row, every column and every colour patch; no two eggs touch
//   Day & Night  half suns, half moons in every line; never three alike side by side; = and x join neighbours
//   Flight Path  one line through every square, passing the numbers in order; it cannot pass a cloud
// Each has exactly one answer. Nests and Day & Night are only handed out when they can be worked out step by
// step with the reasons the hints give, so a child never has to guess.

function rng(text) {   // mulberry32 over a string hash
    var h = 2166136261
    for (var i = 0; i < text.length; i++) h = Math.imul(h ^ text.charCodeAt(i), 16777619)
    return function () {
        h = (h + 0x6D2B79F5) | 0
        var t = Math.imul(h ^ (h >>> 15), 1 | h)
        t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t
        return ((t ^ (t >>> 14)) >>> 0) / 4294967296
    }
}
function shuffled(list, random) {
    var a = list.slice()
    for (var i = a.length - 1; i > 0; i--) { var j = Math.floor(random() * (i + 1)); var t = a[i]; a[i] = a[j]; a[j] = t }
    return a
}
function around(i, n) {   // the squares that share a side
    var out = [], r = Math.floor(i / n), c = i % n
    if (r > 0) out.push(i - n)
    if (r < n - 1) out.push(i + n)
    if (c > 0) out.push(i - 1)
    if (c < n - 1) out.push(i + 1)
    return out
}
function range(n) { var a = []; for (var i = 0; i < n; i++) a.push(i); return a }

// ---------- Nests ----------
function nestSolutions(n, region, most) {
    var found = 0, cols = [], patches = []
    function place(row, last) {
        if (row === n) { found++; return }
        for (var c = 0; c < n && found < most; c++) {
            var p = region[row * n + c]
            if (cols[c] || patches[p] || (row && Math.abs(c - last) < 2)) continue
            cols[c] = patches[p] = true
            place(row + 1, c)
            cols[c] = patches[p] = false
        }
    }
    place(0, -9)
    return found
}
function nests(seed) {
    var n = 7, random = rng("nests " + seed)
    for (;;) {
        var eggs = []
        ;(function fill(row) {
            if (row === n) return true
            var order = shuffled(range(n), random)
            for (var k = 0; k < n; k++) {
                var c = order[k]
                if (eggs.indexOf(c) >= 0 || (row && Math.abs(c - eggs[row - 1]) < 2)) continue
                eggs.push(c)
                if (fill(row + 1)) return true
                eggs.pop()
            }
            return false
        })(0)
        // grow one patch out of every egg, then move patch edges until only one answer is left
        var region = []
        for (var i = 0; i < n * n; i++) region.push(-1)
        for (var r = 0; r < n; r++) region[r * n + eggs[r]] = r
        var free = n * n - n
        while (free > 0) {
            var i2 = Math.floor(random() * n * n)
            if (region[i2] >= 0) continue
            var near = around(i2, n).filter(function (j) { return region[j] >= 0 })
            if (!near.length) continue
            region[i2] = region[near[Math.floor(random() * near.length)]]
            free--
        }
        var size = []
        for (var q = 0; q < n * n; q++) size[region[q]] = (size[region[q]] || 0) + 1
        if (size.filter(function (x) { return x === 1 }).length > 1) continue   // patches of one square give too much away
        var made = {n: n, region: region, answer: eggs.map(function (col, row) { return row * n + col })}
        if (nestSolutions(n, region, 2) === 1 && nestsReasoned(made)) return made
    }
}
function nestsProblems(p, cells) {   // cells: 0 empty, 1 crossed out, 2 egg
    var n = p.n, bad = {}, eggs = []
    for (var i = 0; i < n * n; i++) if (cells[i] === 2) eggs.push(i)
    for (var a = 0; a < eggs.length; a++)
        for (var b = a + 1; b < eggs.length; b++) {
            var x = eggs[a], y = eggs[b], dr = Math.abs(Math.floor(x / n) - Math.floor(y / n)), dc = Math.abs(x % n - y % n)
            if (!dr || !dc || (dr < 2 && dc < 2) || p.region[x] === p.region[y]) bad[x] = bad[y] = true
        }
    return bad
}
function nestsSolved(p, cells) {
    var count = 0
    for (var i = 0; i < cells.length; i++) count += cells[i] === 2
    return count === p.n && Object.keys(nestsProblems(p, cells)).length === 0
}


// Reasoning. `open` says which squares could still hold an egg, `egg` which do. The next thing that follows:
//   {put: "egg" or "twig", cells, because, rule, unit}
function nestUnits(p) {
    var n = p.n, out = []
    for (var k = 0; k < n; k++) {
        out.push({kind: "row", at: k, cells: range(n).map(function (x) { return k * n + x })})
        out.push({kind: "column", at: k, cells: range(n).map(function (x) { return x * n + k })})
        out.push({kind: "patch", at: k, cells: range(n * n).filter(function (i) { return p.region[i] === k })})
    }
    return out
}
function nestBlocks(p, a, b) {   // would an egg in a keep b empty?
    var n = p.n, dr = Math.abs(Math.floor(a / n) - Math.floor(b / n)), dc = Math.abs(a % n - b % n)
    return a !== b && (!dr || !dc || (dr < 2 && dc < 2) || p.region[a] === p.region[b])
}
function nestsStep(p, open, egg, units) {
    var n = p.n, left = []
    units.forEach(function (u) {
        if (!u.cells.some(function (i) { return egg[i] })) left.push({u: u, room: u.cells.filter(function (i) { return open[i] })})
    })
    for (var a = 0; a < left.length; a++)
        if (left[a].room.length === 1) return {put: "egg", cells: left[a].room, because: left[a].u.cells, rule: "single", unit: left[a].u}
    function others(from, to) {   // all the room of some units of one kind lies in as many units of the other kind
        var A = left.filter(function (x) { return x.u.kind === from }), B = left.filter(function (x) { return x.u.kind === to })
        for (var size = 1; size <= 3; size++) {
            var got = pick(B, size, [], 0, function (set) {
                var inside = {}
                set.forEach(function (x) { x.u.cells.forEach(function (i) { inside[i] = true }) })
                var held = A.filter(function (x) { return x.room.every(function (i) { return inside[i] }) })
                if (held.length !== set.length) return null
                var mine = {}
                held.forEach(function (x) { x.u.cells.forEach(function (i) { mine[i] = true }) })
                var off = []
                set.forEach(function (x) { x.room.forEach(function (i) { if (!mine[i] && off.indexOf(i) < 0) off.push(i) }) })
                return off.length ? {put: "twig", cells: off, because: [].concat.apply([], held.map(function (x) { return x.room })), rule: "confined",
                                     units: held.map(function (x) { return x.u }), inside: set.map(function (x) { return x.u })} : null
            })
            if (got) return got
        }
        return null
    }
    function pick(list, size, set, from, test) {
        if (set.length === size) return test(set)
        for (var k = from; k < list.length; k++) {
            var r = pick(list, size, set.concat([list[k]]), k + 1, test)
            if (r) return r
        }
        return null
    }
    var best = null
    ;[["patch", "row"], ["patch", "column"], ["row", "patch"], ["column", "patch"]].forEach(function (w) {
        var r = others(w[0], w[1])
        if (r && (!best || r.units.length < best.units.length)) best = r
    })
    if (best && best.units.length === 1) return best
    // a square whose egg would leave some row, column or patch with no room
    for (var u = 0; u < left.length; u++) {
        var room = left[u].room, off = []
        for (var i = 0; i < n * n; i++)
            if (open[i] && left[u].u.cells.indexOf(i) < 0 && room.every(function (j) { return nestBlocks(p, i, j) })) off.push(i)
        if (off.length) return {put: "twig", cells: off, because: room, rule: "starve", unit: left[u].u}
    }
    return best
}
function nestsPut(p, open, egg, i) {
    egg[i] = true
    for (var j = 0; j < open.length; j++) if (i === j || nestBlocks(p, i, j)) open[j] = false
}
function nestsReasoned(p) {
    var open = p.region.map(function () { return true }), egg = p.region.map(function () { return false }), units = nestUnits(p)
    for (var eggs = 0; eggs < p.n;) {
        var s = nestsStep(p, open, egg, units)
        if (!s) return false
        if (s.put === "egg") { nestsPut(p, open, egg, s.cells[0]); eggs++ }
        else s.cells.forEach(function (i) { open[i] = false })
    }
    return true
}
var patchNames = ["yellow", "green", "blue", "red", "orange", "mint", "grey"]
function unitName(u) { return u.kind === "patch" ? "the " + patchNames[u.at] + " patch" : u.kind + " " + (u.at + 1) }
function listed(names) { return names.length < 2 ? names[0] : names.slice(0, -1).join(", ") + " and " + names[names.length - 1] }
// What to look at next, on the board as it stands. {cells, because, wrong, text}
function nestsHint(p, cells) {
    var open = [], egg = [], i
    for (i = 0; i < cells.length; i++) {
        var right = p.answer.indexOf(i) >= 0
        if (cells[i] === 2 && !right) return {cells: [i], because: [], wrong: true, text: "This egg can't stay here. Take it away and look at its row, column and patch again."}
        if (cells[i] === 1 && right) return {cells: [i], because: [], wrong: true, text: "This square was ruled out too early. An egg may still fit here."}
        open.push(cells[i] !== 1); egg.push(false)
    }
    for (i = 0; i < cells.length; i++) if (cells[i] === 2) nestsPut(p, open, egg, i)
    var s = nestsStep(p, open, egg, nestUnits(p))
    if (!s) return null
    var text, many = s.cells.length > 1
    if (s.rule === "single") text = "Only one square is left for the egg of " + unitName(s.unit) + "."
    else if (s.rule === "starve") text = "An egg in " + (many ? "any of these squares" : "this square") + " would leave no room in " + unitName(s.unit) + ". Rule " + (many ? "them" : "it") + " out."
    else if (s.units.length === 1) text = "All the room of " + unitName(s.units[0]) + " is in " + unitName(s.inside[0]) + ". Its egg goes there, so rule out the other squares of " + unitName(s.inside[0]) + "."
    else text = "The eggs of " + listed(s.units.map(unitName)) + " all go in " + listed(s.inside.map(unitName)) + ". No other egg fits there, so rule out these squares."
    return {cells: s.cells, because: s.because.filter(function (i) { return s.cells.indexOf(i) < 0 && !egg[i] && open[i] }), text: text}
}

// ---------- Day & Night ----------   cells: 0 empty, 1 sun, 2 moon
function lines(n) {
    var out = []
    for (var i = 0; i < n; i++) {
        out.push(range(n).map(function (k) { return i * n + k }))
        out.push(range(n).map(function (k) { return k * n + i }))
    }
    return out
}
function fits(n, cells, links, all) {
    for (var l = 0; l < all.length; l++) {
        var line = all[l], count = [0, 0, 0]
        for (var k = 0; k < n; k++) {
            var v = cells[line[k]]
            count[v]++
            if (v && k >= 2 && cells[line[k - 1]] === v && cells[line[k - 2]] === v) return false
        }
        if (count[1] > n / 2 || count[2] > n / 2) return false
    }
    for (var j = 0; j < links.length; j++) {
        var a = cells[links[j][0]], b = cells[links[j][1]]
        if (a && b && (a === b) !== links[j][2]) return false
    }
    return true
}
function dnCount(n, cells, links, all, most) {
    var at = cells.indexOf(0)
    if (at < 0) return 1
    var found = 0
    for (var v = 1; v <= 2 && found < most; v++) {
        cells[at] = v
        if (fits(n, cells, links, all)) found += dnCount(n, cells, links, all, most - found)
        cells[at] = 0
    }
    return found
}
function daynight(seed) {
    var n = 6, random = rng("daynight " + seed), all = lines(n)
    var full = []
    for (var i = 0; i < n * n; i++) full.push(0)
    ;(function fill(at) {
        if (at === n * n) return true
        var order = random() < 0.5 ? [1, 2] : [2, 1]
        for (var k = 0; k < 2; k++) {
            full[at] = order[k]
            if (fits(n, full, [], all) && fill(at + 1)) return true
        }
        full[at] = 0
        return false
    })(0)
    var pairs = []
    for (var c = 0; c < n * n; c++) {
        if (c % n < n - 1) pairs.push([c, c + 1])
        if (c < n * (n - 1)) pairs.push([c, c + n])
    }
    var links = shuffled(pairs, random).slice(0, 8).map(function (p) { return [p[0], p[1], full[p[0]] === full[p[1]]] })
    var given = full.slice(), order = shuffled(range(n * n), random)
    for (var o = 0; o < order.length; o++) {
        var keep = given[order[o]]
        given[order[o]] = 0
        // one that still follows by reasoning has one answer: every step is forced
        if (!dnReasoned(n, given.slice(), links, all)) given[order[o]] = keep
    }
    return {n: n, given: given, links: links, answer: full}
}
// Reasoning: the next square that can only be one of the two. {cells, value, because, rule, line}
function dnFills(n, cells, line, links) {   // every way to finish one line
    var inside = links.filter(function (l) { return line.indexOf(l[0]) >= 0 && line.indexOf(l[1]) >= 0 })
        .map(function (l) { return [line.indexOf(l[0]), line.indexOf(l[1]), l[2]] }), out = [], v = []
    ;(function go(k, suns, moons) {
        if (suns > n / 2 || moons > n / 2) return
        if (k === n) { out.push(v.slice()); return }
        for (var x = 1; x <= 2; x++) {
            var was = cells[line[k]]
            if (was && was !== x) continue
            if (k > 1 && v[k - 1] === x && v[k - 2] === x) continue
            v[k] = x
            if (inside.every(function (l) { return l[0] !== k && l[1] !== k || l[0] > k || l[1] > k || (v[l[0]] === v[l[1]]) === l[2] })) go(k + 1, suns + (x === 1), moons + (x === 2))
        }
        v.length = k
    })(0, 0, 0)
    return out
}
function dnStep(n, cells, links, all) {
    var i, k, line, v
    for (i = 0; i < links.length; i++) {
        var a = cells[links[i][0]], b = cells[links[i][1]]
        if (!a !== !b) return {cells: [links[i][a ? 1 : 0]], value: links[i][2] ? a || b : 3 - (a || b), because: [links[i][a ? 0 : 1]], rule: links[i][2] ? "same" : "other"}
    }
    for (i = 0; i < all.length; i++) {
        line = all[i]
        for (k = 0; k < n - 1; k++) {
            v = cells[line[k]]
            if (!v) continue
            if (cells[line[k + 1]] === v) {
                if (k > 0 && !cells[line[k - 1]]) return {cells: [line[k - 1]], value: 3 - v, because: [line[k], line[k + 1]], rule: "pair"}
                if (k < n - 2 && !cells[line[k + 2]]) return {cells: [line[k + 2]], value: 3 - v, because: [line[k], line[k + 1]], rule: "pair"}
            }
            if (k < n - 2 && cells[line[k + 2]] === v && !cells[line[k + 1]]) return {cells: [line[k + 1]], value: 3 - v, because: [line[k], line[k + 2]], rule: "gap"}
        }
    }
    for (i = 0; i < all.length; i++) {
        line = all[i]
        for (v = 1; v <= 2; v++) {
            var have = line.filter(function (x) { return cells[x] === v }), free = line.filter(function (x) { return !cells[x] })
            if (have.length === n / 2 && free.length) return {cells: free, value: 3 - v, because: have, rule: "full", line: i}
        }
    }
    for (i = 0; i < all.length; i++) {
        line = all[i]
        if (line.every(function (x) { return cells[x] })) continue
        var ways = dnFills(n, cells, line, links)
        for (k = 0; k < n; k++)
            if (!cells[line[k]] && ways.length && ways.every(function (w) { return w[k] === ways[0][k] }))
                return {cells: [line[k]], value: ways[0][k], because: line.filter(function (x) { return cells[x] }), rule: "line", line: i}
    }
    return null
}
function dnReasoned(n, cells, links, all) {
    for (;;) {
        if (cells.indexOf(0) < 0) return true
        var s = dnStep(n, cells, links, all)
        if (!s) return false
        s.cells.forEach(function (i) { cells[i] = s.value })
    }
}
function daynightHint(p, cells) {
    for (var i = 0; i < cells.length; i++)
        if (cells[i] && cells[i] !== p.answer[i]) return {cells: [i], because: [], wrong: true, text: "This " + (cells[i] === 1 ? "sun" : "moon") + " doesn't fit here. Change it, then check the squares around it."}
    var s = dnStep(p.n, cells, p.links, lines(p.n))
    if (!s) return null
    var it = s.value === 1 ? "sun" : "moon", not = s.value === 1 ? "moon" : "sun"
    var where = s.line === undefined ? "" : (s.line % 2 ? "column " : "row ") + (Math.floor(s.line / 2) + 1)
    return {cells: s.cells, because: s.because, value: s.value, text:
        s.rule === "same" ? "The = says these two are alike. So this is a " + it + " too." :
        s.rule === "other" ? "The × says these two are different. So this is a " + it + "." :
        s.rule === "pair" ? "Two " + not + "s are already side by side. A third is not allowed, so this is a " + it + "." :
        s.rule === "gap" ? "With a " + not + " here there would be three in a row. So this is a " + it + "." :
        s.rule === "full" ? where.charAt(0).toUpperCase() + where.slice(1) + " already has its three " + not + "s. Fill the rest with " + it + "s." :
        "Look along " + where + ". Try both here: only a " + it + " lets you finish it with three of each."}
}
function daynightProblems(p, cells) {
    var n = p.n, bad = {}, all = lines(n)
    all.forEach(function (line) {
        var count = [0, 0, 0]
        for (var k = 0; k < n; k++) {
            var v = cells[line[k]]
            count[v]++
            if (v && k >= 2 && cells[line[k - 1]] === v && cells[line[k - 2]] === v) bad[line[k]] = bad[line[k - 1]] = bad[line[k - 2]] = true
        }
        for (var s = 1; s <= 2; s++)
            if (count[s] > n / 2) line.forEach(function (i) { if (cells[i] === s) bad[i] = true })
    })
    p.links.forEach(function (l) {
        var a = cells[l[0]], b = cells[l[1]]
        if (a && b && (a === b) !== l[2]) bad[l[0]] = bad[l[1]] = true
    })
    return bad
}
function daynightSolved(p, cells) { return cells.indexOf(0) < 0 && Object.keys(daynightProblems(p, cells)).length === 0 }

// ---------- Flight Path ----------
function flight(seed) {
    var n = 6, random = rng("flight " + seed), path = []
    for (var r = 0; r < n; r++)
        for (var c = 0; c < n; c++) path.push(r * n + (r % 2 ? n - 1 - c : c))
    // "backbite": turn an end of the path back into itself, many times over, for a winding path that still fills the board
    for (var step = 0; step < 4000; step++) {
        if (random() < 0.5) path.reverse()
        var end = path[0], near = around(end, n)
        var next = near[Math.floor(random() * near.length)]
        var at = path.indexOf(next)
        if (at > 1) path = path.slice(0, at).reverse().concat(path.slice(at))
    }
    var k = 8, marks = {}, N = n * n
    for (var m = 0; m < k; m++) {
        var spot = Math.round(m * (N - 1) / (k - 1))
        if (m > 0 && m < k - 1) spot += Math.floor(random() * 3) - 1
        marks[path[spot]] = m + 1
    }
    // Clouds close the ways that other lines would take, until only this one is left; then those not needed go.
    var p = {n: n, marks: marks, count: k, answer: path, walls: []}, used = {}
    for (var q = 1; q < N; q++) used[edge(path[q - 1], path[q])] = true
    for (;;) {
        var other = flightLines(p, 12).filter(function (l) { return l.some(function (x, y) { return x !== path[y] }) })
        if (!other.length) break
        var votes = {}, best = "", most = 0
        other.forEach(function (l) { for (var y = 1; y < N; y++) { var e = edge(l[y - 1], l[y]); if (!used[e]) votes[e] = (votes[e] || 0) + 1 } })
        for (var e in votes) { var weight = votes[e] + random() * 0.9; if (weight > most) { most = weight; best = e } }
        p.walls.push(best.split("-").map(Number))
    }
    for (var w = p.walls.length - 1; w >= 0; w--) {
        var taken = p.walls.splice(w, 1)[0]
        if (flightLines(p, 2).length > 1) p.walls.splice(w, 0, taken)
    }
    return p
}
function edge(a, b) { return Math.min(a, b) + "-" + Math.max(a, b) }
function walled(p, a, b) {
    for (var i = 0; i < (p.walls || []).length; i++) { var w = p.walls[i]; if ((w[0] === a && w[1] === b) || (w[0] === b && w[1] === a)) return true }
    return false
}
// up to `most` lines that solve the puzzle. A line is given up as soon as it cuts a square off.
function flightLines(p, most) {
    var n = p.n, N = n * n, near = [], mark = [], used = [], path = [], out = [], seen = [], stack = [], stamp = 0
    for (var i = 0; i < N; i++) {
        near.push(around(i, n).filter(function (j) { return !walled(p, i, j) }))
        mark.push(p.marks[i] || 0); used.push(false); seen.push(0); stack.push(0)
    }
    var last = mark.indexOf(p.count)
    function hopeful(head, left) {
        var top = 0, count = 0
        stamp++
        stack[top++] = head; seen[head] = stamp
        while (top) {
            var a = near[stack[--top]]
            for (var k = 0; k < a.length; k++) if (!used[a[k]] && seen[a[k]] !== stamp) { seen[a[k]] = stamp; count++; stack[top++] = a[k] }
        }
        if (count !== left) return false
        for (var i = 0; i < N; i++) {
            if (used[i] || i === last) continue
            var ways = 0, b = near[i]
            for (var j = 0; j < b.length; j++) if (!used[b[j]] || b[j] === head) ways++
            if (ways < 2) return false
        }
        return true
    }
    function go(i, next) {
        used[i] = true; path.push(i)
        if (path.length === N) out.push(path.slice())
        else if (i !== last && hopeful(i, N - path.length)) {
            var a = near[i]
            for (var k = 0; k < a.length && out.length < most; k++) {
                var b = a[k], m = mark[b]
                if (!used[b] && (!m || m === next)) go(b, m ? next + 1 : next)
            }
        }
        used[i] = false; path.pop()
    }
    go(flightStart(p), 2)
    return out
}
function flightHint(p, path) {
    for (var i = 0; i < path.length; i++)
        if (path[i] !== p.answer[i]) return {cells: [path[i - 1]], because: [], wrong: true, back: i, text: "From here on the line can't reach every square. Go back to this one and turn another way."}
    var next = p.answer.slice(path.length, path.length + 3)
    return {cells: next, because: [], path: (path.length ? [path[path.length - 1]] : []).concat(next),
            text: path.length ? "Fly this way next. Any other way leaves a square behind." : "Start at number 1 and fly this way."}
}
function flightStart(p) { for (var i in p.marks) if (p.marks[i] === 1) return Number(i); return 0 }
// may this square be added to the path?
function flightCanGo(p, path, i) {
    if (!path.length) return i === flightStart(p)
    if (path.indexOf(i) >= 0 || around(path[path.length - 1], p.n).indexOf(i) < 0 || walled(p, path[path.length - 1], i)) return false
    var mark = p.marks[i]
    if (!mark) return true
    var passed = 0
    for (var k = 0; k < path.length; k++) if (p.marks[path[k]]) passed++
    return mark === passed + 1
}
function flightSolved(p, path) {
    if (path.length !== p.n * p.n) return false
    var so = []
    for (var k = 0; k < path.length; k++) {
        if (!flightCanGo(p, so, path[k])) return false
        so.push(path[k])
    }
    return p.marks[path[path.length - 1]] === p.count
}

// ---------- keeping a half done board ----------
// One short line of text: kind, seconds, hints, then the squares (or the line, two digits for each square).
function packed(kind, squares, seconds, hints) {
    return kind + "." + Math.max(0, Math.round(seconds)) + "." + (hints || 0) + "." +
        (kind === "flight" ? squares.map(function (i) { return (i < 10 ? "0" : "") + i }).join("") : squares.join(""))
}
function unpacked(kind, p, text) {   // null when it isn't a board of this puzzle
    var part = String(text || "").split("."), N = p.n * p.n, cells = [], trail = [], i
    if (part.length !== 4 || part[0] !== kind || !/^\d{1,6}$/.test(part[1]) || !/^\d{1,2}$/.test(part[2]) || !/^\d*$/.test(part[3])) return null
    if (kind === "flight") {
        for (i = 0; i + 1 < part[3].length; i += 2) {
            var at = Number(part[3].substr(i, 2))
            if (!flightCanGo(p, trail, at)) return null
            trail.push(at)
        }
    } else {
        cells = part[3].split("").map(Number)
        if (cells.length !== N || cells.some(function (v) { return v > 2 })) return null
        if (p.given && p.given.some(function (v, k) { return v && v !== cells[k] })) return null
    }
    return {cells: cells, trail: trail, seconds: Number(part[1]), hints: Number(part[2])}
}
// Kept for as long as the desktop runs: today's puzzles, so each is made once, and boards for a Feather that
// has no place to keep them (before 3.2.0).
var made = {}, holding = {}, seen = {}
function today(kind, day) {
    if (!kind || !day) return null
    if (made.day !== day) made = {day: day}
    if (!made[kind]) made[kind] = {nests: nests, daynight: daynight, flight: flight}[kind](day)
    return made[kind]
}
function hold(day, kind, text) {
    if (holding.day !== day) holding = {day: day}
    holding[kind] = text
}
function held(day, kind, stored) { return holding.day === day && holding[kind] !== undefined ? holding[kind] : stored || "" }
