#include "web.h"
#include <ESPmDNS.h>
#include <Update.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <string.h>
#include <stdlib.h>
#include "page.h"
#include "settings.h"

namespace {

constexpr size_t CMD_MAX = 128;
const char *AP_SSID = "Armold-Robot";
const char *AP_PASS = "armold-robot";  // WPA2, legalább 8 karakter

httpd_handle_t g_srv = nullptr;
QueueHandle_t g_q = nullptr;
volatile bool g_ota = false;
volatile uint32_t g_rebootAt = 0;
char g_mode[8] = "-";
char g_ip[20] = "-";
char g_ssid[33] = "";
bool g_haveSta = false;
uint32_t g_lostSince = 0;

struct Msg {
  char text[CMD_MAX];
};

void setIp(const IPAddress &ip) { snprintf(g_ip, sizeof g_ip, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]); }

void startAp() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  strlcpy(g_mode, "AP", sizeof g_mode);
  strlcpy(g_ssid, AP_SSID, sizeof g_ssid);
  setIp(WiFi.softAPIP());
}

esp_err_t indexHandler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/html; charset=utf-8");
  return httpd_resp_send(req, PAGE, HTTPD_RESP_USE_STRLEN);
}

esp_err_t wsHandler(httpd_req_t *req) {
  if (req->method == HTTP_GET) return ESP_OK;  // a kézfogás kész
  uint8_t buf[CMD_MAX];
  httpd_ws_frame_t f = {};
  f.type = HTTPD_WS_TYPE_TEXT;
  esp_err_t r = httpd_ws_recv_frame(req, &f, 0);
  if (r != ESP_OK) return r;
  if (f.len == 0) return ESP_OK;
  if (f.len >= sizeof buf) return ESP_FAIL;  // túl hosszú: a kapcsolat bezárul
  f.payload = buf;
  r = httpd_ws_recv_frame(req, &f, f.len);
  if (r != ESP_OK) return r;
  if (f.type == HTTPD_WS_TYPE_TEXT) {
    buf[f.len] = 0;
    Msg m;
    memcpy(m.text, buf, f.len + 1);
    xQueueSend(g_q, &m, 0);  // tele sor esetén a parancs elveszik, a kliens újraküldi
  }
  return ESP_OK;
}

esp_err_t otaHandler(httpd_req_t *req) {
  const size_t total = req->content_len;
  if (total == 0) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "ures fajl");
    return ESP_FAIL;
  }
  g_ota = true;
  if (!Update.begin(total)) {
    g_ota = false;
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Update.begin hiba (tul nagy fajl?)");
    return ESP_FAIL;
  }
  char buf[1024];
  size_t left = total;
  while (left > 0) {
    const int r = httpd_req_recv(req, buf, left < sizeof buf ? left : sizeof buf);
    if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (r <= 0 || Update.write(reinterpret_cast<uint8_t *>(buf), static_cast<size_t>(r)) != static_cast<size_t>(r)) {
      Update.abort();
      g_ota = false;
      httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "feltoltesi hiba");
      return ESP_FAIL;
    }
    left -= static_cast<size_t>(r);
  }
  if (!Update.end(true)) {
    g_ota = false;
    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "ervenytelen firmware");
    return ESP_FAIL;
  }
  httpd_resp_sendstr(req, "OK, ujraindul");
  g_rebootAt = millis() + 800;
  return ESP_OK;
}

const char *dataName(const char *uri) {
  if (strcmp(uri, "/data/positions") == 0) return "positions";
  if (strcmp(uri, "/data/sequences") == 0) return "sequences";
  return nullptr;
}

esp_err_t dataGet(httpd_req_t *req) {
  const char *name = dataName(req->uri);
  if (!name) return httpd_resp_send_404(req);
  char *buf = static_cast<char *>(malloc(DATA_MAX + 1));
  if (!buf) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "memoria");
  dataRead(name, buf, DATA_MAX + 1);
  httpd_resp_set_type(req, "text/plain; charset=utf-8");
  const esp_err_t r = httpd_resp_send(req, buf, HTTPD_RESP_USE_STRLEN);
  free(buf);
  return r;
}

esp_err_t dataPost(httpd_req_t *req) {
  const char *name = dataName(req->uri);
  if (!name) return httpd_resp_send_404(req);
  const size_t total = req->content_len;
  if (total > DATA_MAX) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "tul nagy (max 8192 bajt)");
  char *buf = static_cast<char *>(malloc(DATA_MAX + 1));
  if (!buf) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "memoria");
  size_t got = 0;
  while (got < total) {
    const int r = httpd_req_recv(req, buf + got, total - got);
    if (r == HTTPD_SOCK_ERR_TIMEOUT) continue;
    if (r <= 0) {
      free(buf);
      return ESP_FAIL;
    }
    got += static_cast<size_t>(r);
  }
  const bool ok = dataWrite(name, buf, total);
  free(buf);
  if (!ok) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "irasi hiba");
  return httpd_resp_sendstr(req, "OK");
}

void startServer() {
  g_q = xQueueCreate(16, sizeof(Msg));
  httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
  cfg.max_open_sockets = 6;
  cfg.stack_size = 8192;
  cfg.core_id = 0;  // a WiFi magja; a vezérlőciklus az Arduino loop() magján fut
  cfg.lru_purge_enable = true;
  cfg.uri_match_fn = httpd_uri_match_wildcard;
  cfg.max_uri_handlers = 10;
  if (httpd_start(&g_srv, &cfg) != ESP_OK) {
    g_srv = nullptr;
    return;
  }
  httpd_uri_t idx = {};
  idx.uri = "/";
  idx.method = HTTP_GET;
  idx.handler = indexHandler;
  httpd_register_uri_handler(g_srv, &idx);

  httpd_uri_t ws = {};
  ws.uri = "/ws";
  ws.method = HTTP_GET;
  ws.handler = wsHandler;
  ws.is_websocket = true;
  httpd_register_uri_handler(g_srv, &ws);

  httpd_uri_t dget = {};
  dget.uri = "/data/*";
  dget.method = HTTP_GET;
  dget.handler = dataGet;
  httpd_register_uri_handler(g_srv, &dget);

  httpd_uri_t dpost = {};
  dpost.uri = "/data/*";
  dpost.method = HTTP_POST;
  dpost.handler = dataPost;
  httpd_register_uri_handler(g_srv, &dpost);

  httpd_uri_t ota = {};
  ota.uri = "/update";
  ota.method = HTTP_POST;
  ota.handler = otaHandler;
  httpd_register_uri_handler(g_srv, &ota);
}

}  // namespace

void webBegin(const char *ssid, const char *pass) {
  WiFi.persistent(false);
  if (ssid && ssid[0]) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, pass);
    const uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 12000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      g_haveSta = true;
      strlcpy(g_mode, "STA", sizeof g_mode);
      strlcpy(g_ssid, ssid, sizeof g_ssid);
      setIp(WiFi.localIP());
    }
  }
  if (!g_haveSta) startAp();
  MDNS.begin("armold");
  startServer();
}

void webTick() {
  if (g_rebootAt && millis() > g_rebootAt) ESP.restart();
  // Elvesztett hálózat: 30 s után saját hotspot is indul, hogy elérhető maradjon
  if (g_haveSta && strcmp(g_mode, "STA") == 0) {
    if (WiFi.status() == WL_CONNECTED) {
      g_lostSince = 0;
    } else if (g_lostSince == 0) {
      g_lostSince = millis();
    } else if (millis() - g_lostSince > 30000) {
      WiFi.mode(WIFI_AP_STA);
      WiFi.softAP(AP_SSID, AP_PASS);
      strlcpy(g_mode, "AP", sizeof g_mode);
      strlcpy(g_ssid, AP_SSID, sizeof g_ssid);
      setIp(WiFi.softAPIP());
    }
  }
}

bool webPopCommand(char *out, size_t cap) {
  if (!g_q) return false;
  Msg m;
  if (xQueueReceive(g_q, &m, 0) != pdTRUE) return false;
  strlcpy(out, m.text, cap);
  return true;
}

void webBroadcast(const char *json) {
  if (!g_srv) return;
  int fds[8];
  size_t n = 8;
  if (httpd_get_client_list(g_srv, &n, fds) != ESP_OK) return;
  httpd_ws_frame_t f = {};
  f.type = HTTPD_WS_TYPE_TEXT;
  f.payload = reinterpret_cast<uint8_t *>(const_cast<char *>(json));
  f.len = strlen(json);
  for (size_t i = 0; i < n; i++)
    if (httpd_ws_get_fd_info(g_srv, fds[i]) == HTTPD_WS_CLIENT_WEBSOCKET) httpd_ws_send_frame_async(g_srv, fds[i], &f);
}

size_t webClients() {
  if (!g_srv) return 0;
  int fds[8];
  size_t n = 8, c = 0;
  if (httpd_get_client_list(g_srv, &n, fds) != ESP_OK) return 0;
  for (size_t i = 0; i < n; i++)
    if (httpd_ws_get_fd_info(g_srv, fds[i]) == HTTPD_WS_CLIENT_WEBSOCKET) c++;
  return c;
}

bool webOtaActive() { return g_ota; }
const char *webMode() { return g_mode; }
const char *webIp() { return g_ip; }
const char *webSsid() { return g_ssid; }
