// Screenshots a parent asks for. Nothing here runs on a timer: a picture is taken only for that one request.
// The picture is read from the child's display by a short-lived copy of this service, turned into a JPEG by a
// process that owns nothing, and kept where only the service can read it.
#pragma once
#include <xcb/xcb.h>

#include <fcntl.h>
#include <grp.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace screens {

// featherd --grab DISPLAY XAUTHORITY: writes "FGRB width height\n" and the pixels to standard output
inline int grab(const char *display, const char *xauth) {
    setenv("XAUTHORITY", xauth, 1);
    xcb_connection_t *c = xcb_connect(display, nullptr);
    if (xcb_connection_has_error(c)) return 1;
    const xcb_screen_t *screen = xcb_setup_roots_iterator(xcb_get_setup(c)).data;
    xcb_get_geometry_reply_t *g = xcb_get_geometry_reply(c, xcb_get_geometry(c, screen->root), nullptr);
    if (!g || g->width > 7680 || g->height > 4320) return 1;
    xcb_get_image_reply_t *image = xcb_get_image_reply(c, xcb_get_image(c, XCB_IMAGE_FORMAT_Z_PIXMAP, screen->root, 0, 0, g->width, g->height, ~0u), nullptr);
    const size_t need = size_t(g->width) * g->height * 4;
    if (!image || size_t(xcb_get_image_data_length(image)) < need) return 1;
    printf("FGRB %u %u\n", g->width, g->height);
    const bool ok = fwrite(xcb_get_image_data(image), 1, need, stdout) == need;
    free(image);
    free(g);
    xcb_disconnect(c);
    return ok && fflush(stdout) == 0 ? 0 : 1;
}

// the JPEG, or nothing. `grabber` is this service's own program, `encoder` is feather-shell.
inline std::string take(const std::string &grabber, const std::string &encoder, const std::string &display, const std::string &xauth) {
    int raw[2], jpg[2];
    if (pipe2(raw, O_CLOEXEC) != 0) return "";
    if (pipe2(jpg, O_CLOEXEC) != 0) { close(raw[0]); close(raw[1]); return ""; }
    const passwd *nobody = getpwnam("nobody");
    const uid_t plainUid = nobody ? nobody->pw_uid : 65534;
    const gid_t plainGid = nobody ? nobody->pw_gid : 65534;
    const pid_t reader = fork();
    if (reader == 0) {
        dup2(raw[1], 1);
        execl(grabber.c_str(), grabber.c_str(), "--grab", display.c_str(), xauth.c_str(), (char *)nullptr);
        _exit(127);
    }
    const pid_t maker = fork();
    if (maker == 0) {
        dup2(raw[0], 0);
        dup2(jpg[1], 1);
        if (geteuid() == 0 && (setgroups(0, nullptr) != 0 || setgid(plainGid) != 0 || setuid(plainUid) != 0)) _exit(126);
        execl(encoder.c_str(), encoder.c_str(), "--encode-screen", (char *)nullptr);
        _exit(127);
    }
    close(raw[0]);
    close(raw[1]);
    close(jpg[1]);
    std::string out;
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    bool fine = reader > 0 && maker > 0;
    while (fine) {
        const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now()).count();
        if (left <= 0) { fine = false; break; }
        pollfd p{jpg[0], POLLIN, 0};
        if (poll(&p, 1, int(left)) <= 0) continue;
        char buf[65536];
        const ssize_t n = read(jpg[0], buf, sizeof buf);
        if (n <= 0) break;
        out.append(buf, n);
        if (out.size() > 6u << 20) fine = false;
    }
    close(jpg[0]);
    for (pid_t pid : {reader, maker}) {
        if (pid <= 0) continue;
        if (!fine) kill(pid, SIGKILL);
        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
        fine = fine && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }
    return fine && out.size() > 100 ? out : std::string();
}
}
