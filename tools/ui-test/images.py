"""Writes the pictures that images.sh shows, each as a file to `cat`. Usage: images.py FOLDER"""
import base64, os, struct, sys, zlib

os.chdir(sys.argv[1])


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def png(w, h, colour):
    head = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head) + chunk(b"IDAT", zlib.compress((b"\0" + bytes(colour) * w) * h, 1)) + chunk(b"IEND", b"")


def kitty(keys, data):
    text = base64.b64encode(data).decode()
    parts = [text[i:i + 4096] for i in range(0, len(text), 4096)]
    out = ""
    for i, part in enumerate(parts):
        first = keys + "," if i == 0 else ""
        out += f"\x1b_G{first}q=2,m={int(i < len(parts) - 1)};{part}\x1b\\"
    return out


def write(name, text):
    with open(name, "w") as f:
        f.write(text)


def raw(w, h, colour, keys=""):
    return kitty(f"a=T,f=32,s={w},v={h}{keys}", bytes(colour) * (w * h))


RED, GREEN, BLUE, YELLOW, WHITE = (255, 0, 0, 255), (0, 255, 0, 255), (0, 0, 255, 255), (255, 255, 0, 255), (255, 255, 255, 255)
write("raw", raw(200, 100, RED) + "\n")
write("png", kitty("a=T,f=100", png(200, 100, GREEN)) + "\n")
with open("photo.png", "wb") as f:
    f.write(png(200, 100, BLUE))
write("photo", kitty("a=T,f=100,c=60,r=20", png(4000, 3000, BLUE)) + "\n")
write("file", kitty("a=T,f=100,t=f,c=60,r=20", os.path.abspath("photo.png").encode()) + "\n")
write("behind", raw(200, 100, BLUE, ",z=-1,C=1") + "\u2588\u2588\u2588\n\n\n\n\n")
write("sixel", "\x1bPq#0;2;100;100;0#0" + "!200~-" * 10 + "\x1b\\")
second = kitty("a=f,f=32,s=200,v=100,i=7,z=400", bytes(YELLOW) * 20000)
write("moving", raw(200, 100, WHITE, ",i=7") + second + "\x1b_Ga=a,i=7,r=1,z=400,q=2;\x1b\\\x1b_Ga=a,i=7,s=3,v=1,q=2;\x1b\\\n")
# More pictures than one pane may hold, 60 to a line. The last ones differ in colour only.
write("many", "".join(raw(6, 20, (255, n, 0, 255), f",c=1,r=1,C=1,i={100 + n}") + ("\x1b[C" if n % 60 < 59 else "\r\n") for n in range(200)) + "\n")
