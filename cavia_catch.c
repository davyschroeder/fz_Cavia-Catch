/*
 * Cavia Catch - Invict Game Studio
 * Flipper Zero external app (.fap). Build: ufbt launch
 *
 * Catch the falling vegetables, dodge the stones and popcorn over danger.
 *
 * Left/right: walk   OK/up: popcorn jump   Back: pause
 * Back on the title screen, or hold Back: quit
 */
#include <furi.h>
#include <gui/gui.h>
#include <input/input.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>
#include <stdlib.h>
#include <stdio.h>

#define SCREEN_W 128
#define SCREEN_H 64
#define GROUND 57
#define MAX_ITEMS 20
#define MAX_FX 8
#define BEST_PATH APP_DATA_PATH("best.bin")

static const uint8_t cav_r_a[] = {0x00,0x03,0xf8,0x0f,0x3c,0x10,0x3e,0x24,0x1e,0x20,0x0e,0x30,0x04,0x10,0xf8,0x0f,0x50,0x0a}; /* 14x9 */
static const uint8_t cav_r_b[] = {0x00,0x03,0xf8,0x0f,0x3c,0x10,0x3e,0x24,0x1e,0x20,0x0e,0x30,0x04,0x10,0xf8,0x0f,0xa0,0x14}; /* 14x9 */
static const uint8_t cav_l_a[] = {0x30,0x00,0xfc,0x07,0x02,0x0f,0x09,0x1f,0x01,0x1e,0x03,0x1c,0x02,0x08,0xfc,0x07,0x94,0x02}; /* 14x9 */
static const uint8_t cav_l_b[] = {0x30,0x00,0xfc,0x07,0x02,0x0f,0x09,0x1f,0x01,0x1e,0x03,0x1c,0x02,0x08,0xfc,0x07,0x4a,0x01}; /* 14x9 */
static const uint8_t spr_carrot[] = {0x11,0x0a,0x04,0x1f,0x1b,0x1f,0x0e,0x06,0x04}; /* 5x9 */
static const uint8_t spr_leaf[] = {0x1c,0x2a,0x49,0x55,0x2a,0x1c,0x08}; /* 7x7 */
static const uint8_t spr_cuke[] = {0x1c,0x22,0x55,0x49,0x55,0x22,0x1c}; /* 7x7 */
static const uint8_t spr_gold[] = {0x49,0x2a,0x1c,0x7f,0x1c,0x2a,0x49}; /* 7x7 */
static const uint8_t spr_rock[] = {0x1c,0x3e,0x7b,0x7d,0x7f,0x3e}; /* 7x6 */
static const uint8_t spr_heart[] = {0x0a,0x1f,0x1f,0x0e,0x04}; /* 5x5 */
static const uint8_t spr_heart0[] = {0x0a,0x15,0x11,0x0a,0x04}; /* 5x5 */

typedef enum { KCarrot, KLeaf, KCuke, KGold, KRock } Kind;
static const uint8_t* const SPR[] = {spr_carrot, spr_leaf, spr_cuke, spr_gold, spr_rock};
static const uint8_t SW[] = {5, 7, 7, 7, 7};
static const uint8_t SH[] = {9, 7, 7, 7, 6};

typedef enum { StTitle, StPlay, StPause, StOver } State;
typedef enum { EvTick, EvInput } EvType;
typedef struct {
    EvType type;
    InputEvent input;
} AppEvent;

typedef struct {
    float x, y, vx, vy;
    Kind k;
    bool alive, bounced;
} Item;

typedef struct {
    float x, y;
    int8_t t;
    bool poof;
    char s[4];
} Fx;

typedef struct {
    FuriMutex* mutex;
    State st;
    uint32_t tick;
    float px, ph, pvy, charge;
    int8_t dir;
    bool air, left, right, new_best;
    uint8_t step;
    Item items[MAX_ITEMS];
    Fx fx[MAX_FX];
    int score, lives, best, spawn, inv, shake, level, msg;
} Game;

/* ---------- sound ---------- */
static const NotificationSequence seq_catch = {&message_note_c6, &message_delay_10, &message_sound_off, NULL};
static const NotificationSequence seq_gold = {
    &message_note_c6, &message_delay_25, &message_note_e6, &message_delay_25,
    &message_note_g6, &message_delay_50, &message_sound_off, NULL};
static const NotificationSequence seq_jump = {&message_note_e5, &message_delay_10, &message_note_b5, &message_delay_25, &message_sound_off, NULL};
static const NotificationSequence seq_bounce = {&message_note_g6, &message_delay_10, &message_note_b6, &message_delay_10, &message_sound_off, NULL};
static const NotificationSequence seq_hit = {
    &message_vibro_on, &message_note_c4, &message_delay_100, &message_sound_off,
    &message_vibro_off, NULL};
static const NotificationSequence seq_over = {
    &message_note_g4, &message_delay_100, &message_note_e4, &message_delay_100,
    &message_note_c4, &message_delay_250, &message_sound_off, NULL};
static const NotificationSequence seq_start = {&message_note_e5, &message_delay_50, &message_note_b5, &message_delay_50, &message_sound_off, NULL};

static float rndf(float a, float b) {
    return a + (float)(rand() % 1000) / 1000.0f * (b - a);
}

/* ---------- highscore ---------- */
static int best_load(void) {
    int best = 0;
    Storage* s = furi_record_open(RECORD_STORAGE);
    File* f = storage_file_alloc(s);
    if(storage_file_open(f, BEST_PATH, FSAM_READ, FSOM_OPEN_EXISTING)) {
        if(storage_file_read(f, &best, sizeof(best)) != sizeof(best)) best = 0;
    }
    storage_file_close(f);
    storage_file_free(f);
    furi_record_close(RECORD_STORAGE);
    return best;
}

static void best_save(int best) {
    Storage* s = furi_record_open(RECORD_STORAGE);
    File* f = storage_file_alloc(s);
    if(storage_file_open(f, BEST_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
        storage_file_write(f, &best, sizeof(best));
    }
    storage_file_close(f);
    storage_file_free(f);
    furi_record_close(RECORD_STORAGE);
}

/* ---------- game ---------- */
static void game_reset(Game* g) {
    g->px = 57;
    g->ph = 0;
    g->pvy = 0;
    g->dir = 1;
    g->air = false;
    g->step = 0;
    g->charge = 1;
    g->score = 0;
    g->lives = 3;
    g->spawn = 30;
    g->inv = 0;
    g->shake = 0;
    g->level = 1;
    g->msg = 0;
    g->new_best = false;
    for(int i = 0; i < MAX_ITEMS; i++) g->items[i].alive = false;
    for(int i = 0; i < MAX_FX; i++) g->fx[i].t = 0;
}

static void fx_add(Game* g, float x, float y, const char* s, bool poof, int8_t t) {
    for(int i = 0; i < MAX_FX; i++) {
        if(g->fx[i].t <= 0) {
            g->fx[i].x = x;
            g->fx[i].y = y;
            g->fx[i].t = t;
            g->fx[i].poof = poof;
            snprintf(g->fx[i].s, sizeof(g->fx[i].s), "%s", s ? s : "");
            return;
        }
    }
}

static void item_add(Game* g) {
    for(int i = 0; i < MAX_ITEMS; i++) {
        Item* it = &g->items[i];
        if(it->alive) continue;
        float r = rndf(0, 1);
        float rock_p = 0.22f + g->level * 0.025f;
        if(rock_p > 0.5f) rock_p = 0.5f;
        if(r < 0.035f)
            it->k = KGold;
        else if(r < 0.035f + rock_p)
            it->k = KRock;
        else
            it->k = (Kind)(rand() % 3);
        it->x = rndf(2, SCREEN_W - 2 - SW[it->k]);
        it->y = -SH[it->k];
        it->vx = 0;
        it->vy = rndf(0.45f, 0.75f) + g->level * 0.07f;
        it->bounced = false;
        it->alive = true;
        return;
    }
}

static bool overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static void jump(Game* g, NotificationApp* n) {
    if(!g->air && g->charge >= 1.0f) {
        g->air = true;
        g->pvy = 3.2f;
        g->charge = 0;
        notification_message(n, &seq_jump);
    }
}

static void game_update(Game* g, NotificationApp* n) {
    g->tick++;
    if(g->shake > 0) g->shake--; /* in every state, or the game-over screen would keep shaking */
    if(g->st != StPlay) return;

    bool moving = false;
    if(g->left) {
        g->px -= 1.6f;
        g->dir = -1;
        moving = true;
    }
    if(g->right) {
        g->px += 1.6f;
        g->dir = 1;
        moving = true;
    }
    if(g->px < 0) g->px = 0;
    if(g->px > SCREEN_W - 14) g->px = SCREEN_W - 14;
    if(moving && g->tick % 5 == 0) g->step ^= 1;

    if(g->air) {
        g->ph += g->pvy;
        g->pvy -= 0.25f;
        if(g->ph <= 0) {
            g->ph = 0;
            g->air = false;
            g->pvy = 0;
        }
    }
    if(g->charge < 1.0f) {
        g->charge += 1.0f / 45.0f;
        if(g->charge > 1.0f) g->charge = 1.0f;
    }
    if(g->inv > 0) g->inv--;
    if(g->msg > 0) g->msg--;

    if(--g->spawn <= 0) {
        item_add(g);
        int base = 38 - (int)(g->level * 2.4f);
        if(base < 9) base = 9;
        g->spawn = base + rand() % 14;
    }

    float top = GROUND - 9 - (int)(g->ph + 0.5f);
    for(int i = 0; i < MAX_ITEMS; i++) {
        Item* it = &g->items[i];
        if(!it->alive) continue;
        it->x += it->vx;
        it->y += it->vy;
        if(it->bounced) it->vy += 0.18f;
        uint8_t w = SW[it->k], h = SH[it->k];

        if(!it->bounced && overlap(g->px + 1, top, 12, 8, it->x, it->y, w, h)) {
            if(it->k == KRock) {
                if(g->air) {
                    it->bounced = true;
                    it->vy = -2.2f;
                    it->vx = (it->x + 3 < g->px + 7) ? -1.4f : 1.4f;
                    g->score += 2;
                    fx_add(g, it->x, it->y - 4, "+2", false, 24);
                    notification_message(n, &seq_bounce);
                } else if(g->inv == 0) {
                    it->alive = false;
                    g->lives--;
                    g->inv = 50;
                    g->shake = 8;
                    if(g->lives <= 0) {
                        g->st = StOver;
                        g->tick = 0;
                        if(g->score > g->best) {
                            g->best = g->score;
                            g->new_best = true;
                            best_save(g->best);
                        }
                        notification_message(n, &seq_over);
                    } else {
                        notification_message(n, &seq_hit);
                    }
                }
            } else {
                it->alive = false;
                int v = (it->k == KGold) ? 5 : 1;
                g->score += v;
                fx_add(g, it->x, it->y - 4, v == 5 ? "+5" : "+1", false, 24);
                if(it->k == KGold) {
                    if(g->lives < 5) g->lives++;
                    notification_message(n, &seq_gold);
                } else {
                    notification_message(n, &seq_catch);
                }
                int nl = 1 + g->score / 12;
                if(nl > g->level) {
                    g->level = nl;
                    g->msg = 45;
                }
            }
            continue;
        }
        if(!it->bounced && it->y + h >= GROUND) {
            it->alive = false;
            if(it->k == KRock && g->shake < 2) g->shake = 2;
            fx_add(g, it->x + w / 2, GROUND - 1, NULL, true, 8);
        }
        if(it->y > SCREEN_H + 10 || it->x < -10 || it->x > SCREEN_W + 10) it->alive = false;
    }
    for(int i = 0; i < MAX_FX; i++) {
        if(g->fx[i].t > 0) {
            g->fx[i].t--;
            if(!g->fx[i].poof) g->fx[i].y -= 0.5f;
        }
    }
}

/* ---------- drawing ---------- */
static void draw_cavia(Canvas* c, int x, int y, int dir, int step, bool air) {
    const uint8_t* s = dir > 0 ? (step ? cav_r_b : cav_r_a) : (step ? cav_l_b : cav_l_a);
    canvas_draw_xbm(c, x, y, 14, air ? 8 : 9, s);
    if(air) {
        canvas_draw_dot(c, x + 3, y + 9);
        canvas_draw_dot(c, x + 10, y + 9);
    }
}

static void draw_ground(Canvas* c, int ox, int oy) {
    /* the ground line spans the screen, so the shake only moves it up and down */
    canvas_draw_box(c, 0, GROUND + oy, SCREEN_W, 1);
    for(int x = 0; x < SCREEN_W; x += 6) {
        canvas_draw_dot(c, x + ox, GROUND + 1 + oy);
        canvas_draw_dot(c, x + 2 + ox, GROUND + 2 + oy);
    }
}

static void draw_cb(Canvas* c, void* ctx) {
    Game* g = ctx;
    if(furi_mutex_acquire(g->mutex, 25) != FuriStatusOk) return;
    char buf[48];
    canvas_clear(c);
    canvas_set_color(c, ColorBlack);
    canvas_set_bitmap_mode(c, true); /* sprites only draw their own pixels */

    if(g->st == StTitle) {
        canvas_set_font(c, FontPrimary);
        canvas_draw_str_aligned(c, 64, 4, AlignCenter, AlignTop, "CAVIA CATCH");
        int cy = (int)(g->tick * 0.5f) % 80 - 10;
        canvas_draw_xbm(c, 30, cy, 5, 9, spr_carrot);
        int ly = (int)(g->tick * 0.4f + 40) % 80 - 10;
        canvas_draw_xbm(c, 92, ly, 7, 7, spr_leaf);
        int wx = (int)(g->tick * 0.8f) % (SCREEN_W + 28) - 14;
        draw_cavia(c, wx, GROUND - 9, 1, (g->tick >> 2) & 1, false);
        draw_ground(c, 0, 0);
        canvas_set_font(c, FontSecondary);
        if(((g->tick >> 4) & 1) == 0) canvas_draw_str_aligned(c, 64, 22, AlignCenter, AlignTop, "Press OK");
        snprintf(buf, sizeof(buf), "Best %d", g->best);
        canvas_draw_str_aligned(c, 64, 33, AlignCenter, AlignTop, buf);
        canvas_set_bitmap_mode(c, false);
        furi_mutex_release(g->mutex);
        return;
    }

    int ox = 0, oy = 0;
    if(g->shake > 0) {
        ox = rand() % 3 - 1;
        oy = rand() % 3 - 1;
    }
    draw_ground(c, ox, oy);
    for(int i = 0; i < MAX_ITEMS; i++) {
        Item* it = &g->items[i];
        if(it->alive) canvas_draw_xbm(c, (int)it->x + ox, (int)it->y + oy, SW[it->k], SH[it->k], SPR[it->k]);
    }
    canvas_set_font(c, FontSecondary);
    for(int i = 0; i < MAX_FX; i++) {
        Fx* f = &g->fx[i];
        if(f->t <= 0) continue;
        if(f->poof) {
            int r = 8 - f->t;
            canvas_draw_dot(c, f->x - r + ox, f->y + oy);
            canvas_draw_dot(c, f->x + r + ox, f->y + oy);
            canvas_draw_dot(c, f->x - r + 1 + ox, f->y - 1 + oy);
            canvas_draw_dot(c, f->x + r - 1 + ox, f->y - 1 + oy);
        } else {
            canvas_draw_str(c, (int)f->x + ox, (int)f->y + 7 + oy, f->s);
        }
    }
    int top = GROUND - 9 - (int)(g->ph + 0.5f);
    if(!(g->inv > 0 && ((g->inv >> 2) & 1))) draw_cavia(c, (int)g->px + ox, top + oy, g->dir, g->step, g->air);

    /* HUD */
    int n = g->lives > 3 ? g->lives : 3;
    for(int i = 0; i < n; i++) canvas_draw_xbm(c, 1 + i * 7, 1, 5, 5, i < g->lives ? spr_heart : spr_heart0);
    snprintf(buf, sizeof(buf), "%d", g->score);
    canvas_draw_str_aligned(c, 127, 0, AlignRight, AlignTop, buf);
    canvas_draw_frame(c, 1, 59, 32, 5);
    canvas_draw_box(c, 2, 60, (int)(g->charge * 30), 3);
    if(g->charge >= 1.0f && ((g->tick >> 3) & 1)) canvas_draw_str(c, 36, 64, "POP!");
    snprintf(buf, sizeof(buf), "Lv%d", g->level);
    canvas_draw_str_aligned(c, 127, 64, AlignRight, AlignBottom, buf);
    if(g->msg > 0 && ((g->msg >> 2) & 1)) canvas_draw_str_aligned(c, 64, 14, AlignCenter, AlignTop, "Faster!");

    if(g->st == StPause) {
        canvas_set_color(c, ColorWhite);
        canvas_draw_box(c, 28, 18, 72, 24);
        canvas_set_color(c, ColorBlack);
        canvas_draw_frame(c, 28, 18, 72, 24);
        canvas_set_font(c, FontPrimary);
        canvas_draw_str_aligned(c, 64, 21, AlignCenter, AlignTop, "PAUSE");
        canvas_set_font(c, FontSecondary);
        canvas_draw_str_aligned(c, 64, 32, AlignCenter, AlignTop, "OK = resume");
    } else if(g->st == StOver) {
        canvas_set_color(c, ColorWhite);
        canvas_draw_box(c, 16, 6, 96, 48);
        canvas_set_color(c, ColorBlack);
        canvas_draw_frame(c, 16, 6, 96, 48);
        canvas_draw_frame(c, 18, 8, 92, 44);
        canvas_set_font(c, FontPrimary);
        canvas_draw_str_aligned(c, 64, 11, AlignCenter, AlignTop, "GAME OVER");
        canvas_set_font(c, FontSecondary);
        snprintf(buf, sizeof(buf), "Score %d  Best %d", g->score, g->best);
        canvas_draw_str_aligned(c, 64, 25, AlignCenter, AlignTop, buf);
        if(g->new_best && ((g->tick >> 3) & 1))
            canvas_draw_str_aligned(c, 64, 34, AlignCenter, AlignTop, "New record!");
        canvas_draw_str_aligned(c, 64, 43, AlignCenter, AlignTop, "OK = again");
    }
    canvas_set_bitmap_mode(c, false);
    furi_mutex_release(g->mutex);
}

/* ---------- callbacks ---------- */
static void input_cb(InputEvent* e, void* ctx) {
    FuriMessageQueue* q = ctx;
    AppEvent ev = {.type = EvInput, .input = *e};
    furi_message_queue_put(q, &ev, 0);
}

static void timer_cb(void* ctx) {
    FuriMessageQueue* q = ctx;
    AppEvent ev = {.type = EvTick};
    furi_message_queue_put(q, &ev, 0);
}

/* ---------- main ---------- */
int32_t cavia_catch_app(void* p) {
    UNUSED(p);
    srand(furi_get_tick());

    Game* g = malloc(sizeof(Game));
    memset(g, 0, sizeof(Game));
    g->mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    game_reset(g);
    g->st = StTitle;
    g->best = best_load();

    FuriMessageQueue* q = furi_message_queue_alloc(8, sizeof(AppEvent));
    ViewPort* vp = view_port_alloc();
    view_port_draw_callback_set(vp, draw_cb, g);
    view_port_input_callback_set(vp, input_cb, q);
    Gui* gui = furi_record_open(RECORD_GUI);
    gui_add_view_port(gui, vp, GuiLayerFullscreen);
    NotificationApp* notif = furi_record_open(RECORD_NOTIFICATION);
    notification_message(notif, &sequence_display_backlight_enforce_on);

    FuriTimer* timer = furi_timer_alloc(timer_cb, FuriTimerTypePeriodic, q);
    furi_timer_start(timer, furi_kernel_get_tick_frequency() / 30);

    bool running = true;
    AppEvent ev;
    while(running) {
        if(furi_message_queue_get(q, &ev, FuriWaitForever) != FuriStatusOk) continue;
        furi_mutex_acquire(g->mutex, FuriWaitForever);
        if(ev.type == EvTick) {
            game_update(g, notif);
        } else {
            InputEvent* e = &ev.input;
            if(e->key == InputKeyLeft && (e->type == InputTypePress || e->type == InputTypeRelease))
                g->left = (e->type == InputTypePress);
            if(e->key == InputKeyRight && (e->type == InputTypePress || e->type == InputTypeRelease))
                g->right = (e->type == InputTypePress);

            if(e->key == InputKeyBack && e->type == InputTypeLong) {
                running = false;
            } else if(e->type == InputTypePress) {
                switch(g->st) {
                case StTitle:
                    if(e->key == InputKeyOk) {
                        game_reset(g);
                        g->st = StPlay;
                        notification_message(notif, &seq_start);
                    }
                    break;
                case StPlay:
                    if(e->key == InputKeyOk || e->key == InputKeyUp) jump(g, notif);
                    break;
                case StPause:
                    if(e->key == InputKeyOk) g->st = StPlay;
                    break;
                case StOver:
                    if(e->key == InputKeyOk && g->tick > 20) {
                        game_reset(g);
                        g->st = StPlay;
                        notification_message(notif, &seq_start);
                    }
                    break;
                }
            } else if(e->type == InputTypeShort && e->key == InputKeyBack) {
                if(g->st == StTitle)
                    running = false;
                else if(g->st == StPlay)
                    g->st = StPause;
                else if(g->st == StPause)
                    g->st = StPlay;
                else if(g->st == StOver)
                    g->st = StTitle;
            }
        }
        furi_mutex_release(g->mutex);
        view_port_update(vp);
    }

    furi_timer_stop(timer);
    furi_timer_free(timer);
    notification_message(notif, &sequence_display_backlight_enforce_auto);
    furi_record_close(RECORD_NOTIFICATION);
    gui_remove_view_port(gui, vp);
    view_port_free(vp);
    furi_record_close(RECORD_GUI);
    furi_message_queue_free(q);
    furi_mutex_free(g->mutex);
    free(g);
    return 0;
}
