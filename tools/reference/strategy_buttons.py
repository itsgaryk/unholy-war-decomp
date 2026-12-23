#!/usr/bin/env python3
"""Writes a file for --buttons that plays a strategy match, or a fight with --fight. It goes through the menus and then presses
the buttons of the player. The movies must be off.
"""
import argparse
import random

# Buttons, and how many blanks (60 a second) to wait
TO_WAR_MENU = "500 cross 310 down 40 cross 300"
# The secret sequence that opens all maps
SEQUENCE = ["square circle"] + ["select"] * 4 + ["start"] * 3 + ["square"] * 2 + ["circle", "square circle"]
TO_FIGHT_MENU = "500 cross 310 cross 300"
TO_FIGHT = "down 20 right 40 down 40 cross 300"
TO_START = "down 20 down 40 cross 240 cross 300 cross 200 cross 200 cross 200 cross 200 cross 200"
FIRST_OPPONENT = 2  # what the menu shows at first
OPPONENTS = 7
PLAY = ["cross"] * 6 + ["up", "up", "down", "left", "right", "left", "right", "square", "triangle", "r1",
                        "up cross", "left cross", "right cross", "square cross"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("seed", type=int)
    parser.add_argument("presses", type=int, help="1500 by chance last for about 160,000 ticks; at most 2000")
    parser.add_argument("--map", type=int, default=1, choices=range(1, 13), metavar="1-12")
    parser.add_argument("--opponent", type=int, default=3, choices=range(OPPONENTS), metavar="0-6",
                        help="0: a second player, 1 to 3: the computer moves second, 4 to 6: first")
    parser.add_argument("--player", default="chance", choices=["chance", "wait"],
                        help="wait: only a cross now and then, for --computer-plays")
    parser.add_argument("--fight", type=int, metavar="N",
                        help="instead, a fight of two teams at the place N steps to the right of the first")
    options = parser.parse_args()
    random.seed(options.seed)
    blank = 0

    def press(buttons, held):
        nonlocal blank
        print(blank, 1, buttons)
        print(blank + held, 1)
        blank += held + 14

    def follow(words):
        nonlocal blank
        for word in words.split():
            if word.isdigit():
                blank += int(word)
            else:
                press(word, 6)

    def go_to_match():
        follow(TO_WAR_MENU)
        if options.map > 1:
            for buttons in SEQUENCE:
                press(buttons, 6)
            follow("40")
        follow("right 40 " * (options.map - 1) + "down 20")
        follow("right 40 " * ((options.opponent - FIRST_OPPONENT) % OPPONENTS) + TO_START)

    if options.fight is not None:
        follow(TO_FIGHT_MENU + " " + TO_FIGHT + " right 40" * options.fight + " cross 300 cross 200 cross 200")
    else:
        go_to_match()
    for _ in range(options.presses):
        if options.player == "wait":
            press("cross", 6)
            blank += random.randint(60, 140)
        else:
            press(random.choice(PLAY), random.choice([4, 8, 20, 50]))
            blank += random.choice([2, 10, 30])


if __name__ == "__main__":
    main()
