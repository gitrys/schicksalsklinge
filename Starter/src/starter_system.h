/*
 * starter_system.h - Plattformschicht des Starters (K132): ein Quelltext fuer Windows und Linux
 *
 * Windows: nur die bisherigen Systemdateien, sonst nichts.
 * Linux:   echtes SDL2. Die wenigen Windows-Aufrufe, die der Starter benutzt (Dateien, Schrift, Prozesse), bildet
 *          starter_system_linux.cpp mit gleichen Namen nach. Es ist kein allgemeiner Windows-Ersatz.
 */
#ifndef STARTER_SYSTEM_H
#define STARTER_SYSTEM_H

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <shlobj.h>
#include <direct.h>
#include <io.h>

#include "SDL2/SDL.h"

#define SYS_NAME "Windows"
#define SYS_UND_DOS "Windows & DOSBox"
#define SYS_ALLE_WEGE "Windows, DOSBox & Browser"
#define SYS_UND_DOS2 "Windows und DOSBox"
#define SYS_WEGE_HILFE "Windows, DOSBox und"
#define SYS_OPENGLNB " (DOSBox: openglnb 4:3)"
#define SYS_BEREIT "Startbereit – Alle drei Wege (Windows, DOSBox, Browser) stehen bereit"
#define SYS_ALLE_DREI "alle drei Wege (Windows, DOSBox & Browser)"
#define SYS_DREI "drei "
#define SYS_ALLE_GROSS "ALLE drei"
#define SYS_KEIN_ORDNER "Spielordner: Noch nicht gewählt – bitte Ordner ins Fenster ziehen oder [Ordner …] klicken."
#define SYS_DOS_EXE(davor, spiel) + davor + get_active_dos_exe_name(spiel)
#define SYS_DOS_WEG true
#define SYS_TRENNER '\\'
#define SYS_TRENNER_S "\\"
#define SYS_FENSTER 0
#define SYS_LEINWAND_GROESSE SDL_GetWindowSize
#define SYS_TASTE(taste) (taste)

#else

#include <SDL2/SDL.h>
#include "dsa_renderer.h"
#include <stdint.h>
#include <stdio.h>
#include <strings.h>
#include <wchar.h>
#include <string>
#include <vector>

#define SYS_NAME "Linux"
#define SYS_UND_DOS "Linux"
#define SYS_ALLE_WEGE "Linux & Browser"
#define SYS_UND_DOS2 "Linux"
#define SYS_WEGE_HILFE "Linux und"
#define SYS_OPENGLNB ""
#define SYS_BEREIT "Startbereit – Linux und Browser stehen bereit"
#define SYS_ALLE_DREI SYS_ALLE_WEGE
#define SYS_DREI ""
#define SYS_ALLE_GROSS "BEIDE"
#define SYS_KEIN_ORDNER "Noch kein Spielordner – ins Fenster ziehen oder [Ordner …] klicken."
#define SYS_DOS_EXE(davor, spiel)
#define SYS_DOS_WEG false
#define SYS_TRENNER '/'
#define SYS_TRENNER_S "/"
#define SYS_FENSTER SDL_WINDOW_ALLOW_HIGHDPI
#define SYS_LEINWAND_GROESSE(fenster, b, h) SDL_GetRendererOutputSize(g_renderer, b, h)

/* --- SDL: Zusaetze des Windows-Ersatzes und sicherer Start wie in den Spielen --- */
#define SDL_Init dsa_sdl_start
#define SDL_CreateRenderer(fenster, nr, art) dsa_renderer_anlegen(fenster)
SDL_Rect SDL_FitLogicalRect(int win_w, int win_h, int logical_w, int logical_h);
void SDL_SetHandCursor(int hand);
static inline void SDL_SetResizeCallback(void (*)(void)) {}

/* --- Tasten: der Starter rechnet mit den Tastennummern von Windows --- */
#define VK_BACK   0x08
#define VK_TAB    0x09
#define VK_RETURN 0x0D
#define VK_ESCAPE 0x1B
#define VK_SPACE  0x20
#define VK_PRIOR  0x21
#define VK_NEXT   0x22
#define VK_END    0x23
#define VK_HOME   0x24
#define VK_LEFT   0x25
#define VK_UP     0x26
#define VK_RIGHT  0x27
#define VK_DOWN   0x28
#define VK_F1     0x70
#define VK_F2     0x71
#define VK_F5     0x74
SDL_KeyboardEvent sys_taste(const SDL_KeyboardEvent &taste);
SDL_KeyboardEvent sys_zeichen(uint32_t zeichen);
#define SYS_TASTE(taste) sys_taste(taste)

/* --- Grundtypen --- */
typedef uint32_t DWORD;
typedef int      BOOL;
typedef int      INT;
typedef unsigned UINT;
typedef uint16_t WORD;
typedef intptr_t HINSTANCE;
typedef intptr_t INT_PTR;
#define MAX_PATH 4096
#define FALSE 0
#define TRUE  1
#define _stricmp  strcasecmp
#define _strnicmp strncasecmp

/* --- Dateien: '\\' gilt wie '/', Gross- und Kleinschreibung ist egal --- */
std::string sys_pfad(const char *pfad);
FILE *sys_fopen(const char *pfad, const char *art);
#define fopen sys_fopen
char *_fullpath(char *ziel, const char *pfad, size_t platz);
int _mkdir(const char *pfad);
int _putenv(const char *zeile);

#define INVALID_FILE_ATTRIBUTES  0xFFFFFFFFu
#define FILE_ATTRIBUTE_DIRECTORY 0x10u
#define FILE_ATTRIBUTE_NORMAL    0x80u
#define FILE_ATTRIBUTE_TEMPORARY 0x100u
#define FILE_FLAG_DELETE_ON_CLOSE 0u
#define GENERIC_WRITE 0u
#define FILE_SHARE_READ 0u
#define FILE_SHARE_WRITE 0u
#define CREATE_ALWAYS 0u
struct FILETIME { DWORD dwLowDateTime, dwHighDateTime; };
struct WIN32_FILE_ATTRIBUTE_DATA { DWORD dwFileAttributes; FILETIME ftLastWriteTime; DWORD nFileSizeHigh, nFileSizeLow; };
struct WIN32_FIND_DATAA { DWORD dwFileAttributes; char cFileName[1024]; };
enum { GetFileExInfoStandard };
struct SysHandle;
typedef SysHandle *HANDLE;
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
DWORD GetFileAttributesA(const char *pfad);
BOOL  GetFileAttributesExA(const char *pfad, int art, WIN32_FILE_ATTRIBUTE_DATA *daten);
BOOL  SetFileAttributesA(const char *pfad, DWORD attribute);
HANDLE CreateFileA(const char *pfad, DWORD, DWORD, void *, DWORD, DWORD, void *);
BOOL  DeleteFileA(const char *pfad);
BOOL  CopyFileA(const char *von, const char *nach, BOOL nicht_ersetzen);
HANDLE FindFirstFileA(const char *muster, WIN32_FIND_DATAA *daten);
BOOL  FindNextFileA(HANDLE h, WIN32_FIND_DATAA *daten);
BOOL  FindClose(HANDLE h);
BOOL  CloseHandle(HANDLE h);
DWORD GetModuleFileNameA(void *, char *ziel, DWORD platz);
DWORD GetShortPathNameA(const char *lang, char *kurz, DWORD platz);

/* --- Zeit und Prozesse --- */
struct SYSTEMTIME { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; };
void  GetLocalTime(SYSTEMTIME *zeit);
void  Sleep(DWORD ms);
DWORD GetCurrentProcessId(void);
struct STARTUPINFOA { DWORD cb, dwFlags; WORD wShowWindow; };
struct PROCESS_INFORMATION { HANDLE hProcess, hThread; DWORD dwProcessId; };
#define CREATE_NO_WINDOW 0u
#define CREATE_NEW_CONSOLE 0u
#define STARTF_USESHOWWINDOW 0u
#define SW_SHOWNOACTIVATE 0
#define SW_SHOWNORMAL 1
#define SW_SHOW 5
#define WAIT_OBJECT_0 0u
#define WAIT_TIMEOUT 258u
/* PowerShell und cmd gibt es hier nicht, der DOS-Weg ist unter Linux abgeschaltet */
static inline BOOL CreateProcessA(void *, char *, void *, void *, BOOL, DWORD, void *, const char *, STARTUPINFOA *, PROCESS_INFORMATION *) { return FALSE; }
BOOL  sys_starte(const std::vector<std::string> &befehl, const std::string &ordner, PROCESS_INFORMATION *pi);
DWORD WaitForSingleObject(HANDLE h, DWORD ms);
BOOL  GetExitCodeProcess(HANDLE h, DWORD *code);
BOOL  TerminateProcess(HANDLE h, DWORD code);
/* Bildschirmmasse braucht nur der DOS-Weg */
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
static inline int GetSystemMetrics(int) { return 0; }
/* Nur fuer Webadressen: xdg-open */
HINSTANCE ShellExecuteA(void *, const char *, const char *ziel, const char *, const char *, int);

/* --- Auswahldialog: 1 gewaehlt, 0 abgebrochen, -1 kein Dialog vorhanden --- */
int sys_auswahl(const std::string &titel, bool ordner, std::string &ergebnis, void (*warten)(void));

/* --- Schrift: der benutzte Teil von GDI, gezeichnet mit stb_truetype und den Dateien in Schrift/ --- */
struct SysGdi;
typedef SysGdi *HDC;
typedef SysGdi *HGDIOBJ;
typedef SysGdi *HBITMAP;
typedef SysGdi *HFONT;
typedef SysGdi *HRGN;
struct SIZE { long cx, cy; };
struct BITMAPINFOHEADER { DWORD biSize; int biWidth, biHeight; WORD biPlanes, biBitCount; DWORD biCompression; };
struct BITMAPINFO { BITMAPINFOHEADER bmiHeader; };
#define BI_RGB 0
#define DIB_RGB_COLORS 0
#define TRANSPARENT 1
#define DEFAULT_GUI_FONT 17
#define FW_NORMAL 400
#define FW_SEMIBOLD 600
#define FW_BOLD 700
#define DEFAULT_CHARSET 1
#define OUT_TT_PRECIS 4
#define OUT_DEFAULT_PRECIS 0
#define CLIP_DEFAULT_PRECIS 0
#define CLEARTYPE_QUALITY 5
#define ANTIALIASED_QUALITY 4
#define DEFAULT_PITCH 0
#define FF_DONTCARE 0
#define FF_SWISS 32
#define CP_UTF8 65001
#define RGB(r, g, b) ((DWORD)((r) | ((g) << 8) | ((b) << 16)))
void sys_schrift_ordner(const std::string &ordner);
static inline HDC GetDC(void *) { return NULL; }
static inline int ReleaseDC(void *, HDC) { return 1; }
static inline int SetBkMode(HDC, int) { return 1; }
static inline BOOL GdiFlush(void) { return TRUE; }
HDC     CreateCompatibleDC(HDC);
HBITMAP CreateDIBSection(HDC, const BITMAPINFO *bmi, UINT, void **bits, void *, DWORD);
HGDIOBJ SelectObject(HDC dc, HGDIOBJ obj);
BOOL    DeleteObject(HGDIOBJ obj);
HGDIOBJ GetStockObject(int);
HRGN    CreateRectRgn(int x0, int y0, int x1, int y1);
int     SelectClipRgn(HDC dc, HRGN rgn);
HFONT   CreateFontW(int hoehe, int, int, int, int fett, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, const wchar_t *);
DWORD   SetTextColor(HDC dc, DWORD farbe);
BOOL    GetTextExtentPoint32W(HDC dc, const wchar_t *text, int n, SIZE *groesse);
BOOL    GetTextExtentExPointW(HDC dc, const wchar_t *text, int n, int, int *, int *enden, SIZE *groesse);
BOOL    ExtTextOutW(HDC dc, int x, int y, UINT, const void *, const wchar_t *text, UINT n, const int *breiten);
int     MultiByteToWideChar(UINT seite, DWORD, const char *text, int, wchar_t *ziel, int platz);

#endif
#endif
