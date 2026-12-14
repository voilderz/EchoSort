# EchoSort

**Ultrasonik ölçümle parça ayıran ESP32 konveyörü**

EchoSort, hareketli banttaki parçaların yüksekliğini tek bir HC-SR04 sensörüyle ayırt eder. ESP32, her geçişte aldığı mesafe ölçümlerini işler ve Edge Impulse modelini kart üzerinde çalıştırır. Bant çıkışındaki MG90S servo, küçük parçayı **sağ hazneye**, büyük parçayı **sol hazneye** yönlendirir. Yönler bandın ilerleme yönüne göredir.

![Turkuaz küp ve turuncu prizmanın sensör altından geçişi ve servo kapakla iki hazneye ayrılması](docs/media/sorting-demo.gif)

*FreeCAD montajından hazırlanan animasyonda turkuaz küp 1 cm, turuncu prizma 2 cm yüksekliğindedir.*

## Bir parça banttan geçerken

1. **Algılama.** HC-SR04 her 65 ms'de bir bandı ölçer. İki yakın ölçüm bir geçişi başlatır. ESP32, ilk algılamadan itibaren 2 saniyelik pencerede en kısa geçerli mesafeyi saklar. Böylece karar tek bir anlık okumaya bağlı kalmaz.
2. **Sınıflandırma.** Sensör bandın üstünde olduğu için yüksek parça sensöre daha çok yaklaşır. Model, geçişin en kısa mesafesini santimetre cinsinden alır ve iki sınıf için skor üretir. ESP32 yön kararını ilk algılama zamanıyla birlikte sıraya ekler.
3. **Ayırma.** Bu prototipte sensörden kapağa yolculuk yaklaşık 3 saniye sürer. Kapak beklenen varıştan 300 ms önce harekete başlar. Tek parça geçişinde varıştan 4 saniye sonra düz konumuna döner. Arka arkaya ters yön gerektiren parçalar çok yakınsa yazılım seri monitöre uyarı yazar.

## Fiziksel prototip

![Bant, üst sensör köprüsü ve çıkış mekanizmasıyla kurulu prototip](Images/1.jpg)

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
