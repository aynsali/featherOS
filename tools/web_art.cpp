// Writes the four chest drawings the dashboard shows. Run after changing src/badge_art.hpp:
//   g++ -std=c++20 -fPIC tools/web_art.cpp -o /tmp/web_art $(pkg-config --cflags --libs Qt6Core) && /tmp/web_art web
#include <QFile>
#include <QString>
#include "../src/badge_art.hpp"

int main(int argc, char **argv) {
    const char *names[] = {"wood", "silver", "gold", "gem"};
    for (int i = 0; i < 4 && argc > 1; ++i) {
        QFile f(QString(argv[1]) + "/chest-" + names[i] + ".svg");
        if (!f.open(QIODevice::WriteOnly)) return 1;
        f.write(("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 200 200\">" + badgeart::gameChest(i, "closed") + "</svg>\n").toUtf8());
    }
    return 0;
}
