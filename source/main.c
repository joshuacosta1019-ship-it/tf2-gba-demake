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

    while (1) {
        vsync();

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
            bx = (facing == 1) ? (px + PLAYER_W) : (px - PROJ_W);
            bvx = facing * 5;
            cooldown = 12;
        }

        if (bullet_active) {
            bx += bvx;
            if (bx < -PROJ_W || bx > SCREEN_W) {
                bullet_active = 0;
            }
        }

        fill_screen(bg_color);

        int wx = (facing == 1) ? (px + 4) : (px + PLAYER_W - 4 - WEAPON_W);
        int wy = py + 6;
        draw_sprite(wx, wy, WEAPON_W, WEAPON_H, WEAPON_SPR, facing == -1);
        draw_sprite(px, py, PLAYER_W, PLAYER_H, PLAYER_SPR, facing == -1);

        if (bullet_active) {
            draw_sprite(bx, by, PROJ_W, PROJ_H, PROJ_SPR, bvx < 0);
        }
    }
}
