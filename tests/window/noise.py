"""Changes the screen a little each time a line arrives on the named pipe. Usage: noise.py PIPE SEED"""
import random, shutil, sys

pick = random.Random(int(sys.argv[2]))
WORDS = ["vein", "blåbærgrød", "Ågård", "=> != ===", "日本語", "🙂👩‍🚀", "🇩🇰✅👍🏽", "ﷺ", "Z͑ͫ̓̎a̴̡̢̧l̷̨g̵̢o̶", "┌─┬┐│└┴╯", "▁▂▃▄▅▆▇█", "⠿⡇⣿", "\ue0b0\ue0b2", "gjpqy", "◢◣◤◥╱╲"]


def style():
    n = pick.choice([0, 0, 1, 2, 3, 4, 7, 9, 21, 53])
    line = f"\x1b[4:{pick.randint(1, 5)}m" if n == 4 else f"\x1b[{n}m"
    ink = f"\x1b[38;5;{pick.randint(1, 255)}m" if pick.random() < 0.5 else ""
    back = f"\x1b[48;5;{pick.randint(1, 255)}m" if pick.random() < 0.3 else ""
    return line + ink + back


def words(n):
    return " ".join(style() + pick.choice(WORDS) for _ in range(n)) + "\x1b[0m"


def step(rows, cols):
    r, c, big = pick.randint(1, rows), pick.randint(1, cols), pick.randint(2, 6)
    top = pick.randint(1, rows - 3)
    return pick.choice([
        lambda: f"\x1b[{r};{c}H{words(1)}",
        lambda: f"\x1b[{r};{c}H",
        lambda: f"\x1b[{r};1H\x1b[2K{words(4)}",
        # The two places an editor changes with every letter.
        lambda: f"\x1b[{rows};1H\x1b[K{r},{c}\x1b[{r};{c}Hx",
        lambda: "".join(f"\x1b[{pick.randint(1, rows)};{pick.randint(1, cols)}H{words(1)}" for _ in range(8)),
        lambda: f"\x1b[{top};{rows}r\x1b[{pick.choice('ST')}\x1b[r",
        lambda: f"\x1b[{rows};1H" + "\r\n" * big + words(3),
        lambda: f"\x1b[{r};1H\x1b[{pick.choice('LM')}",
        lambda: f"\x1b[{r};{c}H\x1b[{pick.choice(['J', '1J', 'K', '1K', '5P', '5@', '9X'])}",
        lambda: f"\x1b[?25{pick.choice('hl')}\x1b[{pick.choice([2, 4, 6])} q",
        lambda: f"\x1b[?1049{pick.choice('hl')}{words(5)}",
        lambda: f"\x1b[?5{pick.choice('hlll')}",
        lambda: f"\x1b[{r};{c}H\x1b]8;;https://example.com\x1b\\link\x1b]8;;\x1b\\",
    ])()


sys.stdout.write("\x1b[2J" + "".join(f"\x1b[{i};1H{words(5)}" for i in range(1, 40)))
sys.stdout.flush()
with open(sys.argv[1]) as pipe:
    for _ in pipe:
        size = shutil.get_terminal_size()
        sys.stdout.write(step(size.lines, size.columns))
        sys.stdout.flush()
sys.stdout.write("\x1b[?1049l\x1b[?5l\x1b[?25h\x1b[r\x1b[0m\x1b[2J\x1b[H")
