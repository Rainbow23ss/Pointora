# Pointora

Windows için tek dosyalık (C++17, Win32 + GDI+) imleç değiştirme programı. Kullanıcı Türkçe konuşuyor. README İngilizce; program ilk açılışta her zaman İngilizce, Türkçe programın içinden seçilir.

## Değişmez ilke
Sistemi yormamalı: arka plan işlemi, servis, zamanlayıcı ya da kanca yok. Program `.cur`/`.ani` üretir, kayıt defterine yazar, kapanabilir. Bunu bozan bir özellik (ör. imleç izi, saate göre değişim) istenirse önce kullanıcıya bedelini söyle ve onay al.

## Komutlar
- `build.bat` → `build\Pointora.exe` (derleyici: pip'teki `ziglang`, yoksa kurar)
- `build.bat onizleme` → `build\onizleme.png`: tüm stiller × 17 imleç, altında hareketli okların kareleri. Çizime dokunan her değişiklikten sonra üret ve bak. Ayarları değiştirmez.
- `build.bat test` → `tools\test.cpp`: kategori sayıları, tıklama noktaları, `.ani` yapısı, kayıtlı stiller, düğme yerleşimi, tema kontrastı, klavye. İmleç ayarına dokunmaz. Şekil, stil ya da kayıt biçimi değişince çalıştır.
- `build.bat gif` → `docs\efektler.gif`: README'deki hareketli stiller (`tools\gif.cpp` kareleri çizer, `tools\gif.py` Pillow ile birleştirir). Hareketli stil, hareket ya da hız değişince yenile.
- `build.bat yayin` → `build\yayin`: exe + `SHA256.txt`. `.github/workflows/build.yml` `v*` etiketinde aynı komutu çalıştırıp Releases'a ekler. Sürüm numarası `app.rc` içinde; sürüm notları `RELEASE_NOTES.md` (her sürümde yenile).
- Her exe derlemesinden sonra `tools\gizlilik.py` kişisel iz arar (kullanıcı adı, bilgisayar adı, klasör yolu); bulursa derleme hata verir.
- Derleme "erişim engellendi" derse program açıktır; kapat.

## imlec.cpp haritası
- `ROLES`: 17 imleç; kayıt adı, Windows varsayılan dosyası, tıklama noktası (32 birimlik alanda)
- `PRESETS`: 24 stil (ad, şekil, iki dolgu rengi, kenar, parıltı, kategori, hareket)
- `lang`, `tr(İngilizce, Türkçe)`, `fill` (%s yerine ad): iki dil. Arayüze yazı eklerken ikisini de ver; sabit tablolar `[2][N]`, stillerin İngilizce adı `PRESET_EN` (PRESETS ile aynı sıra). Düğmeler `B_LANG`, kayıt `Dil` (1 Türkçe; yoksa İngilizce, Windows diline bakılmaz). `build.bat test` yazıların düğmelere sığdığını iki dilde ölçer
- `enum Anim`, `tone`, `setTones`: ok hareketi (Nabız, Akış, Gökkuşağı, Işık geçişi); `tone` bir noktanın o karedeki rengi. Yalnızca ok (Arrow, AppStarting) hareket eder. Kareleri Windows oynatır, programda zamanlayıcı yok
- `enum Shape`, `addArrow`: ok şekilleri. `drawVector`: diğer roller. `render`: bitmap; PIXEL küçük ızgaradan büyütülür
- `hotspot`: tıklama noktası. Yeni ok şekli eklenince burayı da güncelle, yoksa tıklama kayar
- `makeCur`, `makeAni`, `curFile`: dosya üretimi (`frameCount`: Wait ve AppStarting 12 kare; Arrow hareketliyse 16 kare ve `Arrow.ani`, değilse `Arrow.cur`)
- `backup`, `restore`, `applyDefault`, `applyStyle`, `activate`: Windows ayarı
- `loadMine`, `saveMine`, `deleteMine`: adla kaydedilen stiller. `askName`: ad penceresi
- `saveState`, `loadState`: son uygulanan seçim; eski sürümün 20 baytlık kaydını da okur
- Stil düzenleyici ayrı bir pencere değil: ana penceredeki düğmeler `cur`'u değiştirir (`B_FILL` üst renk, `B_FILL2` alt renk, `B_EDGE`, `B_GLOW` parıltı, `B_SHAPE` ok şekli, `B_ANIM` hareket). "Parıltı" = `glow`; `SHINE` hareketinin arayüzdeki adı "Işık geçişi"
- `layout`, `paint`, `click`, `proc`: elle çizilen arayüz (96 dpi mantıksal ölçü, `S` ile çarpılır). Üç sütun: stiller (0–268), önizleme (268–668), ayarlar (668–960); altta işlem çubuğu. Gerçek boyutlu imleç `S` ile değil `M` ile ölçeklenir: Windows %125'te imleci büyütmez
- `drawBig`: büyütülmüş ok (parıltı kenarda kesilmez). `drawCur`: gerçek bitmap. Büyük önizleme durağandır; hareket, imleç önizlemenin üstüne gelince görünür (pencereye zamanlayıcı ekleme)
- `Theme` (`LIGHT`, `DARK`), `loadTheme`: Windows'un uygulama temasına uyar, `WM_SETTINGCHANGE` ile yenilenir. Renkleri `T` üzerinden kullan; `build.bat test` kontrastı (4,5:1) denetler
- `key`, `groupIds`, `entryOf`: klavye. Tab gruplar arasında, ok tuşları grup içinde gezer. Yeni düğmeyi `groupIds`'e de ekle, yoksa klavyeyle ulaşılamaz
- `changed`: seçili stil ilk halinden farklı mı ("değiştirildi")

## Stil eklerken
- `PRESETS` ve `PRESET_EN` sonuna ekle; sıra kayıtlı seçimde kullanılır, araya sokma.
- Her kategori 8 stil (`SLOTS`) tutar; fazlası kendiliğinden sayfalanır (‹ ›). `build.bat test` kategori başına 8 bekler, sayıyı değiştirirsen testi de değiştir.
- `sel`: hazır stil sırası, `MINE`+i kayıtlı stil, -1 hiçbiri. Kart kimliği (0–7) stil değil yer numarasıdır; stile `slotItem` ile ulaş.
- `Shape` ve `Anim` değerleri kayıtlı stillerde sayı olarak durur: sonuna ekle, sırayı bozma; `SHAPE_NAMES` / `ANIM_NAMES` ve düğme genişliklerini de güncelle.

## Güvenlik
- Depo herkese açık olacak: gerçek ad, e-posta, kullanıcı klasörü yolu yazma. Program ağa bağlanmaz; README bunu söz veriyor. `docs\ekran.png` ve `docs\stiller.png` README'de; arayüz ya da stil değişince yenile.
- Ayarlar: `HKCU\Control Panel\Cursors`, `HKCU\Software\Microsoft\Accessibility` (CursorSize). Yedek: `HKCU\Software\Pointora\Yedek`. Kullanıcının stilleri: `...\Stiller` (geri alma ve yedek buna dokunmaz). Dosyalar: `%LOCALAPPDATA%\Pointora`
- Programın eski adı `CustomCursorApp`: `migrate` açılışta eski kayıtları ve klasörü yeni ada taşır, `oursActive` iki adı da tanır (yoksa kendi imlecimiz yedeğin üstüne yazılır).
- Yedek alınamazsa hiçbir şey değiştirilmez; bu davranışı koru. Yönetici izni isteme.
- Boyut, belgelenmemiş `SystemParametersInfo(0x2029)` çağrısıyla ayarlanır.

## Durum
Gerçek Windows 11'de doğrulandı (26.12.2026, %125 ölçek): `build.bat`, dört boyut (ekrana 32/48/64/96 piksel çiziliyor), geri alma, hareketli oklar, adla kaydetme, koyu tema, klavye kullanımı.
Denenmedi: %150 ve üstü gerçek ekran (arayüz yalnızca bellekte %200'e kadar çizildi), farklı ölçekli ikinci ekran, program açıkken Windows temasını değiştirme. Renk, ad ve onay pencereleri Windows'un kendi pencereleridir, koyu temaya uymaz. Ekran okuyucu desteği yok.

Boyutu ölçerken `GetIconInfo` kullanma, her boyutta 32 döndürür; ekrandaki gerçek şekli Desktop Duplication (`GetFramePointerShape`) verir. Claude masaüstü uygulamasından başlatılan süreçlerin kayıt defteri yazımları sanal kopyaya gidebilir: imleç ayarını ve `build\test.exe`'yi Terminal panelinde dene (sanal kopyada "ayni ad ustune yazar" denetimi yanlış yere hata verir).

## Fikirler (kullanıcı seçmedi, sor)
1. Her rol için ayrı dosya seçme  2. Stil paylaşma: tek dosyaya kaydetme ve açma (kullanıcı sonraya bıraktı)  3. Rastgele stil düğmesi  4. Hareket hızı seçimi
