// A small browser that only opens the sites a parent allowed. It runs only while open and has no bridge to Feather.
#include "common.hpp"
#include <gtk/gtk.h>
#include <nlohmann/json.hpp>
#include <webkit2/webkit2.h>

using json = nlohmann::json;
static WebKitWebView *web;
static GtkWidget *entry, *note;
static std::vector<std::string> sites;

static bool ask(const std::string &op, const json &args, json &out) {
    std::string reply;
    if (!askSocket(socketPath(), json{{"op", op}, {"args", args}}.dump(), reply, 5)) return false;
    json o = json::parse(reply, nullptr, false);
    if (o.is_discarded() || !o.value("ok", false)) return false;
    out = o["data"];
    return true;
}
static void loadSites() {
    json state;
    if (!ask("state", json::object(), state)) return;
    sites.clear();
    for (auto &s : state["settings"]["allowed_sites"]) sites.push_back(s);
}
static std::string hostOf(const std::string &uri) {
    GUri *u = g_uri_parse(uri.c_str(), G_URI_FLAGS_NONE, nullptr);
    if (!u) return "";
    std::string scheme = g_uri_get_scheme(u), host = g_uri_get_host(u) ? g_uri_get_host(u) : "";
    g_uri_unref(u);
    if (scheme != "http" && scheme != "https") return "";
    for (char &c : host) c = g_ascii_tolower(c);
    return host;
}
static bool allowed(const std::string &uri) {
    std::string host = hostOf(uri);
    if (host.empty()) return false;
    loadSites();
    for (auto &s : sites)
        if (host == s || (host.size() > s.size() + 1 && host.compare(host.size() - s.size() - 1, std::string::npos, "." + s) == 0)) return true;
    return false;
}
static void stopAt(const std::string &uri) {
    std::string host = hostOf(uri);
    if (host.empty()) host = uri.substr(0, 80);
    gtk_label_set_text(GTK_LABEL(note), (host + " is not on your list. Ask your parent to add it.").c_str());
    gtk_widget_show(note);
    json ignored;
    ask("site_blocked", {{"host", host}}, ignored);
}
static bool white = false;  // the desktop's white theme
static void home() {
    loadSites();
    std::string links;
    for (auto &s : sites) {
        gchar *e = g_markup_escape_text(s.c_str(), -1);
        links += std::string("<a href=\"https://") + e + "\">" + e + "</a>";
        g_free(e);
    }
    std::string page = std::string("<body style='background:") + (white ? "#eef3f0;color:#101613" : "#0a110e;color:#f4f7f5") +
                       ";font:18px system-ui;text-align:center;padding-top:90px'><h1>Your sites</h1>"
                       "<p>Ask your parent to add more.</p><style>a{display:inline-block;margin:8px;padding:16px 24px;border-radius:22px;background:" +
                       (white ? "#ffffff;color:#0a7f54" : "#1d2a23;color:#4be3a0") + ";text-decoration:none}</style>" + links + "</body>";
    webkit_web_view_load_html(web, page.c_str(), "about:blank");
}
static void go(GtkEntry *e, gpointer) {
    std::string text = trim(gtk_entry_get_text(e));
    if (text.empty()) return;
    if (text.find('.') == std::string::npos || text.find(' ') != std::string::npos) {
        gchar *q = g_uri_escape_string(text.c_str(), nullptr, FALSE);
        text = std::string("https://en.wikipedia.org/w/index.php?search=") + q;
        g_free(q);
    } else if (text.find("://") == std::string::npos)
        text = "https://" + text;
    gtk_widget_hide(note);
    if (allowed(text)) webkit_web_view_load_uri(web, text.c_str());
    else stopAt(text);
}
static gboolean policy(WebKitWebView *view, WebKitPolicyDecision *decision, WebKitPolicyDecisionType kind, gpointer) {
    if (kind == WEBKIT_POLICY_DECISION_TYPE_RESPONSE) {
        if (!webkit_response_policy_decision_is_mime_type_supported(WEBKIT_RESPONSE_POLICY_DECISION(decision))) {
            webkit_policy_decision_ignore(decision);
            return TRUE;
        }
        return FALSE;
    }
    WebKitNavigationAction *action = webkit_navigation_policy_decision_get_navigation_action(WEBKIT_NAVIGATION_POLICY_DECISION(decision));
    std::string uri = webkit_uri_request_get_uri(webkit_navigation_action_get_request(action));
    bool passive = webkit_navigation_action_get_navigation_type(action) == WEBKIT_NAVIGATION_TYPE_OTHER;
    if (uri == "about:blank" || (passive && (uri.rfind("about:", 0) == 0 || uri.rfind("data:", 0) == 0 || uri.rfind("blob:", 0) == 0))) return FALSE;
    if (!allowed(uri)) {
        webkit_policy_decision_ignore(decision);
        const char *now = webkit_web_view_get_uri(view);
        if (!passive || (now && uri == now)) stopAt(uri);
        return TRUE;
    }
    if (kind == WEBKIT_POLICY_DECISION_TYPE_NEW_WINDOW_ACTION) {
        webkit_policy_decision_ignore(decision);
        webkit_web_view_load_uri(web, uri.c_str());
        return TRUE;
    }
    gtk_widget_hide(note);
    return FALSE;
}
static void download(WebKitWebContext *, WebKitDownload *d, gpointer) { webkit_download_cancel(d); }
static void moved(GObject *, GParamSpec *, gpointer) {
    const char *u = webkit_web_view_get_uri(web);
    gtk_entry_set_text(GTK_ENTRY(entry), u && std::strncmp(u, "about:", 6) != 0 ? u : "");
}
static void button(GtkWidget *bar, const char *icon, GCallback fn) {
    GtkWidget *b = gtk_button_new_from_icon_name(icon, GTK_ICON_SIZE_BUTTON);
    g_signal_connect(b, "clicked", fn, nullptr);
    gtk_box_pack_start(GTK_BOX(bar), b, FALSE, FALSE, 0);
}

// Minimise, maximise and close, at the top right like Feather's own windows.
static void control(GtkWidget *bar, const char *icon, const char *kind, const char *name, GCallback fn, GtkWidget *win) {
    GtkWidget *b = gtk_button_new_from_icon_name(icon, GTK_ICON_SIZE_MENU);
    gtk_style_context_add_class(gtk_widget_get_style_context(b), "control");
    gtk_style_context_add_class(gtk_widget_get_style_context(b), kind);
    gtk_widget_set_valign(b, GTK_ALIGN_CENTER);
    gtk_widget_set_size_request(b, 32, 32);
    atk_object_set_name(gtk_widget_get_accessible(b), name);
    g_signal_connect(b, "clicked", fn, win);
    gtk_box_pack_end(GTK_BOX(bar), b, FALSE, FALSE, 0);
}
static void toggleMax(GtkWindow *w) { gtk_window_is_maximized(w) ? gtk_window_unmaximize(w) : gtk_window_maximize(w); }
// the bar is the title bar: it moves the window, and a double press fills the screen
static gboolean barPress(GtkWidget *, GdkEventButton *e, gpointer win) {
    if (e->button != 1) return FALSE;
    if (e->type == GDK_2BUTTON_PRESS) toggleMax(GTK_WINDOW(win));
    else if (e->type == GDK_BUTTON_PRESS) gtk_window_begin_move_drag(GTK_WINDOW(win), 1, (int)e->x_root, (int)e->y_root, e->time);
    return TRUE;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    g_set_prgname("feather-browser");  // its own name, so its time is counted as Browser
    gdk_set_program_class("FeatherBrowser");
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "--light") white = true;
    std::string base = std::string(g_get_home_dir()) + "/.local/share/feather/browser", cache = std::string(g_get_home_dir()) + "/.cache/feather/browser";
    WebKitWebsiteDataManager *data = webkit_website_data_manager_new("base-data-directory", base.c_str(), "base-cache-directory", cache.c_str(), nullptr);
    WebKitWebContext *context = webkit_web_context_new_with_website_data_manager(data);
    g_signal_connect(context, "download-started", G_CALLBACK(download), nullptr);
    web = WEBKIT_WEB_VIEW(webkit_web_view_new_with_context(context));
    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL), *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6), *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_window_set_title(GTK_WINDOW(win), "Browser");
    gtk_window_set_default_size(GTK_WINDOW(win), 960, 620);
    gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER);
    g_object_set(gtk_settings_get_default(), "gtk-application-prefer-dark-theme", white ? FALSE : TRUE, nullptr);
    g_object_set(bar, "margin", 8, nullptr);
    // packed from the right edge inwards: close ends up in the corner
    control(bar, "window-close-symbolic", "shut", "Close", G_CALLBACK(+[](GtkButton *, gpointer w) { gtk_window_close(GTK_WINDOW(w)); }), win);
    control(bar, "window-maximize-symbolic", "fill", "Maximise", G_CALLBACK(+[](GtkButton *, gpointer w) { toggleMax(GTK_WINDOW(w)); }), win);
    control(bar, "window-minimize-symbolic", "down", "Minimise", G_CALLBACK(+[](GtkButton *, gpointer w) { gtk_window_iconify(GTK_WINDOW(w)); }), win);
    GtkWidget *space = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_size_request(space, 8, -1);
    gtk_box_pack_end(GTK_BOX(bar), space, FALSE, FALSE, 0);
    button(bar, "go-previous-symbolic", G_CALLBACK(+[](GtkButton *, gpointer) { webkit_web_view_go_back(web); }));
    button(bar, "go-next-symbolic", G_CALLBACK(+[](GtkButton *, gpointer) { webkit_web_view_go_forward(web); }));
    button(bar, "view-refresh-symbolic", G_CALLBACK(+[](GtkButton *, gpointer) { webkit_web_view_reload(web); }));
    button(bar, "go-home-symbolic", G_CALLBACK(+[](GtkButton *, gpointer) { home(); }));
    entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), "Type a site from your list");
    g_signal_connect(entry, "activate", G_CALLBACK(go), nullptr);
    gtk_box_pack_start(GTK_BOX(bar), entry, TRUE, TRUE, 0);
    note = gtk_label_new("");
    g_object_set(note, "xalign", 0.0, "margin", 8, "no-show-all", TRUE, nullptr);
    GtkCssProvider *css = gtk_css_provider_new();
    // Material 3 surfaces, the same as Feather's own windows
    std::string look = white
        ? "window,box{background:#eaf0e8} label{color:#171d19;font-family:Roboto} entry{background:#dee4dd;color:#171d19;border:0;border-radius:18px;padding:5px 16px;background-image:none;box-shadow:none}"
          "button{background:transparent;background-image:none;color:#171d19;border:0;border-radius:16px;box-shadow:none} button:hover{background:#dee4dd} button image{color:#171d19}"
        : "window,box{background:#1b211d} label{color:#dee4dd;font-family:Roboto} entry{background:#303632;color:#dee4dd;border:0;border-radius:18px;padding:5px 16px;background-image:none;box-shadow:none}"
          "button{background:transparent;background-image:none;color:#dee4dd;border:0;border-radius:16px;box-shadow:none} button:hover{background:#303632} button image{color:#dee4dd}";
    look += "button.control{min-width:32px;min-height:32px;padding:0} button.control.shut:hover{background:#c5352b} button.control.shut:hover image{color:#ffffff}";
    gtk_css_provider_load_from_data(css, look.c_str(), -1, nullptr);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    GtkWidget *top = gtk_event_box_new();
    gtk_container_add(GTK_CONTAINER(top), bar);
    g_signal_connect(top, "button-press-event", G_CALLBACK(barPress), win);
    gtk_box_pack_start(GTK_BOX(box), top, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), note, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), GTK_WIDGET(web), TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(win), box);
    g_signal_connect(web, "decide-policy", G_CALLBACK(policy), nullptr);
    g_signal_connect(web, "context-menu", G_CALLBACK(+[](WebKitWebView *, WebKitContextMenu *, GdkEvent *, WebKitHitTestResult *, gpointer) -> gboolean { return TRUE; }), nullptr);
    g_signal_connect(web, "notify::uri", G_CALLBACK(moved), nullptr);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), nullptr);
    home();
    gtk_widget_show_all(win);
    gtk_main();
}
