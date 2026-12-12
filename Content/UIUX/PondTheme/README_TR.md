# Eksik Parça — Gölet teması

Referans: kullanıcının 12 Aralık 2026 tarihinde verdiği aksolotl/gölet UI görseli. Arayüz krem, mercan ve koyu gölet yeşili kullanır; Nunito yazı tipi OFL lisansıyla SourceArt/OFL.txt içinde saklanır. Menü/baş/kol/bacak görselleri bu proje için imagegen ile üretildi. Yazılar görsele gömülü değildir; gerçek Slate/UMG metinleri ve düğmeleridir.

## Kullanım

Asıl projede `/Game/TopDown/L_NPC` → Play: Oyna, Ayarlar, Çıkış; oyun içinde Esc ile duraklatma; gerçek can ve XP; ölümde Tekrar dene/Ana menü. Ayarlar ekranındaki ayrıntılı sekmeler korunur.

`/Game/Axolotl/Levels/L_Semender` yeni karakterin test levelidir. UI köprüsü bu leveli de destekler; mevcut uzuv bileşenine runtime bağlanır. Levelde karşılaşma/sağlık sistemi bulunmuyorsa yeni düşman oluşturmaz ve sahte can/XP göstermez. Yerden uzuv toplama akışı mevcut public manager API'si üzerinden aynı iki aşamalı halkayı açar.

## Korunan mekanik

İlk seçim uzuv, ikinci seçim soket; 1–5/numpad aynı dilimleri seçer. Soket sırası gerçek önizleme açılarını izler. Geri/Esc ilk aşamaya döner. Arena modunda mevcut parçalar korunur. Aksolotlun toplama modunda, gameplay'in izin verdiği dolu soketlerde parça değişimi yapılabilir; eski parçanın düşürülmesini gameplay yönetir. Hover yalnızca kopya karakteri değiştirir; kaynak karakterin mesh/iskelet/materyaline yazılmaz.

## Kapsam

Yeni varlıklar yalnızca Content/UIUX/PondTheme altındadır. Uygulama UI plugin'i ve Source/ErashuUIIntegration içinde; mevcut oyun levelleri ve Config dosyaları değiştirilmez. Native yüklenen tema kaynakları mevcut CookDependencies listesine eklenir. Windows/Shipping paket derlemesi test edilmemiştir.

## Doğrulama ve kayıt

Linux UE 5.8.4 Development Editor derlemesi; gerçek arena akışında 11 kontrol; aksolotl test levelinde menü, mevcut kaynak katalog, iki seçim ve dolu sokete gerçek takma senaryosu doğrulanır. GPU ekran görüntüleri gerçek oyundan RenderOffscreen + shot showui ile alınır. Daha önce kaydedilmiş NullRHI Python editörü kapanışındaki ICU/Slate hatası işlevsel akış sonuçlarından ayrı tutulur.

İşlem yedeği: `/home/eurus/.local/share/erashu-uiux-history/20261212-150649-pond-theme/`. Asıl main derleme onarımı `8dda85d` ayrı bir kayıt/committir; tema commit'i ondan sonra gelir.
