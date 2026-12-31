// The three study apps' icons, drawn here (48-unit drawings on the usual 100-unit tile).
#pragma once
#include <QJsonArray>
#include <QString>

static QJsonArray studyArt(const QString &id) {
    auto tile = [](const char *top, const char *bottom, const QString &body) {
        return QJsonArray{top, bottom, "<g transform=\"scale(2.0833)\">" + body + "</g>"};
    };
    if (id == "academic")
        return tile("#4f7df0", "#24449f", "<path d=\"M13 15h6v18h-6zM21 12h6v21h-6zM29.5 17l5.6 1.5-4 15.5-5.4-1.4z\" fill=\"#fff\"/><path d=\"M11 36h27\" stroke=\"#fff\" stroke-width=\"2.6\" stroke-linecap=\"round\"/>");
    if (id == "ilm")
        return tile("#1ba583", "#075443", "<path d=\"M24 8l4.7 4.7h6.6v6.6L40 24l-4.7 4.7v6.6h-6.6L24 40l-4.7-4.7h-6.6v-6.6L8 24l4.7-4.7v-6.6h6.6z\" fill=\"none\" stroke=\"#f3d792\" stroke-width=\"2.4\"/>"
                                          "<path d=\"M24 19c-2.6-1.7-5.4-2-8-1.4v11c2.6-.6 5.4-.3 8 1.4 2.6-1.7 5.4-2 8-1.4v-11c-2.6-.6-5.4-.3-8 1.4zm0 0v11\" fill=\"none\" stroke=\"#fff\" stroke-width=\"2.2\" stroke-linejoin=\"round\"/>");
    if (id == "build")
        return tile("#8b6cff", "#3d1fa8", "<g stroke=\"#fff\" stroke-width=\"1.6\" stroke-linejoin=\"round\"><path d=\"M15 27l8-4.5 8 4.5-8 4.5z\" fill=\"#ffb08c\"/><path d=\"M15 27v8l8 4.5v-8z\" fill=\"#ff7a45\"/><path d=\"M31 27v8l-8 4.5v-8z\" fill=\"#d9531f\"/>"
                                          "<path d=\"M23 13.5l8-4.5 8 4.5-8 4.5z\" fill=\"#fff\"/><path d=\"M23 13.5v8l8 4.5v-8z\" fill=\"#d9d0ff\"/><path d=\"M39 13.5v8L31 26v-8z\" fill=\"#a893f5\"/></g>");
    return {};
}
