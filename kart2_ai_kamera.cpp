#include <WiFi.h>
#include "esp_camera.h"
#include "img_converters.h"
// #include <otoparkbul_inferencing.h>
// edge impulse modeli yukarıda

const char* ssid = "x"; // değiştirin
const char* password = "x"; // değiştirin

const int LED_PIN = 33;

#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     32

#define SIOD_GPIO_NUM     4
#define SIOC_GPIO_NUM     15

#define Y9_GPIO_NUM       39
#define Y8_GPIO_NUM       36
#define Y7_GPIO_NUM       23
#define Y6_GPIO_NUM       18
#define Y5_GPIO_NUM       14
#define Y4_GPIO_NUM       12
#define Y3_GPIO_NUM       13
#define Y2_GPIO_NUM       21

#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     26
#define PCLK_GPIO_NUM     19

#define CAMERA_WIDTH     320
#define CAMERA_HEIGHT    240
#define CAMERA_CHANNELS  3

#define CAMERA_BUFFER_SIZE \
    (CAMERA_WIDTH * CAMERA_HEIGHT * CAMERA_CHANNELS)

// Görüntü buffer'ı
uint8_t* snapshot_buf = nullptr;


static camera_config_t camera_config = {
    .pin_pwdn = PWDN_GPIO_NUM,
    .pin_reset = RESET_GPIO_NUM,
    .pin_xclk = XCLK_GPIO_NUM,

    .pin_sscb_sda = SIOD_GPIO_NUM,
    .pin_sscb_scl = SIOC_GPIO_NUM,

    .pin_d7 = Y9_GPIO_NUM,
    .pin_d6 = Y8_GPIO_NUM,
    .pin_d5 = Y7_GPIO_NUM,
    .pin_d4 = Y6_GPIO_NUM,
    .pin_d3 = Y5_GPIO_NUM,
    .pin_d2 = Y4_GPIO_NUM,
    .pin_d1 = Y3_GPIO_NUM,
    .pin_d0 = Y2_GPIO_NUM,

    .pin_vsync = VSYNC_GPIO_NUM,
    .pin_href = HREF_GPIO_NUM,
    .pin_pclk = PCLK_GPIO_NUM,

    .xclk_freq_hz = 20000000,

    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_JPEG,
    .frame_size = FRAMESIZE_QVGA,
    .jpeg_quality = 12,

    .fb_count = 1,
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY
};


bool kameraBaslat() {

    esp_err_t err = esp_camera_init(&camera_config);

    if (err != ESP_OK) {

        Serial.printf(
            "Kamera başlatılamadı! Hata kodu: 0x%x\n",
            err
        );

        return false;
    }

    Serial.println("Kamera başarıyla başlatıldı!");

    return true;
}


bool wifiBaglan() {

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    Serial.print("Wi-Fi bağlantısı bekleniyor");

    const unsigned long baslangic = millis();
    const unsigned long zamanAsimi = 20000;

    while (WiFi.status() != WL_CONNECTED) {

        delay(500);
        Serial.print(".");

        if (millis() - baslangic >= zamanAsimi) {

            Serial.println("\nWi-Fi bağlantısı başarısız!");

            WiFi.disconnect();
            return false;
        }
    }

    Serial.println("\nWi-Fi bağlantısı başarılı!");

    Serial.print("IP adresi: ");
    Serial.println(WiFi.localIP());

    return true;
}



bool goruntuAl() {

    camera_fb_t* fb = esp_camera_fb_get();

    if (fb == nullptr) {

        Serial.println("Kameradan görüntü alınamadı!");

        return false;
    }

    // JPEG görüntüyü RGB888'e dönüştür
    bool basarili = fmt2rgb888(
        fb->buf,
        fb->len,
        PIXFORMAT_JPEG,
        snapshot_buf
    );

    // Kamera buffer'ını hemen serbest bırak
    esp_camera_fb_return(fb);

    if (!basarili) {

        Serial.println("JPEG -> RGB dönüşümü başarısız!");

        return false;
    }

    return true;
}

 

void setup() {

    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("================================");
    Serial.println("OtoparkBul - Kamera Sistemi");
    Serial.println("================================");

    // LED
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    // Kamera
    if (!kameraBaslat()) {

        Serial.println("Kamera hatası nedeniyle sistem durduruldu.");

        while (true) {
            delay(1000);
        }
    }

    // Bellek ayır
    snapshot_buf = (uint8_t*)ps_malloc(CAMERA_BUFFER_SIZE);

    if (snapshot_buf == nullptr) {

        Serial.println("PSRAM bellek ayrılamadı!");

        // Normal RAM'i dene
        snapshot_buf = (uint8_t*)malloc(CAMERA_BUFFER_SIZE);
    }

    if (snapshot_buf == nullptr) {

        Serial.println("Bellek yetersiz! Sistem durduruldu.");

        while (true) {
            delay(1000);
        }
    }

    Serial.println("Görüntü belleği hazır.");

    // Wi-Fi
    if (!wifiBaglan()) {

        Serial.println("Wi-Fi olmadığı için sistem durduruldu.");

        while (true) {
            delay(1000);
        }
    }

    Serial.println();
    Serial.println("Sistem hazır!");
}


void loop() {

    // Kameradan görüntü al
    if (!goruntuAl()) {

        digitalWrite(LED_PIN, LOW);

        delay(500);

        return;
    }

    Serial.println("Görüntü başarıyla alındı.");
    
    ei::signal_t signal;

    signal.total_length =
        EI_CLASSIFIER_INPUT_WIDTH *
        EI_CLASSIFIER_INPUT_HEIGHT;

    signal.get_data = &goruntuVerisiAl;

    ei_impulse_result_t result = { 0 };

    EI_IMPULSE_ERROR err =
        run_classifier(&signal, &result, false);

    if (err == EI_IMPULSE_OK) {

        bool arabaGoruldu = false;

        for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {

            if (String(result.classification[ix].label) == "araba" &&
                result.classification[ix].value > 0.80) {

                arabaGoruldu = true;

                Serial.print("ARABA TANINDI - Güven: %");
                Serial.println(result.classification[ix].value * 100);
            }
        }

        if (arabaGoruldu) {
            digitalWrite(LED_PIN, HIGH);
        } else {
            digitalWrite(LED_PIN, LOW);
            Serial.println("Araba algılanmadı.");
        }

    } else {

        Serial.print("Sınıflandırma hatası: ");
        Serial.println(err);

        digitalWrite(LED_PIN, LOW);
    }

    delay(250);
}
