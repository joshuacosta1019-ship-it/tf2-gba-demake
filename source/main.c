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

static int rects_overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return (ax < bx + bw) && (ax + aw > bx) && (ay < by + bh) && (ay + ah > by);
}

static void draw_hud(int pyro_hp, int cpu_hp, unsigned short bg_color) {
    fill_rect(8, 6, 84, 8, RGB15(4, 4, 6));
    fill_rect(148, 6, 84, 8, RGB15(4, 4, 6));

    int pw = (pyro_hp > 0) ? (pyro_hp * 80) / 100 : 0;
    fill_rect(10, 8, 80, 4, bg_color);
    if (pw > 0) fill_rect(10, 8, pw, 4, RGB15(6, 28, 10));

    int cw = (cpu_hp > 0) ? (cpu_hp * 80) / 100 : 0;
    fill_rect(150, 8, 80, 4, bg_color);
    if (cw > 0) fill_rect(150 + (80 - cw), 8, cw, 4, RGB15(30, 8, 8));
}

int main(void) {
    REG_DISPCNT = MODE3 | BG2_ENABLE;

    unsigned short bg_color = RGB15(10, 12, 16);
    fill_screen(bg_color);

    int px = 36, py = 74;
    int p_facing = 1;
    int p_hp = 100;
    int p_cd = 0;

    int pb_active = 0;
    int pbx = 0, pby = 0, pbvx = 0;

    int cx = 192, cy = 74;
    int c_facing = -1;
    int c_hp = 100;
    int c_cd = 45;
    int ai_tick = 0;

    int cb_active = 0;
    int cbx = 0, cby = 0, cbvx = 0;

    int prev_px = px, prev_py = py;
    int prev_pwx = px + PLAYER_W - 2, prev_pwy = py + 6;
    int prev_pbx = 0, prev_pby = 0, prev_pb_active = 0;

    int prev_cx = cx, prev_cy = cy;
    int prev_cwx = cx - ROCKET_W + 2, prev_cwy = cy + 3;
    int prev_cbx = 0, prev_cby = 0, prev_cb_active = 0;

    draw_hud(p_hp, c_hp, bg_color);

    while (1) {
        vsync();

        fill_rect(prev_px - 1, prev_py - 1, PLAYER_W + 2, PLAYER_H + 2, bg_color);
        fill_rect(prev_pwx - 1, prev_pwy - 1, WEAPON_W + 2, WEAPON_H + 2, bg_color);
        if (prev_pb_active) {
            fill_rect(prev_pbx - 1, prev_pby - 1, PROJ_W + 2, PROJ_H + 2, bg_color);
        }

        fill_rect(prev_cx - 1, prev_cy - 1, SOLDIER_W + 2, SOLDIER_H + 2, bg_color);
        fill_rect(prev_cwx - 1, prev_cwy - 1, ROCKET_W + 2, ROCKET_H + 2, bg_color);
        if (prev_cb_active) {
            fill_rect(prev_cbx - 1, prev_cby - 1, ROCKET_PROJ_W + 2, ROCKET_PROJ_H + 2, bg_color);
        }

        unsigned short keys = ~REG_KEYINPUT;
        if (keys & KEY_LEFT)  { px -= 2; p_facing = -1; }
        if (keys & KEY_RIGHT) { px += 2; p_facing = 1;  }
        if (keys & KEY_UP)    { py -= 2; }
        if (keys & KEY_DOWN)  { py += 2; }

        if (px < 4) px = 4;
        if (px > SCREEN_W / 2 - PLAYER_W) px = SCREEN_W / 2 - PLAYER_W;
        if (py < 20) py = 20;
        if (py > SCREEN_H - PLAYER_H - 4) py = SCREEN_H - PLAYER_H - 4;

        if (p_cd > 0) p_cd--;
        if (((keys & KEY_A) || (keys & KEY_B)) && p_cd == 0 && !pb_active) {
            pb_active = 1;
            pby = py + 6;
            pbx = (p_facing == 1) ? (px + PLAYER_W + 2) : (px - PROJ_W - 2);
            pbvx = p_facing * 5;
            p_cd = 12;
        }

        ai_tick++;
        c_facing = (px < cx) ? -1 : 1;

        int target_y = py;
        if ((ai_tick / 40) % 2 == 1) {
            target_y = (py < 80) ? 115 : 42;
        }
        if (cy < target_y - 1) cy += 1;
        else if (cy > target_y + 1) cy -= 1;

        if (cx < SCREEN_W / 2 + 12) cx = SCREEN_W / 2 + 12;
        if (cx > SCREEN_W - SOLDIER_W - 4) cx = SCREEN_W - SOLDIER_W - 4;
        if (cy < 20) cy = 20;
        if (cy > SCREEN_H - SOLDIER_H - 4) cy = SCREEN_H - SOLDIER_H - 4;

        if (c_cd > 0) c_cd--;
        if (c_cd == 0 && !cb_active) {
            cb_active = 1;
            cby = cy + 4;
            cbx = (c_facing == 1) ? (cx + SOLDIER_W + 2) : (cx - ROCKET_PROJ_W - 2);
            cbvx = c_facing * 3;
            c_cd = 65;
        }

        if (pb_active) {
            pbx += pbvx;
            if (pbx < -PROJ_W || pbx > SCREEN_W) {
                pb_active = 0;
            } else if (rects_overlap(pbx, pby, PROJ_W, PROJ_H, cx, cy, SOLDIER_W, SOLDIER_H)) {
                pb_active = 0;
                c_hp -= 15;
                if (c_hp < 0) c_hp = 0;
                draw_hud(p_hp, c_hp, bg_color);
            }
        }

        if (cb_active) {
            cbx += cbvx;
            if (cbx < -ROCKET_PROJ_W || cbx > SCREEN_W) {
                cb_active = 0;
            } else if (rects_overlap(cbx, cby, ROCKET_PROJ_W, ROCKET_PROJ_H, px, py, PLAYER_W, PLAYER_H)) {
                cb_active = 0;
                p_hp -= 20;
                if (p_hp < 0) p_hp = 0;
                draw_hud(p_hp, c_hp, bg_color);
            }
        }

        if (p_hp == 0 || c_hp == 0) {
            p_hp = 100;
            c_hp = 100;
            px = 36; py = 74;
            cx = 192; cy = 74;
            pb_active = 0;
            cb_active = 0;
            c_cd = 45;
            draw_hud(p_hp, c_hp, bg_color);
        }

        int p_weapon_flip = (p_facing == 1) ? 1 : 0;
        int pwx = (p_facing == 1) ? (px + PLAYER_W - 2) : (px - WEAPON_W + 2);
        int pwy = py + 6;

        int c_weapon_flip = (c_facing == -1) ? 1 : 0;
        int cwx = (c_facing == 1) ? (cx + SOLDIER_W - 2) : (cx - ROCKET_W + 2);
        int cwy = cy + 3;

        draw_sprite(pwx, pwy, WEAPON_W, WEAPON_H, WEAPON_SPR, p_weapon_flip);
        draw_sprite(px, py, PLAYER_W, PLAYER_H, PLAYER_SPR, p_facing == 1);
        if (pb_active) {
            draw_sprite(pbx, pby, PROJ_W, PROJ_H, PROJ_SPR, pbvx > 0);
        }

        draw_sprite(cwx, cwy, ROCKET_W, ROCKET_H, ROCKET_LAUNCHER_SPR, c_weapon_flip);
        draw_sprite(cx, cy, SOLDIER_W, SOLDIER_H, SOLDIER_SPR, c_facing == 1);
        if (cb_active) {
            draw_sprite(cbx, cby, ROCKET_PROJ_W, ROCKET_PROJ_H, ROCKET_PROJ_SPR, cbvx > 0);
        }

        prev_px = px; prev_py = py;
        prev_pwx = pwx; prev_pwy = pwy;
        prev_pbx = pbx; prev_pby = pby; prev_pb_active = pb_active;

        prev_cx = cx; prev_cy = cy;
        prev_cwx = cwx; prev_cwy = cwy;
        prev_cbx = cbx; prev_cby = cby; prev_cb_active = cb_active;
    }
}
