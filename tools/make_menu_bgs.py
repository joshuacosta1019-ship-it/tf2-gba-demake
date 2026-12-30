from pathlib import Path
from PIL import Image

WIDTH, HEIGHT = 240, 160
MENU_BG_PIXELS = WIDTH * HEIGHT

ASSETS = [
    ("TITLE_BG", Path("assets/title_bg.png")),
    ("OPTIONS_BG", Path("assets/options_bg.png")),
    ("CLASS_BG", Path("assets/class_bg.png")),
]


def to_rgb555(r: int, g: int, b: int) -> int:
    return ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3)


def main() -> None:
    lines = ['#include "menu_bgs.h"\n']
    any_converted = False

    for symbol, path in ASSETS:
        if not path.exists():
            print(f"Aviso: no se encontró {path}, se deja {symbol} en 0.")
            lines.append(f"const unsigned short {symbol}[MENU_BG_PIXELS] = {{ 0 }};\n")
            continue

        any_converted = True
        img = Image.open(path).convert("RGB")
        if img.size != (WIDTH, HEIGHT):
            img = img.resize((WIDTH, HEIGHT), Image.Resampling.NEAREST)

        pixels = [f"0x{to_rgb555(r, g, b):04X}" for r, g, b in img.getdata()]
        lines.append(f"const unsigned short {symbol}[MENU_BG_PIXELS] = {{")
        for i in range(0, len(pixels), 12):
            lines.append("  " + ", ".join(pixels[i : i + 12]) + ",")
        lines.append("};\n")

    if any_converted:
        out_path = Path("source/menu_bgs.c")
        out_path.write_text("\n".join(lines), encoding="utf-8")
        print("Generado source/menu_bgs.c")
    else:
        print("Sin PNGs en assets/; se conserva source/menu_bgs.c actual.")


if __name__ == "__main__":
    main()
