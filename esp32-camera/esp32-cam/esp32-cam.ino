/*
 * ESP32-CAM (AI-Thinker) camera for the River Cleaner dashboard.
 *
 *   Stream : http://<cam-ip>:81/stream     (MJPEG, CORS enabled - what the dashboard shows)
 *   Ping   : http://<cam-ip>/ping          (the dashboard polls this to show ONLINE / OFFLINE)
 *   Photo  : http://<cam-ip>/capture
 *
 * The camera and the robot ESP32 are NOT wired together. They only share Wi-Fi.
 *
 * Arduino IDE:  Board = "AI Thinker ESP32-CAM"  (or ESP32 Dev Module + PSRAM "Enabled")
 *               Libraries: none extra (esp32-camera is built into the ESP32 core)
 * Flashing:     GPIO0 -> GND, press RESET, upload, remove the GPIO0 wire, press RESET again.
 * Power:        a solid 5 V / 1 A supply on the 5V pin. Weak USB power = "Brownout detector" resets.
 */
#include <Arduino.h>
#include <WiFi.h>
#include "esp_camera.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "img_converters.h"   // frame2jpg() for sensors that cannot output JPEG

// ---------------- network ----------------
// 1 = join the ROBOT's own Wi-Fi "RiverBot" (RECOMMENDED: fixed address 192.168.4.2, no router/hotspot needed)
// 0 = join your phone hotspot (address is given by the phone; read it from the Serial Monitor)
#define JOIN_ROBOT_AP 1

static const char* ROBOT_SSID = "RiverBot";
static const char* ROBOT_PASS = "riverbot123";
// .100 on purpose: the robot hands out 192.168.4.2, .3, .4 ... to phones, so a fixed .2 clashes with the first phone that joins.
static const IPAddress CAM_IP(192, 168, 4, 100);    // type THIS address in the dashboard
static const IPAddress GATEWAY(192, 168, 4, 1);     // the robot
static const IPAddress SUBNET(255, 255, 255, 0);

static const char* HOTSPOT_SSID = "Realme";        // only used when JOIN_ROBOT_AP = 0
static const char* HOTSPOT_PASS = "c1612005";

// ---------------- picture ----------------
static const framesize_t FRAME_SIZE = FRAMESIZE_VGA;  // QVGA (320x240) is smoother, VGA (640x480) is sharper
static const int JPEG_QUALITY = 12;                   // 10 best .. 63 worst
#define FLIP_VERTICAL   0                             // 1 if the picture is upside down
#define FLIP_MIRROR     0                             // 1 to mirror left/right
// Only used when the sensor has NO hardware JPEG (e.g. OV7670/OV7725/GC0308 - the error "JPEG format is not supported on this sensor").
// The camera then sends raw RGB565 and the ESP32 compresses each frame itself: slower, so the picture is smaller.
#define RGB565_BYTE_SWAP 0                            // set to 1 if the colours look wrong (red/blue swapped or garbled)
static const uint8_t SOFT_JPEG_QUALITY = 70;          // 1..100 (higher = better) for the software JPEG encoder

// ---------------- AI-Thinker pin map ----------------
#define PWDN_GPIO_NUM   32
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM    0
#define SIOD_GPIO_NUM   26
#define SIOC_GPIO_NUM   27
#define Y9_GPIO_NUM     35
#define Y8_GPIO_NUM     34
#define Y7_GPIO_NUM     39
#define Y6_GPIO_NUM     36
#define Y5_GPIO_NUM     21
#define Y4_GPIO_NUM     19
#define Y3_GPIO_NUM     18
#define Y2_GPIO_NUM      5
#define VSYNC_GPIO_NUM  25
#define HREF_GPIO_NUM   23
#define PCLK_GPIO_NUM   22

static httpd_handle_t pageServer = nullptr;    // port 80
static httpd_handle_t streamServer = nullptr;  // port 81

static const char* STREAM_TYPE = "multipart/x-mixed-replace;boundary=riverbotframe";
static const char* STREAM_BOUNDARY = "\r\n--riverbotframe\r\n";
static const char* STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static void cors(httpd_req_t* req) { httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*"); }

static esp_err_t pingHandler(httpd_req_t* req) {
  cors(req);
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_send(req, "ok", 2);
}

static bool jpegMode = true;   // false = sensor has no JPEG, we convert RGB565 -> JPEG in software

// Returns a JPEG for this frame. *owned = true means the caller must free(*out).
static bool frameToJpeg(camera_fb_t* fb, uint8_t** out, size_t* len, bool* owned) {
  if (fb->format == PIXFORMAT_JPEG) { *out = fb->buf; *len = fb->len; *owned = false; return true; }
#if RGB565_BYTE_SWAP
  for (size_t i = 0; i + 1 < fb->len; i += 2) { uint8_t t = fb->buf[i]; fb->buf[i] = fb->buf[i + 1]; fb->buf[i + 1] = t; }
#endif
  *owned = true;
  return frame2jpg(fb, SOFT_JPEG_QUALITY, out, len);
}

static esp_err_t captureHandler(httpd_req_t* req) {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) { httpd_resp_send_500(req); return ESP_FAIL; }
  uint8_t* jpg = nullptr; size_t jlen = 0; bool owned = false;
  bool ok = frameToJpeg(fb, &jpg, &jlen, &owned);
  esp_err_t r = ESP_FAIL;
  if (ok) {
    cors(req);
    httpd_resp_set_type(req, "image/jpeg");
    r = httpd_resp_send(req, (const char*)jpg, jlen);
  } else httpd_resp_send_500(req);
  if (owned && jpg) free(jpg);
  esp_camera_fb_return(fb);
  return r;
}

static esp_err_t streamHandler(httpd_req_t* req) {
  esp_err_t res = httpd_resp_set_type(req, STREAM_TYPE);
  if (res != ESP_OK) return res;
  cors(req);
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  char part[64];
  while (true) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) { res = ESP_FAIL; break; }
    uint8_t* jpg = nullptr; size_t jlen = 0; bool owned = false;
    if (!frameToJpeg(fb, &jpg, &jlen, &owned)) { esp_camera_fb_return(fb); res = ESP_FAIL; break; }
    size_t hlen = snprintf(part, sizeof(part), STREAM_PART, (unsigned)jlen);
    res = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, part, hlen);
    if (res == ESP_OK) res = httpd_resp_send_chunk(req, (const char*)jpg, jlen);
    if (owned && jpg) free(jpg);
    esp_camera_fb_return(fb);
    if (res != ESP_OK) break;          // browser closed the stream
    vTaskDelay(pdMS_TO_TICKS(jpegMode ? 1 : 25));   // lets Wi-Fi and the /ping server run; software JPEG would otherwise hog the CPU
  }
  return res;
}

static void startServers() {
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.server_port = 80;
  cfg.lru_purge_enable = true;         // the dashboard polls /ping every 3 s; recycle old sockets
  httpd_uri_t ping = { "/ping", HTTP_GET, pingHandler, nullptr };
  httpd_uri_t cap  = { "/capture", HTTP_GET, captureHandler, nullptr };
  if (httpd_start(&pageServer, &cfg) == ESP_OK) {
    httpd_register_uri_handler(pageServer, &ping);
    httpd_register_uri_handler(pageServer, &cap);
  }
  cfg.server_port = 81;
  cfg.ctrl_port += 1;                  // second server needs its own control port
  cfg.lru_purge_enable = true;
  httpd_uri_t stream = { "/stream", HTTP_GET, streamHandler, nullptr };
  if (httpd_start(&streamServer, &cfg) == ESP_OK) httpd_register_uri_handler(streamServer, &stream);
}

static bool initCamera(pixformat_t fmt, framesize_t size, int quality) {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = Y2_GPIO_NUM; c.pin_d1 = Y3_GPIO_NUM; c.pin_d2 = Y4_GPIO_NUM; c.pin_d3 = Y5_GPIO_NUM;
  c.pin_d4 = Y6_GPIO_NUM; c.pin_d5 = Y7_GPIO_NUM; c.pin_d6 = Y8_GPIO_NUM; c.pin_d7 = Y9_GPIO_NUM;
  c.pin_xclk = XCLK_GPIO_NUM; c.pin_pclk = PCLK_GPIO_NUM; c.pin_vsync = VSYNC_GPIO_NUM; c.pin_href = HREF_GPIO_NUM;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  c.pin_sccb_sda = SIOD_GPIO_NUM; c.pin_sccb_scl = SIOC_GPIO_NUM;
#else
  c.pin_sscb_sda = SIOD_GPIO_NUM; c.pin_sscb_scl = SIOC_GPIO_NUM;
#endif
  c.pin_pwdn = PWDN_GPIO_NUM; c.pin_reset = RESET_GPIO_NUM;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = fmt;
  c.frame_size = size;
  c.jpeg_quality = quality;
  if (psramFound()) {
    c.fb_count = 2; c.fb_location = CAMERA_FB_IN_PSRAM; c.grab_mode = CAMERA_GRAB_LATEST;   // always the newest frame
  } else {
    c.fb_count = 1; c.fb_location = CAMERA_FB_IN_DRAM; c.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    if (c.frame_size > FRAMESIZE_QVGA) c.frame_size = FRAMESIZE_QVGA;   // no PSRAM -> keep it small
  }
  esp_err_t err = esp_camera_init(&c);
  if (err != ESP_OK) { Serial.printf("[CAM] init (%s) failed 0x%x\n", fmt == PIXFORMAT_JPEG ? "JPEG" : "RGB565", err); return false; }
  return true;
}

static bool startCamera() {
  bool ok = initCamera(PIXFORMAT_JPEG, FRAME_SIZE, JPEG_QUALITY);
  jpegMode = ok;
  if (!ok) {
    // 0x106 "JPEG format is not supported on this sensor": this module does not carry an OV2640.
    // Fall back to raw RGB565 + software JPEG. QVGA with PSRAM, tiny QQVGA without.
    Serial.println("[CAM] sensor has no JPEG output -> using RGB565 + software JPEG (smaller, slower picture)");
    esp_camera_deinit();
    delay(200);
    ok = initCamera(PIXFORMAT_RGB565, psramFound() ? FRAMESIZE_QVGA : FRAMESIZE_QQVGA, 12);
  }
  if (!ok) { Serial.println("[CAM] camera not working at all -> check the ribbon cable (latch closed, contacts down), 5V supply, and that the lens board is the right type"); return false; }
  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    Serial.printf("[CAM] sensor PID 0x%02X (0x26 = OV2640, 0x77 = OV7725, 0x76 = OV7670, 0x56 = OV5640, 0x3660 = OV3660)  mode: %s\n",
                  s->id.PID, jpegMode ? "hardware JPEG" : "software JPEG");
    if (s->set_vflip)   s->set_vflip(s, FLIP_VERTICAL);
    if (s->set_hmirror) s->set_hmirror(s, FLIP_MIRROR);
  }
  return true;
}

static void beginWifi() {
#if JOIN_ROBOT_AP
  WiFi.config(CAM_IP, GATEWAY, SUBNET);
  WiFi.begin(ROBOT_SSID, ROBOT_PASS);
#else
  WiFi.begin(HOTSPOT_SSID, HOTSPOT_PASS);
#endif
}

static void connectWifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                 // sleeping Wi-Fi makes the video stutter
  WiFi.setAutoReconnect(true);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);
  // Prints WHY the link dropped: 2/15/202 = auth, 200/201 = AP not found (robot Wi-Fi off or changing channel), 8 = AP kicked us out
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) { Serial.printf("[WiFi] disconnected, reason %d\n", (int)info.wifi_sta_disconnected.reason); },
               ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  beginWifi();
  Serial.printf("[WiFi] joining '%s' ...\n", JOIN_ROBOT_AP ? ROBOT_SSID : HOTSPOT_SSID);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) { delay(300); Serial.print('.'); }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== ESP32-CAM for River Cleaner ===");
  esp_reset_reason_t rr = esp_reset_reason();
  Serial.printf("[BOOT] last reset reason: %s\n", rr == ESP_RST_BROWNOUT ? "BROWNOUT - power supply too weak!" : rr == ESP_RST_PANIC ? "CRASH (panic)" : rr == ESP_RST_POWERON ? "power-on" : "other/software");
  if (!startCamera()) { Serial.println("[CAM] retrying in 5 s ..."); delay(5000); ESP.restart(); }
  connectWifi();
  startServers();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[CAM] READY  stream: http://%s:81/stream   (type exactly this IP into the dashboard)\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("[CAM] not connected yet - will keep retrying");
  }
}

void loop() {
  static uint32_t lastCheck = 0, lostSince = 0, lastStatus = 0;
  uint32_t now = millis();
  if (now - lastCheck >= 3000) {
    lastCheck = now;
    if (WiFi.status() != WL_CONNECTED) {
      if (!lostSince) lostSince = now;
      if (now - lostSince > 60000) { Serial.println("[WiFi] gone for 60 s -> restarting"); delay(100); ESP.restart(); }
      Serial.println("[WiFi] lost - rejoining");
      WiFi.disconnect(); delay(100); beginWifi();          // a clean re-join works better than WiFi.reconnect()
    } else {
      lostSince = 0;
      if (now - lastStatus >= 15000) {
        lastStatus = now;
        Serial.printf("[STATUS] '%s'  cam IP %s  rssi %d dBm  free heap %u (min %u)\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(),
                      WiFi.RSSI(), (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap());
      }
    }
  }
  delay(50);
}
