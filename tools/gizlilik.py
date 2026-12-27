"""Derlenen exe'de derleyen kisiye ait iz (klasor yolu, kullanici ya da bilgisayar adi) kalmis mi, denetler.
Kullanim: python tools/gizlilik.py dosya [dosya...]   Iz varsa 1 ile cikar. Bulunan deger ekrana yazilmaz."""
import os
import sys

GENEL = {"user", "users", "admin", "administrator", "windows", "default", "public", "test"}   # exe'de zaten gecebilen adlar


def aranan():
    yield "kullanici klasoru yolu", ":\\Users\\"
    yield "kullanici klasoru yolu", ":/Users/"
    yield "proje klasoru yolu", os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    yield "hata ayiklama dosyasi yolu", ".pdb"
    for ad, deger in (("kullanici klasoru", os.environ.get("USERPROFILE")), ("kullanici adi", os.environ.get("USERNAME")),
                      ("bilgisayar adi", os.environ.get("COMPUTERNAME"))):
        if deger and len(deger) >= 4 and deger.lower() not in GENEL:
            yield ad, deger


def izler(veri):
    veri = veri.lower()
    bulunan = set()
    for ad, deger in aranan():
        for bicim in {deger, deger.replace("\\", "/")}:
            for kod in ("utf-8", "utf-16-le", "cp1254"):
                if bicim.encode(kod, "ignore").lower() in veri:   # yalnizca ASCII harfler kucultulur, iki tarafta ayni
                    bulunan.add(ad)
    return sorted(bulunan)


def main():
    hata = 0
    for yol in sys.argv[1:]:
        with open(yol, "rb") as f:
            sonuc = izler(f.read())
        print(f"{'KISISEL IZ VAR' if sonuc else 'Kisisel iz yok'}: {yol}" + (f" ({', '.join(sonuc)})" if sonuc else ""))
        hata |= bool(sonuc)
    return hata or len(sys.argv) < 2


sys.exit(main())
