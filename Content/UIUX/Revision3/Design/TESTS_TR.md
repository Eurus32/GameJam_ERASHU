# Doğrulama — 2026-12-11

- Linux UE 5.8 Editor native eklenti derlemesi: başarılı.
- Kaydedilmiş asıl ErashuJam projesi yeniden açılarak iki UIUX levelindeki native host, dört CommonUI Blueprint'i, 6 pin/3 parça içeren model verisi ve materyal/ses varlıkları doğrulandı.
- Native Automation: 4 başarılı, 0 başarısız, 0 uyarılı test. Ayarların bellek üzerinden tam serileştirilmesi, sınırlar, IMC kaynağına dokunmadan yön modifiyerlerinin korunması, çakışma bulma, atomik beden doğrulaması/yeni parça sınırı ve sonraki yolculuk zorluğu.
- Gerçek Vulkan SM5 önizlemesi: ses sürgüsü kaydetme; uygulamayı kapatıp açtıktan sonra %48 ana sesin geri gelmesi; okunur tuş seçicileri; çakışma onayı; pinlere fareyle sürükleme; takılı parçayı omuzdan gövdeye taşıma; gerçek model döndürme ve kemik pinlerinin takibi; ayrı atölye ekranına giriş/çıkış denendi.
- Görüntü onayı ve 15 saniye sonunda otomatik geri dönüş görüldü. Komut satırından pencere moduyla açılan önizlemede doğru önceki modu yakalamak için kayıtlı tercihten değil gerçek viewport boyutu/modundan onay noktası alınacak şekilde düzeltildi.
- İlk parçada geciken 3D görüntü için capture yalnızca görünür atölyede her kare güncellenir. Atölye dışında kapatılır.
- Önceki HUD'un örnek kol/bacak ikonları, native akışta onaylanan gerçek beden verisiyle eşlenir; yeni yolculuk boş bedenle başlar.
- Testler UI sandbox içindir. Fiziksel gamepad, Windows derlemesi ve paketlenmiş dağıtım çalıştırılmadı. Gameplay controller/hasar/gerçek uzuv aktörleri başka ekip üyelerinin alanıdır; belgelenen arayüzden bağlanır.

Tam loglar, otomasyon JSON'u ve SHA-256 bütünlük raporu mesaj yedeğinde tutulur:
`/home/eurus/.local/share/erashu-uiux-history/20261211-settings-3d-revision3/`.

12 Aralık son kayıt doğrulaması: iki kaydedilmiş level ve dört Blueprint yeniden doğrulandı. Automation JSON: 4 başarılı, 0 başarısız, 0 uyarılı. İzlenen UI dışı dosyaların başlangıç SHA-256 özetleri aynı; proje tanımında yalnızca ErashuUIUX etkinleştirmesi var.
