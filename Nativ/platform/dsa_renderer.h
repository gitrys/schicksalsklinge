/*
 * dsa_renderer.h - Renderer anlegen und pruefen (K132, 25.12.2026), gleich in allen drei Spielen
 *
 * Mit der mitgelieferten glibc laesst sich der Grafiktreiber des Systems manchmal nicht laden. SDL_CreateRenderer
 * liefert dann NULL, und das Fenster blieb schwarz (gemeldet von Obi-Wahn). Deshalb: erst die Grafikkarte, und wenn
 * kein Renderer entsteht oder sein erstes Bild nicht stimmt, in Software zeichnen.
 */
#ifndef DSA_RENDERER_H
#define DSA_RENDERER_H

#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

#ifndef _WIN32
/* Textur anlegen, zeichnen und zuruecklesen: Nur wenn die Farbe ankommt, taugt der Renderer. */
static int dsa_renderer_taugt(SDL_Renderer *r) {
    Uint32 bild[16 * 16], punkt = 0;
    SDL_Rect mitte;
    int w = 0, h = 0, i, ok = 0;
    SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 16, 16);
    if (!t) return 0;
    for (i = 0; i < 16 * 16; ++i) bild[i] = 0xFF30A0D0u;
    if (SDL_UpdateTexture(t, NULL, bild, 16 * 4) == 0 && SDL_SetRenderDrawColor(r, 0, 0, 0, 255) == 0 &&
        SDL_RenderClear(r) == 0 && SDL_RenderCopy(r, t, NULL, NULL) == 0 &&
        SDL_GetRendererOutputSize(r, &w, &h) == 0 && w > 0 && h > 0) {
        mitte.x = w / 2; mitte.y = h / 2; mitte.w = 1; mitte.h = 1;
        if (SDL_RenderReadPixels(r, &mitte, SDL_PIXELFORMAT_ARGB8888, &punkt, 4) == 0) {
            int dr = (int)((punkt >> 16) & 0xFF) - 0x30;
            int dg = (int)((punkt >> 8) & 0xFF) - 0xA0;
            int db = (int)(punkt & 0xFF) - 0xD0;
            ok = dr > -9 && dr < 9 && dg > -9 && dg < 9 && db > -9 && db < 9;
        }
    }
    SDL_DestroyTexture(t);
    SDL_RenderClear(r);
    return ok;
}
#endif

/* SDL starten. SDL 2.32 stuerzt unter Wayland in SDL_CreateRenderer ab, wenn sich OpenGL nicht laden laesst. Deshalb
 * vorher pruefen und dann auf X11 wechseln, wo SDL auch ohne Grafiktreiber zeichnen kann. */
static int dsa_sdl_start(Uint32 teile) {
    if (SDL_Init(teile) != 0) {
        fprintf(stderr, "[Grafik] SDL startet nicht: %s\n", SDL_GetError());
        return -1;
    }
#ifndef _WIN32
    {
        const char *anzeige = SDL_GetCurrentVideoDriver();
        if (anzeige && strcmp(anzeige, "wayland") == 0) {
            if (SDL_GL_LoadLibrary(NULL) == 0) {
                SDL_GL_UnloadLibrary();
            } else {
                fprintf(stderr, "[Grafik] Wayland ohne passenden Grafiktreiber (%s), wechsle auf X11.\n", SDL_GetError());
                SDL_QuitSubSystem(SDL_INIT_VIDEO);
                SDL_setenv("SDL_VIDEODRIVER", "x11", 1);
                if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
                    fprintf(stderr, "[Grafik] X11 geht auch nicht: %s\n", SDL_GetError());
                    SDL_Quit();
                    return -1;
                }
            }
        }
    }
#endif
    return 0;
}

static SDL_Renderer *dsa_renderer_anlegen(SDL_Window *fenster) {
    SDL_Renderer *r = SDL_CreateRenderer(fenster, -1, SDL_RENDERER_ACCELERATED);
#ifdef _WIN32
    if (!r) r = SDL_CreateRenderer(fenster, -1, SDL_RENDERER_SOFTWARE);
#else
    SDL_RendererInfo info;
    int versuch;
    if (r && !dsa_renderer_taugt(r)) {
        fprintf(stderr, "[Grafik] Die Grafikkarte liefert kein richtiges Bild, weiche auf Software aus.\n");
        SDL_DestroyRenderer(r);
        r = NULL;
    } else if (!r) {
        fprintf(stderr, "[Grafik] Kein Renderer fuer die Grafikkarte (%s), weiche auf Software aus.\n", SDL_GetError());
    }
    /* Erst ganz ohne Grafiktreiber. Wo das nicht geht (z. B. Wayland), darf SDL das Bild ueber ihn anzeigen. */
    for (versuch = 0; !r && versuch < 2; ++versuch) {
        SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE);
        SDL_SetHintWithPriority(SDL_HINT_FRAMEBUFFER_ACCELERATION, versuch == 0 ? "0" : "1", SDL_HINT_OVERRIDE);
        r = SDL_CreateRenderer(fenster, -1, SDL_RENDERER_SOFTWARE);
        if (r && !dsa_renderer_taugt(r)) {
            SDL_DestroyRenderer(r);
            r = NULL;
        }
    }
    if (r && SDL_GetRendererInfo(r, &info) == 0) {
        fprintf(stderr, "[Grafik] Renderer: %s, Anzeige: %s\n", info.name, SDL_GetCurrentVideoDriver());
    } else if (!r) {
        fprintf(stderr, "[Grafik] Es laesst sich kein Renderer anlegen: %s\n", SDL_GetError());
    }
#endif
    return r;
}

#endif /* DSA_RENDERER_H */
