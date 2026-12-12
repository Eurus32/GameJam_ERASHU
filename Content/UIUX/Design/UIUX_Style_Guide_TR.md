> Bu belge ilk yön çalışmasıdır. Güncel tasarım: ../Revision2/Design/RESEARCH_TR.md

# UI/UX görsel yönü — Eksik Parça

Durum: Tasarım referansı; henüz widget veya animasyon uygulanmadı.
Referans: Hollow Knight: Silksong ana menü ve envanter arayüzü.
GDD: Game Jam / V0.2. Proje adı, atmosfer ve renk paleti kesinleşmemiştir.

## Görsel dil

Koyu, sakin zemin; kırık beyaz metinler; ince, simetrik ve organik süslemeler.
Silksong'un logo, ikon ve görselleri yerine bu oyuna özel eklem, kemik,
boş yuva ve birbirine bağlanan parça motifleri kullanılacak.
Ana menüde geniş boşluklar ve dikey metin seçenekleri; geliştirme ekranında
okunabilir, aynı yapıda üç kartlık taslak. Seçenek sayısı GDD'de öneridir.
Dekorasyon, uzuv etkisinin ve seçim durumunun okunmasını engellememeli.

## Geçici renk ve yazı sistemi

- Arka plan: #10131B
- Panel: #1B202C
- Ana metin: #F1E8D5
- İkincil metin: #B9B4AA
- Odak / seçim: #DFBE82
- Can / hasar: #C96873
- XP: #8DC8BD

Bu renkler referansın birebir örneklemesi değil, bu proje için başlangıç önerisidir.
Metin ve zemin kontrastı uygulamada kontrol edilecek. Bilgi yalnızca renkle aktarılmayacak.
Türkçe karakterleri destekleyen, lisansı uygun serif başlık ve sade gövde yazısı kullanılacak.
1080p taslakta gövde 24, menü 32, ekran başlığı 56 px başlangıç değerleri.

## Ekran şablonları

Ana menü: Üst-orta geçici başlık; altında Oyna / Ayarlar / Çıkış.
Yanlarda özgün organik süsler. Arkada düşük yoğunluklu toz ve hafif sis.

HUD: Sol üstte can, üst bölgede XP ve seviye; kenarda küçük mevcut uzuv simgeleri.
Merkez alan düşmanları ve oyuncuyu görmek için açık kalacak.
Süre, skor ve öldürme sayısı ancak oyun sistemi bunları sağlarsa eklenecek.

Uzuv seçimi: Karartılmış arka plan, kısa başlık, eşit boyutlu geliştirme kartları.
Kart: uzuv görseli, ad, kısa etki açıklaması ve veri sağlanırsa önce/sonra değeri.
Seçili kartta köşe süsleri ve belirgin odak işareti. Gizli kombinasyonlar önceden ifşa edilmeyecek.

Duraklatma: Ortada dar panel; Devam Et / Ayarlar / Ana Menü.
Oyun sonu: Sonuç başlığı; sağlanan sonuç verileri; Tekrar Oyna / Ana Menü.
Onay penceresi: Kısa soru, açık eylem adları; güvenli seçenek başlangıç odağı.

## Hareket ve efekt tarifleri

Aşağıdaki süreler Silksong'dan ölçülmüş değerler değildir; bu proje için öneridir.

- Ekran açılışı: 0.30 sn opaklık 0→1; içerik 12 px aşağıdan yerine gelir, ease-out.
- Menü öğeleri: 0.04 sn aralıkla görünür; tüm menü en geç 0.50 sn içinde kullanılabilir.
- Hover / klavye / gamepad odağı: 0.12 sn metin ve süs rengi geçişi; iki yanda küçük odak motifleri.
- Basma: 0.08 sn ölçek 1→0.98; bırakınca 0.10 sn geri dönüş.
- Ekran kapanışı: 0.18 sn solma. Yinelenen basışlar aynı eylemi tekrar başlatmamalı.
- Geliştirme kartları: 0.06 sn aralıklı giriş; odaklanan kart en fazla 1.02 ölçek.
- Uzuv onayı: 0.20 sn çerçeve parlaması; özgün eklem simgesi kısa süre birleşir.
- XP artışı: 0.20 sn dolum; can azalması anında, geride kalan hasar izi 0.35 sn içinde kapanır.
- Arka plan: Çok hafif toz sürüklenmesi; metinlerin önünden yoğun parçacık geçmez.
- Azaltılmış hareket: Kayma, ölçek ve parçacıklar kapatılabilir; kısa solmalar korunur.

## Common UI eşlemesi

- Ortak menü butonu: CommonButtonBase türevi.
- Ana menü, duraklatma, geliştirme ve onay ekranları: CommonActivatableWidget.
- Menü / modal için ayrı widget stack'leri; üstteki etkileşimli ekran odağı alır.
- HUD: Standart UMG; menü açılışında yanlışlıkla odak almamalı.
- Fare hover'ı ile klavye/gamepad odağı aynı seçilme dilini kullanır.
- Geri dönüşte önceki buton odağı geri yüklenir.
- Common UI eklentisi ve viewport entegrasyonu proje kapsamını etkiler;
  mevcut kapsamda bu ayarlar değiştirilmedi.

## Çalışma sınırı

Tüm yeni tasarım dosyaları ve UI varlıkları Content/UIUX altında tutulacak.
Çalışma haritası: /Game/UIUX/Maps/L_UIUX_Workbench.
Mevcut haritalar, karakterler, GameMode, oyun mantığı ve proje ayarları değiştirilmeyecek.
İlk önizlemeler örnek verilerle yapılacak; oyun sistemlerine bağlantı ayrı entegrasyon işidir.

## Referans bağlantıları

- Ana menü: https://www.mobygames.com/game/246839/hollow-knight-silksong/screenshots/windows/1231019/
- Envanter: https://www.mobygames.com/game/246839/hollow-knight-silksong/screenshots/windows/1231032/
