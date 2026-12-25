#define REG_DISPCNT (*(volatile unsigned short*)0x04000000)
#define VRAM        ((volatile unsigned short*)0x06000000)

#define MODE_3 0x0003
#define BG2_ON 0x0400

int main(void) {
    REG_DISPCNT = MODE_3 | BG2_ON;

    unsigned short red = 0x001F;
    for (int i = 0; i < 240 * 160; i++) {
        VRAM[i] = red;
    }

    while (1) {
    }
}
