"""build/gif.png icindeki kareleri docs/efektler.gif yapar (Pillow gerekir)."""
from PIL import Image, ImageChops

KARE = 16      # imlec.cpp: ARROW_FRAMES
SURE = 100     # ms; makeAni oklarda 6/60 saniye kullanir
SABIT = 48     # hic degismeyen alanlarin (zemin, yazi) renk payi: her karede ayni kalir, titremez

serit = Image.open("build/gif.png").convert("RGB")
en, boy = serit.width, serit.height // KARE
kareler = [serit.crop((0, i * boy, en, (i + 1) * boy)) for i in range(KARE)]

degisen = Image.new("L", (en, boy))
for k in kareler[1:]:
    for kanal in ImageChops.difference(kareler[0], k).split():
        degisen = ImageChops.lighter(degisen, kanal)
degisen = degisen.point(lambda v: 255 if v else 0)

zemin = kareler[0].copy()
zemin.paste(kareler[0].getpixel((0, 0)), mask=degisen)
zemin = zemin.quantize(SABIT, Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
zemin_renk = (zemin.getpalette() + [0] * 768)[:SABIT * 3]

cikti = []
for k in kareler:
    ok = Image.new("RGB", (en, boy), kareler[0].getpixel((0, 0)))
    ok.paste(k, mask=degisen)
    ok = ok.quantize(256 - SABIT, Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    kare = zemin.copy()
    kare.putpalette(zemin_renk + (ok.getpalette() + [0] * 768)[:(256 - SABIT) * 3])
    kare.paste(ok.point(lambda v: min(v + SABIT, 255)), mask=degisen)
    cikti.append(kare)
cikti[0].save("docs/efektler.gif", save_all=True, append_images=cikti[1:], duration=SURE, loop=0, optimize=False)
