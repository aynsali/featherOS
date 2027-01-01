// Prayer times and the Hijri date, worked out on the laptop with no network. The times follow the usual
// astronomical method; Feather starts with the one usual in Bangladesh (Karachi angles, Hanafi Asr) at Savar.
// The Hijri date is the Umm al-Qura calendar, which a parent may shift month by month for the local sighting.
#pragma once
#include <cmath>
#include <ctime>
#include <string>
#include "hijri_table.hpp"

namespace prayer {

enum { FAJR, DHUHR, ASR, MAGHRIB, ISHA, COUNT };
static const char *const KEYS[] = {"fajr", "dhuhr", "asr", "maghrib", "isha"};
static const char *const NAMES[] = {"Fajr", "Dhuhr", "Asr", "Maghrib", "Isha"};

struct Place {
    double lat = 23.8583, lng = 90.2667;   // Savar, Dhaka
    double fajr = 18, isha = 18;           // the sun's angle below the horizon: University of Karachi
    int asr = 2;                           // shadow length for Asr: 2 Hanafi, 1 the others
    int shift[COUNT] = {0, 0, 0, 0, 0};    // minutes a parent adds or takes away
};

struct Day { double start[COUNT]; double sunrise; };   // seconds since 1970

// days since 1970-01-01 of a calendar date
inline long dayNumber(int y, int m, int d) {
    y -= m <= 2;
    const long era = (y >= 0 ? y : y - 399) / 400;
    const long yoe = y - era * 400;
    const long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
inline long dayNumber(const std::string &date) {   // "YYYY-MM-DD"
    return dayNumber(std::atoi(date.c_str()), std::atoi(date.c_str() + 5), std::atoi(date.c_str() + 8));
}

// The times of one date, as moments. Worked in universal time, so the laptop's time zone setting plays no part
// in when a prayer is: only in how it is shown.
inline Day times(long day, const Place &p) {
    const double R = M_PI / 180;
    const double n = day - 10957.5 + 0.5 - p.lng / 360;   // days since noon 1 January 2000, near local noon
    const double g = std::fmod(357.529 + 0.98560028 * n, 360), q = std::fmod(280.459 + 0.98564736 * n, 360);
    const double l = std::fmod(q + 1.915 * std::sin(g * R) + 0.020 * std::sin(2 * g * R), 360);
    const double e = 23.439 - 0.00000036 * n;
    double ra = std::atan2(std::cos(e * R) * std::sin(l * R), std::cos(l * R)) / R / 15;
    if (ra < 0) ra += 24;
    const double dec = std::asin(std::sin(e * R) * std::sin(l * R)) / R;
    double eqt = q / 15 - ra;
    if (eqt > 12) eqt -= 24;
    if (eqt < -12) eqt += 24;
    const double noon = 12 - p.lng / 15 - eqt;   // hours, universal time
    auto span = [&](double altitude) {           // hours between noon and the sun being at this altitude
        double c = (std::sin(altitude * R) - std::sin(p.lat * R) * std::sin(dec * R)) / (std::cos(p.lat * R) * std::cos(dec * R));
        return std::acos(std::max(-1.0, std::min(1.0, c))) / R / 15;
    };
    const double asrAltitude = std::atan(1.0 / (p.asr + std::tan(std::fabs(p.lat - dec) * R))) / R;
    const double midnight = day * 86400.0;
    auto at = [&](double hours, int shift) { return std::floor((midnight + hours * 3600) / 60 + 0.5) * 60 + shift * 60; };
    Day out;
    out.start[FAJR] = at(noon - span(-p.fajr), p.shift[FAJR]);
    out.sunrise = at(noon - span(-0.833), 0);
    out.start[DHUHR] = at(noon + 1.0 / 60, p.shift[DHUHR]);   // a minute after the sun's highest point
    out.start[ASR] = at(noon + span(asrAltitude), p.shift[ASR]);
    out.start[MAGHRIB] = at(noon + span(-0.833), p.shift[MAGHRIB]);
    out.start[ISHA] = at(noon + span(-p.isha), p.shift[ISHA]);
    return out;
}

// when a prayer's time is over: Fajr at sunrise, Isha at the next day's Fajr, the others when the next begins
inline double ends(long day, int which, const Place &p) {
    const Day d = times(day, p);
    if (which == FAJR) return d.sunrise;
    if (which == ISHA) return times(day + 1, p).start[FAJR];
    return d.start[which + 1];
}

// ---------- the Hijri date ----------
struct Hijri { int year = 0, month = 0, day = 0, length = 30; };   // month 1 to 12
static const char *const MONTHS[] = {"Muharram", "Safar", "Rabi al-Awwal", "Rabi al-Thani", "Jumada al-Ula", "Jumada al-Thani",
                                     "Rajab", "Shaban", "Ramadan", "Shawwal", "Dhul Qadah", "Dhul Hijjah"};

// shift(year, month) is the parent's correction for a month, in days: +1 when the month began a day later here
template <class Shift>
Hijri hijri(long day, Shift shift) {
    Hijri out;
    for (int i = 0; i <= HIJRI_LAST - HIJRI_FIRST; ++i) {
        long first = HIJRI[i].start;
        for (int m = 0; m < 12; ++m) {
            const int len = (HIJRI[i].longs >> m & 1) ? 30 : 29;
            const int year = HIJRI_FIRST + i;
            const long from = first + shift(year, m + 1);
            const long next = first + len + shift(m == 11 ? year + 1 : year, m == 11 ? 1 : m + 2);
            if (day >= from && day < next) return {year, m + 1, int(day - from) + 1, int(next - from)};
            first += len;
        }
    }
    return out;
}
inline Hijri hijri(long day) { return hijri(day, [](int, int) { return 0; }); }

}
