#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

// değiştirin
const char* ssid = "x";
const char* password = "x";

// Deneyap Kart v2 Doğru Kamera Pin Tanımlamaları
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     A5   // CAMXC (D18)
#define SIOD_GPIO_NUM     A0   // CAMSD (D23)
#define SIOC_GPIO_NUM     A1   // CAMSC (D22)

#define Y9_GPIO_NUM       A4   // CAMD9 (D19)
#define Y8_GPIO_NUM       A6   // CAMD8 (D17)
#define Y7_GPIO_NUM       D8   // CAMD7
#define Y6_GPIO_NUM       D6   // CAMD6
#define Y5_GPIO_NUM       D4   // CAMD5
#define Y4_GPIO_NUM       D0   // CAMD4
#define Y3_GPIO_NUM       D1   // CAMD3
#define Y2_GPIO_NUM       D5   // CAMD2
#define VSYNC_GPIO_NUM    A2   // CAMV (D21)
#define HREF_GPIO_NUM     A3   // CAMH (D20)
#define PCLK_GPIO_NUM     D7   // CAMPC

WebServer server(80);

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>Edge Impulse Veri Toplama</title>
  <style>
    body { font-family: Arial; text-align: center; background: #1a1a1a; color: white; margin-top: 30px; }
    img { border: 3px solid #f1c40f; border-radius: 8px; width: 320px; height: 320px; object-fit: cover; }
    button { background: #f1c40f; color: black; border: none; padding: 15px 30px; font-size: 18px; 
             font-weight: bold; border-radius: 8px; cursor: pointer; margin-top: 20px; }
    button:hover { background: #d4ac0d; }
  </style>
</head>
<body>
  <h2>Deneyap Kamera - Veri Toplama</h2>
  <img id="cam" src="/capture" />
  <br>
  <button onclick="indirVeYenile()">📸 Fotoğrafı İndir & Yeni Kare</button>
  <p id="sayac">Çekilen Fotoğraf: 0</p>

  <script>
    let count = 0;
    // Görüntüyü sürekli canlı tutmak için
    setInterval(() => {
      document.getElementById('cam').src = '/capture?t=' + new Date().getTime();
    }, 300);

    function indirVeYenile() {
      count++;
      document.getElementById('sayac').innerText = "Çekilen Fotoğraf: " + count;
      const a = document.createElement('a');
      a.href = '/capture?t=' + new Date().getTime();
      a.download = 'sari_araba_' + count + '.jpg';
      document.body.appendChild(a);
      a.click();
      document.body.removeChild(a);
    }
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", INDEX_HTML);
}

void handleCapture() {
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    server.send(500, "text/plain", "Kamera goruntusu alinamadi!");
    return;
  }
  server.sendHeader("Content-Disposition", "inline; filename=capture.jpg");
  server.send_P(200, "image/jpeg", (const char *)fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

void setup() {
  Serial.begin(115200);
  delay(2000); // Seri portun hazirlanmasi icin kritik bekleme
  Serial.println("baslatiliyor...");
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 10000000;
  config.pixel_format = PIXFORMAT_JPEG;
  
  config.frame_size = FRAMESIZE_QVGA; 
  config.jpeg_quality = 10; // 0-63 arası (Düşük sayı = Yüksek kalite)
    if(psramFound()){
    config.jpeg_quality = 10;
    config.fb_count = 2;
    config.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }


  // Kamerayı Başlat
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Kamera baslatilamadi! Hata kodu: 0x%x", err);
    return;
  }

  // Wi-Fi Bağlantısı
  WiFi.begin(ssid, password);
  Serial.print("Wi-Fi agina baglaniliyor");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nBaglandi!");
  Serial.print("Tarayicidan bu adrese gidin: http://");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/capture", handleCapture);
  server.begin();
}

void loop() {
  server.handleClient();
}
