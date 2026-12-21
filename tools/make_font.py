"""Makes the app's font: package/assets/font.png and package/scripts/lib/font.luau.

    python tools/make_font.py <VISE source folder> <Roboto-Medium.ttf>

Run it only to change the letters or the sizes. VISE's own atlas maker does the drawing, on Windows only.
"""

import argparse
import importlib.util
from collections.abc import Iterator
from pathlib import Path
from types import ModuleType
from typing import Any

PACKAGE = Path(__file__).resolve().parent.parent / "package"
SIZES = (34, 58)
CHARACTERS = [
    *range(0x20, 0x7F),  # ASCII
    *range(0xA1, 0x180),  # Latin letters with accents
    *range(0x218, 0x21C),  # Romanian
    *range(0x400, 0x460),  # Cyrillic
    *map(ord, "–—‘’“”•…"),
]
LINE_WIDTH = 110


def load_atlas_maker(vise_folder: Path) -> ModuleType:
    path = vise_folder / "scripts" / "make-ui-kit-atlas.py"
    spec = importlib.util.spec_from_file_location("atlas_maker", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def draw_fonts(maker: ModuleType, atlas: Any, ttf: Path) -> list[dict]:
    if not maker.gdi.AddFontResourceExW(str(ttf), 0x10, None):
        raise SystemExit(f"could not load {ttf}")

    fonts = []
    for size in SIZES:
        ascent, descent, line, glyphs = maker.gdi_font(str(ttf), "Roboto Medium", size, 400, CHARACTERS)
        fonts.append(maker.place_font(atlas, "plain", size, ascent, descent, line, glyphs))
    return fonts


def write_picture(maker: ModuleType, atlas: Any) -> int:
    height = 256
    while height < atlas.y + atlas.row:
        height *= 2
    maker.png(str(PACKAGE / "assets" / "font.png"), maker.W, height, atlas.px[: maker.W * height * 4])
    return height


def glyph_lines(font: dict) -> Iterator[str]:
    line = ""
    for code, *numbers in font["glyphs"]:
        glyph = f"[{code}]={{{','.join(map(str, numbers))}}},"
        if len(line) + len(glyph) > LINE_WIDTH:
            yield line
            line = ""
        line += glyph
    yield line


def write_module(fonts: list[dict], width: int, height: int) -> None:
    lines = [
        "-- Made by tools/make_font.py from Roboto Medium. Do not edit by hand.",
        "-- glyphs[code] = { x, y, width, height, offset, advance }, in pixels at the font size.",
        f"return {{ width = {width}, height = {height}, fonts = {{",
    ]
    for font in fonts:
        lines.append(f"    {{ size = {font['size']}, glyphs = {{")
        lines.extend("        " + line for line in glyph_lines(font))
        lines.append("    } },")
    lines.append("} }")
    module = PACKAGE / "scripts" / "lib" / "font.luau"
    module.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("vise", type=Path, help="VISE source folder")
    parser.add_argument("ttf", type=Path, help="Roboto-Medium.ttf")
    return parser.parse_args()


def main() -> None:
    args = parse_args()
    maker = load_atlas_maker(args.vise)
    atlas = maker.Atlas()
    fonts = draw_fonts(maker, atlas, args.ttf)
    height = write_picture(maker, atlas)
    write_module(fonts, maker.W, height)


if __name__ == "__main__":
    main()
