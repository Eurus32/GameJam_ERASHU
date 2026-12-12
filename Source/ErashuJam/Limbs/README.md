# Modular Limb System

Uzuv kartının tamamı tıklanabilir. Bir kart seçtikten sonra yuvaya tek tıklama önizleme açar, çift tıklama uzvu takar. Ekrandaki numaralarla eşleşen **1–5** tuşları da uyumlu ve boş yuvaya uzvu hemen takar. Sayısal tuş takımı desteklenir.

Yuva paneli C++ ile oluşturulur. Konumu `LimbUpgradeWidget.cpp` dosyasında, `ShowPlacement()` fonksiyonunun sonundaki `Side->SetAnchors()` satırından ayarlanır.

Uzuv prototipini denemek için `/Game/TopDown/Lvl_TopDown` haritasında Play'e basın ve **L** tuşunu kullanın. Bir kart seçin, karakter üzerindeki numaralı işaretlerden veya sağdaki listeden bir yuva seçip önizlemeyi onaylayın. Escape yerleştirmeden kartlara döner veya kart ekranını kapatır. Yuva kalmadığında, limite ulaşıldığında veya katalogda uyumlu uzuv olmadığında ekran açılmaz.

`BP_TopDownGameMode`, `BP_TopDownCharacter` karakterini oluşturur. Karakter Blueprint'inin **Components** panelindeki **LimbManager** bileşeni uzuv sistemini etkinleştirir. **Use Prototype Torso** ve **Enable Prototype Input** seçenekleri bileşenin **Details** panelindedir. Geçici L kontrolü Shipping derlemesinde bağlanmaz.

## Editör kurulumu

- Varsayılan **Catalog**, `/Game/MainJam/Limbs` altındaki kol, bacak ve kafa Data Asset'lerini kullanır. Yeni uzuvlar için Data Asset oluşturup bileşenin **Catalog** listesine ekleyin. İki mesh alanı da doluysa Skeletal Mesh kullanılır. **Selection Weight** ağırlıklı, tekrarsız örneklemeyi kontrol eder. Uygun veriler üçten azsa yalnızca uygun kartlar gösterilir.
- Başlangıç karakterinin mesh'ine veya herhangi bir Scene Component'ine bir **Limb Slot Component** bağlayın. Mesh socket kullanıyorsanız Blueprint'teki **Parent Socket** alanını seçin. Her kök yuva için farklı bir **Slot Id** verin. Karakterde elle tanımlanan yuva yoksa **Prototype Root Slots** listesi kullanılır.
- Başlangıç gövdesinde bir baş, iki omuz ve iki alt bağlantı noktası bulunur. Varsayılan kol, bacak ve kafa her boş noktaya takılabilir. Ek gövde ve uzuv üzerinde yeni bağlantı noktası açma devre dışıdır.
- **Max Limbs** takılan uzuvlara ek bir üst sınır koyar. Başlangıç gövdesi bu sayıya dahil değildir.
- Native ekran `LimbUpgradeWidget` tabanlı bir Common UI widget'ıdır. `Upgrade Widget Class` alanına Blueprint alt sınıfı verilebilir. Tasarımı değiştirmek için **Use Native Layout** seçeneğini kapatıp `On Limb Upgrade State Changed` olayını ve `Manager` erişimini kullanın.

## XP ve istatistik bağlantısı

Beş parça takıldığında gövde bir sonraki forma geçer ve bütün yuvalar boşalır. Ekranın üstündeki sayaç, şimdiye kadar takılan kol, bacak ve kafa toplamlarını gösterir. Form değişiminde gövdenin emdiği uzuvlar birleşim malzemesi olarak saklanır. Beş kol bir kanada, iki kanat bir Ejder Kanadına dönüşebilir. Birleşim o geliştirme hakkını kullanır.

Kanat ve Ejder Kanadı sayaçları eldeki ve gövdeye emilmiş kanatları birlikte sayar. Birleşimde harcanan kanatlar toplamdan düşer. Evrimde karakterin eski mesh bileşenleri gizlenir. Yeni formda görünmesi gereken bir aksesuar varsa bileşenine `KeepOnLimbEvolution` etiketi verilebilir.

**Q** yerdeyken kanat hamlesini tetikler. Tek kanat kısa bir süzülme, iki kanat daha yüksek bir sıçrayış, Ejder Kanadı daha güçlü bir hamle sağlar. Hamle değerleri, bekleme süresi, kanat modelleri ve evrilmiş gövde modeli **LimbManager → Evolution** altında düzenlenebilir.

1. Mevcut Level Up event'inden oyuncu Pawn'ındaki `Begin Limb Upgrade` fonksiyonunu çağırın. Dönüş değeri oturumun açılıp açılmadığını belirtir. XP sistemi arka arkaya ödül veriyorsa bekleyen ödülleri kendi kuyruğunda tutabilir.
2. `On Upgrade Finished` olayını dinleyin. `Placed` başarılı yerleştirmeyi, `Limb Id` seçilen uzvun katalog kimliğini bildirir. İptalde `Placed` false döner.
3. Sağlık ve savaş sistemlerinde `On Stats Changed` veya `Get Limb Modifiers` üzerinden toplam ek değerleri kullanın. Verilen değerler mevcut toplam bonuslardır ve her olayda yeniden toplanmamalıdır. Takma ve sökme işlemleri aynı olayı tetikler.
4. Varsayılan hareket entegrasyonu, `CharacterMovement.MaxWalkSpeed` değerine uzuv hız bonusunu uygular. Hızı yöneten ayrı bir stat sistemi varsa **Apply Character Movement Speed** seçeneğini kapatıp hız bonusunu o sistemde birleştirin.

Sistem prototipin yerel oyuncu akışı için tasarlanmıştır. Yerleştirme ve uzuv durumu ağ üzerinden replike edilmez.
