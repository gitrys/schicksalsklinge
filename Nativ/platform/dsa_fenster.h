/* Gemeinsames fuer die Fenster neben dem Spiel (Minimap und Journal, nur Windows): Besitzer finden, dunkle Titelleiste,
 * mit F8 und F9 holen oder ausblenden, und Tasten ans Spiel weitergeben. */
#pragma once

#ifdef _WIN32
namespace nebenfenster {

static BOOL CALLBACK pruefe_spielfenster(HWND hwnd, LPARAM ziel) {
    char klasse[40] = "";
    if (!IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER)) return TRUE;
    GetClassNameA(hwnd, klasse, sizeof(klasse));
    if (!strcmp(klasse, "DSA_Journal") || !strcmp(klasse, "DSA_Minimap")) return TRUE;
    *(HWND *)ziel = hwnd;
    return FALSE;
}

/* Hauptfenster des Spiels. Es besitzt die anderen Fenster, dadurch liegen sie immer vor ihm und kommen mit nach vorn. */
static HWND spielfenster() {
    HWND hwnd = NULL;
    EnumThreadWindows(GetCurrentThreadId(), pruefe_spielfenster, (LPARAM)&hwnd);
    return hwnd;
}

/* gibt es erst seit Windows 10 */
static void dunkle_titelleiste(HWND hwnd) {
    typedef HRESULT (WINAPI *Attribut)(HWND, DWORD, LPCVOID, DWORD);
    const HMODULE dwm = LoadLibraryA("dwmapi.dll");
    const Attribut setze = dwm ? (Attribut)(void *)GetProcAddress(dwm, "DwmSetWindowAttribute") : NULL;
    const BOOL ja = TRUE;
    if (setze) setze(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &ja, sizeof(ja));
}

/* Liegt ein anderes Fenster davor? Schmale Ueberlappung zaehlt nicht, Fenster haben unsichtbare Greifraender.
 * Was immer im Vordergrund steht, zaehlt auch nicht: davor kaeme das Fenster ohnehin nicht. */
static bool verdeckt(HWND hwnd) {
    const int rand = GetSystemMetrics(SM_CYCAPTION);
    const bool oben = (GetWindowLongA(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    RECT r, w, s;
    GetWindowRect(hwnd, &r);
    for (HWND h = GetWindow(hwnd, GW_HWNDPREV); h; h = GetWindow(h, GW_HWNDPREV)) {
        if (!IsWindowVisible(h) || IsIconic(h) || (!oben && (GetWindowLongA(h, GWL_EXSTYLE) & WS_EX_TOPMOST))) continue;
        if (GetWindowRect(h, &w) && IntersectRect(&s, &r, &w) && s.right - s.left > rand && s.bottom - s.top > rand) return true;
    }
    return false;
}

/* F8 und F9: ein ausgeblendetes oder verdecktes Fenster kommt nach vorn, sonst verschwindet es. Der Fokus geht ans Spiel. */
static void holen_oder_ausblenden(HWND hwnd, HWND spiel) {
    const bool holen = !IsWindowVisible(hwnd) || verdeckt(hwnd);
    if (holen) SetWindowPos(hwnd, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    else ShowWindow(hwnd, SW_HIDE);
    if (spiel && GetForegroundWindow() != spiel) SetForegroundWindow(spiel);
}

/* Eine Taste, die hier statt beim Spiel ankommt. Echte Alt-Tasten wie Alt+F4 bleiben beim Fenster. */
static bool taste_ans_spiel(HWND spiel, UINT msg, WPARAM wp, LPARAM lp) {
    if (!spiel || (msg != WM_KEYDOWN && msg != WM_KEYUP && msg != WM_SYSKEYDOWN && msg != WM_SYSKEYUP) || (lp & (1 << 29))) return false;
    SetForegroundWindow(spiel);
    SendMessageA(spiel, msg, wp, lp);
    return true;
}

} /* namespace nebenfenster */
#endif
