// What the keyboard's volume keys do. Used by the desktop, and by feather-ctl when the desktop is down for a game.
// The machine may have PipeWire, PulseAudio, plain ALSA or no sound at all; each is found when the key is pressed.
#pragma once
#include "common.hpp"

namespace hwkeys {

// cmd is "volume-up", "volume-down" or "volume-mute". Returns the level now (0 when muted), or -1 with no sound.
inline int volume(const std::string &cmd) {
    bool mute = cmd == "volume-mute", up = cmd == "volume-up";
    if (onPath("wpctl")) {
        std::vector<std::string> change = {"wpctl", mute ? "set-mute" : "set-volume", "-l", "1.0", "@DEFAULT_AUDIO_SINK@", mute ? "toggle" : up ? "5%+" : "5%-"};
        if (mute) change.erase(change.begin() + 2, change.begin() + 4);
        runCmd(change, 5);
        if (!mute) runCmd({"wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", "0"}, 5);
        std::string out = runCmd({"wpctl", "get-volume", "@DEFAULT_AUDIO_SINK@"}, 5).out;
        size_t at = out.find_first_of("0123456789");
        if (at != std::string::npos) return out.find("MUTED") != std::string::npos ? 0 : std::min(100, (int)(std::atof(out.c_str() + at) * 100 + 0.5));
    }
    auto percent = [](const std::string &out) {
        size_t pc = out.find('%');
        if (pc == std::string::npos) return -1;
        size_t a = pc;
        while (a > 0 && isdigit((unsigned char)out[a - 1])) --a;
        return a < pc ? std::atoi(out.substr(a, pc - a).c_str()) : -1;
    };
    if (onPath("pactl")) {
        if (mute) runCmd({"pactl", "set-sink-mute", "@DEFAULT_SINK@", "toggle"}, 5);
        else {
            int now = percent(runCmd({"pactl", "get-sink-volume", "@DEFAULT_SINK@"}, 5).out);
            if (now >= 0) {
                runCmd({"pactl", "set-sink-volume", "@DEFAULT_SINK@", std::to_string(std::max(0, std::min(100, now + (up ? 5 : -5)))) + "%"}, 5);
                runCmd({"pactl", "set-sink-mute", "@DEFAULT_SINK@", "0"}, 5);
            }
        }
        int level = percent(runCmd({"pactl", "get-sink-volume", "@DEFAULT_SINK@"}, 5).out);
        if (level >= 0) return runCmd({"pactl", "get-sink-mute", "@DEFAULT_SINK@"}, 5).out.find("yes") != std::string::npos ? 0 : std::min(100, level);
    }
    if (!onPath("amixer")) return -1;
    std::string out = mute ? runCmd({"amixer", "sset", "Master", "toggle"}, 5).out : runCmd({"amixer", "sset", "Master", up ? "5%+" : "5%-", "unmute"}, 5).out;
    int level = percent(out);
    return level < 0 ? -1 : out.find("[off]") != std::string::npos ? 0 : level;
}

}  // namespace hwkeys
