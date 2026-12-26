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

int main(void) {
    REG_DISPCNT = MODE3 | BG2_ENABLE;

    int px = 100;
    int py = 70;
    int facing = 1; // 1 = derecha, -1 = izquierda

    int bullet_active = 0;
    int bx = 0, by = 0, bvx = 0;
    int cooldown = 0;

    unsigned short bg_color = RGB15(10, 12, 16);
    fill_screen(bg_color);

    int weapon_flip = (facing == 1) ? 1 : 0;
    int wx = (facing == 1) ? (px + PLAYER_W - 2) : (px - WEAPON_W + 2);
    int wy = py + 6;

    int prev_px = px, prev_py = py;
    int prev_wx = wx, prev_wy = wy;
    int prev_bx = 0, prev_by = 0, prev_bullet_active = 0;

    while (1) {
        vsync();

        // 1. Borrar solo las zonas ocupadas en el frame anterior
        fill_rect(prev_px - 1, prev_py - 1, PLAYER_W + 2, PLAYER_H + 2, bg_color);
        fill_rect(prev_wx - 1, prev_wy - 1, WEAPON_W + 2, WEAPON_H + 2, bg_color);
        if (prev_bullet_active) {
            fill_rect(prev_bx - 1, prev_by - 1, PROJ_W + 2, PROJ_H + 2, bg_color);
        }

        // 2. Leer entrada y mover
        unsigned short keys = ~REG_KEYINPUT;

        if (keys & KEY_LEFT)  { px -= 2; facing = -1; }
        if (keys & KEY_RIGHT) { px += 2; facing = 1;  }
        if (keys & KEY_UP)    { py -= 2; }
        if (keys & KEY_DOWN)  { py += 2; }

        if (px < 0) px = 0;
        if (px > SCREEN_W - PLAYER_W) px = SCREEN_W - PLAYER_W;
        if (py < 0) py = 0;
        if (py > SCREEN_H - PLAYER_H) py = SCREEN_H - PLAYER_H;

        if (cooldown > 0) cooldown--;

        if (((keys & KEY_A) || (keys & KEY_B)) && cooldown == 0 && !bullet_active) {
            bullet_active = 1;
            by = py + 6;
            bx = (facing == 1) ? (px + PLAYER_W + 2) : (px - PROJ_W - 2);
            bvx = facing * 5;
            cooldown = 12;
        }

        if (bullet_active) {
            bx += bvx;
            if (bx < -PROJ_W || bx > SCREEN_W) {
                bullet_active = 0;
            }
        }

        weapon_flip = (facing == 1) ? 1 : 0;
        wx = (facing == 1) ? (px + PLAYER_W - 2) : (px - WEAPON_W + 2);
        wy = py + 6;

        // 3. Dibujar en las nuevas posiciones (jugador alineado con el arma)
        draw_sprite(wx, wy, WEAPON_W, WEAPON_H, WEAPON_SPR, weapon_flip);
        draw_sprite(px, py, PLAYER_W, PLAYER_H, PLAYER_SPR, facing == 1);

        if (bullet_active) {
            draw_sprite(bx, by, PROJ_W, PROJ_H, PROJ_SPR, bvx > 0);
        }

        // 4. Guardar estado actual para el próximo frame
        prev_px = px; prev_py = py;
        prev_wx = wx; prev_wy = wy;
        prev_bx = bx; prev_by = by;
        prev_bullet_active = bullet_active;
    }
}
