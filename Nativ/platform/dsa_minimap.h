/* Eigenes Fenster fuer die Minimap (DSA_EXTRA_MINIMAP=1). Das Bild malt das Spiel in seinem Rueckruf,
 * hier stehen nur Fenster, Vergroesserung und gemerkte Lage (minimap.ini neben der EXE).
 * Das Fenster nimmt dem Spiel nie den Tastaturfokus. F9 blendet es aus und wieder ein.
 * Nah am Spielfenster rastet es ein und wandert dann mit ihm mit, bis man es wieder wegzieht.
 * Nur Windows, auf anderen Systemen ohne Wirkung. */
#pragma once

static dsa_minimap_cb g_minimap_cb = NULL;

void dsa_platform_register_minimap_cb(dsa_minimap_cb cb) {
    g_minimap_cb = cb;
}

#ifdef _WIN32
namespace minimap {

static const int B = DSA_MINIMAP_B, H = DSA_MINIMAP_H;
static const int FEIN = 4;               /* Zwischenbild fuer krumme Groessen: erst scharf 4x, dann glatt verkleinert */
static HWND     fenster = NULL;
static int      an = -1;
static uint32_t bild[B * H], neu[B * H], fein[B * FEIN * H * FEIN];
static int      maus_x = -1, maus_y = -1;
static DWORD    zuletzt = 0;

enum Seite { FREI, RECHTS, LINKS, UNTEN, OBEN };
static HWND     spiel = NULL;            /* Hauptfenster, Besitzer der Minimap */
static WNDPROC  spiel_proc = NULL;
static int      seite = FREI;            /* an welcher Kante des Spielfensters die Minimap haengt */
static int      versatz = 0;             /* Abstand entlang dieser Kante von der oberen linken Ecke */
static POINT    griff;                   /* Mauszeiger beim Ziehen, relativ zum Fenster */

static void ini_pfad(char *pfad, size_t groesse) {
    snprintf(pfad, groesse, "%s\\minimap.ini", g_exe_dir);
}

static void lage_merken() {
    char pfad[600], text[80];
    RECT r;
    if (!fenster || IsIconic(spiel) || !GetWindowRect(fenster, &r)) return;
    ini_pfad(pfad, sizeof(pfad));
    snprintf(text, sizeof(text), "%ld %ld %ld %ld", (long)r.left, (long)r.top, (long)(r.right - r.left), (long)(r.bottom - r.top));
    WritePrivateProfileStringA("minimap", "lage", text, pfad);
    snprintf(text, sizeof(text), "%d %d", seite, versatz);
    WritePrivateProfileStringA("minimap", "eingerastet", text, pfad);
}

/* Sichtbarer Rahmen. GetWindowRect zaehlt ab Windows 10 einen unsichtbaren Greifrand mit.
 * Der Rahmen von DWM ist in echten Bildpunkten, passt also nur, wenn Windows das Fenster nicht selbst skaliert. */
static RECT sichtbar(HWND hwnd) {
    typedef HRESULT (WINAPI *Attribut)(HWND, DWORD, PVOID, DWORD);
    static Attribut attribut = NULL;
    static int gesucht = 0;
    RECT r = { 0, 0, 0, 0 };
    if (!gesucht) {
        HMODULE dwm = LoadLibraryA("dwmapi.dll");
        if (dwm && IsProcessDPIAware()) attribut = (Attribut)(void *)GetProcAddress(dwm, "DwmGetWindowAttribute");
        gesucht = 1;
    }
    if (!attribut || attribut(hwnd, 9 /* DWMWA_EXTENDED_FRAME_BOUNDS */, &r, sizeof(r)) != S_OK || r.right <= r.left)
        GetWindowRect(hwnd, &r);
    return r;
}

/* Im Vollbild, maximiert oder minimiert gibt es keine Kante zum Einrasten */
static int spiel_hat_kanten() {
    return spiel && !IsIconic(spiel) && !IsZoomed(spiel) && (GetWindowLongA(spiel, GWL_STYLE) & WS_CAPTION) == WS_CAPTION;
}

/* Setzt die eingerastete Minimap an ihre Kante */
static void folgen() {
    if (!fenster || seite == FREI || !spiel_hat_kanten()) return;
    const RECT s = sichtbar(spiel), m = sichtbar(fenster);
    RECT r;
    GetWindowRect(fenster, &r);
    int x = s.left + versatz, y = s.top + versatz;
    if (seite == RECHTS) x = s.right;
    if (seite == LINKS)  x = s.left - (m.right - m.left);
    if (seite == UNTEN)  y = s.bottom;
    if (seite == OBEN)   y = s.top - (m.bottom - m.top);
    x += r.left - m.left;
    y += r.top - m.top;
    /* Titelleiste ausserhalb aller Bildschirme: ganz auf den Bildschirm des Spiels holen, sonst ist die Karte weg */
    const int b = (int)(r.right - r.left), h = (int)(r.bottom - r.top), griff_h = GetSystemMetrics(SM_CYCAPTION);
    const RECT titel = { x + griff_h, y + griff_h / 2, x + b - griff_h, y + griff_h };
    if (!MonitorFromRect(&titel, MONITOR_DEFAULTTONULL)) {
        MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        GetMonitorInfoA(MonitorFromWindow(spiel, MONITOR_DEFAULTTOPRIMARY), &mi);
        const RECT &a = mi.rcWork;
        if (x + b > a.right) x = a.right - b;
        if (y + h > a.bottom) y = a.bottom - h;
        if (x < a.left) x = a.left;
        if (y < a.top) y = a.top;
    }
    if (x != r.left || y != r.top)
        SetWindowPos(fenster, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOOWNERZORDER);
}

static int nah(long a, long b, int abstand) {
    return a - b <= abstand && b - a <= abstand;
}

/* Kante, an der m hoechstens abstand Punkte von s entfernt ist */
static int kante(const RECT &s, const RECT &m, int abstand) {
    if (m.top < s.bottom && m.bottom > s.top) {
        if (nah(m.left, s.right, abstand)) return RECHTS;
        if (nah(m.right, s.left, abstand)) return LINKS;
    }
    if (m.left < s.right && m.right > s.left) {
        if (nah(m.top, s.bottom, abstand)) return UNTEN;
        if (nah(m.bottom, s.top, abstand)) return OBEN;
    }
    return FREI;
}

/* Beim Ziehen: r ist die gewuenschte Lage des Fensters und wird an die Kante gezogen */
static void einrasten(RECT *r) {
    if (!spiel_hat_kanten()) return;
    const int abstand = GetSystemMetrics(SM_CYCAPTION);
    const RECT s = sichtbar(spiel), jetzt = sichtbar(fenster);
    RECT f, m = *r;
    GetWindowRect(fenster, &f);
    m.left += jetzt.left - f.left;
    m.top += jetzt.top - f.top;
    m.right += jetzt.right - f.right;
    m.bottom += jetzt.bottom - f.bottom;
    long dx = 0, dy = 0;
    const int k = kante(s, m, abstand);
    if (k == FREI) return;
    if (k == RECHTS) dx = s.right - m.left;
    if (k == LINKS)  dx = s.left - m.right;
    if (k == UNTEN)  dy = s.bottom - m.top;
    if (k == OBEN)   dy = s.top - m.bottom;
    /* entlang der Kante buendig mit den Ecken des Spielfensters */
    if (k == RECHTS || k == LINKS) {
        if (nah(m.top, s.top, abstand)) dy = s.top - m.top;
        else if (nah(m.bottom, s.bottom, abstand)) dy = s.bottom - m.bottom;
    } else {
        if (nah(m.left, s.left, abstand)) dx = s.left - m.left;
        else if (nah(m.right, s.right, abstand)) dx = s.right - m.right;
    }
    OffsetRect(r, dx, dy);
}

/* Nach dem Ziehen: haengt die Minimap jetzt an einer Kante? */
static void kante_merken() {
    seite = FREI;
    if (!spiel_hat_kanten()) return;
    const RECT s = sichtbar(spiel), m = sichtbar(fenster);
    seite = kante(s, m, 1);
    versatz = (seite == RECHTS || seite == LINKS) ? (int)(m.top - s.top) : (int)(m.left - s.left);
}

/* Windows versteckt die Minimap beim Minimieren des Spiels meist selbst mit, Wine nicht */
static void mit_minimieren() {
    static int versteckt = 0;
    if (!fenster) return;
    if (IsIconic(spiel)) {
        if (!IsWindowVisible(fenster)) return;
        versteckt = 1;
        ShowWindow(fenster, SW_HIDE);
    } else if (versteckt) {
        versteckt = 0;
        ShowWindow(fenster, SW_SHOWNOACTIVATE);
    }
}

/* Vorgeschaltet vor die Fensterprozedur des Spiels, damit die Minimap schon beim Ziehen mitwandert */
static LRESULT CALLBACK spiel_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    const LRESULT erg = IsWindowUnicode(hwnd) ? CallWindowProcW(spiel_proc, hwnd, msg, wp, lp)
                                              : CallWindowProcA(spiel_proc, hwnd, msg, wp, lp);
    if (msg == WM_WINDOWPOSCHANGED) {
        mit_minimieren();
        folgen();
    }
    if (msg == WM_EXITSIZEMOVE && seite != FREI) lage_merken();
    return erg;
}

static void spiel_beobachten(int ja) {
    if (!spiel || ja == (spiel_proc != NULL)) return;
    const LONG_PTR neu_proc = ja ? (LONG_PTR)spiel_wndproc : (LONG_PTR)spiel_proc;
    const LONG_PTR alt = IsWindowUnicode(spiel) ? SetWindowLongPtrW(spiel, GWLP_WNDPROC, neu_proc)
                                                : SetWindowLongPtrA(spiel, GWLP_WNDPROC, neu_proc);
    spiel_proc = ja ? (WNDPROC)alt : NULL;
}

/* groesste Flaeche im Seitenverhaeltnis der Karte, mittig im Fenster */
static RECT zielflaeche() {
    RECT c;
    GetClientRect(fenster, &c);
    int b = c.right, h = c.bottom;
    if (b * H > h * B) b = h * B / H; else h = b * H / B;
    if (b < 1) b = 1;
    if (h < 1) h = 1;
    RECT z = { (c.right - b) / 2, (c.bottom - h) / 2, 0, 0 };
    z.right = z.left + b;
    z.bottom = z.top + h;
    return z;
}

static void malen(HDC dc) {
    RECT c, z = zielflaeche();
    GetClientRect(fenster, &c);
    const int b = z.right - z.left, h = z.bottom - z.top;
    const int ganz = (b % B == 0) && (h % H == 0);
    const int f = ganz ? 1 : FEIN;
    const uint32_t *quelle = bild;
    if (!ganz) {
        for (int y = 0; y < H * FEIN; ++y)
            for (int x = 0; x < B * FEIN; ++x) fein[y * B * FEIN + x] = bild[(y / FEIN) * B + x / FEIN];
        quelle = fein;
    }
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = B * f;
    bi.bmiHeader.biHeight = -H * f;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    SetStretchBltMode(dc, ganz ? COLORONCOLOR : HALFTONE);
    SetBrushOrgEx(dc, 0, 0, NULL);
    StretchDIBits(dc, z.left, z.top, b, h, 0, 0, B * f, H * f, quelle, &bi, DIB_RGB_COLORS, SRCCOPY);
    ExcludeClipRect(dc, z.left, z.top, z.right, z.bottom);
    FillRect(dc, &c, (HBRUSH)GetStockObject(BLACK_BRUSH));
}

static LRESULT CALLBACK wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        if (fenster) malen(dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SIZE:
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_MOUSEMOVE: {
        RECT z = zielflaeche();
        TRACKMOUSEEVENT t = { sizeof(t), TME_LEAVE, hwnd, 0 };
        maus_x = ((short)LOWORD(lp) - z.left) * B / (z.right - z.left);
        maus_y = ((short)HIWORD(lp) - z.top) * H / (z.bottom - z.top);
        TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE:
        maus_x = maus_y = -1;
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = B;
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = H;
        return 0;
    case WM_ENTERSIZEMOVE: {
        RECT r;
        GetWindowRect(hwnd, &r);
        GetCursorPos(&griff);
        griff.x -= r.left;
        griff.y -= r.top;
        return 0;
    }
    case WM_MOVING: {
        /* immer von der Maus aus rechnen, sonst liesse sich das eingerastete Fenster nicht mehr loesen */
        RECT *r = (RECT *)lp;
        POINT p;
        GetCursorPos(&p);
        OffsetRect(r, p.x - griff.x - r->left, p.y - griff.y - r->top);
        einrasten(r);
        return TRUE;
    }
    case WM_EXITSIZEMOVE:
        kante_merken();
        lage_merken();
        return 0;
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

static BOOL CALLBACK finde_spielfenster(HWND hwnd, LPARAM ziel) {
    if (!IsWindowVisible(hwnd)) return TRUE;
    *(HWND *)ziel = hwnd;
    return FALSE;
}

static void oeffnen() {
    const DWORD stil = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME;
    const DWORD ex = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    char pfad[600], text[80];
    int x, y, b, h;
    spiel = NULL;
    EnumThreadWindows(GetCurrentThreadId(), finde_spielfenster, (LPARAM)&spiel);

    WNDCLASSA wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = wndproc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "DSA_Minimap";
    RegisterClassA(&wc);

    ini_pfad(pfad, sizeof(pfad));
    GetPrivateProfileStringA("minimap", "lage", "", text, sizeof(text), pfad);
    int gemerkt = sscanf(text, "%d %d %d %d", &x, &y, &b, &h) == 4;
    GetPrivateProfileStringA("minimap", "eingerastet", "", text, sizeof(text), pfad);
    if (sscanf(text, "%d %d", &seite, &versatz) != 2 || seite < FREI || seite > OBEN) seite = FREI;
    if (gemerkt) {
        RECT r = { x, y, x + b, y + h };
        gemerkt = MonitorFromRect(&r, MONITOR_DEFAULTTONULL) != NULL;
    }
    if (!gemerkt) {
        /* Rechts neben das Spiel, wenn dort genug Platz ist, sonst in die obere rechte Ecke */
        RECT s = { 0, 0, 0, 0 }, r = { 0, 0, B * 2, H * 2 };
        MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        GetWindowRect(spiel, &s);
        GetMonitorInfoA(MonitorFromWindow(spiel, MONITOR_DEFAULTTOPRIMARY), &mi);
        const RECT &a = mi.rcWork;
        const int platz = (int)(a.right - s.right);
        AdjustWindowRectEx(&r, stil, FALSE, ex);
        const int rand_b = (int)(r.right - r.left) - B * 2, rand_h = (int)(r.bottom - r.top) - H * 2;
        int innen = B * 2;
        if (platz >= B + rand_b && platz < innen + rand_b) innen = platz - rand_b;
        b = innen + rand_b;
        h = innen * H / B + rand_h;
        x = (platz >= b) ? (int)s.right : (int)a.right - b;
        y = (platz >= b && s.top > a.top) ? (int)s.top : (int)a.top;
        seite = (platz >= b) ? RECHTS : FREI;
        versatz = 0;
    }
    fenster = CreateWindowExA(ex, "DSA_Minimap", "Karte (F9)", stil, x, y, b, h, spiel, NULL, wc.hInstance, NULL);
    if (!fenster) return;
    ShowWindow(fenster, SW_SHOWNOACTIVATE);
    folgen();
    spiel_beobachten(1);
}

static void schliessen() {
    spiel_beobachten(0);
    if (fenster) DestroyWindow(fenster);
    fenster = NULL;
    an = 0;
}

/* 0, wenn es keine Minimap gibt: dann bekommt das Spiel die Taste */
static int umschalten(int wiederholt) {
    if (!fenster) return 0;
    if (!wiederholt) ShowWindow(fenster, IsWindowVisible(fenster) ? SW_HIDE : SW_SHOWNOACTIVATE);
    return 1;
}

static void aktualisieren() {
    const DWORD jetzt = GetTickCount();
    if (an < 0) an = g_minimap_cb && dsa_platform_extra_aktiv("DSA_EXTRA_MINIMAP");
    if (!an || jetzt - zuletzt < 100) return;
    zuletzt = jetzt;
    if (!fenster) {
        oeffnen();
        if (!fenster) { an = 0; return; }
    }
    if (!IsWindowVisible(fenster)) return;
    g_minimap_cb(neu, maus_x, maus_y);
    if (memcmp(neu, bild, sizeof(bild))) {
        memcpy(bild, neu, sizeof(bild));
        InvalidateRect(fenster, NULL, FALSE);
    }
}

} // namespace minimap
#else
namespace minimap {
static void aktualisieren() {}
static int umschalten(int) { return 0; }
static void schliessen() {}
} // namespace minimap
#endif
