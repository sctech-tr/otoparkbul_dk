# OtoparkBul
[deneyap türkiye](https://deneyap.org) için yaptığı**m** takımlaşma dönemi projesi.<br>
iki kısımdan oluşuyor
1. deneyap kart kısmı
2. [node.js kısmı](https://github.com/sctech-tr/otoparkbul_node)
## kısaca:
- kamera_sunucu.cpp: deneyap kamera çıktısını görebileceğiniz bir sunucu oluşturur (yapay zekayı eğitecek fotoğraflar toplamak için)<br>
- kart1_sensorler_wifi.cpp: her bir park yeri için mesafe sensörlerinden aldığı verileri node.js sitesine gönderir<br>
- kart2_ai_kamera.cpp: edge impulse modeli kullanarak araba gördüğünde led'i yakar ve sayacı artırır
## ÖNEMLİ NOT
- kamera_sunucu.cpp: **[DENEYAP KART V2](https://magaza.deneyapkart.org/tr/product/detail/deneyap-kart-v2-type-c) içindir** 
- kart1_sensorler_wifi.cpp: **[ORİJİNAL DENEYAP KART](https://magaza.deneyapkart.org/tr/product/detail/deneyap-elektronik-gelistirme-seti) içindir** 
- kart2_ai_kamera.cpp: **[DENEYAP KART V2](https://magaza.deneyapkart.org/tr/product/detail/deneyap-kart-v2-type-c) içindir**
## edge impulse kısmı
[edge impulse](https://studio.edgeimpulse.com) kullanarak kamera_sunucu.cpp dosyasından kaydettiğiniz fotoğraflarla bir yapay zeka modeli eğitin ve [arduino ide](https://www.arduino.cc/en/software/)'ye yükleyin.
<br>deneyap kart ide kullanmanızı önermiyorum çünkü yükleme uzun sürüyor ve progress bar yok
<br>partition scheme'i 'huge app' olarak ayarladığınızdan emin olun
