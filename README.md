# ProxySpeed TOTOLINK-OS — Hệ thống Thu & Phát Wi-Fi cho ESP32-C5

Dự án xây dựng giao diện quản trị phong cách **TOTOLINK** (tiếng Việt, hoàn toàn offline khi chạy trên mạch) để **bắt & phát lại Wi-Fi (AP+STA Repeater + NAPT)** trên chip **ESP32-C5 (2.4 GHz / 5 GHz Wi-Fi 6)**, lập trình bằng **Arduino IDE**, lưu trữ & phát hành qua **GitHub**, kết nối tên miền **`proxyspeed.click`** qua **Cloudflare DNS**.

---

## Cấu trúc thư mục

```text
proxyspeed-totolink-esp32c5/
├── .github/workflows/deploy-pages.yml  # Tự động deploy thư mục docs/ lên GitHub Pages
├── backup/default-config.json          # File cấu hình mẫu để Import/Export
├── docs/                               # Cổng web công khai tại https://proxyspeed.click
│   ├── CNAME                           # Khai báo tên miền proxyspeed.click
│   ├── index.html                      # Giao diện TOTOLINK Demo + Hướng dẫn DNS & Arduino
│   ├── style.css
│   ├── app.js
│   └── version.json                    # Manifest OTA để ESP32-C5 kiểm tra bản mới
└── firmware/ProxySpeed_ESP32C5/
    ├── ProxySpeed_ESP32C5.ino          # Mã nguồn chính Arduino cho ESP32-C5
    ├── config.h                        # Thông số mặc định (AP, Admin, GitHub, Domain)
    └── web_ui.h                        # Giao diện TOTOLINK nhúng sẵn trong Flash (PROGMEM)
```

---

## Kiến trúc hoạt động (tên miền `proxyspeed.click` + GitHub + ESP32-C5)

- **Trang web cục bộ trên ESP32-C5 (`http://192.168.4.1` hoặc `http://proxyspeed.local`):**
  Chạy trực tiếp trong bộ nhớ Flash của mạch, **không cần Internet** để quét Wi-Fi 2.4G/5G, bắt sóng mạng gốc, bật **NAPT** chia sẻ Internet, xem thiết bị kết nối, chỉnh **TX Power**, xem **Nhật ký hệ thống**, chẩn đoán Internet/DNS, đổi mật khẩu, sao lưu JSON và **nâng cấp Web UI nóng (`esp32_ui.html` lưu trên LittleFS)** hoặc nạp firmware `.bin`.
- **Cổng GitHub Pages (`https://proxyspeed.click`):**
  Do ESP32-C5 nằm sau router gia đình (không có IP công cộng tĩnh), tên miền `proxyspeed.click` được trỏ qua **Cloudflare DNS → GitHub Pages** để:
  1. Lưu trữ & xem trước giao diện TOTOLINK-OS từ mọi nơi.
  2. Lưu trữ mã nguồn Arduino và file sao lưu cấu hình (không chứa mật khẩu).
  3. Cung cấp `https://proxyspeed.click/version.json` để ESP32-C5 **tự kiểm tra & cập nhật Firmware OTA** từ **GitHub Releases**.

---

## Bước 1: Nạp code lên ESP32-C5 bằng Arduino IDE

1. Mở **Arduino IDE 2.x** → vào **File → Preferences**.
2. Ở mục **Additional boards manager URLs**, dán đường dẫn:
   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. Vào **Tools → Board → Boards Manager**, tìm `esp32` (của **Espressif Systems**) và cài phiên bản **≥ 3.2.0** (khuyến nghị **3.3.x** trở lên).
4. Mở file `firmware/ProxySpeed_ESP32C5/ProxySpeed_ESP32C5.ino` (đảm bảo cùng thư mục có đủ `config.h` và `web_ui.h`).
5. Mở `config.h` và sửa `GITHUB_OWNER` thành tên tài khoản GitHub của bạn.
6. Chọn cấu hình mạch:
   - **Board:** `ESP32C5 Dev Module`
   - **USB CDC On Boot:** `Enabled` *(nếu nạp qua cổng USB native của ESP32-C5)*
   - **Flash Size:** `4MB` *(hoặc `8MB` tùy phiên bản module bạn dùng)*
   - **Partition Scheme:** `Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS)` *(khuyến nghị cho cả Firmware OTA + LittleFS nâng cấp Web UI)*
   - **Upload Speed:** `921600`
7. Dự án **không cần cài thêm bất kỳ thư viện ngoài nào**. Nhấn **Upload (→)**.

---

## Bước 2: Sử dụng giao diện thu & phát Wi-Fi trên ESP32-C5

1. Trên điện thoại/máy tính, kết nối vào Wi-Fi do ESP32-C5 phát:
   - **Tên Wi-Fi:** `TOTOLINK_ProxySpeed_C5`
   - **Mật khẩu mặc định:** `12345678`
2. Mở trình duyệt vào **`http://192.168.4.1`** hoặc **`http://proxyspeed.local`** (nếu chưa bắt mạng gốc, Captive Portal sẽ tự chuyển hướng về trang quản trị).
3. Đăng nhập quản trị:
   - **Tài khoản:** `admin`
   - **Mật khẩu:** `admin` *(hãy đổi ngay trong mục **Hệ thống & Bảo mật**!)*
4. Vào mục **Cài đặt nhanh** → nhấn **Quét Wi-Fi 2.4G / 5G** → chọn mạng gốc → nhập mật khẩu mạng gốc + đặt tên Wi-Fi phát lại → nhấn **Áp dụng & Thu phát ngay**.
5. Sau khi ESP32-C5 khởi động lại và kết nối thành công mạng gốc, **NAPT** tự bật và **Captive DNS tự tắt** để các thiết bị con truy cập Internet bình thường.

---

## Bước 3: Lưu trữ mã nguồn lên GitHub

1. Tạo một repository mới trên GitHub tên **`proxyspeed-totolink-esp32c5`**.
2. Mở Terminal / PowerShell tại thư mục dự án và chạy:
   ```powershell
   git init
   git add .
   git commit -m "ProxySpeed TOTOLINK-OS ESP32-C5 v1.0.0"
   git branch -M main
   git remote add origin https://github.com/machvanthuong06-cmd/proxyspeed-totolink-esp32c5.git
   git push -u origin main
   ```
   *(Tài khoản GitHub đã được điền sẵn: `machvanthuong06-cmd`.)*
3. Vào repository → **Settings → Pages**:
   - Ở mục **Source**, chọn **GitHub Actions** (workflow `.github/workflows/deploy-pages.yml` sẽ tự deploy thư mục `docs/`).
   - Ở mục **Custom domain**, điền **`proxyspeed.click`** và nhấn **Save** (tích **Enforce HTTPS** sau khi DNS nhận).

> **Lưu ý bảo mật:** Không bao giờ đẩy mật khẩu Wi-Fi thật hoặc file `backup/private-*.json` lên GitHub repository ở chế độ Public.

---

## Bước 4: Trỏ tên miền `proxyspeed.click` trên Cloudflare DNS

Tên miền của bạn đang dùng Nameserver Cloudflare:
- `jim.ns.cloudflare.com`
- `mckenzie.ns.cloudflare.com`

Vào **Cloudflare Dashboard → `proxyspeed.click` → DNS → Records**, thêm 5 bản ghi sau (tắt đám mây cam → chọn **DNS only** để GitHub cấp SSL):

| Type | Name | Content | Proxy status |
|---|---|---|---|
| `A` | `@` | `185.199.108.153` | DNS only |
| `A` | `@` | `185.199.109.153` | DNS only |
| `A` | `@` | `185.199.110.153` | DNS only |
| `A` | `@` | `185.199.111.153` | DNS only |
| `CNAME` | `www` | `machvanthuong06-cmd.github.io` | DNS only |

Sau 2–10 phút, truy cập **`https://proxyspeed.click`** để mở cổng web TOTOLINK-OS của bạn!

---

## Bước 5: Phát hành Firmware OTA qua GitHub Releases

1. Trong Arduino IDE, chọn **Sketch → Export Compiled Binary** để xuất file `.bin`.
2. Trên GitHub, vào **Releases → Create a new release**, gắn tag ví dụ `v1.0.1` và đính kèm file **`ProxySpeed_ESP32C5.ino.bin`**.
3. Cập nhật file `docs/version.json` (`version`, `firmware_url`, `notes`) rồi `git push`.
4. Trên ESP32-C5, vào mục **Tên miền & GitHub OTA** → **Kiểm tra bản mới** → **Cập nhật ngay**.

---

## Lưu ý kỹ thuật quan trọng cho ESP32-C5

- **Single-radio dual-band:** ESP32-C5 hỗ trợ cả 2.4 GHz và 5 GHz (Wi-Fi 6) trên **một bộ thu phát vô tuyến duy nhất**. Khi thu & phát đồng thời (`AP+STA`), hãy chọn chế độ băng tần **Auto** để đạt độ ổn định tốt nhất.
- **Định tuyến NAPT:** Khi đổi trạng thái kết nối mạng gốc hoặc sửa cài đặt AP, hãy chờ khoảng 10–15 giây để mạch ổn định lại IP và DHCP.
- **Bảo mật:** Đổi mật khẩu mặc định `admin / admin` và mật khẩu Wi-Fi `12345678` ngay sau khi cài đặt xong.
