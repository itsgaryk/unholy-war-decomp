#!/usr/bin/env python3
"""Writes a file for --buttons that plays the first strategy map against the computer (hard, first to
move). It goes through the menus and then presses buttons by chance.

usage: strategy_buttons.py <seed> <presses> > FILE       1500 presses last for about 160,000 ticks
"""
import random
import sys

# Buttons, and how many blanks (60 a second) to wait. The movies must be off.
MENUS = ("500 cross 310 down 40 cross 300 down 20 right 40 right 40 right 40 right 40 down 20 down 40 "
         "cross 240 cross 300 cross 200 cross 200 cross 200 cross 200 cross 200").split()
PLAY = ["cross"] * 6 + ["up", "up", "down", "left", "right", "left", "right", "square", "triangle", "r1",
                        "up cross", "left cross", "right cross", "square cross"]


def main():
    random.seed(int(sys.argv[1]))
    blank = 0

    def press(buttons, held):
        nonlocal blank
        print(blank, 1, buttons)
        print(blank + held, 1)
        blank += held + 14

    for word in MENUS:
        if word.isdigit():
            blank += int(word)
        else:
            press(word, 6)
    for _ in range(int(sys.argv[2])):
        press(random.choice(PLAY), random.choice([4, 8, 20, 50]))
        blank += random.choice([2, 10, 30])


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main()
