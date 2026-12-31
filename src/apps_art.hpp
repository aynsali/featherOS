// Feather's own app icons, in the current Android manner: a white circle holding a flat, coloured mark.
// Drawn on a 100-unit square.
#pragma once
#include <QString>

static QString appMark(const QString &id) {
    if (id == "browser")   // a globe
        return R"(<circle cx="50" cy="50" r="27" fill="#d7e8ff"/><g fill="none" stroke="#1a6fe0" stroke-width="5.5"><circle cx="50" cy="50" r="27"/><ellipse cx="50" cy="50" rx="11.5" ry="27"/><path d="M24 41h52M24 59h52"/></g>)";
    if (id == "files")
        return R"(<path d="M22 32a6 6 0 0 1 6-6h13l8 8h23a6 6 0 0 1 6 6v6H22Z" fill="#1c64d9"/><rect x="22" y="39" width="56" height="35" rx="7" fill="#5b9dff"/><rect x="33" y="59" width="22" height="6" rx="3" fill="#d6e6ff"/>)";
    if (id == "academic")   // a graduation cap
        return R"(<path d="M32 49v17c0 5 8 10 18 10s18-5 18-10V49L50 58Z" fill="#7d9bea"/><path d="M50 27 18 42l32 15 32-15Z" fill="#3457a8"/><path d="M76 46v20" stroke="#f0a41e" stroke-width="5" stroke-linecap="round"/><circle cx="76" cy="69" r="5" fill="#f0a41e"/>)";
    if (id == "ilm")   // a lantern
        return R"(<circle cx="50" cy="20" r="5.500" fill="none" stroke="#0c7a68" stroke-width="3.500"/><path d="M41 24h18l8 11H33Z" fill="#0c7a68"/><rect x="34" y="34" width="32" height="34" rx="9" fill="#19a58c"/><path d="M50 41c7 8 9 13 5 18a6.500 6.500 0 0 1-10 0c-4-5-2-10 5-18Z" fill="#ffd45e"/><rect x="38" y="70" width="24" height="8" rx="4" fill="#0c7a68"/>)";
    if (id == "build")   // blocks
        return R"(<rect x="24" y="52" width="24" height="24" rx="6" fill="#7a4fe0"/><rect x="52" y="52" width="24" height="24" rx="6" fill="#f2a72e"/><rect x="38" y="24" width="24" height="24" rx="6" fill="#22b8a6"/>)";
    if (id == "quran")   // a book open on its stand
        return R"(<path d="m34 60 32 18M66 60 34 78" stroke="#a9743f" stroke-width="7" stroke-linecap="round"/><path d="M50 34c-8-7-19-8-28-6v28c10-2 20 0 28 6 8-6 18-8 28-6V28c-9-2-20-1-28 6Z" fill="#17845a"/><path d="M50 36v24" stroke="#ffffff" stroke-width="3.5"/><path d="M29 37c6-1 10 0 14 2M29 46c6-1 10 0 14 2M71 37c-6-1-10 0-14 2M71 46c-6-1-10 0-14 2" fill="none" stroke="#bfead4" stroke-width="3" stroke-linecap="round"/>)";
    if (id == "code")
        return R"(<g fill="none" stroke-width="8" stroke-linecap="round" stroke-linejoin="round"><path d="M36 35 22 50l14 15M64 35l14 15-14 15" stroke="#7048e8"/><path d="M55 29 45 71" stroke="#f08c2e"/></g>)";
    if (id == "notes")
        return R"(<rect x="27" y="22" width="44" height="56" rx="8" fill="#ffd257"/><path d="M36 37h26M36 49h26M36 61h15" stroke="#8a6100" stroke-width="5" stroke-linecap="round"/><path d="m60 70 4-12 14-15 8 8-14 15Z" fill="#e8622c"/>)";
    if (id == "terminal")
        return R"(<rect x="21" y="25" width="58" height="50" rx="11" fill="#2b303c"/><path d="m32 40 11 10-11 10" fill="none" stroke="#5be39a" stroke-width="6" stroke-linecap="round" stroke-linejoin="round"/><path d="M50 62h18" stroke="#ffffff" stroke-width="6" stroke-linecap="round"/>)";
    if (id == "arena")   // a shield with a bolt
        return R"(<path d="M50 21 76 31v17c0 17-11 28-26 33-15-5-26-16-26-33V31Z" fill="#d93f33"/><path d="M55 31 37 54h11l-3 17 19-25H52Z" fill="#ffd45e"/>)";
    if (id == "music")
        return R"(<path d="M41 32 72 25v38" fill="none" stroke="#c2275a" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"/><path d="M41 32v39" stroke="#c2275a" stroke-width="7" stroke-linecap="round"/><ellipse cx="33" cy="71" rx="11" ry="9" fill="#ef5a86"/><ellipse cx="64" cy="64" rx="11" ry="9" fill="#ef5a86"/>)";
    if (id == "parent")   // a grown-up and a child
        return R"(<circle cx="40" cy="34" r="11" fill="#2f7d66"/><path d="M21 74c0-16 8-25 19-25s19 9 19 25Z" fill="#2f7d66"/><circle cx="66" cy="46" r="9" fill="#f29a2e"/><path d="M50 76c0-12 7-18 16-18s16 6 16 18Z" fill="#f29a2e"/>)";
    if (id == "settings") {
        QString teeth;
        for (int a = 0; a < 360; a += 45) teeth += QString(R"x(<rect x="44" y="21" width="12" height="17" rx="4" transform="rotate(%1 50 50)"/>)x").arg(a);
        return "<g fill=\"#5d6a78\">" + teeth + "</g><circle cx=\"50\" cy=\"50\" r=\"17\" fill=\"none\" stroke=\"#5d6a78\" stroke-width=\"12\"/><circle cx=\"50\" cy=\"50\" r=\"7\" fill=\"#3b82f6\"/>";
    }
    if (id == "screentime")   // an hourglass
        return R"(<path d="M34 29c0 13 12 14 12 21S34 58 34 71h32c0-13-12-14-12-21s12-8 12-21Z" fill="#bfe9f2"/><path d="M41 71c1-8 6-10 9-13 3 3 8 5 9 13ZM41 39h18c-2 5-7 6-9 9-2-3-7-4-9-9Z" fill="#f2a72e"/><path d="M29 26h42M29 74h42" stroke="#1788a3" stroke-width="8" stroke-linecap="round"/>)";
    if (id == "games")   // a game pad
        return R"(<path d="M34 34h32c11 0 17 12 18 27 1 9-4 14-10 13-7-1-9-10-15-10H41c-6 0-8 9-15 10-6 1-11-4-10-13 1-15 7-27 18-27Z" fill="#2e9e47"/><path d="M36 43v14M29 50h14" stroke="#ffffff" stroke-width="5.500" stroke-linecap="round"/><circle cx="63" cy="55" r="4.500" fill="#ffd45e"/><circle cx="72" cy="45" r="4.500" fill="#ffffff"/>)";
    if (id == "rewards")   // a cup
        return R"(<path d="M33 30H22c0 14 6 21 16 22M67 30h11c0 14-6 21-16 22" fill="none" stroke="#d28a0c" stroke-width="6" stroke-linecap="round"/><path d="M32 24h36v19c0 12-8 20-18 20s-18-8-18-20Z" fill="#f6b21f"/><path d="M50 61v10" stroke="#d28a0c" stroke-width="8"/><rect x="34" y="70" width="32" height="8" rx="4" fill="#d28a0c"/><path d="m50 31 3.500 7.500 8 1-6 5.500 1.500 8-7-4-7 4 1.500-8-6-5.500 8-1Z" fill="#ffffff"/>)";
    if (id == "videos")   // a clapper board
        return R"(<rect x="24" y="43" width="52" height="33" rx="8" fill="#5b4bc4"/><path d="m23 33 50-10 3 12-50 10Z" fill="#8b7cf0"/><path d="m35 31 8 10M51 28l8 10" stroke="#ffffff" stroke-width="5"/><path d="M44 51v17l15-8.500Z" fill="#ffffff"/>)";
    if (id == "learn")
        return R"(<path d="M50 34c-8-7-19-8-28-6v40c10-2 20 0 28 6Z" fill="#2f6bd8"/><path d="M50 34c8-7 19-8 28-6v40c-10-2-20 0-28 6Z" fill="#7fabf5"/>)";
    // any other program
    return R"(<rect x="27" y="27" width="21" height="21" rx="7" fill="#3b82f6"/><rect x="52" y="27" width="21" height="21" rx="10.500" fill="#ef5a4c"/><rect x="27" y="52" width="21" height="21" rx="10.500" fill="#f2a72e"/><rect x="52" y="52" width="21" height="21" rx="7" fill="#2e9e47"/>)";
}
