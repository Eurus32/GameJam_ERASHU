# Eksik Parça — UI/UX Revision 2

## Aç ve dene

Ana proje: ErashuJam.uproject (UE 5.8).
Content/UIUX/Maps/L_UIUX_Workbench levelini açıp Play'e bas.
Aynı tasarımın bağımsız leveli: Content/UIUX/Revision2/Maps/L_UIUX_Anatomy.
Projenin varsayılan haritası değiştirilmedi.

- Fare / Enter / Space: menü ve kart seçimi.
- Esc: bağlama göre duraklat, devam et veya geri dön. Zorunlu uzuv seçimi atlanmaz.
- 1 / 2 / 3: uzuv seçiminde kartı seç.
- F1: normalde gizli önizleme kontrollerini göster/gizle.
- L: yalnızca HUD ekranında örnek uzuv seçimini aç.
- H: yalnızca HUD ekranında örnek hasarı göster.
- F3: örnek oyun sonu ekranını aç.

Ayarlar → Değiştir, azaltılmış hareketi açar/kapatır. Yalnızca bu arayüz oturumuna etki eder;
oyun ayarı veya işletim sistemi tercihi kaydetmez. Geri dön, ayarların açıldığı ekrana döner.
Yeniden başla, örnek can/XP ve son eklenen uzuv göstergesini sıfırlar.

## Kapsam ve bileşenler

- WBP_AnatomyHUD: saydam, menüden bağımsız HUD. Can, gecikmeli hasar izi, XP, seviye, uzuv yuvaları ve kazanım bildirimi.
- WBP_AnatomyWorkbench: ana menü, HUD akışı, duraklatma, uzuv seçimi, sonuç, hareket ayarı ve iki onay penceresi.
- WBP_AnatomyMenuButton / WBP_AnatomyLimbCard: gerçek CommonButtonBase bileşenleri; ortak odak ve basma davranışları.
- CommonAnimatedSwitcher: native 220 ms ekran solması.
- Blueprint Tick grafikleri: küçük menü hareketi, odak interpolasyonu, kart ölçeği, giriş sıralaması, hasar izi, XP dolumu ve kazanım tepkisi.
- BP_AnatomyPreviewHost: arayüzü yalnızca UIUX test levellerinde başlatır.
- Art / SourceArt: özgün geometrik süs ve uzuv simgeleri. Fonts: gömülü Noto Sans / Noto Serif; lisans SourceArt/FONT_LICENSE.txt.

1920×1080 tasarım alanı ScaleBox ile en-boy oranı korunarak pencereye sığdırılır.
HUD merkezde test düğmesi bulundurmaz. Arka plandaki sade halkalı sahne yalnızca UI önizleme zeminidir.
Nihai karakter, level veya çevre sanatını temsil etmez.

## Oyun entegrasyonu sınırı

Bu çalışma gerçek düşman, can, XP, uzuv üretimi, kayıt veya oynanış duraklatması sistemlerine bağlanmadı.
Can 75/100, XP %45 ve seviye 3 başlangıç örnekleridir. Kartlardaki hedef/sürat/direnç değerleri taslaktır.
Seçim yalnızca örnek HUD yuvasını, bildirimi ve XP göstergesini günceller.
Ses ayarları ve diğer ekip üyelerinin VFX/oynanış varlıkları değiştirilmedi.
Gamepad geri tuşu kodlandı; fiziksel gamepad ile doğrulanmadı.

## Araştırma ve doğrulama

RESEARCH_TR.md; incelenen ekranları, kaynakları, bilgi hiyerarşisini ve hareket kararlarını içerir.
Ticari oyunların görselleri projeye aktarılmadı.
Akış testleri gerçek Vulkan/Slate çalışan PIE üzerinde yapıldı; null RHI animasyon boyaması için kullanılmadı.
Görsel kayıtlarda yalnızca bu arayüzün penceresi yakalandı.
Son doğrulama sonuçları ve geri alma noktası ana Design/WORK_LOG_TR.md dosyasına kaydedilir.
