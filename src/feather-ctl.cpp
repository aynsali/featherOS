// Send one keyboard-shortcut command to the running Feather desktop.
#include "common.hpp"
#include "hwkeys.hpp"

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    if (std::string(argv[1]) == "--ping") {  // is the rules service answering?
        sockaddr_un a;
        int fd = unixAddress(socketPath(), a);
        return fd >= 0 && connect(fd, (sockaddr *)&a, sizeof a) == 0 ? 0 : 1;
    }
    if (std::string(argv[1]) == "--game-on") {  // is a game mode game running? (the desktop stays down until it ends)
        std::string reply;
        return askSocket(socketPath(), "{\"op\":\"game_on\"}", reply, 5) && reply.find("\"data\":true") != std::string::npos ? 0 : 1;
    }
    if (std::string(argv[1]) == "--end-game") {
        std::string reply;
        return askSocket(socketPath(), "{\"op\":\"game_end\"}", reply, 5) ? 0 : 1;
    }
    const char *run = std::getenv("XDG_RUNTIME_DIR");
    std::string path = (run && *run ? std::string(run) : "/tmp/runtime-" + std::to_string(getuid())) + "/feather-shell.sock";
    sockaddr_un a;
    int fd = unixAddress(path, a);
    if (fd < 0 || connect(fd, (sockaddr *)&a, sizeof a) != 0) {
        // the desktop is down (an action game has the computer): the keys still work, without the drawer
        std::string cmd = argv[1], reply;
        if (cmd.rfind("volume-", 0) == 0) return hwkeys::volume(cmd) < 0;
        if (cmd.rfind("brightness-", 0) == 0)
            return !askSocket(socketPath(), std::string("{\"op\":\"brightness_key\",\"args\":{\"step\":") + (cmd == "brightness-up" ? "1" : "-1") + "}}", reply, 5);
        return 1;
    }
    return sendAll(fd, argv[1]) ? 0 : 1;
}
