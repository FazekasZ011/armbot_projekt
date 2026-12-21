// v0.1.0 - 1 db MKS SERVO42D (CAN) tesztje. Mozgásparancsot nem küld.
#include <driver/twai.h>
#include <mks_protocol.h>
#include "config.h"

static void printFrame(const char *dir, uint32_t id, const uint8_t *d, uint8_t len) {
  Serial.printf("%s ID=%03lX [%u]", dir, (unsigned long)id, len);
  for (uint8_t i = 0; i < len; i++) Serial.printf(" %02X", d[i]);
  Serial.println();
}

static bool canBegin() {
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(PIN_CAN_TX, PIN_CAN_RX, TWAI_MODE_NORMAL);
  twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  return twai_driver_install(&g, &t, &f) == ESP_OK && twai_start() == ESP_OK;
}

// Bus-off után helyreállítás; true, ha a busz használható.
static bool canReady() {
  twai_status_info_t s;
  if (twai_get_status_info(&s) != ESP_OK) return false;
  if (s.state == TWAI_STATE_RUNNING) return true;
  if (s.state == TWAI_STATE_BUS_OFF) twai_initiate_recovery();
  else if (s.state == TWAI_STATE_STOPPED) twai_start();
  Serial.println("CAN busz nem kész (bekötés? lezárás? bitráta?), próbáld újra.");
  return false;
}

static void printBusStatus() {
  twai_status_info_t s;
  if (twai_get_status_info(&s) != ESP_OK) return;
  Serial.printf("busz: allapot=%d tx_err=%lu rx_err=%lu bus_err=%lu\n", (int)s.state,
                (unsigned long)s.tx_error_counter, (unsigned long)s.rx_error_counter,
                (unsigned long)s.bus_error_count);
}

// Kérés küldése és a hozzá tartozó (azonos ID, azonos kód) válasz megvárása.
static bool request(const mks::Frame &req, mks::Frame &reply) {
  if (!canReady()) return false;

  twai_message_t tx = {};
  while (twai_receive(&tx, 0) == ESP_OK) {}  // régi keretek eldobása

  tx = {};
  tx.identifier = req.id;
  tx.data_length_code = req.len;
  memcpy(tx.data, req.data, req.len);
  printFrame("TX", req.id, req.data, req.len);
  if (twai_transmit(&tx, pdMS_TO_TICKS(20)) != ESP_OK) {
    Serial.println("Küldési hiba.");
    return false;
  }

  const uint32_t start = millis();
  while (millis() - start < REPLY_TIMEOUT_MS) {
    twai_message_t rx;
    if (twai_receive(&rx, pdMS_TO_TICKS(10)) != ESP_OK) continue;
    if (rx.extd || rx.rtr || rx.data_length_code > 8) continue;
    printFrame("RX", rx.identifier, rx.data, rx.data_length_code);
    if (rx.identifier != req.id || rx.data[0] != req.data[0]) continue;

    reply = {};
    reply.id = rx.identifier;
    reply.len = rx.data_length_code;
    memcpy(reply.data, rx.data, reply.len);
    if (mks::isValid(reply)) return true;
    Serial.println("Hibás CRC.");
  }
  Serial.println("Nincs válasz.");
  printBusStatus();
  return false;
}

static void queryByte(mks::Code code, const char *label, const uint8_t *payload = nullptr, size_t n = 0) {
  mks::Frame reply;
  uint8_t value;
  if (request(mks::makeFrame(MOTOR_ID, code, payload, n), reply) && mks::parseByte(reply, code, value))
    Serial.printf("%s: %u\n", label, value);
}

static void readEncoder() {
  mks::Frame reply;
  int64_t counts;
  if (request(mks::makeFrame(MOTOR_ID, mks::READ_ENCODER), reply) && mks::parseEncoder(reply, counts))
    Serial.printf("Enkoder: %lld (motortengely %.2f fok)\n", (long long)counts, counts * 360.0 / 16384.0);
}

static void printHelp() {
  Serial.println("s=allapot  p=enkoder  n=enable allapot  1=enable  0=disable  x=VESZSTOP  b=busz  h=sugo");
}

void setup() {
  Serial.begin(115200);
  delay(1500);  // USB CDC felállása
  if (!canBegin()) {
    Serial.println("TWAI indítási hiba.");
    while (true) delay(1000);
  }
  printHelp();
}

void loop() {
  if (!Serial.available()) return;
  const uint8_t on = 1, off = 0;
  switch (Serial.read()) {
    case 's': queryByte(mks::QUERY_STATUS, "Futasi allapot"); break;
    case 'p': readEncoder(); break;
    case 'n': queryByte(mks::READ_ENABLE, "Engedelyezve"); break;
    case '1': queryByte(mks::SET_ENABLE, "Enable eredmeny", &on, 1); break;
    case '0': queryByte(mks::SET_ENABLE, "Disable eredmeny", &off, 1); break;
    case 'x': queryByte(mks::EMERGENCY_STOP, "Stop eredmeny"); break;
    case 'b': printBusStatus(); break;
    case 'h': printHelp(); break;
    default: break;
  }
}
