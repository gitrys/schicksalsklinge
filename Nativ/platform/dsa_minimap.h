/* Eigenes Fenster fuer die Minimap (DSA_EXTRA_MINIMAP=1). Das Bild malt das Spiel in seinem Rueckruf,
 * hier stehen nur Fenster, Vergroesserung und gemerkte Lage (minimap.ini neben der EXE).
 * Das Fenster nimmt dem Spiel nie den Tastaturfokus. F9 blendet es aus und wieder ein.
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

static void ini_pfad(char *pfad, size_t groesse) {
    snprintf(pfad, groesse, "%s\\minimap.ini", g_exe_dir);
}

static void lage_merken() {
    char pfad[600], text[80];
    RECT r;
    if (!fenster || IsIconic(fenster) || !GetWindowRect(fenster, &r)) return;
    ini_pfad(pfad, sizeof(pfad));
    snprintf(text, sizeof(text), "%ld %ld %ld %ld", (long)r.left, (long)r.top, (long)(r.right - r.left), (long)(r.bottom - r.top));
    WritePrivateProfileStringA("minimap", "lage", text, pfad);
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
    case WM_EXITSIZEMOVE:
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
    HWND spiel = NULL;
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
    }
    fenster = CreateWindowExA(ex, "DSA_Minimap", "Karte (F9)", stil, x, y, b, h, spiel, NULL, wc.hInstance, NULL);
    if (fenster) ShowWindow(fenster, SW_SHOWNOACTIVATE);
}

static void schliessen() {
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
