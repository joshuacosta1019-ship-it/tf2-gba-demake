#include <gba_video.h>
#include <gba_interrupt.h>
#include <gba_systemcalls.h>

int main(void) {
    irqInit();
    irqEnable(IRQ_VBLANK);

    SetMode(MODE_3 | BG2_ON);

    volatile unsigned short* vram = (unsigned short*)0x06000000;
    unsigned short red = 0x001F;

    for (int i = 0; i < 240 * 160; i++) {
        vram[i] = red;
    }

    while (1) {
        VBlankIntrWait();
    }
    return 0;
}
