# Eksik Parça — UI/UX araştırması ve tasarım kararları

Tarih: 11 Aralık 2026. GDD V0.2 ve kullanıcının Silksong referansı esas alındı.
Araştırma; oyun ekranlarının görsel incelenmesini, oyun UX analizlerini ve erişilebilirlik kaynaklarını kapsar.
Aşağıdaki yerleşim ve süreler bu proje için tasarım kararlarıdır; referans oyunlardan ölçülmüş sayılar değildir.

## Referanslardan oyuna aktarılanlar

| Referans | İncelenen özellik | Bizim oyundaki karşılığı |
| --- | --- | --- |
| Hollow Knight: Silksong | Koyu atmosfer; büyük serif başlık; ferah, dikey metin menüsü; odak süsleri | Ana menüde tipografi öncelikli kompozisyon; sıcak fildişi ve soluk altın; özgün eklem halkası |
| Hades / Hades II | Bir seçeneğin simgesi, etkisi ve karar eylemi aynı bölgede; sahneyle uyumlu çerçeve | Uzuv seçiminde bölge, kısa sonuç ve sayısal etki aynı kartta; seçenekler eşit bilgi yapısında |
| Vampire Survivors | Yoğun savaş alanında kenara taşınmış durum bilgileri; seviye atlayınca ayrı karar katmanı | Ortayı kapatmayan HUD; XP üst kenarda, can ve uzuvlar alt köşelerde; seçimde arka planın sakinleşmesi |
| Xbox XAG 112 / 113 | Tutarlı gezinme; görülebilen ve anlamlı odak | Fare hover'ı ve klavye odağında aynı işaret; ekrana uygun ilk eylem; bağlama göre geri dönüş |
| Xbox XAG 101 / 102 | Okunabilir metin ve arka planla yeterli kontrast | Türkçe destekli fontlar; açıklamalar için sade sans; gerekli metinde koyu arka plaka; rengin yanında yazı ve simge |
| Xbox XAG 117 | Hareket ve dikkat dağıtıcı efektleri azaltabilmek | Arka plan kayması, kart büyümesi ve hasar parlamasını azaltan çalışan UI seçeneği |
| Game UI Motion | Süre, hareket mesafesi ve easing'in birlikte tasarlanması | Hızlı odak tepkisi; küçük kayma; kademeli kart girişi; uzun ve tekrar eden ekran beklemelerinden kaçınma |

Ticari oyunların logo, karakter, ikon veya dokuları projeye alınmadı. İncelenen ekranlar yalnızca araştırma referansı.
Yeni PNG çizimleri ve eklem simgeleri bu proje için geometrik olarak üretildi; nihai karakter ve level sanatı değildir.

## Bilgi hiyerarşisi

Savaş sırasında ilk öncelik karakter, yaklaşan düşmanlar ve kaçış alanıdır. HUD merkezde kutu veya test düğmesi bulundurmaz.
Can ikinci bakışta okunur. XP ve seviye üst kenarda tek gruptur. Takılı uzuvlar alt sağda küçük ikonlarla görünür.
Uzuvların ayrıntılı açıklamaları savaş HUD'ına yüklenmez; seçim ekranında okunur.

GDD'de olmayan yetenek çubuğu, mana, görev izleyicisi, boss paneli veya kalıcı mağaza eklenmedi.
Üç seçim ve uzuv etkileri hâlâ örnek veridir; kesin tasarım/balans kararı sayılmaz.

## Ekran akışı

Ana menü → HUD → duraklatma → devam.
HUD → uzuv seçimi → kazanım bildirimi → HUD.
Oyun sonu → yeniden başla / ana menü.
Ayarlar açıldığı ekrana geri döner. Çıkış ve yolculuğu bırakma ayrı onay ister.
Önizleme kontrolleri F1 ile açılan, varsayılan gizli ayrı bir katmandadır.

## Hareketin amacı

| Olay | Davranış | Başlangıç ayarı |
| --- | --- | --- |
| Ekran değişimi | Native CommonAnimatedSwitcher solması ve küçük içerik yerleşmesi | 220 ms crossfade; 18 px'e kadar kayma |
| Menü odağı | Süsün görünmesi ve metnin hafif yaklaşması | Yaklaşık 100–180 ms tepki; 7 px |
| Kart odağı / basma | Odak parıltısı; küçük büyüme ve basma hissi | En fazla %1.8 büyüme; %2.5 basma farkı |
| Kartların açılması | Soldan sağa kademeli görünme | Küçük eşik farkları; seçim akışını uzatmaz |
| Hasar | Can anında azalır; geride kalan iz kapanır | Trail interpolation; kısa kenar tepkisi |
| Uzuv kazanımı | Kısa parlama ve isim bildirimi; XP dolumu | Bildirim 2.8 sn; parlama yaklaşık 1 sn |
| Menü atmosferi | Sembolde düşük genlikli salınım; hafif toz katmanı | 6 px sembol, 18 px toz hareketi |

Azaltılmış harekette otomatik salınım, kart ölçek değişimi ve hasar parlaması kapatılır; bilgi veren odak işareti korunur.
Bu seçenek tam bir erişilebilirlik sertifikası değildir; fiziksel gamepad ve yardımcı teknolojiler ayrıca test edilmelidir.

## Renk / tipografi

Gece yeşili zemin, fildişi metin, altın süs, yeşil gelişim ve sıcak mercan can.
Serif yalnızca başlık ve menü kimliğinde; açıklama ve sayılarda Noto Sans.
Fontlar UFont/FontFace varlıkları olarak pakete dahil edilir. Türkçe İ/ı/Ş/ş/Ğ/ğ/Ç/ç/Ö/ö/Ü/ü kontrol edilir.
Dekoratif ince çizgiler gerekli bilgiyi taşımaz. Önemli yazıların kontrastı hedefi en az 4.5:1; büyük metinde en az 3:1.

## Kaynaklar

- Silksong menü ekranı: https://www.hardwareluxx.de/index.php/news/software/spiele/67754-kostenloser-dlc-sea-of-sorrow-kommt-2026-fuer-silksong.html
- Hades II seçim ekranı: https://www.videogamer.com/guides/hades-2-boons-list/
- Vampire Survivors seçim ekranı: https://keepgamingon.com/vampiresurvivors/
- Vampire Survivors XP / seviye: https://vampire.survivors.wiki/w/Level_up
- Hades UX incelemesi (ikincil analiz): https://teemo.dev/game-design/hades/systems/ux-ui-and-accessibility/
- XAG 101, metin: https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/101
- XAG 102, kontrast: https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/102
- XAG 112, gezinme: https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/112
- XAG 113, odak: https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/113
- XAG 117, hareket: https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/117
- Animasyon tasarımı: https://gameanimation.info/en/archives/5418

Game UI Database erişimi bu oturumda başarısız oldu; bu sitedeki içerik incelenmiş gibi kullanılmadı.
Microsoft sayfaları arşiv uyarısı gösteriyor; buradaki genel ilkeler proje kararlarına dayanak olarak kullanıldı, güncel sertifikasyon şartı olduğu iddia edilmiyor.
