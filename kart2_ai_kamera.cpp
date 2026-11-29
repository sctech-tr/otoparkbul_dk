#include "esp_camera.h"
#include "img_converters.h"
// #include <otoparkbul_inferencing.h>

const int LED_PIN = D2;

// Deneyap Kart v2 Doğru Kamera Pin Tanımlamaları
#define PWDN_GPIO_NUM     -1
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM     A5
#define SIOD_GPIO_NUM     A0
#define SIOC_GPIO_NUM     A1

#define Y9_GPIO_NUM       A4
#define Y8_GPIO_NUM       A6
#define Y7_GPIO_NUM       D8
#define Y6_GPIO_NUM       D6
#define Y5_GPIO_NUM       D4
#define Y4_GPIO_NUM       D0
#define Y3_GPIO_NUM       D1
#define Y2_GPIO_NUM       D5
#define VSYNC_GPIO_NUM    A2
#define HREF_GPIO_NUM     A3
#define PCLK_GPIO_NUM     D7

#define CAMERA_WIDTH     320
#define CAMERA_HEIGHT    240
#define CAMERA_CHANNELS  3
#define CAMERA_BUFFER_SIZE (CAMERA_WIDTH * CAMERA_HEIGHT * CAMERA_CHANNELS)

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

    .xclk_freq_hz = 16000000, // Kararlı iletişim için 16MHz
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_JPEG,
    .frame_size = FRAMESIZE_QVGA, // 320x240
    .jpeg_quality = 12,
    .fb_count = 1,
    .fb_location = CAMERA_FB_IN_PSRAM,
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY
};

// Edge Impulse'ın RGB888 tamponundan veri okumasını sağlayan eksik fonksiyon
static int goruntuVerisiAl(size_t offset, size_t length, float *out_ptr) {
    size_t pixel_ix = offset * 3;
    size_t pixels_left = length;
    size_t out_ptr_ix = 0;

    while (pixels_left != 0) {
        // RGB888 baytlarını Edge Impulse'ın beklediği 0xRRGGBB formatına çevirir
        out_ptr[out_ptr_ix] = (snapshot_buf[pixel_ix] << 16) + 
                              (snapshot_buf[pixel_ix + 1] << 8) + 
                              snapshot_buf[pixel_ix + 2];
        out_ptr_ix++;
        pixel_ix += 3;
        pixels_left--;
    }
    return 0;
}

bool kameraBaslat() {
    // PSRAM yoksa RAM'e düşmesi için güvenlik kontrolü
    if (!psramFound()) {
        camera_config.fb_location = CAMERA_FB_IN_DRAM;
    }

    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        Serial.printf("Kamera başlatılamadı! Hata kodu: 0x%x\n", err);
        return false;
    }
    Serial.println("Kamera başarıyla başlatıldı!");
    return true;
}

bool goruntuAl() {
    camera_fb_t* fb = esp_camera_fb_get();
    if (fb == nullptr) {
        Serial.println("Kameradan görüntü alınamadı!");
        return false;
    }

    bool basarili = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, snapshot_buf);
    esp_camera_fb_return(fb);

    if (!basarili) {
        Serial.println("JPEG -> RGB dönüşümü başarısız!");
        return false;
    }
    return true;
}

void setup() {
    Serial.begin(115200);
    delay(2000); // USB CDC seri portunun uyanması için kritik bekleme

    Serial.println("\n================================");
    Serial.println("OtoparkBul - Kamera Sistemi");
    Serial.println("================================");

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    if (!kameraBaslat()) {
        Serial.println("Kamera hatası nedeniyle sistem durduruldu.");
        while (true) { delay(1000); }
    }

    // Görüntü tamponu için bellek ayır
    if (psramFound()) {
        snapshot_buf = (uint8_t*)ps_malloc(CAMERA_BUFFER_SIZE);
    }
    if (snapshot_buf == nullptr) {
        Serial.println("PSRAM ayrılamadı, normal RAM deneniyor...");
        snapshot_buf = (uint8_t*)malloc(CAMERA_BUFFER_SIZE);
    }
    if (snapshot_buf == nullptr) {
        Serial.println("Bellek yetersiz! Sistem durduruldu.");
        while (true) { delay(1000); }
    }

    Serial.println("Görüntü belleği hazır.\nSistem hazır!");
}

void loop() {
    if (!goruntuAl()) {
        digitalWrite(LED_PIN, LOW);
        delay(500);
        return;
    }

    Serial.println("Görüntü başarıyla alındı.");
    ei::signal_t signal;
    signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
    signal.get_data = &goruntuVerisiAl;

    ei_impulse_result_t result = { 0 };
    EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);

    if (err == EI_IMPULSE_OK) {
        bool arabaGoruldu = false;

        for (size_t ix = 0; ix < result.bounding_boxes_count; ix++) {
            auto bb = result.bounding_boxes[ix];

            if (bb.value > 0.80 && String(bb.label) == "araba") {
                arabaGoruldu = true;
                Serial.println("ARABA TANINDI!");
                Serial.print("Güven: %"); Serial.println(bb.value * 100);
                Serial.print("X: "); Serial.print(bb.x);
                Serial.print(" Y: "); Serial.println(bb.y);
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
