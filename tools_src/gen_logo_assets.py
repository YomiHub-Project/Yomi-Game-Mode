"""0.1.1 (Claude): logo set for Windows/ICO/Appx/Linux from Yomi-Logo (sheet "logo sizes": Assets / Windows Appx / ICO).
Usage: python tools_src/gen_logo_assets.py <path to Yomi-Logo/Yomi-Icon/PNG/Yomi-Game Mode.png>
Writes: res/app.ico (16,20,24,32 BMP + 40,48,64,96,128,256 PNG), res/brand/logo_{48,128,192,512,1024}.png,
        appx/assets/*.png (scale-100/125/150/200/400 + Square44x44 targetsize/altform-unplated), linux/icons/<n>x<n>.png
"""
import io, os, struct, sys
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BG = (0x0E, 0x14, 0x28, 255)

def load(src):
    im = Image.open(src).convert("RGBA")
    return im.crop(im.getchannel("A").getbbox())      # logo content only (fill ratios below are relative to the frame)

def fit(logo, w, h, fill, bg=None):
    side = max(1, round(min(w, h) * fill))
    lg = logo.resize((side, side), Image.LANCZOS)
    can = Image.new("RGBA", (w, h), bg if bg else (0, 0, 0, 0))
    can.alpha_composite(lg, ((w - side) // 2, (h - side) // 2))
    return can

def png_bytes(im):
    b = io.BytesIO(); im.save(b, "PNG", optimize=True); return b.getvalue()

def bmp_entry(im):            # 32-bit BGRA DIB + AND mask (classic ICO, best for 16..32 px on Win7)
    w, h = im.size
    px = im.transpose(Image.FLIP_TOP_BOTTOM).tobytes("raw", "BGRA")
    mask_row = ((w + 31) // 32) * 4
    hdr = struct.pack("<IiiHHIIiiII", 40, w, h * 2, 1, 32, 0, len(px) + mask_row * h, 0, 0, 0, 0)
    return hdr + px + b"\0" * (mask_row * h)

def write_ico(logo, path, sizes_bmp=(16, 20, 24, 32), sizes_png=(40, 48, 64, 96, 128, 256)):
    entries = []
    for s in sizes_bmp: entries.append((s, bmp_entry(fit(logo, s, s, 1.0))))
    for s in sizes_png: entries.append((s, png_bytes(fit(logo, s, s, 1.0))))
    out = struct.pack("<HHH", 0, 1, len(entries)); off = 6 + 16 * len(entries); data = b""
    for s, d in entries:
        out += struct.pack("<BBBBHHII", s % 256, s % 256, 0, 0, 1, 32, len(d), off); off += len(d); data += d
    open(path, "wb").write(out + data)

def main(src):
    logo = load(src)
    write_ico(logo, os.path.join(ROOT, "res", "app.ico"))
    bd = os.path.join(ROOT, "res", "brand"); os.makedirs(bd, exist_ok=True)
    for s in (48, 128, 192, 512, 1024): fit(logo, s, s, 1.0).save(os.path.join(bd, f"logo_{s}.png"), optimize=True)
    ad = os.path.join(ROOT, "appx", "assets"); os.makedirs(ad, exist_ok=True)
    for f in os.listdir(ad): os.remove(os.path.join(ad, f))
    # name, base w, base h, logo fill, background   (sheet "Windows Appx")
    tiles = [("Square44x44Logo", 44, 44, 0.95, None), ("StoreLogo", 50, 50, 0.96, None),
             ("Square71x71Logo", 71, 71, 0.76, None), ("Square150x150Logo", 150, 150, 0.76, None),
             ("Square310x310Logo", 310, 310, 0.76, None), ("Wide310x150Logo", 310, 150, 0.76, BG),
             ("SplashScreen", 620, 300, 0.60, BG)]
    for name, w, h, fill, bg in tiles:
        scales = (100, 200) if name == "SplashScreen" else (100, 150, 200) if w >= 150 else (100, 125, 150, 200, 400)   # 400% only for the small icons
        for sc in scales:   # 0.1.1 size: no 400% for the big tiles/splash (Windows picks the nearest scale)
            fit(logo, round(w * sc / 100), round(h * sc / 100), fill, bg).save(os.path.join(ad, f"{name}.scale-{sc}.png"), optimize=True)
    for t in (16, 24, 32, 48, 256):     # taskbar / Start / Explorer icons (logo sheet: targetsize-16/24/32/48/256)
        im = fit(logo, t, t, 1.0)
        im.save(os.path.join(ad, f"Square44x44Logo.targetsize-{t}.png"), optimize=True)
        im.save(os.path.join(ad, f"Square44x44Logo.targetsize-{t}_altform-unplated.png"), optimize=True)   # taskbar without plate
    ld = os.path.join(ROOT, "linux", "icons"); os.makedirs(ld, exist_ok=True)
    for s in (48, 64, 128, 256, 512): fit(logo, s, s, 1.0).save(os.path.join(ld, f"{s}x{s}.png"), optimize=True)
    fit(logo, 256, 256, 1.0).save(os.path.join(ROOT, "linux", "yomi-game-mod-launcher.png"), optimize=True)
    print("ok", os.path.getsize(os.path.join(ROOT, "res", "app.ico")), "B app.ico,", len(os.listdir(ad)), "appx assets")

if __name__ == "__main__":
    main(sys.argv[1])
