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

    // Pyro (Jugador)
    int px = 40, py = 74;
    int facing = 1;
    int p_hp = 100;
    int cooldown = 0;

    int bullet_active = 0;
    int bx = 0, by = 0, bvx = 0;

    // Soldier (CPU) con movimiento libre en X e Y
    int cx = 185, cy = 74;
    int c_facing = -1;
    int c_hp = 100;
    int c_cooldown = 45;
    int ai_timer = 0;
    int c_vx = -1, c_vy = 1;

    int cb_active = 0;
    int cbx = 0, cby = 0, cbvx = 0;

    int p_weapon_flip = (facing == 1) ? 1 : 0;
    int wx = (facing == 1) ? (px + PLAYER_W - 2) : (px - WEAPON_W + 2);
    int wy = py + 6;

    int c_weapon_flip = (c_facing == -1) ? 1 : 0;
    int cwx = (c_facing == 1) ? (cx + SOLDIER_W - 2) : (cx - ROCKET_W + 2);
    int cwy = cy + 3;

    int prev_px = px, prev_py = py;
    int prev_wx = wx, prev_wy = wy;
    int prev_bx = 0, prev_by = 0, prev_bullet_active = 0;

    int prev_cx = cx, prev_cy = cy;
    int prev_cwx = cwx, prev_cwy = cwy;
    int prev_cbx = 0, prev_cby = 0, prev_cb_active = 0;

    draw_hud(p_hp, c_hp, bg_color);

    while (1) {
        vsync();

        // 1. Borrar zonas anteriores
        fill_rect(prev_px - 1, prev_py - 1, PLAYER_W + 2, PLAYER_H + 2, bg_color);
        fill_rect(prev_wx - 1, prev_wy - 1, WEAPON_W + 2, WEAPON_H + 2, bg_color);
        if (prev_bullet_active) {
            fill_rect(prev_bx - 1, prev_by - 1, PROJ_W + 2, PROJ_H + 2, bg_color);
        }

        fill_rect(prev_cx - 1, prev_cy - 1, SOLDIER_W + 2, SOLDIER_H + 2, bg_color);
        fill_rect(prev_cwx - 1, prev_cwy - 1, ROCKET_W + 2, ROCKET_H + 2, bg_color);
        if (prev_cb_active) {
            fill_rect(prev_cbx - 1, prev_cby - 1, ROCKET_PROJ_W + 2, ROCKET_PROJ_H + 2, bg_color);
        }

        // 2. Movimiento libre del jugador (Pyro)
        unsigned short keys = ~REG_KEYINPUT;
        if (keys & KEY_LEFT)  { px -= 2; facing = -1; }
        if (keys & KEY_RIGHT) { px += 2; facing = 1;  }
        if (keys & KEY_UP)    { py -= 2; }
        if (keys & KEY_DOWN)  { py += 2; }

        if (px < 0) px = 0;
        if (px > SCREEN_W - PLAYER_W) px = SCREEN_W - PLAYER_W;
        if (py < 18) py = 18;
        if (py > SCREEN_H - PLAYER_H) py = SCREEN_H - PLAYER_H;

        if (cooldown > 0) cooldown--;
        if (((keys & KEY_A) || (keys & KEY_B)) && cooldown == 0 && !bullet_active) {
            bullet_active = 1;
            by = py + 6;
            bx = (facing == 1) ? (px + PLAYER_W + 2) : (px - PROJ_W - 2);
            bvx = facing * 5;
            cooldown = 12;
        }

        // 3. Movimiento libre del CPU (Soldier) por toda la pantalla
        ai_timer++;
        if (ai_timer % 45 == 0) {
            int dx = px - cx;
            int dy = py - cy;

            // Mantiene una distancia media para flanquear en X y Y
            if (dx > 75) c_vx = 1;
            else if (dx < -75) c_vx = -1;
            else c_vx = ((ai_timer / 45) % 2 == 0) ? 1 : -1;

            if (dy > 14) c_vy = 1;
            else if (dy < -14) c_vy = -1;
            else c_vy = ((ai_timer / 90) % 2 == 0) ? -1 : 1;
        }

        cx += c_vx;
        cy += c_vy;

        if (cx < 0) { cx = 0; c_vx = 1; }
        if (cx > SCREEN_W - SOLDIER_W) { cx = SCREEN_W - SOLDIER_W; c_vx = -1; }
        if (cy < 18) { cy = 18; c_vy = 1; }
        if (cy > SCREEN_H - SOLDIER_H) { cy = SCREEN_H - SOLDIER_H; c_vy = -1; }

        c_facing = (px < cx) ? -1 : 1;

        if (c_cooldown > 0) c_cooldown--;
        if (c_cooldown == 0 && !cb_active) {
            cb_active = 1;
            cby = cy + 4;
            cbx = (c_facing == 1) ? (cx + SOLDIER_W + 2) : (cx - ROCKET_PROJ_W - 2);
            cbvx = c_facing * 3;
            c_cooldown = 60;
        }

        // 4. Proyectiles y colisiones
        if (bullet_active) {
            bx += bvx;
            if (bx < -PROJ_W || bx > SCREEN_W) {
                bullet_active = 0;
            } else if (rects_overlap(bx, by, PROJ_W, PROJ_H, cx, cy, SOLDIER_W, SOLDIER_H)) {
                bullet_active = 0;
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
            px = 40; py = 74; facing = 1;
            cx = 185; cy = 74; c_facing = -1;
            bullet_active = 0;
            cb_active = 0;
            c_cooldown = 45;
            draw_hud(p_hp, c_hp, bg_color);
        }

        // 5. Orientación y posiciones
        p_weapon_flip = (facing == 1) ? 1 : 0;
        wx = (facing == 1) ? (px + PLAYER_W - 2) : (px - WEAPON_W + 2);
        wy = py + 6;

        c_weapon_flip = (c_facing == -1) ? 1 : 0;
        cwx = (c_facing == 1) ? (cx + SOLDIER_W - 2) : (cx - ROCKET_W + 2);
        cwy = cy + 3;

        // 6. Dibujar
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

        // 7. Guardar estados previos
        prev_px = px; prev_py = py;
        prev_wx = wx; prev_wy = wy;
        prev_bx = bx; prev_by = by; prev_bullet_active = bullet_active;

        prev_cx = cx; prev_cy = cy;
        prev_cwx = cwx; prev_cwy = cwy;
        prev_cbx = cbx; prev_cby = cby; prev_cb_active = cb_active;
    }
}
