"""Makes the line on the HUD: package/assets/hud.png and package/scripts/lib/hud_art.luau.

    uv run --with pillow python tools/make_hud.py <Roboto-BoldCondensed.ttf>

Run it only to change the icon or the letters. These letters are for what the game's own font lacks, like Cyrillic: the
others come from the player's game (src/hud_letters.cpp). A pixel here is a unit of the game's HUD, 2160 to a screen.
"""

import argparse
import math
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFont

TOOLS = Path(__file__).resolve().parent
PACKAGE = TOOLS.parent / "package"
WIDTH, HEIGHT = 2048, 1024
SMOOTH = 4  # everything is drawn this many times bigger
LINE_WIDTH = 110

# Measured on the game's own icons. The radii: the grey disc, a line, the band where the progress runs, a line.
DISC, DISC_STEPS, LOGO_WIDTH = 72, 48, 33
GREY_RADIUS, BAND_INNER, BAND_OUTER, EDGE = 24.5, 27.5, 32.5, 35.6
INK, GREY, BAND_OPACITY = (34, 34, 45), (49, 49, 49), 0.6

CAPITALS, OUTLINE = 41, 3  # the height of the game's capitals, and the black around its letters
CHARACTERS = [
    *range(0x20, 0x7F),  # ASCII
    *range(0xA1, 0x180),  # Latin letters with accents
    *range(0x218, 0x21C),  # Romanian
    *range(0x400, 0x460),  # Cyrillic
    *map(ord, "–—‘’“”•…"),
]
LACKING = {0x21A: 0x162, 0x21B: 0x163}  # Roboto has the Romanian T only with a cedilla, which looks the same


class Sheet:
    """Puts pictures side by side, in rows."""

    def __init__(self) -> None:
        self.image = Image.new("RGBA", (WIDTH, HEIGHT), (255, 255, 255, 0))
        self.x = self.y = self.row = 0

    def new_row(self) -> int:
        self.x, self.y, self.row = 0, self.y + self.row + 1, 0
        return self.y

    def add(self, picture: Image.Image) -> tuple[int, int, int, int]:
        if picture.mode == "L":  # only a mask: it is white
            mask, picture = picture, Image.new("RGBA", picture.size, (255, 255, 255, 0))
            picture.putalpha(mask)
        if self.x + picture.width > WIDTH:
            self.new_row()
        if self.y + picture.height > HEIGHT:
            raise SystemExit("the picture is full")

        place = (self.x, self.y, picture.width, picture.height)
        self.image.paste(picture, place[:2])
        self.x += picture.width + 1
        self.row = max(self.row, picture.height)
        return place


def ring(outer: float, inner: float = 0, turn: float = 1) -> Image.Image:
    scale = SMOOTH * 2
    side = DISC * scale

    def box(radius: float) -> list[float]:
        return [side / 2 - radius * scale] * 2 + [side / 2 + radius * scale] * 2

    mask = Image.new("L", (side, side), 0)
    draw = ImageDraw.Draw(mask)
    if turn < 1:
        draw.pieslice(box(outer), -90, -90 + 360 * turn, fill=255)
    else:
        draw.ellipse(box(outer), fill=255)
    if inner:
        draw.ellipse(box(inner), fill=0)
    return mask.resize((DISC, DISC), Image.BOX)


def draw_disc() -> Image.Image:
    grey = ring(GREY_RADIUS)
    lines = ImageChops.add(ring(EDGE, BAND_OUTER), ring(BAND_INNER, GREY_RADIUS))
    band = ring(BAND_OUTER, BAND_INNER).point(lambda alpha: round(alpha * BAND_OPACITY))
    disc = Image.composite(
        Image.new("RGBA", grey.size, (*GREY, 255)), Image.new("RGBA", grey.size, (*INK, 255)), grey
    )
    disc.putalpha(ImageChops.add(ImageChops.add(lines, grey), band))
    return disc


def draw_logo() -> Image.Image:
    logo = Image.open(TOOLS / "hud_logo.png").getchannel("A")
    return logo.resize((LOGO_WIDTH, round(logo.height * LOGO_WIDTH / logo.width)), Image.LANCZOS)


def load_font(ttf: Path) -> ImageFont.FreeTypeFont:
    capitals = -ImageFont.truetype(str(ttf), 100).getbbox("H", anchor="ls")[1]
    return ImageFont.truetype(str(ttf), round(100 * CAPITALS * SMOOTH / capitals))


def draw_letter(font: ImageFont.FreeTypeFont, character: str) -> tuple[Image.Image, Image.Image, int, int]:
    """The letter, the same letter fatter, and where they start from the pen and from the line they stand on."""
    box = font.getbbox(character, anchor="ls")
    left, top = (math.floor(side / SMOOTH) - OUTLINE for side in box[:2])
    right, bottom = (math.ceil(side / SMOOTH) + OUTLINE for side in box[2:])
    size = (right - left, bottom - top)

    letter = Image.new("L", (size[0] * SMOOTH, size[1] * SMOOTH), 0)
    ImageDraw.Draw(letter).text((-left * SMOOTH, -top * SMOOTH), character, fill=255, font=font, anchor="ls")
    fat = letter
    for step in range(48):
        angle = 2 * math.pi * step / 48
        moved = (round(OUTLINE * SMOOTH * math.cos(angle)), round(OUTLINE * SMOOTH * math.sin(angle)))
        fat = ImageChops.lighter(fat, ImageChops.offset(letter, *moved))
    return letter.resize(size, Image.BOX), fat.resize(size, Image.BOX), left, top


def table(items: list[str], indent: str) -> list[str]:
    lines = [""]
    for item in items:
        if len(lines[-1]) + len(item) > LINE_WIDTH:
            lines.append("")
        lines[-1] += item
    return [indent + line for line in lines]


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("ttf", type=Path, help="Roboto-BoldCondensed.ttf")
    return parser.parse_args()


def main() -> None:
    font = load_font(parse_args().ttf)
    sheet = Sheet()
    disc = sheet.add(draw_disc())
    logo = sheet.add(draw_logo())
    rings = [sheet.add(ring(BAND_OUTER, BAND_INNER, step / DISC_STEPS)) for step in range(1, DISC_STEPS + 1)]

    characters = {code: chr(LACKING.get(code, code)) for code in CHARACTERS}
    letters = {code: draw_letter(font, character) for code, character in characters.items()}
    tallest_first = sorted(letters, key=lambda code: -letters[code][0].height)  # or they wouldn't fit
    letters_top = sheet.new_row()
    places = {code: sheet.add(letters[code][0]) for code in tallest_first}
    outline = sheet.new_row() - letters_top
    for code in tallest_first:
        sheet.add(letters[code][1])

    rows = []
    for code, (_, _, left, top) in letters.items():
        numbers = [*places[code], left, top, round(font.getlength(characters[code]) / SMOOTH, 2)]
        rows.append(f"[{code}]={{{','.join(map(str, numbers))}}},")
    module = [
        "-- Made by tools/make_hud.py from Roboto Condensed Bold. Do not edit by hand. In units of the HUD.",
        "-- letters[code] = { x, y, width, height, left, top, advance }, with the outline `outline` further down.",
        f"return {{ width = {WIDTH}, height = {HEIGHT}, outline = {outline},",
        f"    disc = {{{','.join(map(str, disc))}}},",
        f"    logo = {{{','.join(map(str, logo))}}},",
        "    rings = {",
        *table([f"{{{','.join(map(str, place))}}}," for place in rings], "        "),
        "    },",
        "    letters = {",
        *table(rows, "        "),
        "    },",
        "}",
    ]
    sheet.image.save(PACKAGE / "assets" / "hud.png", optimize=True)
    (PACKAGE / "scripts" / "lib" / "hud_art.luau").write_text("\n".join(module) + "\n", encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
