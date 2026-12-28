#include "sprites.h"

#define REG_DISPCNT  (*(volatile unsigned short*)0x04000000)
#define REG_VCOUNT   (*(volatile unsigned short*)0x04000006)
#define REG_KEYINPUT (*(volatile unsigned short*)0x04000130)

#define MODE3       0x0003
#define BG2_ENABLE  0x0400
#define VRAM        ((volatile unsigned short*)0x06000000)

#define SCREEN_W 240
#define SCREEN_H 160

#define KEY_A     (1 << 0)
#define KEY_B     (1 << 1)
#define KEY_RIGHT (1 << 4)
#define KEY_LEFT  (1 << 5)
#define KEY_UP    (1 << 6)
#define KEY_DOWN  (1 << 7)

#define C_T SPR_TRANSPARENT
#define C_R RGB15(28, 3, 4)
#define C_D RGB15(6, 2, 2)

static const unsigned short HEART_FULL[25] = {
    C_T, C_R, C_T, C_R, C_T,
    C_R, C_R, C_R, C_R, C_R,
    C_R, C_R, C_R, C_R, C_R,
    C_T, C_R, C_R, C_R, C_T,
    C_T, C_T, C_R, C_T, C_T
};

static const unsigned short HEART_HALF[25] = {
    C_T, C_R, C_T, C_T, C_T,
    C_R, C_R, C_T, C_T, C_T,
    C_R, C_R, C_T, C_T, C_T,
    C_T, C_R, C_T, C_T, C_T,
    C_T, C_T, C_T, C_T, C_T
};

static const unsigned short HEART_EMPTY[25] = {
    C_T, C_D, C_T, C_D, C_T,
    C_D, C_T, C_D, C_T, C_D,
    C_D, C_T, C_T, C_T, C_D,
    C_T, C_D, C_T, C_D, C_T,
    C_T, C_T, C_D, C_T, C_T
};

static void vsync(void) {
    while (REG_VCOUNT >= 160);
    while (REG_VCOUNT < 160);
}

static void fill_screen(unsigned short color) {
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++) {
        VRAM[i] = color;
    }
}

static void fill_rect(int x, int y, int w, int h, unsigned short color) {
    for (int py = 0; py < h; py++) {
        int sy = y + py;
        if (sy < 0 || sy >= SCREEN_H) continue;
        for (int px = 0; px < w; px++) {
            int sx = x + px;
            if (sx < 0 || sx >= SCREEN_W) continue;
            VRAM[sy * SCREEN_W + sx] = color;
        }
    }
}

static void draw_sprite(int x, int y, int w, int h, const unsigned short *spr, int flip_x) {
    for (int py = 0; py < h; py++) {
        int sy = y + py;
        if (sy < 0 || sy >= SCREEN_H) continue;
        for (int px = 0; px < w; px++) {
            int sx = x + px;
            if (sx < 0 || sx >= SCREEN_W) continue;
            int src_x = flip_x ? (w - 1 - px) : px;
            unsigned short color = spr[py * w + src_x];
            if (color != SPR_TRANSPARENT) {
                VRAM[sy * SCREEN_W + sx] = color;
            }
        }
    }
}

static void draw_hearts(int center_x, int head_y, int hp) {
    for (int i = 0; i < 3; i++) {
        int hx = center_x + (i * 6) - 8;
        int hy = head_y - 8;
        if (hp >= (i + 1) * 2) {
            draw_sprite(hx, hy, 5, 5, HEART_FULL, 0);
        } else if (hp == (i * 2) + 1) {
            draw_sprite(hx, hy, 5, 5, HEART_HALF, 0);
        } else {
            draw_sprite(hx, hy, 5, 5, HEART_EMPTY, 0);
        }
    }
}

static int rects_overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return (ax < bx + bw) && (ax + aw > bx) && (ay < by + bh) && (ay + ah > by);
}
#ifndef KEY_START
#define KEY_START      (1 << 3)
#endif
#ifndef KEY_R
#define KEY_R          (1 << 8)
#endif
#ifndef KEY_L
#define KEY_L          (1 << 9)
#endif

#define MENU_BG        RGB15(6, 5, 4)
#define MENU_PANEL     RGB15(9, 7, 6)
#define MENU_CREAM     RGB15(28, 25, 21)
#define MENU_ORANGE    RGB15(28, 13, 3)
#define MENU_BORDER    RGB15(17, 15, 13)
#define MENU_BTN       RGB15(16, 13, 11)
#define MENU_BTN_SEL   RGB15(25, 20, 14)
#define MENU_RED       RGB15(24, 6, 4)
#define MENU_BLU       RGB15(6, 12, 22)

typedef enum {
    MENU_STATE_TITLE,
    MENU_STATE_OPTIONS,
    MENU_STATE_CLASS_SELECT,
    MENU_STATE_DONE
} MenuState;

typedef struct {
    int music_on;
    int show_fps;
    int lang; /* 0 = ESP, 1 = ENG */
} MenuOptions;

static int g_selected_class = 1; /* 0 = Soldier, 1 = Pyro */
static int g_selected_team  = 0; /* 0 = RED, 1 = BLU */
static MenuOptions g_opt_saved = { 1, 0, 0 };

static unsigned short menu_prev_keys = 0xFFFF;

static int menu_key_hit(unsigned short mask) {
    unsigned short now = ~REG_KEYINPUT;
    return (now & mask) && !(menu_prev_keys & mask);
}

static void menu_wait_vblank(void) {
    while (REG_VCOUNT >= 160) {}
    while (REG_VCOUNT < 160) {}
}

static void menu_fill_rect(int x, int y, int w, int h, unsigned short color) {
    for (int py = y; py < y + h; py++) {
        if (py < 0 || py >= SCREEN_H) continue;
        for (int px = x; px < x + w; px++) {
            if (px < 0 || px >= SCREEN_W) continue;
            VRAM[py * SCREEN_W + px] = color;
        }
    }
}

static void menu_border(int x, int y, int w, int h, unsigned short color) {
    menu_fill_rect(x, y, w, 1, color);
    menu_fill_rect(x, y + h - 1, w, 1, color);
    menu_fill_rect(x, y, 1, h, color);
    menu_fill_rect(x + w - 1, y, 1, h, color);
}

static void menu_draw_title(int cursor) {
    menu_fill_rect(0, 0, SCREEN_W, SCREEN_H, MENU_BG);
    menu_fill_rect(14, 16, 118, 16, MENU_ORANGE);

    menu_fill_rect(14, 48, 98, 60, MENU_PANEL);
    menu_border(14, 48, 98, 60, MENU_CREAM);
    menu_fill_rect(18, 64, 90, 40, MENU_CREAM);

    for (int i = 0; i < 3; i++) {
        int y = 69 + (i * 12);
        menu_fill_rect(24, y, 8, 6, (i == cursor) ? MENU_ORANGE : MENU_PANEL);
        menu_fill_rect(36, y + 1, 58, 4, MENU_BORDER);
    }

    menu_fill_rect(168, 44, 44, 116, MENU_BORDER);
}

static void menu_draw_options(int cursor, MenuOptions opt) {
    menu_fill_rect(0, 0, SCREEN_W, SCREEN_H, MENU_BG);
    menu_fill_rect(72, 10, 96, 10, MENU_ORANGE);

    menu_fill_rect(10, 26, 220, 100, MENU_PANEL);
    menu_border(10, 26, 220, 100, MENU_BORDER);

    menu_fill_rect(20, 42, 8, 8, cursor == 0 ? MENU_ORANGE : MENU_BORDER);
    menu_fill_rect(170, 42, 42, 8, opt.music_on ? MENU_CREAM : MENU_BTN);

    menu_fill_rect(20, 66, 8, 8, cursor == 1 ? MENU_ORANGE : MENU_BORDER);
    menu_fill_rect(170, 66, 42, 8, opt.show_fps ? MENU_CREAM : MENU_BTN);

    menu_fill_rect(20, 90, 8, 8, cursor == 2 ? MENU_ORANGE : MENU_BORDER);
    menu_fill_rect(170, 90, 42, 8, opt.lang ? MENU_BLU : MENU_RED);

    menu_fill_rect(54, 134, 60, 18, cursor == 3 ? MENU_BTN_SEL : MENU_BTN);
    menu_fill_rect(126, 134, 60, 18, cursor == 4 ? MENU_BTN_SEL : MENU_BTN);
}

static void menu_draw_class_select(int cls_cur, int team_cur, int focus) {
    menu_fill_rect(0, 0, SCREEN_W, SCREEN_H, MENU_BG);

    menu_fill_rect(26, 4, 188, 24, MENU_PANEL);
    menu_border(88, 6, 26, 20, cls_cur == 0 ? MENU_ORANGE : MENU_BORDER);
    menu_border(126, 6, 26, 20, cls_cur == 1 ? MENU_ORANGE : MENU_BORDER);

    menu_fill_rect(18, 56, 10, 10, MENU_RED);
    menu_fill_rect(34, 56, 10, 10, MENU_BLU);
    menu_border(team_cur == 0 ? 17 : 33, 55, 12, 12, MENU_CREAM);

    menu_fill_rect(102, 42, 36, 84, cls_cur == 0 ? MENU_RED : MENU_ORANGE);

    menu_fill_rect(158, 48, 68, 72, MENU_PANEL);
    menu_border(158, 48, 68, 72, MENU_BORDER);

    menu_fill_rect(8, 138, 52, 16, focus == 1 ? MENU_BTN_SEL : MENU_BTN);
    menu_fill_rect(180, 138, 52, 16, focus == 2 ? MENU_BTN_SEL : MENU_BTN);
}

static void run_menus_before_game(void) {
    MenuState state = MENU_STATE_TITLE;
    MenuOptions opt_temp = g_opt_saved;

    int title_cursor = 0;
    int opt_cursor = 0;
    int class_cursor = g_selected_class;
    int team_cursor = g_selected_team;
    int focus = 0;

    menu_prev_keys = ~REG_KEYINPUT;

    while (state != MENU_STATE_DONE) {
        menu_wait_vblank();

        if (state == MENU_STATE_TITLE) {
            if (menu_key_hit(KEY_DOWN)) title_cursor = (title_cursor + 1) % 3;
            if (menu_key_hit(KEY_UP))   title_cursor = (title_cursor + 2) % 3;

            if (menu_key_hit(KEY_A) || menu_key_hit(KEY_START)) {
                if (title_cursor == 0) state = MENU_STATE_DONE;
                else if (title_cursor == 1) { opt_temp = g_opt_saved; opt_cursor = 0; state = MENU_STATE_OPTIONS; }
                else { focus = 0; state = MENU_STATE_CLASS_SELECT; }
            }
            menu_draw_title(title_cursor);
        } else if (state == MENU_STATE_OPTIONS) {
            if (menu_key_hit(KEY_DOWN)) opt_cursor = (opt_cursor + 1) % 5;
            if (menu_key_hit(KEY_UP))   opt_cursor = (opt_cursor + 4) % 5;

            if (menu_key_hit(KEY_LEFT) || menu_key_hit(KEY_RIGHT)) {
                if (opt_cursor == 0) opt_temp.music_on = !opt_temp.music_on;
                else if (opt_cursor == 1) opt_temp.show_fps = !opt_temp.show_fps;
                else if (opt_cursor == 2) opt_temp.lang = !opt_temp.lang;
                else if (opt_cursor == 3) opt_cursor = 4;
                else if (opt_cursor == 4) opt_cursor = 3;
            }

            if (menu_key_hit(KEY_A)) {
                if (opt_cursor == 0) opt_temp.music_on = !opt_temp.music_on;
                else if (opt_cursor == 1) opt_temp.show_fps = !opt_temp.show_fps;
                else if (opt_cursor == 2) opt_temp.lang = !opt_temp.lang;
                else if (opt_cursor == 3) state = MENU_STATE_TITLE;
                else if (opt_cursor == 4) { g_opt_saved = opt_temp; state = MENU_STATE_TITLE; }
            }
            if (menu_key_hit(KEY_B)) state = MENU_STATE_TITLE;
            menu_draw_options(opt_cursor, opt_temp);
        } else if (state == MENU_STATE_CLASS_SELECT) {
            if (focus == 0) {
                if (menu_key_hit(KEY_LEFT) || menu_key_hit(KEY_RIGHT)) class_cursor = !class_cursor;
                if (menu_key_hit(KEY_L)) team_cursor = 0;
                if (menu_key_hit(KEY_R)) team_cursor = 1;
                if (menu_key_hit(KEY_DOWN)) focus = 2;
            } else {
                if (menu_key_hit(KEY_LEFT) || menu_key_hit(KEY_RIGHT)) focus = (focus == 1) ? 2 : 1;
                if (menu_key_hit(KEY_UP)) focus = 0;
            }

            if (menu_key_hit(KEY_A)) {
                if (focus == 1) state = MENU_STATE_TITLE;
                else {
                    g_selected_class = class_cursor;
                    g_selected_team = team_cursor;
                    state = MENU_STATE_DONE;
                }
            }
            if (menu_key_hit(KEY_B)) state = MENU_STATE_TITLE;
            menu_draw_class_select(class_cursor, team_cursor, focus);
        }

        menu_prev_keys = ~REG_KEYINPUT;
    }
}

int main(void) {
    REG_DISPCNT = MODE3 | BG2_ENABLE;

    const unsigned short bg_color = RGB15(10, 12, 16);
    fill_screen(bg_color);
run_menus_before_game();
fill_screen(bg_color);

    // Pyro (Jugador): 6 hp = 3 corazones (cada hit quita medio corazón)
    int px = 40, py = 74;
    int facing = 1;
    int p_hp = 6;
    int cooldown = 0;

    int bullet_active = 0;
    int bx = 0, by = 0, bvx = 0;

    // Soldier (CPU): 6 hp = 3 corazones
    int cx = 185, cy = 74;
    int c_facing = -1;
    int c_hp = 6;
    int c_cooldown = 45;
    int ai_timer = 0;
    int c_vx = -1, c_vy = 1;

    int cb_active = 0;
    int cbx = 0, cby = 0, cbvx = 0;

    int wx = (facing == 1) ? (px + PLAYER_W - 1) : (px - WEAPON_W + 1);
    int wy = py + 4;
    int p_weapon_flip = (facing == 1) ? 1 : 0;

    int cwx = (c_facing == 1) ? (cx + SOLDIER_W - 1) : (cx - ROCKET_W + 1);
    int cwy = cy + 3;
    int c_weapon_flip = (c_facing == -1) ? 1 : 0;

    int prev_px = px, prev_py = py;
    int prev_wx = wx, prev_wy = wy;
    int prev_bx = 0, prev_by = 0, prev_bullet_active = 0;

    int prev_cx = cx, prev_cy = cy;
    int prev_cwx = cwx, prev_cwy = cwy;
    int prev_cbx = 0, prev_cby = 0, prev_cb_active = 0;

    while (1) {
        vsync();

        // 1. Borrar zonas anteriores (cuerpo, corazones, armas y proyectiles)
        fill_rect(prev_px - 12, prev_py - 11, PLAYER_W + 24, PLAYER_H + 14, bg_color);
        fill_rect(prev_wx - 2, prev_wy - 2, WEAPON_W + 4, WEAPON_H + 4, bg_color);
        if (prev_bullet_active) {
            fill_rect(prev_bx - 2, prev_by - 2, PROJ_W + 4, PROJ_H + 4, bg_color);
        }

        fill_rect(prev_cx - 12, prev_cy - 11, SOLDIER_W + 24, SOLDIER_H + 14, bg_color);
        fill_rect(prev_cwx - 2, prev_cwy - 2, ROCKET_W + 4, ROCKET_H + 4, bg_color);
        if (prev_cb_active) {
            fill_rect(prev_cbx - 2, prev_cby - 2, ROCKET_PROJ_W + 4, ROCKET_PROJ_H + 4, bg_color);
        }

        // 2. Movimiento libre de Pyro
        unsigned short keys = ~REG_KEYINPUT;
        if (keys & KEY_LEFT)  { px -= 2; facing = -1; }
        if (keys & KEY_RIGHT) { px += 2; facing = 1;  }
        if (keys & KEY_UP)    { py -= 2; }
        if (keys & KEY_DOWN)  { py += 2; }

        if (px < 10) px = 10;
        if (px > SCREEN_W - PLAYER_W - 10) px = SCREEN_W - PLAYER_W - 10;
        if (py < 18) py = 18;
        if (py > SCREEN_H - PLAYER_H - 4) py = SCREEN_H - PLAYER_H - 4;

        if (cooldown > 0) cooldown--;
        if (((keys & KEY_A) || (keys & KEY_B)) && cooldown == 0 && !bullet_active) {
            bullet_active = 1;
            by = py + 4;
            bx = (facing == 1) ? (px + PLAYER_W + 2) : (px - PROJ_W - 2);
            bvx = facing * 5;
            cooldown = 14;
        }

        // 3. Movimiento libre de Soldier (CPU) en X e Y
        ai_timer++;
        if (ai_timer % 35 == 0) {
            int dx = px - cx;
            int dy = py - cy;

            if (dx > 65) c_vx = 1;
            else if (dx < -65) c_vx = -1;
            else c_vx = ((ai_timer / 35) % 2 == 0) ? 1 : -1;

            if (dy > 10) c_vy = 1;
            else if (dy < -10) c_vy = -1;
            else c_vy = ((ai_timer / 70) % 2 == 0) ? -1 : 1;
        }

        cx += c_vx;
        cy += c_vy;

        if (cx < 10) { cx = 10; c_vx = 1; }
        if (cx > SCREEN_W - SOLDIER_W - 10) { cx = SCREEN_W - SOLDIER_W - 10; c_vx = -1; }
        if (cy < 18) { cy = 18; c_vy = 1; }
        if (cy > SCREEN_H - SOLDIER_H - 4) { cy = SCREEN_H - SOLDIER_H - 4; c_vy = -1; }

        c_facing = (px < cx) ? -1 : 1;

        if (c_cooldown > 0) c_cooldown--;
        if (c_cooldown == 0 && !cb_active) {
            cb_active = 1;
            cby = cy + 4;
            cbx = (c_facing == 1) ? (cx + SOLDIER_W + 2) : (cx - ROCKET_PROJ_W - 2);
            cbvx = c_facing * 3;
            c_cooldown = 55;
        }

        // 4. Colisiones (cada golpe quita 1 de 6 = medio corazón)
        if (bullet_active) {
            bx += bvx;
            if (bx < -PROJ_W || bx > SCREEN_W) {
                bullet_active = 0;
            } else if (rects_overlap(bx, by, PROJ_W, PROJ_H, cx, cy, SOLDIER_W, SOLDIER_H)) {
                bullet_active = 0;
                if (c_hp > 0) c_hp--;
            }
        }

        if (cb_active) {
            cbx += cbvx;
            if (cbx < -ROCKET_PROJ_W || cbx > SCREEN_W) {
                cb_active = 0;
            } else if (rects_overlap(cbx, cby, ROCKET_PROJ_W, ROCKET_PROJ_H, px, py, PLAYER_W, PLAYER_H)) {
                cb_active = 0;
                if (p_hp > 0) p_hp--;
            }
        }

        // 5. Reinicio al morir
        if (p_hp == 0 || c_hp == 0) {
            p_hp = 6;
            c_hp = 6;
            px = 40; py = 74; facing = 1;
            cx = 185; cy = 74; c_facing = -1;
            bullet_active = 0;
            cb_active = 0;
            c_cooldown = 45;
        }

        p_weapon_flip = (facing == 1) ? 1 : 0;
        wx = (facing == 1) ? (px + PLAYER_W - 1) : (px - WEAPON_W + 1);
        wy = py + 4;

        c_weapon_flip = (c_facing == -1) ? 1 : 0;
        cwx = (c_facing == 1) ? (cx + SOLDIER_W - 1) : (cx - ROCKET_W + 1);
        cwy = cy + 3;

        // 6. Dibujar todo
        draw_sprite(wx, wy, WEAPON_W, WEAPON_H, WEAPON_SPR, p_weapon_flip);
        draw_sprite(px, py, PLAYER_W, PLAYER_H, PLAYER_SPR, facing == 1);
        if (bullet_active) {
            draw_sprite(bx, by, PROJ_W, PROJ_H, PROJ_SPR, bvx > 0);
        }

        draw_sprite(cwx, cwy, ROCKET_W, ROCKET_H, ROCKET_LAUNCHER_SPR, c_weapon_flip);
        draw_sprite(cx, cy, SOLDIER_W, SOLDIER_H, SOLDIER_SPR, c_facing == 1);
        if (cb_active) {
            draw_sprite(cbx, cby, ROCKET_PROJ_W, ROCKET_PROJ_H, ROCKET_PROJ_SPR, cbvx > 0);
        }

        draw_hearts(px + (PLAYER_W / 2), py, p_hp);
        draw_hearts(cx + (SOLDIER_W / 2), cy, c_hp);

        prev_px = px; prev_py = py;
        prev_wx = wx; prev_wy = wy;
        prev_bx = bx; prev_by = by; prev_bullet_active = bullet_active;

        prev_cx = cx; prev_cy = cy;
        prev_cwx = cwx; prev_cwy = cwy;
        prev_cbx = cbx; prev_cby = cby; prev_cb_active = cb_active;
    }
}
