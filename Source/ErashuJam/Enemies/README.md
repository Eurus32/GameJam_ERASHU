# Düşman sistemi

1. **Sağlık ve ölüm.** Oyuncu ve düşman mevcut `BPC_Health` bileşenini kullanır. Bileşen eksikse karşılaşma yönetilen düşmana ekler. Unreal'ın `Apply Damage` olayı bu bileşene iletilir. Ölüm işlemi bir kez çalışır ve kontrolcüsü oyuncu olan son vuruş XP kazandırır.
2. **Düşman davranışı.** Yönetilen `BP_EnemyCharacter` hedefe navigasyonla yaklaşır. Saldırı öncesi duraksar. Vuruş anında oyuncu menzilin dışındaysa veya görüş hattı kapanmışsa hasar uygulanmaz.
3. **Dalgalar.** İlk dalgada hedef üç canlı düşmandır. Her 25 saniyede hedef iki artar, varsayılan üst sınır 24'tür. Düşmanlar oyuncudan uzakta, NavMesh üzerindeki erişilebilir noktalarda doğar.
4. **İlerleme ve yenilgi.** Oyuncunun öldürdüğü temel düşman 10 XP verir. İlk seviye için 20 XP gerekir. Seviye başına gereken XP 5 artar. Seviye yükseldiğinde uzuv seçimi açılır. Can sıfıra inince hareket ve karşılaşma durur. **Yenildin** ekranında **R** veya **Yeniden Başlat** ile aynı harita baştan yüklenir.
5. **Varyantlar.** İlk dalgada takipçi, ikinci dalgadan itibaren hızlı ve kırılgan koşucu, üçüncü dalgadan itibaren yavaş ve dayanıklı ağır düşman üretilebilir. Üçü de mevcut düşman Blueprint'ini kullanır. Karşılaşma aktöründen sağlık, hız ve hasar katsayıları ayarlanabilir.

## Deneme

`Lvl_TopDown`, `Level_TP_Beyza` veya `L_NPC` haritasında Play'e basın. Bu haritalarda geçici otomatik saldırı, kırmızı saldırı hazırlığı halkası ve XP geri bildirimi açıktır. Otomatik saldırı menzil ve görüş hattı içindeki en yakın farklı düşmanlardan, form seviyesi kadar hedefe vurur. Yeterli XP toplandığında `LimbManager` uzuv seçimini açar. Oyuncu Blueprint'inde sağlık bileşeni bulunmuyorsa karşılaşma mevcut `BPC_Health` ile 100 can ekler.

Varsayılan karşılaşmayı başka bir haritada açmak için haritanın kısa adını `Config/DefaultGame.ini` içindeki **AutoStartMaps** listesine ekleyin. Haritaya özel ayarlar için bir **EnemyEncounter** aktörü yerleştirip **Enemy Class** ve **Health Class** alanlarını doldurun. Elle yerleştirilmiş karşılaşma varsa ikinci bir aktör oluşturulmaz. Engellerin etrafından takip için NavMesh gerekir. Otomatik prototip karşılaşmalarında NavMesh kullanılamadığında zemin kontrolü ve doğrudan takip devreye girebilir. Gerçek oyuncu saldırısı bağlandığında saldırıda `Apply Damage` çağırın, **Event Instigator** olarak oyuncunun kontrolcüsünü verin ve prototip otomatik saldırıyı kapatın.

Saldırı hazırlığı, düşman ölümü, oyuncu ölümü ve XP değişimi Blueprint olaylarıyla animasyon, VFX ve HUD'a bağlanabilir. Bu dilimde XP doğrudan verilir. XP yerde toplanan bir nesne olarak üretilmez.

Varsayılan karşılaşma düşman öldüğünde **Hit** efektini düşmanın konumunda, oyuncu seviye atladığında **Upgrade** efektini oyuncunun ayaklarında oynatır. İkisi de **EnemyEncounter → Encounter → VFX** altında değiştirilebilir.
