"""Makes the names in package/scripts/lib/icon_names.luau, and writes them to the output.

    python tools/make_icon_names.py

Run it only if VISE gives other numbers to the icons that mods add: `map_sprite_first`, in its core/src/game_ui.cpp.
"""

from collections.abc import Iterable
from itertools import product
from string import ascii_lowercase

FIRST = 0x4D535052
COUNT = 64
PREFIX = "blip_lastfm_"
HALF = 4  # letters. The names have two halves, and one is looked for from each end of the hash
MASK = 0xFFFFFFFF


def add(value: int, letters: Iterable[str]) -> int:
    for letter in letters:
        value = (value + ord(letter)) * 1025 & MASK
        value ^= value >> 6
    return value


def finish(value: int) -> int:
    value = value * 9 & MASK
    value ^= value >> 11
    return value * 32769 & MASK


def undo_shift(value: int, shift: int) -> int:
    result = value
    for _ in range(32 // shift):
        result = value ^ (result >> shift)
    return result


def undo_multiply(value: int, factor: int) -> int:
    return value * pow(factor, -1, 1 << 32) & MASK


def undo_finish(value: int) -> int:
    return undo_multiply(undo_shift(undo_multiply(value, 32769), 11), 9)


def undo_add(value: int, letters: Iterable[str]) -> int:
    for letter in reversed(tuple(letters)):
        value = undo_multiply(undo_shift(value, 6), 1025) - ord(letter) & MASK
    return value


def main() -> None:
    halves = list(product(ascii_lowercase, repeat=HALF))
    start = add(0, PREFIX)
    first_halves = {add(start, half): half for half in halves}
    for number in range(FIRST, FIRST + COUNT):
        end = undo_finish(number)
        second = next(half for half in halves if undo_add(end, half) in first_halves)
        name = PREFIX + "".join(first_halves[undo_add(end, second)] + second)
        assert finish(add(0, name)) == number
        print(name.upper())


if __name__ == "__main__":
    main()
