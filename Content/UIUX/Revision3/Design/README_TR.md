# Ayarlar ve 3D beden atölyesi — Revision 3

Canlı oyun entegrasyonu tamamlandı: [Kullanım ve test leveli](../../Integration/README_TR.md). Aşağıdaki bilgiler bağımsız sandbox içindir.

UI test leveli: `/Game/UIUX/Revision3/Maps/L_UIUX_Assembly`.
Ana çalışma leveli: `/Game/UIUX/Maps/L_UIUX_Workbench`.
Native host: `ErashuUIHost`. Yeni eklenti: `Plugins/ErashuUIUX`.
Bu leveller UI örnek verisi kullanır; mevcut gameplay levellerinden bağımsızdır.

## Kullanım

Ana menü → Ayarlar: Ses, Kontroller, Görüntü, Arayüz, Oynanış sekmeleri.
Sesler taslak değişirken dinlenebilir. Uygula ve kaydet kalıcıdır; kaydetmeden çıkış sesleri geri alır.
Tuşa tıkla, yeni tuşa bas. Esc tuş seçimini iptal eder. Çakışan atamalar onayla yer değiştirir.
Enter/Tab/Esc menü navigasyonu için korunur; varsayılan Duraklat ataması Esc'dir.
Pencere/çözünürlük değişikliğinde 15 saniye içinde Koru seçilmezse önceki görüntüye dönülür.
PIE sırasında editörün penceresi/kalitesi değiştirilmez; ayar bağımsız oyunda uygulanır.

Yolculuğa başla → L: 3D beden atölyesi. L ve duraklatma tuşu yeniden atanabilir.

- Soldaki uzvu karakter üstündeki pine veya pin etiketine sürükle.
- Sol tuşla boş bir model alanını sürükleyerek döndür; tekerlekle yakınlaştır; çift tıkla sıfırla.
- Takılı parçayı pininden başka pine taşı. Kaynak parça, geçerli hedefe bırakılmadan sökülmez.
- Dolu bağlantıya bırakınca değişim onayı gerekir. Vazgeç mevcut parçayı korur.
- Sök / Geri al / Ctrl+Z ve kaydetmeden çıkış kullanılabilir.
- Klavye alternatifi: parçayı seç → model alanına odaklan → Tab ile pin seç → Enter ile tak.
- Bedenini onayla taslağı kaydeder ve HUD'a döner. Her ziyarette örnek olarak bir yeni parça hakkı vardır; mevcut parçayı taşımak hak tüketmez.

## Gerçek sanat varlıklarını bağlamak

`/Game/UIUX/Revision3/DA_Anatomy` veri varlığını düzenle:

- BodyMesh: önizlenecek skeletal mesh. Kaynak mesh/skeleton değiştirilmez.
- HiddenBodyBones: yalnızca önizleme bileşeninde gizlenecek kemikler; hazır gövde kullanıldığında listeyi boşalt.
- Mounts: kimlik, görünen Türkçe etiket, bone/socket adı, ofset ve takma rotasyonu. Bone yoksa LocalPosition kullanılır.
- Limbs: kimlik, metinler, StaticMesh **veya** SkeletalMesh, RelativeTransform, AllowedSlots.
- AllowedSlots boşsa tüm pinler uygundur. Örnek katalog serbesttir; sıra dışı anatomi desteklenir.
- NewPartsPerVisit: yeni parça hakkı. Bu değer örnek akış içindir; gameplay geliştiricisi seviye ödülüyle eşleştirebilir.

Mevcut Manny gövdesi ve üretilen eklemli 3D parçalar geçici test modelleridir. Nihai karakter sanatı değildir.
Önizleme gerçek SceneCapture2D kullanır; model ve takılı parçalar döner, pinler kemiklerden yeniden projekte edilir.
Capture yalnızca atölye görünürken güncellenir. Yeni bileşenler sadece önizleme aktörüne aittir.

## Gameplay entegrasyon sınırı

`Get Game Instance Subsystem → ErashuUISubsystem`:

| API | Kullanım |
| --- | --- |
| Committed / OnSettingsApplied | Kaydedilmiş tercihler / değişiklik bildirimi |
| BuildRemappedContext(Source) | Runtime kopya üretir; kaynak IMC'yi değiştirmez. Hareketin swizzle/negate ve trigger ayarları korunur. IA_Look/IA_MouseLook için hassasiyet/ters Y eklenir. |
| GetAudioClass(Music/Effects/Interface) | Ses ekibinin SoundCue/MetaSound kaynaklarına atayabileceği gerçek kanal sınıfları |
| StartNewRun / GetDamageMultiplier | Zorluğu yeni yolculuk başında sabitler; Rahat .75 / Standart 1 / Zorlu 1.35 örnek gelen hasar çarpanları |
| Equipment / OnEquipmentCommitted | Atomik şekilde onaylanmış MountId → LimbId eşlemesi; State.Slots içinde gelir |
| CanAttach / CommitEquipment | Kimlik/uygunluk ve yeni parça hakkı doğrulaması |

Oyuncunun Enhanced Input Local Player Subsystem'ine kaynak IMC yerine üretilen runtime kopyayı ekle. Ayar değiştiğinde eski runtime kopyayı kaldırıp yeniden üret; kaynak IMC'nin priority değerini koru. Bu işlem mevcut controller Blueprint'ine otomatik yazılmadı.
Müzik/efekt kaynakları ilgili ses sınıflarına bağlanmadan kanal sürgüleri oyundaki o kaynakları sınıflandıramaz. Ana ses Engine Master üzerinden etkilidir; Dene düğmeleri ilgili kanalda gerçek ses üretir.
Zorluk ve ekipman olayı mevcut hasar/uzuv sistemi tarafından tüketilmelidir. Bu çalışma başka ekip üyelerinin gameplay koduna veya karakter varlıklarına değişiklik yapmaz.

Ayar kaydı: `Saved/SaveGames/Erashu_UIUX_Preferences_v3.sav` (şema 1).
Equipment yolculuk içi durumdur; uygulama kapanınca otomatik oyun kaydı oluşturulmaz.

## Derleme ve kapsam

UE 5.8, CommonUI ve EnhancedInput bağımlılıkları vardır. Linux Editor native modülü derlenip test edilmiştir.
Başka platformda eklentinin Source klasöründen o platform için derleme gerekir. Binaries/Intermediate Git kapsamına girmez.
Önceki Revision2 haritası korunur. NativePanels bayrağı yalnızca yeni host tarafından etkinleştirilir.

Yedek: `/home/eurus/.local/share/erashu-uiux-history/20261211-settings-3d-revision3/`.
Geri almadan önce after.json özetlerini karşılaştır; başkasının sonradan değiştirdiği dosyanın üzerine yazma.
