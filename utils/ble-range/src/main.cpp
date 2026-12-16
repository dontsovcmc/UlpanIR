// Измеритель дальности Bluetooth на ESP32-C6 Super Mini.
//
// Подключается к двум BLE HID-устройствам сразу (наш пульт в режиме «Bluetooth», селфи-кнопки) и на каждое
// нажатие пишет в USB строку JSON с RSSI связи. Команды и события — ../README.md, «Протокол».
// Страница ../web/index.html шлёт команды и показывает лог через Web Serial.

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLESecurity.h>

#include "host/ble_gap.h"
#include "host/ble_store.h"

namespace {

const int SLOTS = 2;           // два пульта разом (CONFIG_BT_NIMBLE_MAX_CONNECTIONS = 3 в ядре)
const uint32_t RSSI_MS = 1000;  // живой RSSI каждого подключённого раз в секунду
const uint32_t CONNECT_MS = 10000;
const uint32_t SECURE_MS = 15000;  // сопряжение «Just Works» с новой кнопкой — несколько секунд
const BLEUUID HID_SERVICE((uint16_t)0x1812);
const BLEUUID HID_REPORT((uint16_t)0x2A4D);

struct Slot {
  BLEClient *client = nullptr;
  String addr, name;
  int reports = 0;
  bool up = false;
  volatile bool lost = false;  // отключился: выставляет стек, сообщает loop()
};
Slot slots[SLOTS];

struct Report {  // уведомление из задачи стека → loop(): RSSI читаем вне колбэка стека
  uint8_t slot;
  uint8_t len;
  uint16_t handle;
  uint32_t t;
  uint8_t data[20];
};
QueueHandle_t reports;

struct Found {  // результат последнего поиска: тип адреса нужен для подключения
  String addr;
  uint8_t type;
  String name;
};
Found found[32];
int found_n = 0;

// ---- вывод ----
String jstr(const String &s) {
  String o = "\"";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') o += '\\', o += c;
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o + "\"";
}

void connected_event(int i) {
  Slot &s = slots[i];
  Serial.printf("{\"ev\":\"connected\",\"slot\":%d,\"addr\":%s,\"name\":%s,\"reports\":%d,\"rssi\":%d}\n", i,
                jstr(s.addr).c_str(), jstr(s.name).c_str(), s.reports, s.client->getRssi());
}

// Страницу перезагрузили или переподключили USB, а связи с пультами живы — сообщаем о них после hello
void hello() {
  Serial.printf("{\"ev\":\"hello\",\"fw\":\"%s\",\"slots\":%d}\n", FW_VERSION, SLOTS);
  for (int i = 0; i < SLOTS; i++)
    if (slots[i].up) connected_event(i);
}

void error(const String &msg, const String &addr = "") {
  Serial.printf("{\"ev\":\"error\",\"msg\":%s,\"addr\":%s}\n", jstr(msg).c_str(), jstr(addr).c_str());
}

int slot_of(BLEClient *c) {
  for (int i = 0; i < SLOTS; i++)
    if (slots[i].client == c) return i;
  return -1;
}

int slot_by_addr(const String &addr) {
  for (int i = 0; i < SLOTS; i++)
    if (slots[i].up && slots[i].addr.equalsIgnoreCase(addr)) return i;
  return -1;
}

// ---- стек BLE ----
class Callbacks : public BLEClientCallbacks {
  void onConnect(BLEClient *) override {}
  void onDisconnect(BLEClient *c) override {
    int i = slot_of(c);
    if (i >= 0) slots[i].lost = true;
  }
};
Callbacks callbacks;

void on_report(BLERemoteCharacteristic *ch, uint8_t *data, size_t len, bool) {
  int i = slot_of(ch->getRemoteService()->getClient());
  if (i < 0) return;
  Report r{};
  r.slot = (uint8_t)i;
  r.handle = ch->getHandle();
  r.t = millis();
  r.len = (uint8_t)(len < sizeof(r.data) ? len : sizeof(r.data));
  memcpy(r.data, data, r.len);
  xQueueSend(reports, &r, 0);  // очередь полна — нажатие теряется, а не блокирует стек
}

// Шифрование своей связи. BLESecurity ядра держит один флаг «уже начато» на все связи и ждёт без срока —
// со вторым пультом оно зависает или не начинает сопряжение. Поэтому сами: по handle связи, с таймаутом.
bool encrypted(uint16_t conn) {
  ble_gap_conn_desc d;
  return ble_gap_conn_find(conn, &d) == 0 && d.sec_state.encrypted;
}

bool secure(BLEClient *c) {
  uint16_t conn = c->getConnId();
  for (int attempt = 0; attempt < 2; attempt++) {  // вторая попытка: стек стёр устаревший ключ (кнопку сбросили)
    if (encrypted(conn)) return true;
    int rc = ble_gap_security_initiate(conn);
    if (rc != 0 && rc != BLE_HS_EALREADY) return false;
    for (uint32_t t0 = millis(); millis() - t0 < SECURE_MS && c->isConnected();) {
      if (encrypted(conn)) return true;
      delay(20);
    }
    if (!c->isConnected()) return false;
  }
  return encrypted(conn);
}

// ---- команды ----
void cmd_scan(int seconds) {
  BLEScan *scan = BLEDevice::getScan();
  scan->setActiveScan(true);  // имя часто приходит только в ответе на сканирование
  scan->clearResults();
  BLEScanResults *res = scan->start(seconds, false);
  found_n = 0;
  int n = res ? res->getCount() : 0;
  for (int k = 0; k < n && found_n < 32; k++) {
    BLEAdvertisedDevice d = res->getDevice(k);
    bool hid = d.isAdvertisingService(HID_SERVICE) ||
               (d.haveAppearance() && d.getAppearance() >= 0x03C0 && d.getAppearance() <= 0x03CF);
    Found &f = found[found_n++];
    f.addr = d.getAddress().toString();
    f.type = d.getAddressType();
    f.name = d.haveName() ? d.getName() : "";
    Serial.printf("{\"ev\":\"found\",\"addr\":%s,\"name\":%s,\"rssi\":%d,\"hid\":%s}\n", jstr(f.addr).c_str(),
                  jstr(f.name).c_str(), d.getRSSI(), hid ? "true" : "false");
  }
  scan->clearResults();
  Serial.printf("{\"ev\":\"scan_done\",\"count\":%d}\n", found_n);
}

void cmd_connect(const String &addr) {
  if (slot_by_addr(addr) >= 0) return error("уже подключено", addr);
  int i = -1;
  for (int k = 0; k < SLOTS && i < 0; k++)
    if (!slots[k].up) i = k;
  if (i < 0) return error("подключить можно только два — сначала отключите одно", addr);
  const Found *f = nullptr;
  for (int k = 0; k < found_n && !f; k++)
    if (found[k].addr.equalsIgnoreCase(addr)) f = &found[k];
  if (!f) return error("пропало из списка — нажмите «Найти» ещё раз", addr);

  Slot &s = slots[i];
  if (!s.client) {
    s.client = BLEDevice::createClient();
    s.client->setClientCallbacks(&callbacks);
  }
  Serial.printf("{\"ev\":\"connecting\",\"slot\":%d,\"addr\":%s}\n", i, jstr(addr).c_str());
  s.lost = false;
  if (!s.client->connect(BLEAddress(f->addr, f->type), f->type, CONNECT_MS)) return error("не подключилось: проверьте, что кнопка включена и рядом, а на телефоне, с которым она сопряжена, выключен Bluetooth", addr);
  // HID отдаёт нажатия только по шифрованной связи: сопряжение «Just Works», ключи — в NVS
  if (!secure(s.client)) {
    s.client->disconnect();
    return error("сопряжение не прошло: нажмите «Забыть сопряжения» и подключите заново. Не поможет — сбросьте сопряжения на самой кнопке", addr);
  }
  // клиент слота переиспользуется, а службы прошлого устройства в нём закешированы — ищем заново
  s.client->getServices();
  BLERemoteService *svc = s.client->getService(HID_SERVICE);
  if (!svc) {
    s.client->disconnect();
    return error("это не кнопка: устройство не умеет присылать нажатия", addr);
  }
  int n = 0;
  for (auto &kv : *svc->getCharacteristicsByHandle()) {
    BLERemoteCharacteristic *ch = kv.second;
    if (ch->getUUID().equals(HID_REPORT) && ch->canNotify()) {
      ch->registerForNotify(on_report);
      n++;
    }
  }
  if (n == 0) {
    s.client->disconnect();
    return error("кнопка не присылает нажатия — такую модель приёмник не поддерживает", addr);
  }
  s.addr = f->addr;
  s.name = f->name;
  s.reports = n;
  s.up = true;
  connected_event(i);
}

void cmd_disconnect(const String &addr) {
  int i = slot_by_addr(addr);
  if (i < 0) return error("уже отключено", addr);
  slots[i].client->disconnect();  // событие disconnected придёт из loop()
}

void cmd_forget() {
  for (int i = 0; i < SLOTS; i++)
    if (slots[i].up) slots[i].client->disconnect();
  ble_store_clear();
  Serial.println("{\"ev\":\"forgot\"}");
}

void command(String line) {
  line.trim();
  int sp = line.indexOf(' ');
  String cmd = sp < 0 ? line : line.substring(0, sp);
  String arg = sp < 0 ? "" : line.substring(sp + 1);
  arg.trim();
  if (cmd == "hello") hello();
  else if (cmd == "scan") cmd_scan(arg.length() ? constrain(arg.toInt(), 1, 30) : 5);
  else if (cmd == "connect") cmd_connect(arg);
  else if (cmd == "disconnect") cmd_disconnect(arg);
  else if (cmd == "forget") cmd_forget();
  else if (cmd.length()) error("приёмник не понял команду «" + cmd + "»: страница новее прошивки — прошейте приёмник заново");
}

}  // namespace

void setup() {
  Serial.begin(115200);
  reports = xQueueCreate(32, sizeof(Report));
  BLEDevice::init("UlpanIR range");
  BLESecurity::setAuthenticationMode(true, false, true);  // сопряжение с сохранением, без PIN
  BLESecurity::setCapability(ESP_IO_CAP_NONE);
  BLESecurity::setForceAuthentication(false);  // шифруем сами, по своей связи: secure()
  hello();
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (line.length()) command(line);
      line = "";
    } else if (line.length() < 120) {
      line += c;
    }
  }

  Report r;
  while (xQueueReceive(reports, &r, 0) == pdTRUE) {
    Slot &s = slots[r.slot];
    int rssi = s.up ? s.client->getRssi() : 0;  // RSSI той же связи сразу после нажатия
    char hex[3 * sizeof(r.data) + 1] = "";
    for (int k = 0; k < r.len; k++) sprintf(hex + 3 * k, k ? " %02x" : "%02x", r.data[k]);
    Serial.printf("{\"ev\":\"key\",\"slot\":%d,\"addr\":%s,\"t\":%lu,\"rssi\":%d,\"h\":%u,\"data\":\"%s\"}\n", r.slot,
                  jstr(s.addr).c_str(), (unsigned long)r.t, rssi, r.handle, hex);
  }

  for (int i = 0; i < SLOTS; i++) {
    Slot &s = slots[i];
    if (s.up && (s.lost || !s.client->isConnected())) {
      s.up = false;
      s.lost = false;
      Serial.printf("{\"ev\":\"disconnected\",\"slot\":%d,\"addr\":%s}\n", i, jstr(s.addr).c_str());
    }
  }

  static uint32_t last_rssi = 0;
  if (millis() - last_rssi >= RSSI_MS) {
    last_rssi = millis();
    for (int i = 0; i < SLOTS; i++)
      if (slots[i].up)
        Serial.printf("{\"ev\":\"rssi\",\"slot\":%d,\"addr\":%s,\"rssi\":%d}\n", i, jstr(slots[i].addr).c_str(),
                      slots[i].client->getRssi());
  }
  delay(5);
}
