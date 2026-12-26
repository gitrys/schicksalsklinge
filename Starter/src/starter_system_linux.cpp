/*
 * starter_system_linux.cpp - Linux-Seite der Plattformschicht (siehe starter_system.h)
 * Dateien, Prozesse, Auswahldialog (Desktop-Portal, kdialog, zenity) und Schrift.
 */
#ifndef _WIN32
#include "starter_system.h"
#undef fopen

#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <limits.h>
#include <math.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <map>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "stb_truetype.h"
#pragma GCC diagnostic pop

/* ========================================================================= Dateien */

static bool gibt_es(const std::string &p) { struct stat st; return stat(p.c_str(), &st) == 0; }

std::string sys_pfad(const char *pfad) {
    std::string p = pfad ? pfad : "";
    for (size_t i = 0; i < p.size(); ++i) if (p[i] == '\\') p[i] = '/';
    if (p.empty() || gibt_es(p)) return p;
    /* Teil fuer Teil suchen, Gross- und Kleinschreibung egal. Was es nicht gibt, bleibt wie geschrieben. */
    std::string da = (p[0] == '/') ? "/" : "";
    size_t i = 0;
    while (i < p.size()) {
        while (i < p.size() && p[i] == '/') ++i;
        size_t e = p.find('/', i);
        if (e == std::string::npos) e = p.size();
        if (e == i) break;
        std::string teil = p.substr(i, e - i), neu;
        if (gibt_es(da + teil)) {
            neu = teil;
        } else if (DIR *d = opendir(da.empty() ? "." : da.c_str())) {
            while (struct dirent *x = readdir(d)) if (strcasecmp(x->d_name, teil.c_str()) == 0) { neu = x->d_name; break; }
            closedir(d);
        }
        if (neu.empty()) return da + p.substr(i);
        da += neu;
        if (e < p.size()) da += '/';
        i = e;
    }
    return da;
}

FILE *sys_fopen(const char *pfad, const char *art) { return fopen(sys_pfad(pfad).c_str(), art); }

char *_fullpath(char *ziel, const char *pfad, size_t platz) {
    std::string p = sys_pfad(pfad), aus;
    if (p.empty() || p[0] != '/') {
        char hier[PATH_MAX];
        if (!getcwd(hier, sizeof(hier))) return NULL;
        p = std::string(hier) + "/" + p;
    }
    std::vector<std::string> teile;
    for (size_t i = 0; i < p.size();) {
        size_t e = p.find('/', i);
        if (e == std::string::npos) e = p.size();
        std::string t = p.substr(i, e - i);
        if (t == "..") { if (!teile.empty()) teile.pop_back(); }
        else if (!t.empty() && t != ".") teile.push_back(t);
        i = e + 1;
    }
    for (size_t i = 0; i < teile.size(); ++i) aus += "/" + teile[i];
    if (aus.empty()) aus = "/";
    if (aus.size() + 1 > platz) return NULL;
    return strcpy(ziel, aus.c_str());
}

int _mkdir(const char *pfad) { return mkdir(sys_pfad(pfad).c_str(), 0777); }

int _putenv(const char *zeile) {
    const char *g = strchr(zeile, '=');
    if (!g) return -1;
    std::string name(zeile, (size_t)(g - zeile));
    return g[1] ? setenv(name.c_str(), g + 1, 1) : unsetenv(name.c_str());
}

BOOL GetFileAttributesExA(const char *pfad, int, WIN32_FILE_ATTRIBUTE_DATA *d) {
    struct stat st;
    if (!pfad || !pfad[0] || stat(sys_pfad(pfad).c_str(), &st) != 0) return FALSE;
    d->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    d->ftLastWriteTime.dwLowDateTime = (DWORD)st.st_mtim.tv_nsec;
    d->ftLastWriteTime.dwHighDateTime = (DWORD)st.st_mtim.tv_sec;
    d->nFileSizeHigh = (DWORD)((uint64_t)st.st_size >> 32);
    d->nFileSizeLow = (DWORD)st.st_size;
    return TRUE;
}

DWORD GetFileAttributesA(const char *pfad) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    return GetFileAttributesExA(pfad, 0, &d) ? d.dwFileAttributes : INVALID_FILE_ATTRIBUTES;
}

BOOL SetFileAttributesA(const char *pfad, DWORD) {
    std::string p = sys_pfad(pfad);
    struct stat st;
    return stat(p.c_str(), &st) == 0 && chmod(p.c_str(), st.st_mode | S_IWUSR) == 0;
}

BOOL DeleteFileA(const char *pfad) { return unlink(sys_pfad(pfad).c_str()) == 0; }

BOOL CopyFileA(const char *von, const char *nach, BOOL nicht_ersetzen) {
    std::string a = sys_pfad(von), b = sys_pfad(nach);
    if (nicht_ersetzen && gibt_es(b)) return FALSE;
    FILE *in = fopen(a.c_str(), "rb");
    if (!in) return FALSE;
    FILE *aus = fopen(b.c_str(), "wb");
    if (!aus) { fclose(in); return FALSE; }
    char puffer[65536];
    size_t n;
    bool gut = true;
    while ((n = fread(puffer, 1, sizeof(puffer), in)) > 0) if (fwrite(puffer, 1, n, aus) != n) { gut = false; break; }
    if (ferror(in)) gut = false;
    fclose(in);
    if (fclose(aus) != 0) gut = false;
    return gut;
}

struct SysHandle {
    enum Art { DATEI, SUCHE, PROZESS } art;
    int fd;
    DIR *dir;
    std::string ordner, muster;
    pid_t pid;
    bool fertig;
    DWORD code;
    explicit SysHandle(Art a) : art(a), fd(-1), dir(NULL), pid(0), fertig(false), code(0) {}
};

HANDLE CreateFileA(const char *pfad, DWORD, DWORD, void *, DWORD, DWORD, void *) {
    int fd = open(sys_pfad(pfad).c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666);
    if (fd < 0) return INVALID_HANDLE_VALUE;
    HANDLE h = new SysHandle(SysHandle::DATEI);
    h->fd = fd;
    return h;
}

BOOL FindNextFileA(HANDLE h, WIN32_FIND_DATAA *d) {
    while (struct dirent *x = readdir(h->dir)) {
        if (fnmatch(h->muster.c_str(), x->d_name, FNM_CASEFOLD) != 0) continue;
        struct stat st;
        if (stat((h->ordner + "/" + x->d_name).c_str(), &st) != 0) continue;
        d->dwFileAttributes = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
        snprintf(d->cFileName, sizeof(d->cFileName), "%s", x->d_name);
        return TRUE;
    }
    return FALSE;
}

HANDLE FindFirstFileA(const char *muster, WIN32_FIND_DATAA *d) {
    std::string p = sys_pfad(muster);
    size_t t = p.find_last_of('/');
    HANDLE h = new SysHandle(SysHandle::SUCHE);
    h->ordner = (t == std::string::npos) ? "." : (t == 0 ? "/" : p.substr(0, t));
    h->muster = (t == std::string::npos) ? p : p.substr(t + 1);
    h->dir = opendir(h->ordner.c_str());
    if (h->dir && FindNextFileA(h, d)) return h;
    if (h->dir) closedir(h->dir);
    delete h;
    return INVALID_HANDLE_VALUE;
}

BOOL CloseHandle(HANDLE h) {
    if (!h || h == INVALID_HANDLE_VALUE) return FALSE;
    if (h->fd >= 0) close(h->fd);
    if (h->dir) closedir(h->dir);
    delete h;
    return TRUE;
}

BOOL FindClose(HANDLE h) { return CloseHandle(h); }

DWORD GetModuleFileNameA(void *, char *ziel, DWORD platz) {
    char p[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", p, sizeof(p) - 1);
    std::string s = (n > 0) ? std::string(p, (size_t)n) : "";
    size_t t = s.find_last_of('/');
    if (t != std::string::npos && s.compare(t + 1, 3, "ld-") == 0) {
        /* Ueber den mitgelieferten Lader gestartet: ld-linux... --library-path X PROGRAMM */
        s.clear();
        if (FILE *f = fopen("/proc/self/cmdline", "rb")) {
            std::string alles;
            char b[4096];
            size_t k;
            while ((k = fread(b, 1, sizeof(b), f)) > 0) alles.append(b, k);
            fclose(f);
            std::vector<std::string> a;
            for (size_t i = 0; i < alles.size(); i += a.back().size() + 1) a.push_back(alles.c_str() + i);
            for (size_t i = 1; i < a.size(); ++i) {
                if (a[i] == "--library-path") ++i;
                else if (a[i].compare(0, 2, "--") != 0) { s = a[i]; break; }
            }
        }
        if (!s.empty() && _fullpath(p, s.c_str(), sizeof(p))) s = p;
    }
    if (s.empty() || s.size() + 1 > platz) return 0;
    strcpy(ziel, s.c_str());
    return (DWORD)s.size();
}

DWORD GetShortPathNameA(const char *, char *, DWORD) { return 0; }

/* ========================================================================= Zeit und Prozesse */

void GetLocalTime(SYSTEMTIME *z) {
    struct timespec ts;
    struct tm t;
    clock_gettime(CLOCK_REALTIME, &ts);
    localtime_r(&ts.tv_sec, &t);
    z->wYear = (WORD)(t.tm_year + 1900); z->wMonth = (WORD)(t.tm_mon + 1); z->wDayOfWeek = (WORD)t.tm_wday;
    z->wDay = (WORD)t.tm_mday; z->wHour = (WORD)t.tm_hour; z->wMinute = (WORD)t.tm_min; z->wSecond = (WORD)t.tm_sec;
    z->wMilliseconds = (WORD)(ts.tv_nsec / 1000000);
}

void Sleep(DWORD ms) { SDL_Delay(ms); }
DWORD GetCurrentProcessId(void) { return (DWORD)getpid(); }

BOOL sys_starte(const std::vector<std::string> &befehl, const std::string &ordner, PROCESS_INFORMATION *pi) {
    int melde[2];
    if (befehl.empty() || pipe2(melde, O_CLOEXEC) != 0) return FALSE;
    std::vector<char *> a;
    for (size_t i = 0; i < befehl.size(); ++i) a.push_back(const_cast<char *>(befehl[i].c_str()));
    a.push_back(NULL);
    pid_t pid = fork();
    if (pid == 0) {
        setpgid(0, 0);
        if (!ordner.empty() && chdir(ordner.c_str()) != 0) { /* dann eben von hier aus */ }
        execvp(a[0], a.data());
        int f = errno;
        ssize_t egal = write(melde[1], &f, sizeof(f));
        (void)egal;
        _exit(127);
    }
    close(melde[1]);
    int f = 0;
    bool schiefgegangen = pid < 0 || read(melde[0], &f, sizeof(f)) == (ssize_t)sizeof(f);
    close(melde[0]);
    if (schiefgegangen) {
        if (pid > 0) waitpid(pid, NULL, 0);
        return FALSE;
    }
    pi->hThread = NULL;
    pi->hProcess = new SysHandle(SysHandle::PROZESS);
    pi->hProcess->pid = pid;
    pi->dwProcessId = (DWORD)pid;
    return TRUE;
}

DWORD WaitForSingleObject(HANDLE h, DWORD ms) {
    Uint32 start = SDL_GetTicks();
    while (!h->fertig) {
        int st = 0;
        pid_t r = waitpid(h->pid, &st, WNOHANG);
        if (r == h->pid) {
            h->fertig = true;
            h->code = WIFEXITED(st) ? (DWORD)WEXITSTATUS(st) : 128u + (DWORD)WTERMSIG(st);
            break;
        }
        if (r < 0 && errno != EINTR) { h->fertig = true; break; }
        if (SDL_GetTicks() - start >= ms) return WAIT_TIMEOUT;
        SDL_Delay(10);
    }
    return WAIT_OBJECT_0;
}

BOOL GetExitCodeProcess(HANDLE h, DWORD *code) { *code = h->code; return TRUE; }
BOOL TerminateProcess(HANDLE h, DWORD) { return h->fertig || kill(-h->pid, SIGTERM) == 0; }

HINSTANCE ShellExecuteA(void *, const char *, const char *ziel, const char *, const char *, int) {
    pid_t pid = fork();
    if (pid == 0) {
        /* Zweimal abspalten, damit kein beendeter Prozess liegen bleibt */
        if (fork() == 0) {
            setsid();
            execlp("xdg-open", "xdg-open", ziel, (char *)NULL);
            _exit(127);
        }
        _exit(0);
    }
    if (pid < 0) return 0;
    waitpid(pid, NULL, 0);
    return 42;
}

/* ========================================================================= Auswahldialog */

/* Der Teil von libdbus, den das Desktop-Portal braucht. Die Bibliothek wird erst bei Bedarf geladen. */
struct DBusFehler { const char *name, *text; unsigned egal; void *platz; };
struct alignas(16) DBusLauf { char platz[128]; };

static struct {
    void *lib;
    void *(*bus_get_private)(int, DBusFehler *);
    const char *(*bus_get_unique_name)(void *);
    void (*bus_add_match)(void *, const char *, DBusFehler *);
    void (*set_exit)(void *, unsigned);
    void (*verb_close)(void *);
    void (*verb_unref)(void *);
    unsigned (*read_write)(void *, int);
    void *(*pop_message)(void *);
    void *(*send_wait)(void *, void *, int, DBusFehler *);
    void *(*new_call)(const char *, const char *, const char *, const char *);
    void (*msg_unref)(void *);
    unsigned (*is_signal)(void *, const char *, const char *);
    const char *(*get_path)(void *);
    void (*anfuegen)(void *, DBusLauf *);
    unsigned (*append)(DBusLauf *, int, const void *);
    unsigned (*open_box)(DBusLauf *, int, const char *, DBusLauf *);
    unsigned (*close_box)(DBusLauf *, DBusLauf *);
    unsigned (*lesen)(void *, DBusLauf *);
    int (*typ)(DBusLauf *);
    void (*wert)(DBusLauf *, void *);
    void (*hinein)(DBusLauf *, DBusLauf *);
    unsigned (*weiter)(DBusLauf *);
    void (*fehler_init)(DBusFehler *);
    unsigned (*fehler_da)(const DBusFehler *);
    void (*fehler_frei)(DBusFehler *);
} db;

static bool dbus_laden(void) {
    if (db.lib) return true;
    void *lib = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
    if (!lib) return false;
    struct { const char *name; void *ziel; } n[] = {
        {"dbus_bus_get_private", &db.bus_get_private}, {"dbus_bus_get_unique_name", &db.bus_get_unique_name},
        {"dbus_bus_add_match", &db.bus_add_match}, {"dbus_connection_set_exit_on_disconnect", &db.set_exit},
        {"dbus_connection_close", &db.verb_close}, {"dbus_connection_unref", &db.verb_unref},
        {"dbus_connection_read_write", &db.read_write}, {"dbus_connection_pop_message", &db.pop_message},
        {"dbus_connection_send_with_reply_and_block", &db.send_wait}, {"dbus_message_new_method_call", &db.new_call},
        {"dbus_message_unref", &db.msg_unref}, {"dbus_message_is_signal", &db.is_signal}, {"dbus_message_get_path", &db.get_path},
        {"dbus_message_iter_init_append", &db.anfuegen}, {"dbus_message_iter_append_basic", &db.append},
        {"dbus_message_iter_open_container", &db.open_box}, {"dbus_message_iter_close_container", &db.close_box},
        {"dbus_message_iter_init", &db.lesen}, {"dbus_message_iter_get_arg_type", &db.typ},
        {"dbus_message_iter_get_basic", &db.wert}, {"dbus_message_iter_recurse", &db.hinein}, {"dbus_message_iter_next", &db.weiter},
        {"dbus_error_init", &db.fehler_init}, {"dbus_error_is_set", &db.fehler_da}, {"dbus_error_free", &db.fehler_frei}};
    for (size_t i = 0; i < sizeof(n) / sizeof(n[0]); ++i) {
        void *f = dlsym(lib, n[i].name);
        if (!f) { dlclose(lib); return false; }
        memcpy(n[i].ziel, &f, sizeof(f));
    }
    db.lib = lib;
    return true;
}

static void dbus_option(DBusLauf *feld, const char *name, const char *art, const void *wert) {
    DBusLauf paar, var;
    db.open_box(feld, 'e', NULL, &paar);
    db.append(&paar, 's', &name);
    db.open_box(&paar, 'v', art, &var);
    db.append(&var, art[0], wert);
    db.close_box(&paar, &var);
    db.close_box(feld, &paar);
}

static std::string aus_adresse(const char *u) {
    std::string r;
    if (strncmp(u, "file://", 7) != 0) return r;
    for (u += 7; *u && *u != '/'; ++u) {}
    for (; *u; ++u) {
        if (*u == '%' && isxdigit((unsigned char)u[1]) && isxdigit((unsigned char)u[2])) {
            char h[3] = {u[1], u[2], 0};
            r += (char)strtol(h, NULL, 16);
            u += 2;
        } else r += *u;
    }
    return r;
}

static int portal_auswahl(const std::string &titel, bool ordner, std::string &ergebnis, void (*warten)(void)) {
    static const char *DIENST = "org.freedesktop.portal.Desktop", *PFAD = "/org/freedesktop/portal/desktop";
    static const char *WAHL = "org.freedesktop.portal.FileChooser";
    if (!dbus_laden()) return -1;
    DBusFehler f;
    db.fehler_init(&f);
    void *c = db.bus_get_private(0, &f);
    if (!c) { db.fehler_frei(&f); return -1; }
    db.set_exit(c, 0);
    int rc = -1;

    /* Ordner kann das Portal erst ab Fassung 3 auswaehlen */
    DWORD fassung = 0;
    {
        const char *prop = "version";
        DBusLauf a, v;
        void *m = db.new_call(DIENST, PFAD, "org.freedesktop.DBus.Properties", "Get");
        db.anfuegen(m, &a);
        db.append(&a, 's', &WAHL);
        db.append(&a, 's', &prop);
        void *r = db.send_wait(c, m, 5000, &f);
        db.msg_unref(m);
        if (r) {
            if (db.lesen(r, &a) && db.typ(&a) == 'v') { db.hinein(&a, &v); if (db.typ(&v) == 'u') db.wert(&v, &fassung); }
            db.msg_unref(r);
        }
        db.fehler_frei(&f);
    }
    if (fassung >= (ordner ? 3u : 1u)) {
        static int nr = 0;
        char marke[40];
        snprintf(marke, sizeof(marke), "nordland%d_%d", (int)getpid(), ++nr);
        std::string name = db.bus_get_unique_name(c) + 1;
        for (size_t i = 0; i < name.size(); ++i) if (name[i] == '.') name[i] = '_';
        std::string anfrage = std::string(PFAD) + "/request/" + name + "/" + marke;
        db.bus_add_match(c, ("type='signal',interface='org.freedesktop.portal.Request',member='Response',path='" + anfrage + "'").c_str(), &f);
        db.fehler_frei(&f);

        DBusLauf a, opt;
        const char *leer = "", *t = titel.c_str(), *mk = marke;
        unsigned ja = 1;
        void *m = db.new_call(DIENST, PFAD, WAHL, "OpenFile");
        db.anfuegen(m, &a);
        db.append(&a, 's', &leer);
        db.append(&a, 's', &t);
        db.open_box(&a, 'a', "{sv}", &opt);
        dbus_option(&opt, "handle_token", "s", &mk);
        dbus_option(&opt, "modal", "b", &ja);
        if (ordner) {
            dbus_option(&opt, "directory", "b", &ja);
        } else {
            DBusLauf paar, var, liste, eintrag, muster, eins;
            const char *schl = "filters", *anz = "CD-Image (*.cue)", *ms = "*.[cC][uU][eE]";
            unsigned glob = 0;
            db.open_box(&opt, 'e', NULL, &paar);
            db.append(&paar, 's', &schl);
            db.open_box(&paar, 'v', "a(sa(us))", &var);
            db.open_box(&var, 'a', "(sa(us))", &liste);
            db.open_box(&liste, 'r', NULL, &eintrag);
            db.append(&eintrag, 's', &anz);
            db.open_box(&eintrag, 'a', "(us)", &muster);
            db.open_box(&muster, 'r', NULL, &eins);
            db.append(&eins, 'u', &glob);
            db.append(&eins, 's', &ms);
            db.close_box(&muster, &eins);
            db.close_box(&eintrag, &muster);
            db.close_box(&liste, &eintrag);
            db.close_box(&var, &liste);
            db.close_box(&paar, &var);
            db.close_box(&opt, &paar);
        }
        db.close_box(&a, &opt);
        void *r = db.send_wait(c, m, 20000, &f);
        db.msg_unref(m);
        if (r) {
            db.msg_unref(r);
            rc = -2;
            while (rc == -2 && db.read_write(c, 30)) {
                while (void *s = db.pop_message(c)) {
                    const char *sp = db.get_path(s);
                    if (rc == -2 && db.is_signal(s, "org.freedesktop.portal.Request", "Response") && sp && anfrage == sp) {
                        DBusLauf l, feld, paar, var, urls;
                        unsigned antwort = 2;
                        rc = 0;
                        if (db.lesen(s, &l) && db.typ(&l) == 'u') {
                            db.wert(&l, &antwort);
                            db.weiter(&l);
                            if (antwort == 0 && db.typ(&l) == 'a')
                                for (db.hinein(&l, &feld); db.typ(&feld) == 'e'; db.weiter(&feld)) {
                                    const char *schl = "";
                                    db.hinein(&feld, &paar);
                                    db.wert(&paar, &schl);
                                    db.weiter(&paar);
                                    if (strcmp(schl, "uris") != 0) continue;
                                    db.hinein(&paar, &var);
                                    if (db.typ(&var) != 'a') continue;
                                    db.hinein(&var, &urls);
                                    if (db.typ(&urls) == 's') {
                                        const char *u = "";
                                        db.wert(&urls, &u);
                                        ergebnis = aus_adresse(u);
                                        rc = ergebnis.empty() ? 0 : 1;
                                    }
                                }
                        }
                    }
                    db.msg_unref(s);
                }
                if (warten) warten();
            }
            if (rc == -2) rc = 0;
        }
        db.fehler_frei(&f);
    }
    db.verb_close(c);
    db.verb_unref(c);
    return rc;
}

static bool im_pfad(const char *name) {
    const char *p = getenv("PATH");
    std::string s = p ? p : "/usr/bin:/bin";
    for (size_t i = 0; i <= s.size();) {
        size_t e = s.find(':', i);
        if (e == std::string::npos) e = s.size();
        if (access((s.substr(i, e - i) + "/" + name).c_str(), X_OK) == 0) return true;
        i = e + 1;
    }
    return false;
}

static int programm_auswahl(const std::vector<std::string> &befehl, std::string &ergebnis, void (*warten)(void)) {
    int rohr[2];
    if (pipe2(rohr, O_CLOEXEC) != 0) return -1;
    std::vector<char *> a;
    for (size_t i = 0; i < befehl.size(); ++i) a.push_back(const_cast<char *>(befehl[i].c_str()));
    a.push_back(NULL);
    pid_t pid = fork();
    if (pid == 0) {
        dup2(rohr[1], 1);
        execvp(a[0], a.data());
        _exit(127);
    }
    close(rohr[1]);
    if (pid < 0) { close(rohr[0]); return -1; }
    fcntl(rohr[0], F_SETFL, O_NONBLOCK);
    std::string aus;
    int st = 0;
    for (bool ende = false; !ende;) {
        ende = waitpid(pid, &st, WNOHANG) != 0;
        char b[1024];
        ssize_t n;
        while ((n = read(rohr[0], b, sizeof(b))) > 0) aus.append(b, (size_t)n);
        if (!ende) { SDL_Delay(30); if (warten) warten(); }
    }
    close(rohr[0]);
    while (!aus.empty() && (aus.back() == '\n' || aus.back() == '\r')) aus.pop_back();
    if (WIFEXITED(st) && WEXITSTATUS(st) == 0 && !aus.empty()) { ergebnis = aus; return 1; }
    return (WIFEXITED(st) && WEXITSTATUS(st) == 1) ? 0 : -1;
}

int sys_auswahl(const std::string &titel, bool ordner, std::string &ergebnis, void (*warten)(void)) {
    int rc = portal_auswahl(titel, ordner, ergebnis, warten);
    const char *heim = getenv("HOME");
    std::vector<std::string> b;
    if (rc < 0 && im_pfad("kdialog")) {
        b = {"kdialog", "--title", titel, ordner ? "--getexistingdirectory" : "--getopenfilename", heim ? heim : "/"};
        if (!ordner) b.push_back("CD-Image (*.cue *.CUE)");
        rc = programm_auswahl(b, ergebnis, warten);
    }
    if (rc < 0 && im_pfad("zenity")) {
        b = {"zenity", "--file-selection", "--title=" + titel};
        if (ordner) b.push_back("--directory");
        else b.push_back("--file-filter=CD-Image (*.cue) | *.cue *.CUE");
        rc = programm_auswahl(b, ergebnis, warten);
    }
    return rc;
}

/* ========================================================================= SDL-Zusaetze */

SDL_Rect SDL_FitLogicalRect(int win_w, int win_h, int logical_w, int logical_h) {
    SDL_Rect vp;
    if (win_w < 1) win_w = 1;
    if (win_h < 1) win_h = 1;
    if ((long long)win_w * logical_h <= (long long)win_h * logical_w) {
        vp.w = win_w;
        vp.h = (int)(((long long)win_w * logical_h + logical_w / 2) / logical_w);
    } else {
        vp.h = win_h;
        vp.w = (int)(((long long)win_h * logical_w + logical_h / 2) / logical_h);
    }
    if (vp.w < 1) vp.w = 1;
    if (vp.h < 1) vp.h = 1;
    vp.x = (win_w - vp.w) / 2;
    vp.y = (win_h - vp.h) / 2;
    return vp;
}

void SDL_SetHandCursor(int hand) {
    static SDL_Cursor *zeiger[2];
    static int jetzt = 0;
    if (hand == jetzt) return;
    if (!zeiger[hand]) zeiger[hand] = SDL_CreateSystemCursor(hand ? SDL_SYSTEM_CURSOR_HAND : SDL_SYSTEM_CURSOR_ARROW);
    if (zeiger[hand]) SDL_SetCursor(zeiger[hand]);
    jetzt = hand;
}

SDL_KeyboardEvent sys_taste(const SDL_KeyboardEvent &taste) {
    static const int tafel[][2] = {
        {SDLK_BACKSPACE, VK_BACK}, {SDLK_TAB, VK_TAB}, {SDLK_RETURN, VK_RETURN}, {SDLK_KP_ENTER, VK_RETURN}, {SDLK_ESCAPE, VK_ESCAPE},
        {SDLK_PAGEUP, VK_PRIOR}, {SDLK_PAGEDOWN, VK_NEXT}, {SDLK_END, VK_END}, {SDLK_HOME, VK_HOME}, {SDLK_LEFT, VK_LEFT},
        {SDLK_UP, VK_UP}, {SDLK_RIGHT, VK_RIGHT}, {SDLK_DOWN, VK_DOWN}, {SDLK_F1, VK_F1}, {SDLK_F2, VK_F2}, {SDLK_F5, VK_F5}};
    SDL_KeyboardEvent e = taste;
    int k = (int)taste.keysym.sym, vk = 0;
    if (k >= 'a' && k <= 'z') vk = k - 32;
    else if (k == ' ' || (k >= '0' && k <= '9')) vk = k;
    else for (size_t i = 0; i < sizeof(tafel) / sizeof(tafel[0]); ++i) if (tafel[i][0] == k) vk = tafel[i][1];
    e.keysym.sym = (SDL_Keycode)vk;
    e.keysym.unused = 0;
    return e;
}

SDL_KeyboardEvent sys_zeichen(uint32_t zeichen) {
    SDL_KeyboardEvent e;
    memset(&e, 0, sizeof(e));
    e.type = SDL_KEYDOWN;
    e.keysym.unused = zeichen;
    return e;
}

/* ========================================================================= Schrift */

struct SchriftDatei { std::vector<unsigned char> daten; stbtt_fontinfo info; bool da; };
static SchriftDatei g_schrift[4]; /* normal, halbfett, fett, Sonderzeichen */

struct Zeichen { int breite, b, h, x, y; std::vector<unsigned char> bild; };

struct SysGdi {
    enum Art { DC, BILD, SCHRIFT, BEREICH } art;
    /* DC */
    SysGdi *bild, *schrift;
    DWORD farbe;
    int x0, y0, x1, y1;
    /* Bild */
    int b, h;
    std::vector<uint32_t> punkte;
    /* Schrift */
    int nr, em, oben, hoehe;
    std::map<wchar_t, Zeichen> zeichen;
    explicit SysGdi(Art a) : art(a), bild(NULL), schrift(NULL), farbe(0), x0(0), y0(0), x1(INT_MAX), y1(INT_MAX), b(0), h(0), nr(0), em(0), oben(0), hoehe(0) {}
};

void sys_schrift_ordner(const std::string &ordner) {
    static const char *namen[4] = {"selawk.ttf", "selawksb.ttf", "selawkb.ttf", "DejaVuSans.ttf"};
    for (int i = 0; i < 4; ++i) {
        SchriftDatei &s = g_schrift[i];
        if (s.da) continue;
        FILE *f = fopen(sys_pfad((ordner + "/Schrift/" + namen[i]).c_str()).c_str(), "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        rewind(f);
        s.daten.resize(n > 0 ? (size_t)n : 0);
        s.da = n > 0 && fread(s.daten.data(), 1, (size_t)n, f) == (size_t)n && stbtt_InitFont(&s.info, s.daten.data(), stbtt_GetFontOffsetForIndex(s.daten.data(), 0));
        fclose(f);
    }
}

HDC CreateCompatibleDC(HDC) { return new SysGdi(SysGdi::DC); }

HBITMAP CreateDIBSection(HDC, const BITMAPINFO *bmi, UINT, void **bits, void *, DWORD) {
    int b = bmi->bmiHeader.biWidth, h = abs(bmi->bmiHeader.biHeight);
    if (b < 1 || h < 1) return NULL;
    SysGdi *g = new SysGdi(SysGdi::BILD);
    g->b = b;
    g->h = h;
    g->punkte.assign((size_t)b * (size_t)h, 0);
    *bits = g->punkte.data();
    return g;
}

HGDIOBJ GetStockObject(int) { return NULL; }

HGDIOBJ SelectObject(HDC dc, HGDIOBJ obj) {
    if (!obj) { dc->schrift = NULL; return NULL; }
    if (obj->art == SysGdi::BILD) dc->bild = obj;
    if (obj->art == SysGdi::SCHRIFT) dc->schrift = obj;
    return NULL;
}

BOOL DeleteObject(HGDIOBJ obj) { delete obj; return TRUE; }

HRGN CreateRectRgn(int x0, int y0, int x1, int y1) {
    SysGdi *g = new SysGdi(SysGdi::BEREICH);
    g->x0 = x0; g->y0 = y0; g->x1 = x1; g->y1 = y1;
    return g;
}

int SelectClipRgn(HDC dc, HRGN r) {
    dc->x0 = r ? r->x0 : 0; dc->y0 = r ? r->y0 : 0;
    dc->x1 = r ? r->x1 : INT_MAX; dc->y1 = r ? r->y1 : INT_MAX;
    return 1;
}

HFONT CreateFontW(int hoehe, int, int, int, int fett, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, const wchar_t *) {
    SysGdi *g = new SysGdi(SysGdi::SCHRIFT);
    g->nr = fett >= FW_BOLD ? 2 : (fett >= FW_SEMIBOLD ? 1 : 0);
    g->em = abs(hoehe) < 1 ? 1 : abs(hoehe);
    /* Zeilenmasse der Selawik: 2210 ueber und 514 unter der Grundlinie bei 2048 Einheiten, wie Segoe UI */
    g->oben = (int)floor(g->em * 2210.0 / 2048.0 + 0.5);
    g->hoehe = g->oben + (int)floor(g->em * 514.0 / 2048.0 + 0.5);
    return g;
}

DWORD SetTextColor(HDC dc, DWORD farbe) { DWORD alt = dc->farbe; dc->farbe = farbe; return alt; }

static const Zeichen &zeichen_holen(SysGdi *s, wchar_t c) {
    std::map<wchar_t, Zeichen>::iterator it = s->zeichen.find(c);
    if (it != s->zeichen.end()) return it->second;
    Zeichen &z = s->zeichen[c];
    z.breite = z.b = z.h = z.x = z.y = 0;
    int nr = s->nr, g = 0;
    if (g_schrift[nr].da) g = stbtt_FindGlyphIndex(&g_schrift[nr].info, (int)c);
    if (!g && g_schrift[3].da) {
        int e = stbtt_FindGlyphIndex(&g_schrift[3].info, (int)c);
        if (e || !g_schrift[nr].da) { nr = 3; g = e; }
    }
    if (!g_schrift[nr].da) { z.breite = s->em / 2; return z; }
    stbtt_fontinfo *f = &g_schrift[nr].info;
    float m = stbtt_ScaleForMappingEmToPixels(f, (float)s->em);
    int weite = 0, links = 0, x0, y0, x1, y1;
    stbtt_GetGlyphHMetrics(f, g, &weite, &links);
    z.breite = (int)floor(weite * m + 0.5f);
    /* Rahmen aus den Umrissen: der in der Schrift eingetragene ist z. B. bei "..." (U+2026) der Selawik zu klein */
    stbtt_vertex *v = NULL;
    int vn = stbtt_GetGlyphShape(f, g, &v);
    float fx0 = 1e9f, fy0 = 1e9f, fx1 = -1e9f, fy1 = -1e9f;
    for (int i = 0; i < vn; ++i) {
        int px[2] = {v[i].x, v[i].cx}, py[2] = {v[i].y, v[i].cy};
        for (int k = 0; k < (v[i].type == STBTT_vcurve ? 2 : 1); ++k) {
            fx0 = SDL_min(fx0, px[k] * m); fx1 = SDL_max(fx1, px[k] * m);
            fy0 = SDL_min(fy0, -py[k] * m); fy1 = SDL_max(fy1, -py[k] * m);
        }
    }
    if (vn > 0) { x0 = (int)floor(fx0); y0 = (int)floor(fy0); x1 = (int)ceil(fx1); y1 = (int)ceil(fy1); }
    else x0 = y0 = x1 = y1 = 0;
    z.x = x0; z.y = y0; z.b = x1 - x0; z.h = y1 - y0;
    if (z.b > 0 && z.h > 0) {
        z.bild.resize((size_t)z.b * (size_t)z.h);
        stbtt__bitmap bild;
        bild.w = z.b; bild.h = z.h; bild.stride = z.b; bild.pixels = z.bild.data();
        stbtt_Rasterize(&bild, 0.35f, v, vn, m, m, 0, 0, x0, y0, 1, NULL);
    }
    stbtt_FreeShape(f, v);
    return z;
}

BOOL GetTextExtentExPointW(HDC dc, const wchar_t *text, int n, int, int *, int *enden, SIZE *g) {
    if (!dc->schrift) return FALSE;
    int x = 0;
    for (int i = 0; i < n; ++i) {
        x += zeichen_holen(dc->schrift, text[i]).breite;
        if (enden) enden[i] = x;
    }
    g->cx = x;
    g->cy = dc->schrift->hoehe;
    return TRUE;
}

BOOL GetTextExtentPoint32W(HDC dc, const wchar_t *text, int n, SIZE *g) { return GetTextExtentExPointW(dc, text, n, 0, NULL, NULL, g); }

BOOL ExtTextOutW(HDC dc, int x, int y, UINT, const void *, const wchar_t *text, UINT n, const int *breiten) {
    SysGdi *s = dc->schrift, *b = dc->bild;
    if (!s || !b) return FALSE;
    int cx0 = dc->x0 < 0 ? 0 : dc->x0, cy0 = dc->y0 < 0 ? 0 : dc->y0;
    int cx1 = dc->x1 > b->b ? b->b : dc->x1, cy1 = dc->y1 > b->h ? b->h : dc->y1;
    int fr = (int)(dc->farbe & 255), fg = (int)((dc->farbe >> 8) & 255), fb = (int)((dc->farbe >> 16) & 255);
    for (UINT i = 0; i < n; ++i) {
        const Zeichen &z = zeichen_holen(s, text[i]);
        for (int zy = 0; zy < z.h; ++zy) {
            int py = y + s->oben + z.y + zy;
            if (py < cy0 || py >= cy1) continue;
            uint32_t *reihe = &b->punkte[(size_t)py * (size_t)b->b];
            for (int zx = 0; zx < z.b; ++zx) {
                int px = x + z.x + zx, a = z.bild[(size_t)zy * (size_t)z.b + (size_t)zx];
                if (!a || px < cx0 || px >= cx1) continue;
                uint32_t u = reihe[px];
                int r = (int)((u >> 16) & 255), g = (int)((u >> 8) & 255), bl = (int)(u & 255);
                r += (fr - r) * a / 255; g += (fg - g) * a / 255; bl += (fb - bl) * a / 255;
                reihe[px] = 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)bl;
            }
        }
        x += breiten ? breiten[i] : z.breite;
    }
    return TRUE;
}

int MultiByteToWideChar(UINT seite, DWORD, const char *text, int, wchar_t *ziel, int platz) {
    int n = 0;
    const unsigned char *p = (const unsigned char *)text;
    while (*p) {
        uint32_t c = *p++;
        if (seite == CP_UTF8 && c >= 0x80) {
            int mehr = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : (c >= 0xC0 ? 1 : -1));
            c = mehr == 3 ? c & 7 : (mehr == 2 ? c & 15 : (mehr == 1 ? c & 31 : 0xFFFD));
            for (; mehr > 0; --mehr) {
                if ((*p & 0xC0) != 0x80) { c = 0xFFFD; break; }
                c = (c << 6) | (*p++ & 0x3F);
            }
        }
        if (n + 1 >= platz) return 0;
        ziel[n++] = (wchar_t)c;
    }
    ziel[n++] = 0;
    return n;
}
#endif
