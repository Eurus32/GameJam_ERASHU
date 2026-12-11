# Düşman sistemi

1. **Sağlık ve ölüm.** Oyuncu ve düşman mevcut `BPC_Health` bileşenini kullanır. Bileşen eksikse karşılaşma yönetilen düşmana ekler. Unreal'ın `Apply Damage` olayı bu bileşene iletilir. Ölüm işlemi bir kez çalışır ve kontrolcüsü oyuncu olan son vuruş XP kazandırır.
2. **Düşman davranışı.** Yönetilen `BP_EnemyCharacter` hedefe navigasyonla yaklaşır. Saldırı öncesi duraksar. Vuruş anında oyuncu menzilin dışındaysa veya görüş hattı kapanmışsa hasar uygulanmaz.
3. **Dalgalar.** İlk dalgada hedef üç canlı düşmandır. Her 25 saniyede hedef iki artar, varsayılan üst sınır 24'tür. Düşmanlar oyuncudan uzakta, NavMesh üzerindeki erişilebilir noktalarda doğar.
4. **İlerleme.** Temel oyuncu öldürmesi 10 XP verir. İlk seviye için 20 XP gerekir. Seviye başına gereken XP 5 artar. Seviye yükseldiğinde uzuv seçimi açılır. Oyuncu ölünce karşılaşma durur.
5. **Varyantlar.** İlk dalgada takipçi, ikinci dalgadan itibaren hızlı ve kırılgan koşucu, üçüncü dalgadan itibaren yavaş ve dayanıklı ağır düşman üretilebilir. Üçü de mevcut düşman Blueprint'ini kullanır. Karşılaşma aktöründen sağlık, hız ve hasar katsayıları ayarlanabilir.

## Deneme

`Level_TP_Beyza` haritasında Play'e basın. Bu harita geçici otomatik saldırıyı, kırmızı saldırı hazırlığı halkasını ve XP geri bildirimini açar. Yeterli XP toplandığında `LimbManager` uzuv seçimini açar. Klavyeden bir saldırı tuşuna basmak gerekmez.

Karşılaşmayı başka bir haritaya eklemek için bir **EnemyEncounter** aktörü yerleştirip **Enemy Class** ve **Health Class** alanlarını doldurun. Engellerin etrafından takip için oyuncunun erişebildiği alanda NavMesh gerekir. Beyza test arenasında NavMesh hazır olana kadar zemin kontrolü ve doğrudan takip devreye girebilir. Beyza haritasına elle bir karşılaşma aktörü koyarsanız harita açılışında otomatik aktör ayrıca oluşturulmaz. Gerçek oyuncu saldırısı bağlandığında saldırıda `Apply Damage` çağırın, **Event Instigator** olarak oyuncunun kontrolcüsünü verin ve prototip otomatik saldırıyı kapatın.

Saldırı hazırlığı, düşman ölümü, oyuncu ölümü ve XP değişimi Blueprint olaylarıyla animasyon, VFX ve HUD'a bağlanabilir. Bu dilimde XP doğrudan verilir. XP yerde toplanan bir nesne olarak üretilmez.
