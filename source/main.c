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

int main(void) {
    REG_DISPCNT = MODE3 | BG2_ENABLE;

    const unsigned short bg_color = RGB15(10, 12, 16);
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
