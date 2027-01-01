// Made once from ICU's islamic-umalqura calendar (tools/make_hijri.cpp): years 1440 to 1500.
// start = first day of Muharram, in days since 1970-01-01; long = bit m set when month m+1 has 30 days.
static constexpr int HIJRI_FIRST = 1440, HIJRI_LAST = 1500;
struct HijriYear { int start; unsigned short longs; };
static constexpr HijriYear HIJRI[] = {
    {17785, 0x2ba},    {18139, 0x5b5},    {18494, 0x5aa},    {18848, 0xd55},
    {19203, 0xa9a},    {19557, 0x92e},    {19911, 0x26e},    {20265, 0x55d},
    {20620, 0xada},    {20975, 0x6d4},    {21329, 0x6a5},    {21683, 0xb27},
    {22038, 0xa4d},    {22392, 0x4ad},    {22746, 0x56d},    {23101, 0xb5a},
    {23456, 0x754},    {23810, 0xf49},    {24165, 0xe92},    {24519, 0xd26},
    {24873, 0xa56},    {25227, 0x356},    {25581, 0x6b5},    {25936, 0xbaa},
    {26291, 0xb92},    {26645, 0xb25},    {26999, 0x68b},    {27353, 0xa9b},
    {27708, 0x55a},    {28062, 0xada},    {28417, 0x5b4},    {28771, 0xda9},
    {29126, 0xb52},    {29480, 0xa9a},    {29834, 0x536},    {30188, 0x276},
    {30542, 0x575},    {30897, 0xaf2},    {31252, 0x6d4},    {31606, 0x6a9},
    {31960, 0x555},    {32314, 0x2ad},    {32668, 0x4bd},    {33023, 0x9ba},
    {33378, 0x574},    {33732, 0xb69},    {34087, 0xb52},    {34441, 0xa95},
    {34795, 0x52d},    {35149, 0xa5d},    {35504, 0x4da},    {35858, 0xad9},
    {36213, 0x6b2},    {36567, 0xe95},    {36922, 0xe2a},    {37276, 0xc96},
    {37630, 0x92e},    {37984, 0xaad},    {38339, 0x56a},    {38693, 0xd65},
    {39048, 0xd4a},};
