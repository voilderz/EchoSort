# EchoSort

**Ultrasonik ölçümle parça ayıran ESP32 konveyörü**

EchoSort, hareketli banttaki parçaların yüksekliğini tek bir HC-SR04 sensörüyle ayırt eder. ESP32, her geçişte aldığı mesafe ölçümlerini işler ve Edge Impulse modelini kart üzerinde çalıştırır. Bant çıkışındaki MG90S servo, küçük parçayı **sağ hazneye**, büyük parçayı **sol hazneye** yönlendirir. Yönler bandın ilerleme yönüne göredir.

<img src="docs/media/sorting-demo.gif" width="960" alt="Konveyör küçük küpü sağ hazneye, büyük prizmayı sol hazneye yönlendiriyor.">

*FreeCAD montajından hazırlanan animasyonda turkuaz küp 1 cm, turuncu prizma 2 cm yüksekliğindedir.*

## Edge AI araştırması

### İlk deneme · Üç sınıflı sinir ağı

HC-SR04’ün mesafe ölçümleri 15 Hz hızında Edge Impulse’a aktarıldı. İlk denemede üç özellik kullanan sinir ağı her ölçüm penceresini **boş bant**, **küçük parça** veya **büyük parça** olarak sınıflandırdı. INT8 modelin doğrulama doğruluğu **%64,6** oldu. Ancak kapağın nasıl davranacağını anlamak için sınıfları ayrı incelemek gerekiyordu.

| Gerçek sınıf | Doğru tanınma | Ayırıcı açısından sonuç |
| --- | ---: | --- |
| Boş bant | %100 | Doğrulamadaki boş bant pencerelerinin tamamı tanındı. |
| Küçük parça | %44,4 | Küçük parça pencerelerinin %55,6’sı boş bant sayıldı. |
| Büyük parça | %0 | Büyük parça pencerelerinin %91,7’si küçük parça sayıldı. Bu karar kapağı ters yöne gönderirdi. |

![Edge Impulse Studio’da ilk denemenin INT8 doğrulama sonuçları, karışıklık matrisi ve özellik dağılımı](docs/media/edge-impulse-dogrulama.png)

### İkinci deneme · Her parça geçişi için tek karar

Bir küp sensörün altına girerken, tam altındayken ve çıkarken farklı mesafeler ölçülüyor. Bant da hareket sırasında esniyor. İkinci denemede sınıflandırma birimi **bir parçanın bütün geçişi** olarak seçildi. Sensör yukarıdan baktığı için parçanın üst yüzeyine en çok yaklaştığı an, parça yüksekliği hakkında bilgi taşıyor.

ESP32 iki yakın ölçümle geçişi başlatıyor. İlk algılamadan itibaren **2 saniye** boyunca **1,80 cm ≤ mesafe < 3,75 cm** aralığındaki en küçük değeri saklıyor. Bu tek özellik (`min_cm`), iki çıkışlı ONNX modelini besliyor. Modelin karar sınırı **2,155 cm**. Daha düşük minimum büyük parçayı, daha yüksek minimum küçük parçayı destekliyor. Boş bant kontrolünü yazılım üstleniyor. Ardışık üç boş bant ölçümünden sonra sistem yeni parçayı kabul ediyor.

Sunumda raporlanan **birini dışarıda bırakma** değerlendirmesinde **19 parça kaydının 17’si doğru ayrıldı (%89,5)**. Ayrıca beş kontrol kaydının beşi doğru sınıflandırıldı. İlk denemedeki %64,6 üç sınıflı ölçüm pencerelerini, %89,5 ise iki boyut arasındaki geçiş kararlarını ölçüyor. İkinci sonuç, ayırıcının fiziksel görevini doğrudan değerlendiriyor.

### Modelden servo hareketine

Edge Impulse’tan dışa aktarılan çıkarım kütüphanesi PlatformIO yazılımına gömülü. ESP32, geçiş tamamlandığında `run_classifier()` çağrısıyla iki sınıfın skorunu kart üzerinde hesaplıyor. Büyük parçayı sola, küçük parçayı sağa gönderecek komutu **ilk algılama zamanıyla** birlikte sıraya alıyor. Böylece ölçüm için geçen 2 saniye, taşıma süresine ikinci kez eklenmiyor.

Bu prototipte sensörden kapağa yolculuk yaklaşık **3 saniye** sürüyor. Kapak beklenen varıştan **300 ms önce** dönmeye başlıyor ve tek parça geçişinde varıştan **4 saniye sonra** düz konuma dönüyor. Arka arkaya gelen iki parça ters yön gerektirirse ve ilk parça için bekleme sürüyorsa yazılım seri monitöre uyarı yazıyor.

[ONNX modeli](edge_ai/conveyor_event_size.onnx) · [ESP32 üzerinde çıkarım ve servo kontrolü](platformio/src/main.cpp) · [Ultrasonik ölçüm kayıtları](Training_Datas/)

## Fiziksel prototip

<p align="center">
  <a href="docs/media/prototip.png"><img src="docs/media/prototip.png" width="340" alt="EchoSort prototipinin bant, sensör köprüsü ve ayırıcı kapağı"></a>
</p>

12 V adaptör, L298N üzerinden redüktörlü DC bant motorunu besler. LM2596 kontrol devresi için 5 V sağlar. ESP32 üzerinde ultrasonik tetikleme GPIO18'e, gerilim bölücüden gelen yankı sinyali GPIO19'a, servo kumandası GPIO25'e bağlıdır.

![Prototipin güç, motor sürücü ve kontrol bağlantılarının şeması](docs/media/devre-semasi.png)

[KiCad şema kaynağı](KiCAD/KiCAD.kicad_sch) · [Servo ve sensörlü FreeCAD montajı](CAD/Konveyor-Montaj.FCStd)

## ESP32'ye yükleme

PlatformIO kurulu bir terminalde, depo kökünden çalıştır:

```bash
cd platformio
pio run -e esp32doit-devkit-v1 -t upload
pio device monitor -b 115200
```

Seri monitörde ölçülen mesafe, model skorları ve kapağın yönü görünür. Sensör yüksekliği ya da bant hızı değişirse mesafe sınırlarını ve `travelMs` süresini yeni ölçümlere göre ayarla. [Kontrol yazılımı](platformio/src/main.cpp)

| PlatformIO ortamı | İşlev |
| --- | --- |
| `esp32doit-devkit-v1` | Modeli çalıştırır ve servoyu yönetir. |
| `olcum` | Ultrasonik ölçümleri seri monitörden izlemeyi sağlar. |
| `edge_veri` | Edge Impulse Data Forwarder için sayısal ölçüm akışı üretir. |

[Ölçüm kayıtları](Training_Datas/) · [ONNX modeli](edge_ai/conveyor_event_size.onnx) · [ESP32 çıkarım kütüphanesi](platformio/lib/conveyor_belt_ai_inferencing/)

**Tasarım ve uygulama:** Batın Sarı
