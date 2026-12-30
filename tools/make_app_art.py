"""Makes the plates and most icons of the app on the phone, in package/assets/.

    uv run --with pillow python tools/make_app_art.py

Run it only to change them. They are white, so that the app picks the color. The plates have two pixels to
a unit of its page, and the icons one size for all their uses.
"""

import math
from collections.abc import Callable
from pathlib import Path

from PIL import Image, ImageDraw

ASSETS = Path(__file__).resolve().parent.parent / "package" / "assets"
SCALE = 2
SMOOTH = 8  # everything is drawn this many times bigger
ICON = 72  # pixels a side

# Width, height and radius of the corners. The rows are named after their height.
PLATES = {
    "plate-84": (630, 84, 20),
    "plate-88": (630, 88, 20),
    "plate-104": (630, 104, 20),
    "plate-112": (630, 112, 20),
    "plate-142": (630, 142, 20),
    "plate-246": (630, 246, 20),
    "plate-530": (630, 530, 20),
    "cover": (260, 260, 20),
    "levels": (568, 62, 16),
    "level": (179, 52, 12),
    "screen": (526, 296, 14),
    "map": (112, 72, 10),
}

Point = tuple[float, float]


class Pen:
    """Draws in the pixels of the final picture."""

    def __init__(self, width: int, height: int) -> None:
        self.size = (width, height)
        self.mask = Image.new("L", (width * SMOOTH, height * SMOOTH), 0)
        self.draw = ImageDraw.Draw(self.mask)

    def circle(self, x: float, y: float, radius: float) -> None:
        self.ellipse(x - radius, y - radius, x + radius, y + radius)

    def ellipse(self, *box: float) -> None:
        self.draw.ellipse([side * SMOOTH for side in box], fill=255)

    def polygon(self, points: list[Point]) -> None:
        self.draw.polygon([(x * SMOOTH, y * SMOOTH) for x, y in points], fill=255)

    def line(self, points: list[Point], width: float) -> None:
        """With round ends and corners."""
        for (x1, y1), (x2, y2) in zip(points, points[1:]):
            length = math.hypot(x2 - x1, y2 - y1) or 1
            across, down = (y1 - y2) / length * width / 2, (x2 - x1) / length * width / 2
            one_side = [(x1 + across, y1 + down), (x2 + across, y2 + down)]
            self.polygon([*one_side, (x2 - across, y2 - down), (x1 - across, y1 - down)])
        for x, y in points:
            self.circle(x, y, width / 2)

    def save(self, name: str) -> None:
        picture = Image.new("RGBA", self.size, (255, 255, 255, 0))
        picture.putalpha(self.mask.resize(self.size, Image.BOX))
        picture.save(ASSETS / f"{name}.png", optimize=True)


def arc(x: float, y: float, radius_x: float, radius_y: float, start: int, end: int) -> list[Point]:
    """In degrees, clockwise from the right."""
    angles = [math.radians(angle) for angle in range(start, end + 1)]
    return [(x + radius_x * math.cos(angle), y + radius_y * math.sin(angle)) for angle in angles]


def bezier(a: Point, b: Point, c: Point, d: Point) -> list[Point]:
    steps = [step / 24 for step in range(25)]
    weights = [((1 - t) ** 3, 3 * (1 - t) ** 2 * t, 3 * (1 - t) * t**2, t**3) for t in steps]
    return [tuple(sum(w * p[axis] for w, p in zip(weight, (a, b, c, d))) for axis in (0, 1)) for weight in weights]


def draw_waves(pen: Pen) -> None:
    pen.circle(36, 36, 9)
    for radius in (18, 30):
        for start in (-48, 132):
            pen.line(arc(36, 36, radius, radius, start, start + 96), 7)


def draw_bell(pen: Pen) -> None:
    right = bezier((53, 30), (53, 42), (56, 45), (60, 51))
    left = [(72 - x, y) for x, y in reversed(right)]
    body = arc(36, 30, 17, 17, 180, 360) + right + left
    pen.polygon(body)
    pen.line([*body, body[0]], 5)
    pen.ellipse(31, 5, 41, 17)
    pen.polygon(arc(36, 58, 9, 9, 0, 180))


def draw_account(pen: Pen) -> None:
    pen.circle(36, 21, 13)
    shoulders = arc(36, 63, 22, 20, 180, 360)
    pen.polygon(shoulders)
    pen.line([*shoulders, shoulders[0]], 6)


def draw_chevron(pen: Pen) -> None:
    pen.line([(26, 12), (50, 36), (26, 60)], 9)


def draw_back(pen: Pen) -> None:
    pen.line([(46, 12), (22, 36), (46, 60)], 9)


ICONS: dict[str, Callable[[Pen], None]] = {
    "waves": draw_waves,
    "bell": draw_bell,
    "account": draw_account,
    "chevron": draw_chevron,
    "back": draw_back,
}


def main() -> None:
    for name, (width, height, radius) in PLATES.items():
        pen = Pen(width * SCALE, height * SCALE)
        right, bottom = pen.mask.width - 1, pen.mask.height - 1
        pen.draw.rounded_rectangle((0, 0, right, bottom), radius * SCALE * SMOOTH, fill=255)
        pen.save(name)
    for name, draw in ICONS.items():
        pen = Pen(ICON, ICON)
        draw(pen)
        pen.save(name)


if __name__ == "__main__":
    main()
