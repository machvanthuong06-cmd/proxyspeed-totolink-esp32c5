/*
 * ============================================================================
 *  ProxySpeed TOTOLINK-OS v1.1.0 for ESP32-C5 (Dual-Band 2.4GHz / 5GHz Wi-Fi 6)
 *  Chức năng: Thu & phát lại Wi-Fi (AP+STA Repeater + NAPT NAT Router)
 *  Tính năng Web nâng cao:
 *    - Nâng cấp Web UI nóng (LittleFS) trực tiếp từ GitHub / Upload .html
 *    - Tự động fallback về giao diện PROGMEM gốc nếu xóa /web_ui.html
 *    - Kiểm tra & cập nhật Firmware OTA (.bin) qua GitHub Releases
 *    - Nhật ký hệ thống (System Log), Kiểm tra Internet/DNS (Diagnostics)
 *    - Chỉnh công suất phát Wi-Fi (TX Power) & Lịch tự khởi động lại
 *  Tên miền : proxyspeed.click (Cloudflare DNS + GitHub Pages + OTA)
 *
 *  Yêu cầu Arduino IDE:
 *    - Espressif esp32 Board Package >= 3.2.0 (đã phát hiện 3.3.12 trên máy!)
 *    - Board: ESP32C5 Dev Module
 *    - Partition Scheme: Default 4MB with spiffs (hoặc phân vùng có OTA + SPIFFS/LittleFS)
 *    - KHÔNG cần cài thêm bất kỳ thư viện ngoài nào!
 * ============================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <Update.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#include <esp_wifi.h>
#include <esp_wifi_ap_get_sta_list.h>
#include <esp_system.h>

#include "config.h"
#include "web_ui.h"

// ---------------------- Kiểu dữ liệu cấu hình ----------------------
struct DeviceConfig {
  // Thu sóng (STA)
  String staSsid;
  String staPass;
  bool staAutoReconnect;

  // Phát sóng (AP)
  String apSsid;
  String apPass;
  uint8_t apChannel;
  uint8_t apMaxConn;
  bool apHidden;
  bool naptEnabled;

  // Vô tuyến (ESP32-C5)
  uint8_t bandMode;        // 0=Auto, 1=2.4GHz Only, 2=5GHz Only
  uint8_t txPowerDbm;      // 2..20 dBm
  uint16_t autoRebootHours;// 0=Tắt

  // Đăng nhập quản trị
  String adminUser;
  String adminPass;

  // GitHub / OTA / Web Upgrade
  String githubOwner;
  String githubRepo;
  String otaUrl;
  String webUiUrl;
  String webUiVersion;
};

// ---------------------- Biến toàn cục ----------------------
Preferences prefs;
WebServer server(HTTP_PORT);
DNSServer dnsServer;
DeviceConfig cfg;

bool littleFsReady = false;
bool dnsPortalActive = false;
bool naptActive = false;
bool staConnecting = false;
unsigned long staConnectStartMs = 0;
unsigned long lastStaRetryMs = 0;
unsigned long rebootScheduledAt = 0;

// Session đăng nhập
String activeToken = "";
unsigned long tokenCreatedAt = 0;

// Kết quả kiểm tra OTA gần nhất
String otaLatestVersion = "";
String otaLatestWebVersion = "";
String otaBinUrl = "";
String otaWebUrl = "";
String otaReleaseNotes = "";
String otaLastStatus = "Chưa kiểm tra";

// Nhật ký hệ thống (ring buffer)
String logBuf[LOG_MAX_ENTRIES];
int logHead = 0;
int logCount = 0;

// ---------------------- Tiện ích Log, JSON & Chuỗi ----------------------
String formatUptime(unsigned long sec) {
  unsigned long h = sec / 3600UL;
  unsigned long m = (sec % 3600UL) / 60UL;
  unsigned long s = sec % 60UL;
  char buf[20];
  snprintf(buf, sizeof(buf), "%02lu:%02lu:%02lu", h, m, s);
  return String(buf);
}

void addLog(const String& msg) {
  String entry = "[" + formatUptime(millis() / 1000UL) + "] " + msg;
  logBuf[logHead] = entry;
  logHead = (logHead + 1) % LOG_MAX_ENTRIES;
  if (logCount < LOG_MAX_ENTRIES) logCount++;
  Serial.println(entry);
}

String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    switch (c) {
      case '\"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<uint8_t>(c) < 0x20) {
          char buf[8];
          snprintf(buf, sizeof(buf), "\\u%04x", static_cast<uint8_t>(c));
          out += buf;
        } else {
          out += c;
        }
        break;
    }
  }
  return out;
}

String extractJsonString(const String& json, const String& key) {
  String pattern = "\"" + key + "\"";
  int keyPos = json.indexOf(pattern);
  if (keyPos < 0) return "";
  int colonPos = json.indexOf(':', keyPos + pattern.length());
  if (colonPos < 0) return "";
  int startQuote = json.indexOf('"', colonPos + 1);
  if (startQuote < 0) return "";
  String val;
  bool esc = false;
  for (size_t i = startQuote + 1; i < json.length(); i++) {
    char c = json[i];
    if (esc) {
      if (c == 'n') val += '\n';
      else if (c == 'r') val += '\r';
      else if (c == 't') val += '\t';
      else val += c;
      esc = false;
    } else if (c == '\\') {
      esc = true;
    } else if (c == '"') {
      break;
    } else {
      val += c;
    }
  }
  return val;
}

int rssiToPercent(int rssi) {
  if (rssi <= -100) return 0;
  if (rssi >= -50) return 100;
  return 2 * (rssi + 100);
}

const char* channelToBand(int ch) {
  if (ch >= 1 && ch <= 14) return "2.4G";
  if (ch >= 32) return "5G";
  return "?";
}

const char* authModeName(wifi_auth_mode_t mode) {
  switch (mode) {
    case WIFI_AUTH_OPEN: return "OPEN";
    case WIFI_AUTH_WEP: return "WEP";
    case WIFI_AUTH_WPA_PSK: return "WPA";
    case WIFI_AUTH_WPA2_PSK: return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK: return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2-Ent";
    case WIFI_AUTH_WPA3_PSK: return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK: return "WPA2/WPA3";
    default: return "SECURED";
  }
}

const char* bandModeLabel(uint8_t bm) {
  switch (bm) {
    case 1: return "2.4 GHz";
    case 2: return "5 GHz";
    default: return "Auto (2.4G/5G)";
  }
}

// ---------------------- CORS & Response Helper ----------------------
void sendCorsHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type, Authorization, X-Auth-Token");
}

void sendJson(int code, const String& body) {
  sendCorsHeaders();
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json; charset=utf-8", body);
}

void handleOptions() {
  sendCorsHeaders();
  server.send(204);
}

// ---------------------- Xác thực đăng nhập ----------------------
String generateToken() {
  char buf[33];
  snprintf(buf, sizeof(buf), "%08lx%08lx%08lx%08lx",
           (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());
  return String(buf);
}

String getRequestToken() {
  if (server.hasHeader("X-Auth-Token")) return server.header("X-Auth-Token");
  if (server.hasHeader("Authorization")) {
    String auth = server.header("Authorization");
    if (auth.startsWith("Bearer ")) return auth.substring(7);
  }
  if (server.hasArg("token")) return server.arg("token");
  if (server.hasHeader("Cookie")) {
    String cookie = server.header("Cookie");
    int idx = cookie.indexOf("ps_token=");
    if (idx >= 0) {
      int end = cookie.indexOf(';', idx);
      if (end < 0) end = cookie.length();
      return cookie.substring(idx + 9, end);
    }
  }
  return "";
}

bool isAuthenticated() {
  if (activeToken.length() == 0) return false;
  if (millis() - tokenCreatedAt > SESSION_TIMEOUT_MS) {
    activeToken = "";
    return false;
  }
  String tok = getRequestToken();
  return tok.length() > 0 && tok == activeToken;
}

bool requireAuth() {
  if (!isAuthenticated()) {
    sendJson(401, "{\"ok\":false,\"error\":\"Chưa đăng nhập hoặc phiên đã hết hạn\"}");
    return false;
  }
  tokenCreatedAt = millis();
  return true;
}

// ---------------------- LittleFS & Web UI Upgrade ----------------------
bool hasCustomWebUi() {
  if (!littleFsReady) return false;
  if (!LittleFS.exists(WEB_UI_FS_PATH)) return false;
  File f = LittleFS.open(WEB_UI_FS_PATH, "r");
  if (!f) return false;
  size_t sz = f.size();
  f.close();
  return sz > 500;
}

size_t getCustomWebUiSize() {
  if (!littleFsReady || !LittleFS.exists(WEB_UI_FS_PATH)) return 0;
  File f = LittleFS.open(WEB_UI_FS_PATH, "r");
  if (!f) return 0;
  size_t sz = f.size();
  f.close();
  return sz;
}

// ---------------------- Lưu / Đọc cấu hình NVS ----------------------
void loadConfig() {
  prefs.begin("proxyspeed", true);
  cfg.staSsid          = prefs.getString("sta_ssid", "");
  cfg.staPass          = prefs.getString("sta_pass", "");
  cfg.staAutoReconnect = prefs.getBool("sta_auto", true);

  cfg.apSsid           = prefs.getString("ap_ssid", DEFAULT_AP_SSID);
  cfg.apPass           = prefs.getString("ap_pass", DEFAULT_AP_PASS);
  cfg.apChannel        = prefs.getUChar("ap_ch", DEFAULT_AP_CHANNEL);
  cfg.apMaxConn        = prefs.getUChar("ap_max", DEFAULT_AP_MAX_CONN);
  cfg.apHidden         = prefs.getBool("ap_hide", DEFAULT_AP_HIDDEN);
  cfg.naptEnabled      = prefs.getBool("napt_en", DEFAULT_NAPT_EN);

  cfg.bandMode         = prefs.getUChar("band_mode", 0);
  cfg.txPowerDbm       = prefs.getUChar("tx_pwr", DEFAULT_TX_POWER_DBM);
  cfg.autoRebootHours  = prefs.getUShort("auto_rbt", DEFAULT_AUTO_REBOOT);

  cfg.adminUser        = prefs.getString("adm_user", DEFAULT_ADMIN_USER);
  cfg.adminPass        = prefs.getString("adm_pass", DEFAULT_ADMIN_PASS);

  cfg.githubOwner      = prefs.getString("gh_owner", GITHUB_OWNER);
  cfg.githubRepo       = prefs.getString("gh_repo", GITHUB_REPO);
  cfg.otaUrl           = prefs.getString("ota_url", OTA_MANIFEST_URL);
  cfg.webUiUrl         = prefs.getString("web_url", WEB_UI_UPDATE_URL);
  cfg.webUiVersion     = prefs.getString("web_ver", WEB_UI_VERSION);
  prefs.end();

  if (cfg.apSsid.length() == 0) cfg.apSsid = DEFAULT_AP_SSID;
  if (cfg.apMaxConn < 1 || cfg.apMaxConn > 10) cfg.apMaxConn = DEFAULT_AP_MAX_CONN;
  if (cfg.bandMode > 2) cfg.bandMode = 0;
  if (cfg.txPowerDbm < 2 || cfg.txPowerDbm > 20) cfg.txPowerDbm = DEFAULT_TX_POWER_DBM;
  if (cfg.adminUser.length() == 0) cfg.adminUser = DEFAULT_ADMIN_USER;
  if (cfg.adminPass.length() == 0) cfg.adminPass = DEFAULT_ADMIN_PASS;
  if (cfg.webUiUrl.length() == 0) cfg.webUiUrl = WEB_UI_UPDATE_URL;
  if (cfg.otaUrl.length() == 0) cfg.otaUrl = OTA_MANIFEST_URL;
}

void saveConfig() {
  prefs.begin("proxyspeed", false);
  prefs.putString("sta_ssid", cfg.staSsid);
  prefs.putString("sta_pass", cfg.staPass);
  prefs.putBool("sta_auto", cfg.staAutoReconnect);

  prefs.putString("ap_ssid", cfg.apSsid);
  prefs.putString("ap_pass", cfg.apPass);
  prefs.putUChar("ap_ch", cfg.apChannel);
  prefs.putUChar("ap_max", cfg.apMaxConn);
  prefs.putBool("ap_hide", cfg.apHidden);
  prefs.putBool("napt_en", cfg.naptEnabled);

  prefs.putUChar("band_mode", cfg.bandMode);
  prefs.putUChar("tx_pwr", cfg.txPowerDbm);
  prefs.putUShort("auto_rbt", cfg.autoRebootHours);

  prefs.putString("adm_user", cfg.adminUser);
  prefs.putString("adm_pass", cfg.adminPass);

  prefs.putString("gh_owner", cfg.githubOwner);
  prefs.putString("gh_repo", cfg.githubRepo);
  prefs.putString("ota_url", cfg.otaUrl);
  prefs.putString("web_url", cfg.webUiUrl);
  prefs.putString("web_ver", cfg.webUiVersion);
  prefs.end();
}

void factoryResetConfig() {
  prefs.begin("proxyspeed", false);
  prefs.clear();
  prefs.end();
  if (littleFsReady && LittleFS.exists(WEB_UI_FS_PATH)) {
    LittleFS.remove(WEB_UI_FS_PATH);
  }
}

// ---------------------- Quản lý Wi-Fi Dual-Band & NAPT ----------------------
void applyBandMode(uint8_t mode) {
#if defined(SOC_WIFI_SUPPORT_5G) || defined(CONFIG_IDF_TARGET_ESP32C5)
  wifi_band_mode_t bm = WIFI_BAND_MODE_AUTO;
  if (mode == 1) bm = WIFI_BAND_MODE_2G_ONLY;
  else if (mode == 2) bm = WIFI_BAND_MODE_5G_ONLY;

  bool ok = WiFi.setBandMode(bm);
  addLog(String("[WiFi] BandMode ") + bandModeLabel(mode) + (ok ? " -> OK" : " -> FAIL"));
#else
  addLog("[WiFi] Chip hiện tại chỉ hỗ trợ 2.4 GHz");
#endif
}

void applyTxPower(uint8_t dbm) {
  if (dbm < 2) dbm = 2;
  if (dbm > 20) dbm = 20;
  int8_t quarterDbm = static_cast<int8_t>(dbm * 4);
  esp_err_t err = esp_wifi_set_max_tx_power(quarterDbm);
  addLog(String("[RF] TX Power = ") + dbm + " dBm -> " + (err == ESP_OK ? "OK" : "ERR"));
}

void startCaptiveDns() {
  if (!dnsPortalActive) {
    dnsServer.start(DNS_PORT, "*", AP_IP_ADDR);
    dnsPortalActive = true;
    addLog("[DNS] Bật Captive Portal DNS (chế độ cài đặt)");
  }
}

void stopCaptiveDns() {
  if (dnsPortalActive) {
    dnsServer.stop();
    dnsPortalActive = false;
    addLog("[DNS] Tắt Captive Portal DNS (ưu tiên Internet NAPT)");
  }
}

void startSoftAP() {
  WiFi.AP.begin();
  WiFi.AP.config(AP_IP_ADDR, AP_GATEWAY_ADDR, AP_SUBNET_MASK, AP_LEASE_START, AP_DEFAULT_DNS);

  const char* passPtr = (cfg.apPass.length() >= 8) ? cfg.apPass.c_str() : NULL;
  bool ok = WiFi.AP.create(
    cfg.apSsid.c_str(),
    passPtr,
    cfg.apChannel > 0 ? cfg.apChannel : 1,
    cfg.apHidden ? 1 : 0,
    cfg.apMaxConn
  );

  if (ok) {
    WiFi.AP.waitStatusBits(ESP_NETIF_STARTED_BIT, 1500);
    addLog("[AP] Phát Wi-Fi: " + cfg.apSsid + " | IP: " + WiFi.softAPIP().toString());
  } else {
    addLog("[AP] Khởi tạo SoftAP thất bại!");
  }
}

void connectSTA() {
  if (cfg.staSsid.length() == 0) {
    addLog("[STA] Chưa cấu hình mạng gốc");
    return;
  }
  addLog("[STA] Đang kết nối tới: " + cfg.staSsid);
  staConnecting = true;
  staConnectStartMs = millis();
  WiFi.setAutoReconnect(cfg.staAutoReconnect);
  WiFi.begin(cfg.staSsid.c_str(), cfg.staPass.c_str());
}

void updateNaptState(bool enable) {
  if (enable && cfg.naptEnabled && WiFi.status() == WL_CONNECTED) {
    bool ok = WiFi.AP.enableNAPT(true);
    naptActive = ok;
    addLog(String("[NAPT] Chia sẻ Internet: ") + (ok ? "BẬT" : "THẤT BẠI"));
    if (ok) stopCaptiveDns();
  } else {
    WiFi.AP.enableNAPT(false);
    naptActive = false;
    addLog("[NAPT] Đã tắt chia sẻ Internet");
    if (WiFi.status() != WL_CONNECTED) startCaptiveDns();
  }
}

void onNetworkEvent(arduino_event_id_t event, arduino_event_info_t info) {
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      staConnecting = false;
      addLog("[STA] Có IP: " + WiFi.localIP().toString() + " | CH " + String(WiFi.channel()));
      updateNaptState(true);
      break;

    case ARDUINO_EVENT_WIFI_STA_LOST_IP:
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      addLog("[STA] Mất kết nối (reason=" + String(info.wifi_sta_disconnected.reason) + ")");
      updateNaptState(false);
      break;

    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
      addLog("[AP] Thiết bị mới nhận IP: " + IPAddress(info.wifi_ap_staipassigned.ip.addr).toString());
      break;

    default:
      break;
  }
}

// ---------------------- REST API Handlers ----------------------
void handleRoot() {
  sendCorsHeaders();
  server.sendHeader("Cache-Control", "no-cache");
  if (hasCustomWebUi()) {
    File f = LittleFS.open(WEB_UI_FS_PATH, "r");
    if (f) {
      server.streamFile(f, "text/html; charset=utf-8");
      f.close();
      return;
    }
  }
  server.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML);
}

void handleCaptiveRedirect() {
  if (dnsPortalActive) {
    server.sendHeader("Location", String("http://") + AP_IP_ADDR.toString() + "/", true);
    server.send(302, "text/plain", "");
  } else {
    handleRoot();
  }
}

void handleApiInfo() {
  String json = "{";
  json += "\"ok\":true,";
  json += "\"name\":\"" + jsonEscape(FW_NAME) + "\",";
  json += "\"model\":\"" + jsonEscape(FW_MODEL) + "\",";
  json += "\"version\":\"" + jsonEscape(FW_VERSION) + "\",";
  json += "\"web_version\":\"" + jsonEscape(hasCustomWebUi() ? cfg.webUiVersion : WEB_UI_VERSION) + "\",";
  json += "\"web_source\":\"" + String(hasCustomWebUi() ? "littlefs" : "builtin") + "\",";
  json += "\"domain\":\"" + jsonEscape(CUSTOM_DOMAIN) + "\",";
  json += "\"mdns\":\"" + jsonEscape(String(MDNS_HOSTNAME) + ".local") + "\",";
  json += "\"ap_ip\":\"" + WiFi.softAPIP().toString() + "\",";
  json += "\"sta_connected\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + ",";
  json += "\"napt\":" + String(naptActive ? "true" : "false") + ",";
#if defined(SOC_WIFI_SUPPORT_5G) || defined(CONFIG_IDF_TARGET_ESP32C5)
  json += "\"dual_band\":true";
#else
  json += "\"dual_band\":false";
#endif
  json += "}";
  sendJson(200, json);
}

void handleApiLogin() {
  String user = server.arg("username");
  String pass = server.arg("password");
  if (user == cfg.adminUser && pass == cfg.adminPass) {
    activeToken = generateToken();
    tokenCreatedAt = millis();
    addLog("[AUTH] Đăng nhập thành công: " + user);
    sendCorsHeaders();
    server.sendHeader("Set-Cookie", "ps_token=" + activeToken + "; Path=/; SameSite=Lax");
    server.send(200, "application/json; charset=utf-8",
                "{\"ok\":true,\"token\":\"" + activeToken + "\",\"user\":\"" + jsonEscape(cfg.adminUser) + "\"}");
  } else {
    addLog("[AUTH] Đăng nhập sai cho tài khoản: " + user);
    sendJson(401, "{\"ok\":false,\"error\":\"Sai tài khoản hoặc mật khẩu\"}");
  }
}

void handleApiLogout() {
  activeToken = "";
  sendCorsHeaders();
  server.sendHeader("Set-Cookie", "ps_token=; Path=/; Max-Age=0");
  server.send(200, "application/json; charset=utf-8", "{\"ok\":true}");
}

void handleApiStatus() {
  if (!requireAuth()) return;

  bool staConn = (WiFi.status() == WL_CONNECTED);
  int staRssi = staConn ? WiFi.RSSI() : -100;
  int staCh = staConn ? WiFi.channel() : 0;

  wifi_sta_list_t staList;
  memset(&staList, 0, sizeof(staList));
  esp_wifi_ap_get_sta_list(&staList);

  String json = "{";
  json += "\"ok\":true,";
  json += "\"model\":\"" + jsonEscape(FW_MODEL) + "\",";
  json += "\"version\":\"" + jsonEscape(FW_VERSION) + "\",";
  json += "\"domain\":\"" + jsonEscape(CUSTOM_DOMAIN) + "\",";
  json += "\"mdns\":\"" + jsonEscape(String(MDNS_HOSTNAME) + ".local") + "\",";
  json += "\"uptime_sec\":" + String(millis() / 1000UL) + ",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"total_heap\":" + String(ESP.getHeapSize()) + ",";
  json += "\"cpu_mhz\":" + String(ESP.getCpuFreqMHz()) + ",";
  json += "\"chip_model\":\"" + jsonEscape(ESP.getChipModel()) + "\",";
  json += "\"band_mode\":" + String(cfg.bandMode) + ",";
  json += "\"band_label\":\"" + jsonEscape(bandModeLabel(cfg.bandMode)) + "\",";
  json += "\"tx_power\":" + String(cfg.txPowerDbm) + ",";
  json += "\"auto_reboot_hours\":" + String(cfg.autoRebootHours) + ",";
#if defined(SOC_WIFI_SUPPORT_5G) || defined(CONFIG_IDF_TARGET_ESP32C5)
  json += "\"dual_band\":true,";
#else
  json += "\"dual_band\":false,";
#endif

  // STA status
  json += "\"sta\":{";
  json += "\"connected\":" + String(staConn ? "true" : "false") + ",";
  json += "\"connecting\":" + String(staConnecting ? "true" : "false") + ",";
  json += "\"ssid\":\"" + jsonEscape(staConn ? WiFi.SSID() : cfg.staSsid) + "\",";
  json += "\"ip\":\"" + (staConn ? WiFi.localIP().toString() : String("0.0.0.0")) + "\",";
  json += "\"gateway\":\"" + (staConn ? WiFi.gatewayIP().toString() : String("0.0.0.0")) + "\",";
  json += "\"dns\":\"" + (staConn ? WiFi.dnsIP(0).toString() : String("0.0.0.0")) + "\",";
  json += "\"mask\":\"" + (staConn ? WiFi.subnetMask().toString() : String("0.0.0.0")) + "\",";
  json += "\"mac\":\"" + WiFi.macAddress() + "\",";
  json += "\"bssid\":\"" + (staConn ? WiFi.BSSIDstr() : String("")) + "\",";
  json += "\"rssi\":" + String(staConn ? staRssi : 0) + ",";
  json += "\"quality\":" + String(staConn ? rssiToPercent(staRssi) : 0) + ",";
  json += "\"channel\":" + String(staCh) + ",";
  json += "\"band\":\"" + String(staConn ? channelToBand(staCh) : "-") + "\",";
  json += "\"auto_reconnect\":" + String(cfg.staAutoReconnect ? "true" : "false");
  json += "},";

  // AP status
  json += "\"ap\":{";
  json += "\"ssid\":\"" + jsonEscape(cfg.apSsid) + "\",";
  json += "\"has_pass\":" + String(cfg.apPass.length() >= 8 ? "true" : "false") + ",";
  json += "\"ip\":\"" + WiFi.softAPIP().toString() + "\",";
  json += "\"mac\":\"" + WiFi.softAPmacAddress() + "\",";
  json += "\"channel\":" + String(cfg.apChannel) + ",";
  json += "\"max_conn\":" + String(cfg.apMaxConn) + ",";
  json += "\"hidden\":" + String(cfg.apHidden ? "true" : "false") + ",";
  json += "\"clients\":" + String(staList.num) + ",";
  json += "\"napt_enabled\":" + String(cfg.naptEnabled ? "true" : "false") + ",";
  json += "\"napt_active\":" + String(naptActive ? "true" : "false") + ",";
  json += "\"captive_dns\":" + String(dnsPortalActive ? "true" : "false");
  json += "},";

  // Web UI / LittleFS info
  json += "\"web\":{";
  json += "\"ready\":" + String(littleFsReady ? "true" : "false") + ",";
  json += "\"custom\":" + String(hasCustomWebUi() ? "true" : "false") + ",";
  json += "\"source\":\"" + String(hasCustomWebUi() ? "LittleFS (đã nâng cấp)" : "PROGMEM (gốc)") + "\",";
  json += "\"version\":\"" + jsonEscape(hasCustomWebUi() ? cfg.webUiVersion : WEB_UI_VERSION) + "\",";
  json += "\"size\":" + String(getCustomWebUiSize()) + ",";
  json += "\"fs_used\":" + String(littleFsReady ? LittleFS.usedBytes() : 0) + ",";
  json += "\"fs_total\":" + String(littleFsReady ? LittleFS.totalBytes() : 0) + ",";
  json += "\"update_url\":\"" + jsonEscape(cfg.webUiUrl) + "\"";
  json += "},";

  // GitHub / OTA info
  json += "\"github\":{";
  json += "\"owner\":\"" + jsonEscape(cfg.githubOwner) + "\",";
  json += "\"repo\":\"" + jsonEscape(cfg.githubRepo) + "\",";
  json += "\"ota_url\":\"" + jsonEscape(cfg.otaUrl) + "\",";
  json += "\"latest_version\":\"" + jsonEscape(otaLatestVersion) + "\",";
  json += "\"latest_web_version\":\"" + jsonEscape(otaLatestWebVersion) + "\",";
  json += "\"bin_url\":\"" + jsonEscape(otaBinUrl) + "\",";
  json += "\"web_url\":\"" + jsonEscape(otaWebUrl) + "\",";
  json += "\"notes\":\"" + jsonEscape(otaReleaseNotes) + "\",";
  json += "\"status\":\"" + jsonEscape(otaLastStatus) + "\"";
  json += "}";

  json += "}";
  sendJson(200, json);
}

void handleApiScan() {
  if (!requireAuth()) return;

  addLog("[Scan] Quét mạng Wi-Fi 2.4GHz / 5GHz...");
  int n = WiFi.scanNetworks(false, false);
  String json = "{\"ok\":true,\"count\":" + String(n > 0 ? n : 0) + ",\"networks\":[";

  if (n > 0) {
    for (int i = 0; i < n; i++) {
      if (i > 0) json += ",";
      int ch = WiFi.channel(i);
      int rssi = WiFi.RSSI(i);
      wifi_auth_mode_t auth = WiFi.encryptionType(i);
      json += "{";
      json += "\"ssid\":\"" + jsonEscape(WiFi.SSID(i)) + "\",";
      json += "\"bssid\":\"" + WiFi.BSSIDstr(i) + "\",";
      json += "\"rssi\":" + String(rssi) + ",";
      json += "\"quality\":" + String(rssiToPercent(rssi)) + ",";
      json += "\"channel\":" + String(ch) + ",";
      json += "\"band\":\"" + String(channelToBand(ch)) + "\",";
      json += "\"auth\":\"" + String(authModeName(auth)) + "\",";
      json += "\"secure\":" + String(auth != WIFI_AUTH_OPEN ? "true" : "false");
      json += "}";
    }
  }
  json += "]}";
  WiFi.scanDelete();
  sendJson(200, json);
}

void handleApiClients() {
  if (!requireAuth()) return;

  wifi_sta_list_t staList;
  memset(&staList, 0, sizeof(staList));
  String json = "{\"ok\":true,\"clients\":[";

  if (esp_wifi_ap_get_sta_list(&staList) == ESP_OK) {
    wifi_sta_mac_ip_list_t ipList;
    memset(&ipList, 0, sizeof(ipList));
    esp_wifi_ap_get_sta_list_with_ip(&staList, &ipList);

    for (int i = 0; i < ipList.num; i++) {
      if (i > 0) json += ",";
      auto st = ipList.sta[i];
      char macBuf[18];
      snprintf(macBuf, sizeof(macBuf), "%02X:%02X:%02X:%02X:%02X:%02X",
               st.mac[0], st.mac[1], st.mac[2], st.mac[3], st.mac[4], st.mac[5]);
      char ipBuf[16];
      snprintf(ipBuf, sizeof(ipBuf), "%d.%d.%d.%d",
               ip4_addr1(&st.ip), ip4_addr2(&st.ip), ip4_addr3(&st.ip), ip4_addr4(&st.ip));

      int rssi = (i < staList.num) ? staList.sta[i].rssi : 0;
      json += "{";
      json += "\"index\":" + String(i + 1) + ",";
      json += "\"mac\":\"" + String(macBuf) + "\",";
      json += "\"ip\":\"" + String(ipBuf) + "\",";
      json += "\"rssi\":" + String(rssi) + ",";
      json += "\"quality\":" + String(rssi != 0 ? rssiToPercent(rssi) : 0);
      json += "}";
    }
  }
  json += "]}";
  sendJson(200, json);
}

void handleApiStaConnect() {
  if (!requireAuth()) return;
  if (!server.hasArg("ssid") || server.arg("ssid").length() == 0) {
    sendJson(400, "{\"ok\":false,\"error\":\"Vui lòng chọn hoặc nhập tên mạng Wi-Fi (SSID)\"}");
    return;
  }

  cfg.staSsid = server.arg("ssid");
  if (server.hasArg("password")) cfg.staPass = server.arg("password");
  if (server.hasArg("auto_reconnect")) {
    cfg.staAutoReconnect = (server.arg("auto_reconnect") == "1" || server.arg("auto_reconnect") == "true");
  }
  if (server.hasArg("band_mode")) {
    int bm = server.arg("band_mode").toInt();
    if (bm >= 0 && bm <= 2) {
      cfg.bandMode = bm;
      applyBandMode(cfg.bandMode);
    }
  }
  saveConfig();
  WiFi.disconnect(false);
  delay(200);
  connectSTA();
  sendJson(200, "{\"ok\":true,\"message\":\"Đã lưu cấu hình và đang kết nối tới mạng gốc...\"}");
}

void handleApiStaDisconnect() {
  if (!requireAuth()) return;
  staConnecting = false;
  WiFi.disconnect(false);
  updateNaptState(false);
  sendJson(200, "{\"ok\":true,\"message\":\"Đã ngắt kết nối mạng gốc\"}");
}

void handleApiApSave() {
  if (!requireAuth()) return;

  String newSsid = server.arg("ap_ssid");
  String newPass = server.arg("ap_pass");
  if (newSsid.length() < 1 || newSsid.length() > 32) {
    sendJson(400, "{\"ok\":false,\"error\":\"Tên Wi-Fi phát lại phải từ 1 đến 32 ký tự\"}");
    return;
  }
  if (newPass.length() > 0 && newPass.length() < 8) {
    sendJson(400, "{\"ok\":false,\"error\":\"Mật khẩu Wi-Fi phát lại phải từ 8 ký tự trở lên (hoặc để trống để giữ cũ)\"}");
    return;
  }

  cfg.apSsid = newSsid;
  if (!(server.hasArg("keep_pass") && server.arg("keep_pass") == "1" && newPass.length() == 0)) {
    cfg.apPass = newPass;
  }
  if (server.hasArg("ap_channel")) {
    int ch = server.arg("ap_channel").toInt();
    if (ch >= 1 && ch <= 165) cfg.apChannel = ch;
  }
  if (server.hasArg("ap_max")) {
    int mc = server.arg("ap_max").toInt();
    if (mc >= 1 && mc <= 10) cfg.apMaxConn = mc;
  }
  if (server.hasArg("ap_hidden")) {
    cfg.apHidden = (server.arg("ap_hidden") == "1" || server.arg("ap_hidden") == "true");
  }
  if (server.hasArg("napt_enabled")) {
    cfg.naptEnabled = (server.arg("napt_enabled") == "1" || server.arg("napt_enabled") == "true");
  }
  if (server.hasArg("band_mode")) {
    int bm = server.arg("band_mode").toInt();
    if (bm >= 0 && bm <= 2) cfg.bandMode = bm;
  }
  if (server.hasArg("tx_power")) {
    int tp = server.arg("tx_power").toInt();
    if (tp >= 2 && tp <= 20) {
      cfg.txPowerDbm = tp;
      applyTxPower(cfg.txPowerDbm);
    }
  }
  if (server.hasArg("auto_reboot_hours")) {
    int ar = server.arg("auto_reboot_hours").toInt();
    if (ar >= 0 && ar <= 720) cfg.autoRebootHours = ar;
  }

  saveConfig();
  addLog("[AP] Đã lưu cài đặt phát sóng -> khởi động lại sau 2s");
  sendJson(200, "{\"ok\":true,\"message\":\"Đã lưu cài đặt phát sóng. Thiết bị sẽ khởi động lại sau 2 giây.\"}");
  rebootScheduledAt = millis() + 2000;
}

void handleApiQuickSetup() {
  if (!requireAuth()) return;

  String staSsid = server.arg("sta_ssid");
  String staPass = server.arg("sta_pass");
  String apSsid  = server.arg("ap_ssid");
  String apPass  = server.arg("ap_pass");

  if (staSsid.length() == 0) {
    sendJson(400, "{\"ok\":false,\"error\":\"Chưa chọn mạng Wi-Fi gốc\"}");
    return;
  }
  if (apSsid.length() == 0) {
    apSsid = staSsid + "_EXT";
    if (apSsid.length() > 32) apSsid = apSsid.substring(0, 32);
  }
  if (apPass.length() > 0 && apPass.length() < 8) {
    sendJson(400, "{\"ok\":false,\"error\":\"Mật khẩu Wi-Fi phát lại phải tối thiểu 8 ký tự\"}");
    return;
  }

  cfg.staSsid = staSsid;
  cfg.staPass = staPass;
  cfg.apSsid  = apSsid;
  if (apPass.length() >= 8) cfg.apPass = apPass;
  cfg.naptEnabled = true;
  cfg.staAutoReconnect = true;
  if (server.hasArg("band_mode")) {
    int bm = server.arg("band_mode").toInt();
    if (bm >= 0 && bm <= 2) cfg.bandMode = bm;
  }

  saveConfig();
  addLog("[Quick] Thiết lập nhanh cho " + staSsid + " -> " + apSsid);
  sendJson(200, "{\"ok\":true,\"message\":\"Thiết lập nhanh thành công! ESP32-C5 đang khởi động lại...\"}");
  rebootScheduledAt = millis() + 2000;
}

void handleApiGithubSave() {
  if (!requireAuth()) return;
  if (server.hasArg("github_owner")) cfg.githubOwner = server.arg("github_owner");
  if (server.hasArg("github_repo"))  cfg.githubRepo  = server.arg("github_repo");
  if (server.hasArg("ota_url"))      cfg.otaUrl      = server.arg("ota_url");
  if (server.hasArg("web_url"))      cfg.webUiUrl    = server.arg("web_url");
  saveConfig();
  addLog("[GitHub] Đã lưu cấu hình GitHub / OTA / Web URL");
  sendJson(200, "{\"ok\":true,\"message\":\"Đã lưu cấu hình GitHub, OTA & Nâng cấp Web\"}");
}

void handleApiOtaCheck() {
  if (!requireAuth()) return;
  if (WiFi.status() != WL_CONNECTED) {
    otaLastStatus = "Cần kết nối mạng gốc (STA) để kiểm tra";
    sendJson(400, "{\"ok\":false,\"error\":\"Thiết bị chưa kết nối Internet qua mạng gốc (STA)\"}");
    return;
  }

  String url = cfg.otaUrl.length() > 0 ? cfg.otaUrl : String(OTA_MANIFEST_URL);
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(15);

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) {
    otaLastStatus = "Không khởi tạo được HTTPS";
    sendJson(500, "{\"ok\":false,\"error\":\"Không thể khởi tạo kết nối HTTPS\"}");
    return;
  }

  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    String payload = http.getString();
    otaLatestVersion    = extractJsonString(payload, "version");
    otaLatestWebVersion = extractJsonString(payload, "web_version");
    otaBinUrl           = extractJsonString(payload, "firmware_url");
    otaWebUrl           = extractJsonString(payload, "web_ui_url");
    otaReleaseNotes     = extractJsonString(payload, "notes");
    if (otaWebUrl.length() == 0) otaWebUrl = cfg.webUiUrl;

    String curWeb = hasCustomWebUi() ? cfg.webUiVersion : String(WEB_UI_VERSION);
    bool hasFwUpdate  = (otaLatestVersion.length() > 0 && otaLatestVersion != FW_VERSION);
    bool hasWebUpdate = (otaLatestWebVersion.length() > 0 && otaLatestWebVersion != curWeb);

    if (hasFwUpdate || hasWebUpdate) {
      otaLastStatus = "Có bản cập nhật mới! FW: v" + otaLatestVersion + " | Web: v" + otaLatestWebVersion;
    } else {
      otaLastStatus = "Đã là bản mới nhất (FW v" + String(FW_VERSION) + " | Web v" + curWeb + ")";
    }
    addLog("[OTA] " + otaLastStatus);

    String json = "{";
    json += "\"ok\":true,";
    json += "\"current\":\"" + jsonEscape(FW_VERSION) + "\",";
    json += "\"latest\":\"" + jsonEscape(otaLatestVersion) + "\",";
    json += "\"current_web\":\"" + jsonEscape(curWeb) + "\",";
    json += "\"latest_web\":\"" + jsonEscape(otaLatestWebVersion) + "\",";
    json += "\"has_update\":" + String(hasFwUpdate ? "true" : "false") + ",";
    json += "\"has_web_update\":" + String(hasWebUpdate ? "true" : "false") + ",";
    json += "\"firmware_url\":\"" + jsonEscape(otaBinUrl) + "\",";
    json += "\"web_ui_url\":\"" + jsonEscape(otaWebUrl) + "\",";
    json += "\"notes\":\"" + jsonEscape(otaReleaseNotes) + "\",";
    json += "\"status\":\"" + jsonEscape(otaLastStatus) + "\"";
    json += "}";
    http.end();
    sendJson(200, json);
  } else {
    otaLastStatus = "Lỗi HTTP " + String(code);
    addLog("[OTA] Lỗi kiểm tra manifest: HTTP " + String(code));
    http.end();
    sendJson(502, "{\"ok\":false,\"error\":\"Không tải được manifest OTA (HTTP " + String(code) + ")\"}");
  }
}

void handleApiOtaApply() {
  if (!requireAuth()) return;
  if (WiFi.status() != WL_CONNECTED) {
    sendJson(400, "{\"ok\":false,\"error\":\"Chưa có Internet để tải firmware\"}");
    return;
  }
  String targetUrl = server.hasArg("url") ? server.arg("url") : otaBinUrl;
  if (!targetUrl.startsWith("https://") && !targetUrl.startsWith("http://")) {
    sendJson(400, "{\"ok\":false,\"error\":\"URL firmware .bin không hợp lệ\"}");
    return;
  }

  addLog("[OTA] Tải firmware: " + targetUrl);
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(30);
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(true);

  t_httpUpdate_return ret = httpUpdate.update(client, targetUrl);
  if (ret == HTTP_UPDATE_FAILED) {
    String err = httpUpdate.getLastErrorString();
    otaLastStatus = "Cập nhật lỗi: " + err;
    addLog("[OTA] Thất bại: " + err);
    sendJson(500, "{\"ok\":false,\"error\":\"" + jsonEscape(err) + "\"}");
  } else if (ret == HTTP_UPDATE_NO_UPDATES) {
    sendJson(200, "{\"ok\":true,\"message\":\"Không có bản cập nhật mới\"}");
  } else {
    sendJson(200, "{\"ok\":true,\"message\":\"Cập nhật thành công, đang khởi động lại...\"}");
  }
}

// -------- Nâng cấp Web UI nóng từ GitHub (LittleFS) --------
void handleApiWebUpdateGithub() {
  if (!requireAuth()) return;
  if (!littleFsReady) {
    sendJson(500, "{\"ok\":false,\"error\":\"LittleFS chưa sẵn sàng trên phân vùng hiện tại\"}");
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    sendJson(400, "{\"ok\":false,\"error\":\"Chưa có Internet qua mạng gốc (STA) để tải Web UI\"}");
    return;
  }

  String url = server.hasArg("url") && server.arg("url").length() > 0
    ? server.arg("url")
    : (otaWebUrl.length() > 0 ? otaWebUrl : cfg.webUiUrl);
  if (!url.startsWith("https://") && !url.startsWith("http://")) {
    sendJson(400, "{\"ok\":false,\"error\":\"URL Web UI không hợp lệ\"}");
    return;
  }

  addLog("[WebUI] Bắt đầu nâng cấp từ: " + url);
  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(25);

  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) {
    sendJson(500, "{\"ok\":false,\"error\":\"Không khởi tạo được kết nối tải Web UI\"}");
    return;
  }

  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    http.end();
    addLog("[WebUI] Lỗi HTTP " + String(code));
    sendJson(502, "{\"ok\":false,\"error\":\"Tải Web UI thất bại (HTTP " + String(code) + ")\"}");
    return;
  }

  String body = http.getString();
  http.end();

  if (body.length() < 1000 || body.indexOf("</html>") < 0) {
    sendJson(400, "{\"ok\":false,\"error\":\"Nội dung file HTML không hợp lệ hoặc bị cắt\"}");
    return;
  }

  File f = LittleFS.open(WEB_UI_FS_PATH, "w");
  if (!f) {
    sendJson(500, "{\"ok\":false,\"error\":\"Không ghi được vào LittleFS\"}");
    return;
  }
  size_t written = f.print(body);
  f.close();

  if (otaLatestWebVersion.length() > 0) cfg.webUiVersion = otaLatestWebVersion;
  saveConfig();
  addLog("[WebUI] Nâng cấp thành công (" + String(written) + " bytes) -> v" + cfg.webUiVersion);
  sendJson(200, "{\"ok\":true,\"size\":" + String(written) + ",\"version\":\"" + jsonEscape(cfg.webUiVersion) + "\",\"message\":\"Nâng cấp Web UI thành công! Hãy tải lại trang.\"}");
}

void handleApiWebReset() {
  if (!requireAuth()) return;
  if (littleFsReady && LittleFS.exists(WEB_UI_FS_PATH)) {
    LittleFS.remove(WEB_UI_FS_PATH);
  }
  cfg.webUiVersion = WEB_UI_VERSION;
  saveConfig();
  addLog("[WebUI] Đã khôi phục giao diện gốc PROGMEM");
  sendJson(200, "{\"ok\":true,\"message\":\"Đã quay về giao diện gốc (PROGMEM). Tải lại trang để áp dụng.\"}");
}

File webUploadFile;
void handleWebUploadDone() {
  if (!requireAuth()) return;
  if (!littleFsReady) {
    sendJson(500, "{\"ok\":false,\"error\":\"LittleFS chưa sẵn sàng\"}");
    return;
  }
  size_t sz = getCustomWebUiSize();
  if (sz < 500) {
    LittleFS.remove(WEB_UI_FS_PATH);
    sendJson(400, "{\"ok\":false,\"error\":\"File HTML không hợp lệ hoặc quá nhỏ\"}");
    return;
  }
  cfg.webUiVersion = "custom";
  saveConfig();
  addLog("[WebUI] Đã upload giao diện mới: " + String(sz) + " bytes");
  sendJson(200, "{\"ok\":true,\"size\":" + String(sz) + ",\"message\":\"Nâng cấp Web UI cục bộ thành công! Hãy tải lại trang.\"}");
}

void handleWebUploadChunk() {
  if (!isAuthenticated() || !littleFsReady) return;
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    webUploadFile = LittleFS.open(WEB_UI_FS_PATH, "w");
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (webUploadFile) webUploadFile.write(upload.buf, upload.currentSize);
  } else if (upload.status == UPLOAD_FILE_END) {
    if (webUploadFile) webUploadFile.close();
  }
}

// -------- Chẩn đoán mạng & Nhật ký hệ thống --------
void handleApiLogs() {
  if (!requireAuth()) return;
  String json = "{\"ok\":true,\"count\":" + String(logCount) + ",\"logs\":[";
  int start = (logCount < LOG_MAX_ENTRIES) ? 0 : logHead;
  for (int i = 0; i < logCount; i++) {
    if (i > 0) json += ",";
    int idx = (start + i) % LOG_MAX_ENTRIES;
    json += "\"" + jsonEscape(logBuf[idx]) + "\"";
  }
  json += "]}";
  sendJson(200, json);
}

void handleApiLogsClear() {
  if (!requireAuth()) return;
  logHead = 0;
  logCount = 0;
  addLog("[SYS] Đã xóa nhật ký hệ thống");
  sendJson(200, "{\"ok\":true,\"message\":\"Đã xóa nhật ký\"}");
}

void handleApiDiagInternet() {
  if (!requireAuth()) return;
  bool staConn = (WiFi.status() == WL_CONNECTED);
  if (!staConn) {
    sendJson(200, "{\"ok\":true,\"internet\":false,\"domain_ok\":false,\"latency_ms\":0,\"message\":\"ESP32-C5 chưa kết nối mạng gốc (STA)\"}");
    return;
  }

  unsigned long t0 = millis();
  HTTPClient http;
  http.setTimeout(5000);
  bool inetOk = false;
  if (http.begin("http://clients3.google.com/generate_204")) {
    int code = http.GET();
    inetOk = (code == 204 || code == 200);
    http.end();
  }
  unsigned long latMs = millis() - t0;

  // Kiểm tra tên miền proxyspeed.click
  bool domainOk = false;
  int domainCode = 0;
  unsigned long t1 = millis();
  WiFiClientSecure sc;
  sc.setInsecure();
  sc.setTimeout(6);
  HTTPClient http2;
  http2.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (http2.begin(sc, OTA_MANIFEST_URL)) {
    domainCode = http2.GET();
    domainOk = (domainCode == 200);
    http2.end();
  }
  unsigned long domainMs = millis() - t1;

  String msg = inetOk
    ? ("Internet hoạt động tốt (" + String(latMs) + " ms)")
    : "Không truy cập được Internet dù đã bắt Wi-Fi gốc";
  addLog("[Diag] " + msg + " | domain=" + String(domainCode));

  String json = "{";
  json += "\"ok\":true,";
  json += "\"internet\":" + String(inetOk ? "true" : "false") + ",";
  json += "\"latency_ms\":" + String(latMs) + ",";
  json += "\"domain_ok\":" + String(domainOk ? "true" : "false") + ",";
  json += "\"domain_http\":" + String(domainCode) + ",";
  json += "\"domain_ms\":" + String(domainMs) + ",";
  json += "\"gateway\":\"" + WiFi.gatewayIP().toString() + "\",";
  json += "\"dns\":\"" + WiFi.dnsIP(0).toString() + "\",";
  json += "\"rssi\":" + String(WiFi.RSSI()) + ",";
  json += "\"message\":\"" + jsonEscape(msg) + "\"";
  json += "}";
  sendJson(200, json);
}

void handleApiPassword() {
  if (!requireAuth()) return;
  String oldPass = server.arg("old_password");
  String newUser = server.arg("new_username");
  String newPass = server.arg("new_password");

  if (oldPass != cfg.adminPass) {
    sendJson(400, "{\"ok\":false,\"error\":\"Mật khẩu hiện tại không đúng\"}");
    return;
  }
  if (newPass.length() < 4) {
    sendJson(400, "{\"ok\":false,\"error\":\"Mật khẩu mới phải từ 4 ký tự trở lên\"}");
    return;
  }
  if (newUser.length() >= 3) cfg.adminUser = newUser;
  cfg.adminPass = newPass;
  saveConfig();
  addLog("[AUTH] Đã cập nhật mật khẩu quản trị");
  sendJson(200, "{\"ok\":true,\"message\":\"Đã đổi thông tin đăng nhập quản trị thành công\"}");
}

void handleApiExportConfig() {
  if (!requireAuth()) return;
  bool includeSecrets = (server.arg("include_secrets") == "1");

  String json = "{";
  json += "\"device\":\"" + jsonEscape(FW_MODEL) + "\",";
  json += "\"version\":\"" + jsonEscape(FW_VERSION) + "\",";
  json += "\"web_version\":\"" + jsonEscape(hasCustomWebUi() ? cfg.webUiVersion : WEB_UI_VERSION) + "\",";
  json += "\"domain\":\"" + jsonEscape(CUSTOM_DOMAIN) + "\",";
  json += "\"sta_ssid\":\"" + jsonEscape(cfg.staSsid) + "\",";
  if (includeSecrets) json += "\"sta_pass\":\"" + jsonEscape(cfg.staPass) + "\",";
  json += "\"sta_auto_reconnect\":" + String(cfg.staAutoReconnect ? "true" : "false") + ",";
  json += "\"ap_ssid\":\"" + jsonEscape(cfg.apSsid) + "\",";
  if (includeSecrets) json += "\"ap_pass\":\"" + jsonEscape(cfg.apPass) + "\",";
  json += "\"ap_channel\":" + String(cfg.apChannel) + ",";
  json += "\"ap_max\":" + String(cfg.apMaxConn) + ",";
  json += "\"ap_hidden\":" + String(cfg.apHidden ? "true" : "false") + ",";
  json += "\"napt_enabled\":" + String(cfg.naptEnabled ? "true" : "false") + ",";
  json += "\"band_mode\":" + String(cfg.bandMode) + ",";
  json += "\"tx_power\":" + String(cfg.txPowerDbm) + ",";
  json += "\"auto_reboot_hours\":" + String(cfg.autoRebootHours) + ",";
  json += "\"github_owner\":\"" + jsonEscape(cfg.githubOwner) + "\",";
  json += "\"github_repo\":\"" + jsonEscape(cfg.githubRepo) + "\",";
  json += "\"ota_url\":\"" + jsonEscape(cfg.otaUrl) + "\",";
  json += "\"web_url\":\"" + jsonEscape(cfg.webUiUrl) + "\"";
  json += "}";

  sendCorsHeaders();
  server.sendHeader("Content-Disposition", "attachment; filename=\"proxyspeed-esp32c5-backup.json\"");
  server.send(200, "application/json; charset=utf-8", json);
}

void handleApiImportConfig() {
  if (!requireAuth()) return;
  String body = server.arg("json");
  if (body.length() == 0) body = server.arg("plain");
  if (body.length() < 10) {
    sendJson(400, "{\"ok\":false,\"error\":\"Dữ liệu JSON sao lưu không hợp lệ\"}");
    return;
  }

  String v;
  v = extractJsonString(body, "sta_ssid");     if (v.length() > 0) cfg.staSsid = v;
  v = extractJsonString(body, "sta_pass");     if (v.length() > 0) cfg.staPass = v;
  v = extractJsonString(body, "ap_ssid");      if (v.length() > 0) cfg.apSsid = v;
  v = extractJsonString(body, "ap_pass");      if (v.length() >= 8) cfg.apPass = v;
  v = extractJsonString(body, "github_owner"); if (v.length() > 0) cfg.githubOwner = v;
  v = extractJsonString(body, "github_repo");  if (v.length() > 0) cfg.githubRepo = v;
  v = extractJsonString(body, "ota_url");      if (v.length() > 0) cfg.otaUrl = v;
  v = extractJsonString(body, "web_url");      if (v.length() > 0) cfg.webUiUrl = v;

  saveConfig();
  addLog("[CFG] Đã khôi phục cấu hình từ JSON");
  sendJson(200, "{\"ok\":true,\"message\":\"Đã khôi phục cấu hình! Thiết bị sẽ khởi động lại sau 2 giây.\"}");
  rebootScheduledAt = millis() + 2000;
}

void handleApiReboot() {
  if (!requireAuth()) return;
  addLog("[SYS] Yêu cầu khởi động lại thủ công");
  sendJson(200, "{\"ok\":true,\"message\":\"Đang khởi động lại ESP32-C5...\"}");
  rebootScheduledAt = millis() + 1500;
}

void handleApiFactoryReset() {
  if (!requireAuth()) return;
  factoryResetConfig();
  addLog("[SYS] Khôi phục cài đặt gốc");
  sendJson(200, "{\"ok\":true,\"message\":\"Đã khôi phục cài đặt gốc. Đang khởi động lại...\"}");
  rebootScheduledAt = millis() + 1500;
}

// Local Web Firmware Upload (.bin)
void handleFirmwareUploadDone() {
  if (!requireAuth()) return;
  if (Update.hasError()) {
    sendJson(500, "{\"ok\":false,\"error\":\"Nạp file .bin thất bại\"}");
  } else {
    addLog("[WebOTA] Nạp file .bin thành công");
    sendJson(200, "{\"ok\":true,\"message\":\"Nạp Firmware thành công! Thiết bị đang khởi động lại...\"}");
    rebootScheduledAt = millis() + 1500;
  }
}

void handleFirmwareUploadChunk() {
  if (!isAuthenticated()) return;
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    Update.write(upload.buf, upload.currentSize);
  } else if (upload.status == UPLOAD_FILE_END) {
    Update.end(true);
  }
}

// ---------------------- Setup Web Routes ----------------------
void setupWebServer() {
  const char* headerKeys[] = {"X-Auth-Token", "Authorization", "Cookie"};
  server.collectHeaders(headerKeys, 3);

  server.on("/", HTTP_GET, handleRoot);

  server.on("/api/info",              HTTP_GET,  handleApiInfo);
  server.on("/api/login",             HTTP_POST, handleApiLogin);
  server.on("/api/logout",            HTTP_POST, handleApiLogout);
  server.on("/api/status",            HTTP_GET,  handleApiStatus);
  server.on("/api/scan",              HTTP_GET,  handleApiScan);
  server.on("/api/clients",           HTTP_GET,  handleApiClients);
  server.on("/api/sta/connect",       HTTP_POST, handleApiStaConnect);
  server.on("/api/sta/disconnect",    HTTP_POST, handleApiStaDisconnect);
  server.on("/api/ap/save",           HTTP_POST, handleApiApSave);
  server.on("/api/quick-setup",       HTTP_POST, handleApiQuickSetup);
  server.on("/api/github/save",       HTTP_POST, handleApiGithubSave);
  server.on("/api/ota/check",         HTTP_POST, handleApiOtaCheck);
  server.on("/api/ota/apply",         HTTP_POST, handleApiOtaApply);
  server.on("/api/web/update-github", HTTP_POST, handleApiWebUpdateGithub);
  server.on("/api/web/reset",         HTTP_POST, handleApiWebReset);
  server.on("/api/web/upload",        HTTP_POST, handleWebUploadDone, handleWebUploadChunk);
  server.on("/api/logs",              HTTP_GET,  handleApiLogs);
  server.on("/api/logs/clear",        HTTP_POST, handleApiLogsClear);
  server.on("/api/diag/internet",     HTTP_GET,  handleApiDiagInternet);
  server.on("/api/password",          HTTP_POST, handleApiPassword);
  server.on("/api/config/export",     HTTP_GET,  handleApiExportConfig);
  server.on("/api/config/import",     HTTP_POST, handleApiImportConfig);
  server.on("/api/reboot",            HTTP_POST, handleApiReboot);
  server.on("/api/factory-reset",     HTTP_POST, handleApiFactoryReset);
  server.on("/api/update",            HTTP_POST, handleFirmwareUploadDone, handleFirmwareUploadChunk);

  // CORS preflight OPTIONS
  const char* optRoutes[] = {
    "/api/login", "/api/logout", "/api/status", "/api/scan", "/api/clients",
    "/api/sta/connect", "/api/sta/disconnect", "/api/ap/save", "/api/quick-setup",
    "/api/github/save", "/api/ota/check", "/api/ota/apply",
    "/api/web/update-github", "/api/web/reset", "/api/web/upload",
    "/api/logs", "/api/logs/clear", "/api/diag/internet",
    "/api/password", "/api/config/export", "/api/config/import",
    "/api/reboot", "/api/factory-reset", "/api/update"
  };
  for (size_t i = 0; i < sizeof(optRoutes) / sizeof(optRoutes[0]); i++) {
    server.on(optRoutes[i], HTTP_OPTIONS, handleOptions);
  }

  // Captive portal probe paths
  server.on("/generate_204", HTTP_GET, handleCaptiveRedirect);
  server.on("/hotspot-detect.html", HTTP_GET, handleCaptiveRedirect);
  server.on("/ncsi.txt", HTTP_GET, handleCaptiveRedirect);
  server.on("/connecttest.txt", HTTP_GET, handleCaptiveRedirect);
  server.onNotFound(handleCaptiveRedirect);

  server.begin();
  addLog("[HTTP] Web Server chạy tại http://" + WiFi.softAPIP().toString());
}

// ---------------------- Arduino setup / loop ----------------------
void setup() {
  Serial.begin(115200);
  delay(800);
  addLog("Khởi động " + String(FW_NAME) + " v" + String(FW_VERSION));

  // Mount LittleFS để hỗ trợ nâng cấp Web UI nóng (tự format nếu chưa có phân vùng)
  littleFsReady = LittleFS.begin(true);
  addLog(littleFsReady
    ? String("[FS] LittleFS OK (") + (hasCustomWebUi() ? "Dùng Web UI nâng cấp" : "Dùng Web UI gốc PROGMEM") + ")"
    : "[FS] LittleFS không khả dụng - dùng PROGMEM gốc");

  loadConfig();
  Network.onEvent(onNetworkEvent);

  WiFi.mode(WIFI_AP_STA);
  applyBandMode(cfg.bandMode);

  startSoftAP();
  applyTxPower(cfg.txPowerDbm);
  startCaptiveDns();

  if (MDNS.begin(MDNS_HOSTNAME)) {
    MDNS.addService("http", "tcp", HTTP_PORT);
    addLog("[mDNS] Kích hoạt: http://" + String(MDNS_HOSTNAME) + ".local");
  }

  setupWebServer();

  if (cfg.staSsid.length() > 0 && cfg.staAutoReconnect) {
    connectSTA();
  }
}

void loop() {
  if (dnsPortalActive) dnsServer.processNextRequest();
  server.handleClient();

  if (staConnecting && (millis() - staConnectStartMs > STA_CONNECT_TIMEOUT_MS)) {
    if (WiFi.status() != WL_CONNECTED) {
      addLog("[STA] Hết thời gian kết nối, thử lại sau");
      staConnecting = false;
      lastStaRetryMs = millis();
      startCaptiveDns();
    }
  }

  if (!staConnecting && cfg.staAutoReconnect && cfg.staSsid.length() > 0 &&
      WiFi.status() != WL_CONNECTED && (millis() - lastStaRetryMs > STA_RETRY_INTERVAL_MS)) {
    lastStaRetryMs = millis();
    connectSTA();
  }

  // Tự động khởi động lại định kỳ nếu người dùng bật
  if (cfg.autoRebootHours > 0) {
    unsigned long limitMs = (unsigned long)cfg.autoRebootHours * 3600000UL;
    if (millis() >= limitMs && rebootScheduledAt == 0) {
      addLog("[SYS] Tự khởi động lại theo lịch (" + String(cfg.autoRebootHours) + " giờ)");
      rebootScheduledAt = millis() + 1500;
    }
  }

  if (rebootScheduledAt > 0 && millis() >= rebootScheduledAt) {
    Serial.println("[SYS] Đang khởi động lại ESP32-C5...");
    delay(100);
    ESP.restart();
  }

  delay(2);
}
