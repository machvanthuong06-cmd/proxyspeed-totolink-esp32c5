#pragma once

// ============================================================
//  PROXYSPEED - TOTOLINK-Style Dual-Band Wi-Fi Repeater
//  Hardware : ESP32-C5 (2.4 GHz + 5 GHz Wi-Fi 6)
//  Domain   : proxyspeed.click (Cloudflare + GitHub Pages)
//  Arduino  : esp32 core v3.2.x / v3.3.x+
// ============================================================

#define FW_NAME           "ProxySpeed TOTOLINK-OS"
#define FW_MODEL          "PS-C5 (ESP32-C5)"
#define FW_VERSION        "1.1.0"
#define WEB_UI_VERSION    "1.1.0"

// Tên miền & GitHub (dùng cho hiển thị + kiểm tra OTA Firmware & Nâng cấp Web UI)
#define CUSTOM_DOMAIN     "proxyspeed.click"
#define MDNS_HOSTNAME     "proxyspeed"   // Truy cập nội bộ: http://proxyspeed.local

// CẤU HÌNH GITHUB
#define GITHUB_OWNER      "machvanthuong06-cmd"
#define GITHUB_REPO       "proxyspeed-totolink-esp32c5"
#define OTA_MANIFEST_URL  "https://proxyspeed.click/version.json"
#define WEB_UI_UPDATE_URL "https://proxyspeed.click/esp32_ui.html"
#define WEB_UI_FS_PATH    "/web_ui.html"

// Cấu hình Wi-Fi phát lại (SoftAP) mặc định khi chưa cấu hình
#define DEFAULT_AP_SSID      "TOTOLINK_ProxySpeed_C5"
#define DEFAULT_AP_PASS      "12345678"
#define DEFAULT_AP_CHANNEL   1
#define DEFAULT_AP_MAX_CONN  8
#define DEFAULT_AP_HIDDEN    false
#define DEFAULT_NAPT_EN      true
#define DEFAULT_TX_POWER_DBM 20     // 2..20 dBm
#define DEFAULT_AUTO_REBOOT  0      // 0 = Tắt, số giờ tự khởi động lại

// Cấu hình IP nội bộ của ESP32-C5 SoftAP
#define AP_IP_ADDR        IPAddress(192, 168, 4, 1)
#define AP_GATEWAY_ADDR   IPAddress(192, 168, 4, 1)
#define AP_SUBNET_MASK    IPAddress(255, 255, 255, 0)
#define AP_LEASE_START    IPAddress(192, 168, 4, 2)
#define AP_DEFAULT_DNS    IPAddress(8, 8, 8, 8)

// Tài khoản đăng nhập trang quản trị mặc định (nên đổi ngay trong mục Hệ thống)
#define DEFAULT_ADMIN_USER  "admin"
#define DEFAULT_ADMIN_PASS  "admin"

// Thời gian timeout (ms)
#define STA_CONNECT_TIMEOUT_MS  15000
#define STA_RETRY_INTERVAL_MS   20000
#define SESSION_TIMEOUT_MS      1800000UL  // 30 phút
#define HTTP_PORT               80
#define DNS_PORT                53
#define LOG_MAX_ENTRIES         40
