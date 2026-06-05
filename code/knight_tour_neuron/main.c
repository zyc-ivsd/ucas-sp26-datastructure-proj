#include "solver.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>

#define WINDOW_W  800
#define WINDOW_H  800
#define CELL_SZ   (WINDOW_W / BOARD_SIZE)
#define FRAMES    10

static SDL_Color C_LIGHT  = {238, 238, 238, 255};
static SDL_Color C_DARK   = {112, 134, 184, 255};
static SDL_Color C_LINE   = {78,  204, 181, 255};
static SDL_Color C_NUM    = {0,   51, 153, 255};

static SDL_Texture *horse_tex = NULL;
static TTF_Font    *font      = NULL;

static int id2x(int id) { return id / BOARD_SIZE; }
static int id2y(int id) { return id % BOARD_SIZE; }

static void draw_board(SDL_Renderer *r) {
    for (int i = 0; i < BOARD_SIZE; i++)
        for (int j = 0; j < BOARD_SIZE; j++) {
            SDL_Color *c = (i + j) % 2 == 0 ? &C_DARK : &C_LIGHT;
            SDL_SetRenderDrawColor(r, c->r, c->g, c->b, c->a);
            SDL_Rect rect = {i * CELL_SZ, j * CELL_SZ, CELL_SZ, CELL_SZ};
            SDL_RenderFillRect(r, &rect);
        }
}

static void draw_knight(SDL_Renderer *r, float fx, float fy) {
    if (!horse_tex) return;
    SDL_Rect dst = {(int)(fx * CELL_SZ), (int)(fy * CELL_SZ), CELL_SZ, CELL_SZ};
    SDL_RenderCopy(r, horse_tex, NULL, &dst);
}

static void draw_num(SDL_Renderer *r, int x, int y, int num) {
    if (!font) return;
    char buf[8]; sprintf(buf, "%d", num);
    SDL_Surface *s = TTF_RenderUTF8_Blended(font, buf, C_NUM);
    if (!s) return;
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
    float max_dim = CELL_SZ * 0.5f;
    float scale = max_dim / (s->h > s->w ? s->h : s->w);
    SDL_Rect dst = { x * CELL_SZ + (CELL_SZ - (int)(s->w * scale)) / 2,
                     y * CELL_SZ + (CELL_SZ - (int)(s->h * scale)) / 2,
                     (int)(s->w * scale), (int)(s->h * scale) };
    SDL_RenderCopy(r, t, NULL, &dst);
    SDL_DestroyTexture(t);
    SDL_FreeSurface(s);
}

static void draw_edges(SDL_Renderer *r, const int *order, int up_to) {
    SDL_SetRenderDrawColor(r, C_LINE.r, C_LINE.g, C_LINE.b, C_LINE.a);
    for (int i = 0; i < up_to; i++) {
        int x1 = id2x(order[i]) * CELL_SZ + CELL_SZ / 2;
        int y1 = id2y(order[i]) * CELL_SZ + CELL_SZ / 2;
        int x2 = id2x(order[i+1]) * CELL_SZ + CELL_SZ / 2;
        int y2 = id2y(order[i+1]) * CELL_SZ + CELL_SZ / 2;
        SDL_RenderDrawLine(r, x1, y1, x2, y2);
    }
}

static SDL_Texture* load_horse(SDL_Renderer *r) {
    const char *paths[] = {"horse.bmp", NULL};
    for (int i = 0; paths[i]; i++) {
        SDL_Surface *s = SDL_LoadBMP(paths[i]);
        if (s) {
            Uint32 key = SDL_MapRGB(s->format, 255, 255, 255);
            SDL_SetColorKey(s, SDL_TRUE, key);
            SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
            SDL_FreeSurface(s);
            if (t) return t;
        }
    }
    return NULL;
}

int main(int argc, char **argv) {
    printf("=== Knight's Tour: Hopfield NN in C + SDL2 ===\n");
    printf("Solving...\n"); fflush(stdout);

    solver_init();
    if (!solver_solve()) { printf("No solution found.\n"); solver_free(); return 1; }

    int order[BOARD_SIZE * BOARD_SIZE];
    solver_verify(order);
    printf("Solution found (%d iterations). Starting animation...\n", solver_converged_iter);

    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 2;
    if (TTF_Init() < 0) return 2;

    SDL_Window   *win = SDL_CreateWindow("Knight's Tour",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_W, WINDOW_H, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    font = TTF_OpenFont("/System/Library/Fonts/Helvetica.ttc", CELL_SZ / 2);
    if (!font) font = TTF_OpenFont("/System/Library/Fonts/Supplemental/Arial Bold.ttf", CELL_SZ / 2);

    horse_tex = load_horse(ren);

    int step = 0, frame = 0, running = 1;
    SDL_Event ev;

    while (running) {
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
            if (ev.type == SDL_KEYDOWN &&
                (ev.key.keysym.sym == SDLK_ESCAPE || ev.key.keysym.sym == SDLK_q))
                running = 0;
        }

        SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
        SDL_RenderClear(ren);

        draw_board(ren);
        draw_edges(ren, order, step);

        for (int i = 0; i <= step; i++)
            draw_num(ren, id2x(order[i]), id2y(order[i]), i + 1);

        if (step < BOARD_SIZE * BOARD_SIZE - 1) {
            float fx = id2x(order[step]), fy = id2y(order[step]);
            float tx = id2x(order[step + 1]), ty = id2y(order[step + 1]);
            float t = (float)frame / FRAMES;
            draw_knight(ren, fx + (tx - fx) * t, fy + (ty - fy) * t);
            if (++frame >= FRAMES) { frame = 0; step++; }
            SDL_Delay(100);
        } else {
            draw_knight(ren, id2x(order[step]), id2y(order[step]));
        }

        SDL_RenderPresent(ren);
    }

    if (horse_tex) SDL_DestroyTexture(horse_tex);
    if (font) TTF_CloseFont(font);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    TTF_Quit();
    SDL_Quit();
    solver_free();
    return 0;
}
