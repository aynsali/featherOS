#include <unicode/ucal.h>
#include <cstdio>
#include <cmath>
int main() {   // the Umm al-Qura calendar: first day of each year since 1970-01-01, and which months have 30 days
    UErrorCode e = U_ZERO_ERROR;
    UChar zone[] = {'U','T','C',0};
    UCalendar *c = ucal_open(zone, -1, "en@calendar=islamic-umalqura", UCAL_DEFAULT, &e);
    const int first = 1440, last = 1500;
    printf("// Made once from ICU's islamic-umalqura calendar (tools/make_hijri.cpp): years %d to %d.\n", first, last);
    printf("// start = first day of Muharram, in days since 1970-01-01; long = bit m set when month m+1 has 30 days.\n");
    printf("static constexpr int HIJRI_FIRST = %d, HIJRI_LAST = %d;\n", first, last);
    printf("struct HijriYear { int start; unsigned short longs; };\nstatic constexpr HijriYear HIJRI[] = {\n");
    for (int y = first; y <= last; ++y) {
        int start = 0; unsigned mask = 0;
        for (int m = 0; m < 12; ++m) {
            ucal_clear(c);
            ucal_set(c, UCAL_YEAR, y); ucal_set(c, UCAL_MONTH, m); ucal_set(c, UCAL_DATE, 1); ucal_set(c, UCAL_HOUR_OF_DAY, 12);
            double ms = ucal_getMillis(c, &e);
            if (m == 0) start = (int)std::floor(ms / 86400000.0);
            if (ucal_getLimit(c, UCAL_DATE, UCAL_ACTUAL_MAXIMUM, &e) == 30) mask |= 1u << m;
        }
        printf("    {%d, 0x%03x},%s", start, mask, (y - first) % 4 == 3 ? "\n" : "");
    }
    printf("};\n");
    ucal_close(c);
    if (U_FAILURE(e)) { fprintf(stderr, "%s\n", u_errorName(e)); return 1; }
    return 0;
}
