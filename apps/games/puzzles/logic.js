.pragma library
// Three daily logic puzzles. Each day's puzzle is made from the date, so it is the same all day.
//   Nests        one egg in every row, every column and every colour patch; no two eggs touch
//   Day & Night  half suns, half moons in every line; never three alike side by side; = and x join neighbours
//   Flight Path  one path through every square, passing the numbers in order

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
        if (nestSolutions(n, region, 2) === 1) return {n: n, region: region}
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
        if (dnCount(n, given.slice(), links, all, 2) !== 1) given[order[o]] = keep
    }
    return {n: n, given: given, links: links}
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
    var k = 8, marks = {}
    for (var m = 0; m < k; m++) {
        var spot = Math.round(m * (n * n - 1) / (k - 1))
        if (m > 0 && m < k - 1) spot += Math.floor(random() * 3) - 1
        marks[path[spot]] = m + 1
    }
    return {n: n, marks: marks, count: k, answer: path}
}
function flightStart(p) { for (var i in p.marks) if (p.marks[i] === 1) return Number(i); return 0 }
// may this square be added to the path?
function flightCanGo(p, path, i) {
    if (!path.length) return i === flightStart(p)
    if (path.indexOf(i) >= 0 || around(path[path.length - 1], p.n).indexOf(i) < 0) return false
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
