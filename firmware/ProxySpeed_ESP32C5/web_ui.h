#pragma once

// Giao diện Web quản trị phong cách TOTOLINK nhúng trực tiếp vào Flash ESP32-C5
// Tự động đồng bộ từ docs/esp32_ui.html (v1.1.0) — chạy offline không cần Internet!

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0">
<title>ProxySpeed TOTOLINK-OS v1.1 | Quản trị Wi-Fi ESP32-C5</title>
<style>
:root{--primary:#0099cc;--primary-dark:#007aa3;--primary-light:#e6f6fc;--sidebar:#1c2d3e;--sidebar-hover:#263c52;--bg:#eef3f7;--card:#ffffff;--head:#f8fbfd;--text:#1e293b;--muted:#64748b;--border:#dbe4ee;--ok:#10b981;--warn:#f59e0b;--err:#ef4444;--r:10px}
body.dark{--bg:#0f172a;--card:#1e293b;--head:#162235;--text:#e2e8f0;--muted:#94a3b8;--border:#334155;--primary-light:#0c354f;--sidebar:#0b1322;--sidebar-hover:#17253d}
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Arial,sans-serif;background:var(--bg);color:var(--text);font-size:14px;line-height:1.5;transition:background .15s,color .15s}
button,input,select,textarea{font-family:inherit;font-size:14px}
a{color:var(--primary);text-decoration:none}
.hidden{display:none!important}
code{background:rgba(0,153,204,.12);padding:2px 5px;border-radius:4px;font-family:Consolas,monospace;font-size:12px}

/* Login */
#loginScreen{min-height:100vh;display:flex;align-items:center;justify-content:center;padding:20px;background:linear-gradient(135deg,#0f2a40 0%,#006d96 55%,#00a8e0 100%)}
.login-box{width:100%;max-width:410px;background:#fff;color:#1e293b;border-radius:14px;overflow:hidden;box-shadow:0 24px 60px rgba(0,0,0,.32)}
.login-head{background:#fff;padding:28px 28px 18px;border-bottom:3px solid var(--primary);text-align:center}
.brand-mark{display:inline-flex;align-items:center;gap:10px;font-size:22px;font-weight:800;letter-spacing:.5px;color:#0f2a40}
.brand-dot{width:34px;height:34px;border-radius:9px;background:linear-gradient(135deg,#00b4ee,#0077a8);color:#fff;display:inline-flex;align-items:center;justify-content:center;font-weight:900;font-size:15px}
.login-sub{font-size:12px;color:#64748b;margin-top:6px}
.login-body{padding:24px 28px 28px}
.form-group{margin-bottom:14px}
.form-group label{display:block;font-weight:600;margin-bottom:5px;font-size:13px}
.form-control{width:100%;padding:9px 12px;border:1px solid var(--border);border-radius:8px;background:var(--card);color:var(--text);outline:none;transition:.15s}
.login-body .form-control{background:#fff;color:#1e293b;border-color:#dbe4ee}
.form-control:focus{border-color:var(--primary);box-shadow:0 0 0 3px rgba(0,153,204,.16)}
.btn{display:inline-flex;align-items:center;justify-content:center;gap:6px;padding:9px 15px;border:none;border-radius:8px;cursor:pointer;font-weight:600;transition:.15s;white-space:nowrap}
.btn:disabled{opacity:.55;cursor:not-allowed}
.btn-primary{background:var(--primary);color:#fff}.btn-primary:hover{background:var(--primary-dark)}
.btn-outline{background:var(--card);color:var(--text);border:1px solid var(--border)}.btn-outline:hover{border-color:var(--primary);color:var(--primary)}
.btn-danger{background:var(--err);color:#fff}.btn-danger:hover{background:#dc2626}
.btn-ok{background:var(--ok);color:#fff}.btn-ok:hover{background:#059669}
.btn-warn{background:var(--warn);color:#fff}
.btn-block{width:100%;padding:11px}
.btn-sm{padding:6px 11px;font-size:12px;border-radius:6px}
.login-hint{margin-top:14px;padding:10px 12px;background:#f1f8fb;border-left:3px solid var(--primary);border-radius:6px;font-size:12px;color:#334155}
.err-box{background:#fef2f2;color:#b91c1c;border:1px solid #fecaca;padding:9px 12px;border-radius:8px;font-size:13px;margin-bottom:12px}

/* App Shell */
.app{display:flex;min-height:100vh}
.sidebar{width:244px;background:var(--sidebar);color:#cbd5e1;display:flex;flex-direction:column;position:fixed;inset:0 auto 0 0;z-index:40;transition:transform .2s}
.sb-brand{padding:16px 18px;border-bottom:1px solid rgba(255,255,255,.08);display:flex;align-items:center;gap:10px;color:#fff}
.sb-brand strong{font-size:16px;letter-spacing:.4px}
.sb-brand small{display:block;color:#7dd3fc;font-size:11px;font-weight:500}
.nav{flex:1;padding:12px 0;overflow-y:auto}
.nav-item{display:flex;align-items:center;gap:11px;padding:11px 18px;color:#cbd5e1;cursor:pointer;border-left:3px solid transparent;transition:.15s;font-weight:500}
.nav-item:hover{background:var(--sidebar-hover);color:#fff}
.nav-item.active{background:rgba(0,153,204,.2);color:#fff;border-left-color:#38bdf8}
.nav-ico{width:18px;text-align:center;font-size:15px}
.sb-foot{padding:12px 18px;border-top:1px solid rgba(255,255,255,.08);font-size:11.5px;color:#94a3b8;line-height:1.6}

.main{flex:1;margin-left:244px;display:flex;flex-direction:column;min-width:0}
.topbar{height:60px;background:var(--card);border-bottom:2px solid var(--primary);display:flex;align-items:center;justify-content:space-between;padding:0 20px;position:sticky;top:0;z-index:30;gap:10px}
.tb-left{display:flex;align-items:center;gap:12px}
.menu-btn{display:none;background:none;border:1px solid var(--border);color:var(--text);border-radius:7px;padding:5px 9px;cursor:pointer;font-size:18px}
.tb-title{font-size:16px;font-weight:700}
.tb-right{display:flex;align-items:center;gap:7px;flex-wrap:wrap}
.pill{display:inline-flex;align-items:center;gap:6px;padding:4px 10px;border-radius:999px;font-size:12px;font-weight:600;background:#f1f5f9;color:#475569}
.pill.ok{background:#ecfdf5;color:#047857}
.pill.warn{background:#fffbeb;color:#b45309}
.pill.err{background:#fef2f2;color:#b91c1c}
.pill.blue{background:var(--primary-light);color:#0284c7}
.dot{width:8px;height:8px;border-radius:50%;background:currentColor;display:inline-block}

.content{padding:20px;max-width:1200px;width:100%}
.page{display:none}.page.active{display:block}
.card{background:var(--card);border:1px solid var(--border);border-radius:var(--r);margin-bottom:16px;overflow:hidden;box-shadow:0 1px 2px rgba(15,23,42,.05)}
.card-head{padding:13px 18px;border-bottom:1px solid var(--border);display:flex;align-items:center;justify-content:space-between;gap:10px;background:var(--head);flex-wrap:wrap}
.card-head h3{font-size:14.5px}
.card-body{padding:18px}

/* Topology Map */
.topo{display:flex;align-items:center;justify-content:space-between;gap:8px;padding:18px 10px;overflow-x:auto}
.topo-node{flex:0 0 130px;text-align:center;padding:12px 8px;border:1px solid var(--border);border-radius:10px;background:var(--card)}
.topo-icon{width:46px;height:46px;border-radius:12px;margin:0 auto 8px;display:flex;align-items:center;justify-content:center;font-size:22px;background:var(--primary-light);color:var(--primary)}
.topo-node.active-node{border-color:var(--primary)}
.topo-node.active-node .topo-icon{background:linear-gradient(135deg,#00b4ee,#0077a8);color:#fff}
.topo-node strong{display:block;font-size:12.5px}
.topo-node small{display:block;font-size:11px;color:var(--muted);margin-top:2px;word-break:break-word}
.topo-line{flex:1;min-width:44px;height:3px;background:#cbd5e1;position:relative;border-radius:3px}
.topo-line.up{background:var(--ok)}
.topo-line span{position:absolute;top:-22px;left:50%;transform:translateX(-50%);font-size:10.5px;font-weight:600;white-space:nowrap;color:var(--text);background:var(--card);padding:1px 6px;border-radius:6px;border:1px solid var(--border)}

/* Grids */
.grid-4{display:grid;grid-template-columns:repeat(4,1fr);gap:14px;margin-bottom:16px}
.grid-2{display:grid;grid-template-columns:repeat(2,1fr);gap:16px}
.kpi{background:var(--card);border:1px solid var(--border);border-radius:var(--r);padding:15px 16px;border-top:3px solid var(--primary)}
.kpi-label{font-size:12px;color:var(--muted);font-weight:600}
.kpi-val{font-size:20px;font-weight:800;margin-top:4px;word-break:break-word}
.kpi-sub{font-size:11.5px;color:var(--muted);margin-top:2px}

.kv{width:100%;border-collapse:collapse}
.kv tr{border-bottom:1px solid var(--border)}
.kv tr:last-child{border-bottom:none}
.kv td{padding:9px 4px;font-size:13px}
.kv td:first-child{color:var(--muted);width:44%}
.kv td:last-child{font-weight:600;text-align:right;word-break:break-all}

/* Table */
.table-wrap{overflow-x:auto}
table.tbl{width:100%;border-collapse:collapse;font-size:13px}
.tbl th,.tbl td{padding:10px 10px;border-bottom:1px solid var(--border);text-align:left;vertical-align:middle}
.tbl th{background:var(--head);font-weight:700;font-size:12px;white-space:nowrap}
.badge{display:inline-block;padding:2px 7px;border-radius:5px;font-size:11px;font-weight:700}
.b-24{background:#dcfce7;color:#166534}
.b-5g{background:#dbeafe;color:#1e40af}
.b-sec{background:#e2e8f0;color:#334155}

/* Signal bars */
.sig{display:inline-flex;align-items:flex-end;gap:2px;height:14px;vertical-align:middle;margin-right:6px}
.sig i{display:block;width:3px;background:#cbd5e1;border-radius:1px}
.sig i:nth-child(1){height:4px}.sig i:nth-child(2){height:7px}.sig i:nth-child(3){height:10px}.sig i:nth-child(4){height:14px}
.sig i.on{background:var(--ok)}.sig.mid i.on{background:var(--warn)}.sig.low i.on{background:var(--err)}

.switch-row{display:flex;align-items:center;justify-content:space-between;padding:10px 0;border-bottom:1px solid var(--border);gap:12px}
.switch-row:last-child{border-bottom:none}
.switch-row small{display:block;color:var(--muted);font-size:12px}
.chk{width:18px;height:18px;accent-color:var(--primary);cursor:pointer}

.steps{display:flex;gap:8px;margin-bottom:16px;flex-wrap:wrap}
.step{flex:1;min-width:120px;padding:9px 12px;border-radius:8px;background:#e2e8f0;color:#475569;font-size:12.5px;font-weight:700;text-align:center}
.step.cur{background:var(--primary);color:#fff}
.step.done{background:var(--ok);color:#fff}

.row-inline{display:flex;gap:8px;flex-wrap:wrap;align-items:center}
.code-box{background:#0f172a;color:#e2e8f0;padding:12px 14px;border-radius:8px;font-family:Consolas,monospace;font-size:12px;overflow-x:auto;white-space:pre-wrap;max-height:320px;overflow-y:auto;line-height:1.6}
.progress{width:100%;height:10px;background:#cbd5e1;border-radius:999px;overflow:hidden;margin-top:8px}
.progress-bar{height:100%;width:0;background:var(--primary);transition:width .2s}
.info-box{padding:10px 12px;border-radius:8px;font-size:12.5px;background:var(--primary-light);border:1px solid rgba(0,153,204,.35);margin-top:10px}

#toast{position:fixed;right:20px;bottom:20px;z-index:99;display:flex;flex-direction:column;gap:8px}
.toast-msg{padding:11px 16px;border-radius:9px;color:#fff;font-size:13px;font-weight:600;box-shadow:0 10px 25px rgba(0,0,0,.22);max-width:340px}
.t-ok{background:#059669}.t-err{background:#dc2626}.t-info{background:#0284c7}

.backdrop{display:none;position:fixed;inset:0;background:rgba(0,0,0,.45);z-index:35}
@media(max-width:960px){.grid-4{grid-template-columns:repeat(2,1fr)}.grid-2{grid-template-columns:1fr}}
@media(max-width:760px){.sidebar{transform:translateX(-100%)}.sidebar.open{transform:translateX(0)}.backdrop.open{display:block}.main{margin-left:0}.menu-btn{display:inline-block}.grid-4{grid-template-columns:1fr}.tb-title{font-size:14px}}
</style>
</head>
<body>

<!-- ==================== ĐĂNG NHẬP ==================== -->
<div id="loginScreen">
  <div class="login-box">
    <div class="login-head">
      <div class="brand-mark"><span class="brand-dot">PS</span>PROXYSPEED</div>
      <div class="login-sub">TOTOLINK-OS v1.1 &bull; Trình quản trị Thu &amp; Phát Wi-Fi ESP32-C5</div>
    </div>
    <form class="login-body" onsubmit="doLogin(event)">
      <div id="loginErr" class="err-box hidden"></div>
      <div class="form-group">
        <label>Tên đăng nhập</label>
        <input id="loginUser" class="form-control" type="text" value="admin" autocomplete="username" required>
      </div>
      <div class="form-group">
        <label>Mật khẩu quản trị</label>
        <input id="loginPass" class="form-control" type="password" placeholder="Nhập mật khẩu" autocomplete="current-password" required>
      </div>
      <button type="submit" class="btn btn-primary btn-block">Đăng nhập hệ thống</button>
      <div class="login-hint">
        Mặc định: tài khoản <strong>admin</strong> / mật khẩu <strong>admin</strong>.<br>
        Cổng nâng cấp GitHub: <strong>proxyspeed.click</strong>
      </div>
    </form>
  </div>
</div>

<!-- ==================== GIAO DIỆN QUẢN TRỊ ==================== -->
<div id="appScreen" class="app hidden">
  <div class="backdrop" id="backdrop" onclick="toggleMenu(false)"></div>
  <aside class="sidebar" id="sidebar">
    <div class="sb-brand">
      <span class="brand-dot">PS</span>
      <div><strong>PROXYSPEED</strong><small>TOTOLINK-OS &bull; ESP32-C5</small></div>
    </div>
    <nav class="nav">
      <div class="nav-item active" data-page="dashboard" onclick="goPage('dashboard')"><span class="nav-ico">&#9635;</span>Tổng quan hệ thống</div>
      <div class="nav-item" data-page="quick" onclick="goPage('quick')"><span class="nav-ico">&#9889;</span>Cài đặt nhanh</div>
      <div class="nav-item" data-page="sta" onclick="goPage('sta')"><span class="nav-ico">&#128246;</span>Thu sóng Wi-Fi (STA)</div>
      <div class="nav-item" data-page="ap" onclick="goPage('ap')"><span class="nav-ico">&#128225;</span>Phát sóng &amp; RF (AP)</div>
      <div class="nav-item" data-page="clients" onclick="goPage('clients')"><span class="nav-ico">&#128187;</span>Thiết bị kết nối</div>
      <div class="nav-item" data-page="tools" onclick="goPage('tools')"><span class="nav-ico">&#128268;</span>Chẩn đoán &amp; Nhật ký</div>
      <div class="nav-item" data-page="github" onclick="goPage('github')"><span class="nav-ico">&#9729;</span>Nâng cấp Web &amp; GitHub</div>
      <div class="nav-item" data-page="system" onclick="goPage('system')"><span class="nav-ico">&#9881;</span>Hệ thống &amp; Bảo mật</div>
    </nav>
    <div class="sb-foot">
      FW: <span id="sbVer">1.1.0</span> &bull; Web: <span id="sbWebVer">1.1.0</span><br>
      Nguồn UI: <span id="sbWebSrc">PROGMEM</span><br>
      proxyspeed.click
    </div>
  </aside>

  <div class="main">
    <header class="topbar">
      <div class="tb-left">
        <button class="menu-btn" onclick="toggleMenu()">&#9776;</button>
        <div class="tb-title" id="pageTitle">Tổng quan hệ thống</div>
      </div>
      <div class="tb-right">
        <span class="pill blue" id="topBand">Band: Auto</span>
        <span class="pill warn" id="topSta"><i class="dot"></i>STA: Đang chờ</span>
        <button class="btn btn-outline btn-sm" onclick="toggleAutoRefresh()" id="btnAutoRef">Tự động: BẬT</button>
        <button class="btn btn-outline btn-sm" onclick="toggleDark()" id="btnDark">&#9790; Tối</button>
        <button class="btn btn-outline btn-sm" onclick="refreshAll()">&#8635;</button>
        <button class="btn btn-outline btn-sm" onclick="doLogout()">Đăng xuất</button>
      </div>
    </header>

    <main class="content">
      <!-- TRANG 1: TỔNG QUAN -->
      <section class="page active" id="page-dashboard">
        <div class="card">
          <div class="card-head">
            <h3>Sơ đồ mạng Thu &amp; Phát (Repeater Topology)</h3>
            <span class="pill ok hidden" id="naptBadge">NAPT Chia sẻ Internet: BẬT</span>
          </div>
          <div class="card-body">
            <div class="topo">
              <div class="topo-node"><div class="topo-icon">&#128241;</div><strong>Thiết bị con</strong><small id="topoClients">0 thiết bị</small></div>
              <div class="topo-line up"><span>Wi-Fi AP</span></div>
              <div class="topo-node active-node"><div class="topo-icon">&#128225;</div><strong>ESP32-C5</strong><small id="topoApIp">192.168.4.1</small></div>
              <div class="topo-line" id="topoStaLine"><span id="topoRssi">Chưa kết nối</span></div>
              <div class="topo-node"><div class="topo-icon">&#127760;</div><strong>Router gốc</strong><small id="topoStaSsid">-</small></div>
              <div class="topo-line" id="topoNetLine"><span id="topoNetState">NAPT</span></div>
              <div class="topo-node"><div class="topo-icon">&#9729;</div><strong>Internet</strong><small id="topoDomain">proxyspeed.click</small></div>
            </div>
          </div>
        </div>

        <div class="grid-4">
          <div class="kpi"><div class="kpi-label">TÍN HIỆU THU (STA)</div><div class="kpi-val" id="kpiRssi">-- dBm</div><div class="kpi-sub" id="kpiStaSub">Chưa kết nối</div></div>
          <div class="kpi"><div class="kpi-label">MẠNG PHÁT LẠI (AP)</div><div class="kpi-val" id="kpiApSsid" style="font-size:15.5px">--</div><div class="kpi-sub" id="kpiApSub">192.168.4.1</div></div>
          <div class="kpi"><div class="kpi-label">THIẾT BỊ ĐANG DÙNG</div><div class="kpi-val" id="kpiClients">0</div><div class="kpi-sub" id="kpiMaxConn">Tối đa 8</div></div>
          <div class="kpi"><div class="kpi-label">HOẠT ĐỘNG / RAM TRỐNG</div><div class="kpi-val" id="kpiUptime">00:00:00</div><div class="kpi-sub" id="kpiHeap">-- KB</div></div>
        </div>

        <div class="grid-2">
          <div class="card">
            <div class="card-head"><h3>Thu sóng (WAN / STA)</h3><button class="btn btn-primary btn-sm" onclick="goPage('sta')">Đổi mạng</button></div>
            <div class="card-body"><table class="kv" id="kvSta"></table></div>
          </div>
          <div class="card">
            <div class="card-head"><h3>Phát sóng (SoftAP / NAPT)</h3><button class="btn btn-primary btn-sm" onclick="goPage('ap')">Cài đặt AP</button></div>
            <div class="card-body"><table class="kv" id="kvAp"></table></div>
          </div>
        </div>
      </section>

      <!-- TRANG 2: CÀI ĐẶT NHANH -->
      <section class="page" id="page-quick">
        <div class="card">
          <div class="card-head"><h3>Thiết lập Nhanh Repeater (3 bước kiểu TOTOLINK)</h3></div>
          <div class="card-body">
            <div class="steps">
              <div class="step cur" id="qStep1">1. Quét &amp; Chọn mạng gốc</div>
              <div class="step" id="qStep2">2. Đặt mật khẩu &amp; Tên phát lại</div>
              <div class="step" id="qStep3">3. Lưu &amp; Khởi động lại</div>
            </div>
            <div id="qPane1">
              <div class="row-inline" style="margin-bottom:12px">
                <button class="btn btn-primary" onclick="scanNetworks('quick')">&#128269; Quét Wi-Fi 2.4G / 5G</button>
                <span class="pill blue" id="qScanHint">Chưa quét</span>
              </div>
              <div class="table-wrap"><table class="tbl"><thead><tr><th>Tên Wi-Fi (SSID)</th><th>Băng tần</th><th>Kênh</th><th>Tín hiệu</th><th>Bảo mật</th><th></th></tr></thead><tbody id="quickScanBody"><tr><td colspan="6" style="text-align:center;color:var(--muted)">Nhấn "Quét Wi-Fi" để tìm mạng gốc</td></tr></tbody></table></div>
            </div>
            <div id="qPane2" class="hidden">
              <div class="grid-2">
                <div>
                  <div class="form-group"><label>Mạng Wi-Fi gốc cần thu</label><input id="qStaSsid" class="form-control" readonly></div>
                  <div class="form-group"><label>Mật khẩu mạng Wi-Fi gốc</label><input id="qStaPass" class="form-control" type="password" placeholder="Để trống nếu mạng mở"></div>
                  <div class="form-group"><label>Chế độ băng tần</label><select id="qBand" class="form-control"><option value="0">Tự động (2.4G / 5G)</option><option value="1">Chỉ 2.4 GHz</option><option value="2">Chỉ 5 GHz</option></select></div>
                </div>
                <div>
                  <div class="form-group"><label>Tên Wi-Fi phát lại mới</label><input id="qApSsid" class="form-control" maxlength="32"></div>
                  <div class="form-group"><label>Mật khẩu Wi-Fi phát lại (≥ 8 ký tự)</label><input id="qApPass" class="form-control" type="password" placeholder="Để trống = giữ cũ"></div>
                </div>
              </div>
              <div class="row-inline">
                <button class="btn btn-outline" onclick="quickSetStep(1)">&larr; Chọn lại</button>
                <button class="btn btn-ok" onclick="submitQuickSetup()">&#10004; Áp dụng &amp; Thu phát ngay</button>
              </div>
            </div>
            <div id="qPane3" class="hidden" style="text-align:center;padding:24px 10px">
              <div style="font-size:42px;color:var(--ok)">&#10004;</div>
              <h3 style="margin:8px 0">Đang khởi động lại ESP32-C5!</h3>
              <p style="color:var(--muted)">Kết nối lại vào Wi-Fi mới sau 10–15 giây và mở <strong>http://192.168.4.1</strong> hoặc <strong>http://proxyspeed.local</strong>.</p>
            </div>
          </div>
        </div>
      </section>

      <!-- TRANG 3: THU SÓNG (STA) -->
      <section class="page" id="page-sta">
        <div class="card">
          <div class="card-head">
            <h3>Quét &amp; Bắt sóng Wi-Fi gốc (2.4 GHz / 5 GHz)</h3>
            <div class="row-inline">
              <button class="btn btn-outline btn-sm" onclick="filterScan('all')">Tất cả</button>
              <button class="btn btn-outline btn-sm" onclick="filterScan('2.4G')">2.4 GHz</button>
              <button class="btn btn-outline btn-sm" onclick="filterScan('5G')">5 GHz</button>
              <button class="btn btn-primary btn-sm" onclick="scanNetworks('sta')">&#128269; Quét mạng</button>
            </div>
          </div>
          <div class="card-body">
            <div class="table-wrap"><table class="tbl"><thead><tr><th>Tên mạng</th><th>BSSID</th><th>Băng tần</th><th>Kênh</th><th>Tín hiệu</th><th>Mã hóa</th><th>Chọn</th></tr></thead><tbody id="staScanBody"><tr><td colspan="7" style="text-align:center;color:var(--muted)">Nhấn "Quét mạng" để hiển thị danh sách Wi-Fi</td></tr></tbody></table></div>
          </div>
        </div>
        <div class="card">
          <div class="card-head"><h3>Kết nối thủ công tới mạng gốc</h3></div>
          <div class="card-body">
            <div class="grid-2">
              <div class="form-group"><label>Tên Wi-Fi (SSID)</label><input id="staSsid" class="form-control"></div>
              <div class="form-group"><label>Mật khẩu Wi-Fi gốc</label><input id="staPass" class="form-control" type="password"></div>
              <div class="form-group"><label>Băng tần ưu tiên</label><select id="staBand" class="form-control"><option value="0">Auto (2.4G / 5G)</option><option value="1">2.4 GHz Only</option><option value="2">5 GHz Only</option></select></div>
              <div class="form-group"><label>Tùy chọn</label><label style="display:flex;align-items:center;gap:8px;padding-top:8px;font-weight:500"><input type="checkbox" id="staAuto" class="chk" checked> Tự động kết nối lại</label></div>
            </div>
            <div class="row-inline">
              <button class="btn btn-primary" onclick="connectSta()">&#128279; Lưu &amp; Kết nối</button>
              <button class="btn btn-danger" onclick="disconnectSta()">Ngắt kết nối STA</button>
            </div>
          </div>
        </div>
      </section>

      <!-- TRANG 4: PHÁT SÓNG & RF (AP) -->
      <section class="page" id="page-ap">
        <div class="card">
          <div class="card-head"><h3>Cấu hình phát lại Wi-Fi (SoftAP), Công suất RF &amp; Lịch khởi động lại</h3></div>
          <div class="card-body">
            <div class="grid-2">
              <div class="form-group"><label>Tên Wi-Fi phát ra (AP SSID)</label><input id="apSsid" class="form-control" maxlength="32"></div>
              <div class="form-group"><label>Mật khẩu mới (để trống = giữ nguyên)</label><input id="apPass" class="form-control" type="password" placeholder="Tối thiểu 8 ký tự"></div>
              <div class="form-group"><label>Kênh phát (Channel)</label><input id="apChannel" class="form-control" type="number" min="1" max="165" value="1"></div>
              <div class="form-group"><label>Số thiết bị tối đa (1–10)</label><input id="apMax" class="form-control" type="number" min="1" max="10" value="8"></div>
              <div class="form-group"><label>Chế độ băng tần vô tuyến</label><select id="apBand" class="form-control"><option value="0">Auto (2.4G / 5G)</option><option value="1">Chỉ 2.4 GHz</option><option value="2">Chỉ 5 GHz</option></select></div>
              <div class="form-group"><label>Công suất phát sóng (TX Power)</label><select id="apTxPower" class="form-control"><option value="20">20 dBm — Tối đa (xuyên tường tốt)</option><option value="15">15 dBm — Cao (khuyến nghị)</option><option value="11">11 dBm — Trung bình (mát máy)</option><option value="2">2 dBm — Tiết kiệm điện / tầm gần</option></select></div>
              <div class="form-group"><label>Tự động khởi động lại định kỳ</label><select id="apAutoReboot" class="form-control"><option value="0">Tắt</option><option value="6">Mỗi 6 giờ</option><option value="12">Mỗi 12 giờ</option><option value="24">Mỗi 24 giờ (1 ngày)</option><option value="48">Mỗi 48 giờ</option><option value="72">Mỗi 72 giờ</option></select></div>
              <div class="form-group"><label>Ghi chú ESP32-C5 Dual-Band</label><div class="info-box" style="margin:0">Chế độ <strong>Auto</strong> ổn định nhất khi thu &amp; phát đồng thời trên 1 radio.</div></div>
            </div>
            <div class="switch-row"><div><strong>Bật chia sẻ Internet (NAT / NAPT)</strong><small>Cho phép thiết bị con truy cập Internet qua mạng gốc</small></div><input type="checkbox" id="apNapt" class="chk" checked></div>
            <div class="switch-row"><div><strong>Ẩn tên Wi-Fi (Hidden SSID)</strong><small>Không hiện trong danh sách quét thông thường</small></div><input type="checkbox" id="apHidden" class="chk"></div>
            <div style="margin-top:16px"><button class="btn btn-primary" onclick="saveAp()">&#128190; Lưu &amp; Khởi động lại</button></div>
          </div>
        </div>
      </section>

      <!-- TRANG 5: THIẾT BỊ KẾT NỐI -->
      <section class="page" id="page-clients">
        <div class="card">
          <div class="card-head"><h3>Thiết bị đang kết nối vào ESP32-C5</h3><button class="btn btn-primary btn-sm" onclick="loadClients()">&#8635; Làm mới</button></div>
          <div class="card-body">
            <div class="table-wrap"><table class="tbl"><thead><tr><th>#</th><th>Địa chỉ IP</th><th>Địa chỉ MAC</th><th>Tín hiệu</th><th>Trạng thái</th></tr></thead><tbody id="clientsBody"><tr><td colspan="5" style="text-align:center;color:var(--muted)">Chưa có thiết bị nào kết nối</td></tr></tbody></table></div>
          </div>
        </div>
      </section>

      <!-- TRANG 6: CHẨN ĐOÁN & NHẬT KÝ -->
      <section class="page" id="page-tools">
        <div class="card">
          <div class="card-head"><h3>Chẩn đoán Internet, DNS &amp; Tên miền proxyspeed.click</h3><button class="btn btn-primary btn-sm" onclick="runDiag()">&#128269; Chạy kiểm tra</button></div>
          <div class="card-body">
            <div id="diagResult" class="info-box" style="margin-top:0">Nhấn "Chạy kiểm tra" để đo độ trễ Internet và khả năng kết nối tới <strong>https://proxyspeed.click/version.json</strong>.</div>
          </div>
        </div>
        <div class="card">
          <div class="card-head">
            <h3>Nhật ký hệ thống (System Log)</h3>
            <div class="row-inline">
              <button class="btn btn-outline btn-sm" onclick="loadLogs()">&#8635; Tải lại</button>
              <button class="btn btn-outline btn-sm" onclick="downloadLogs()">&#11015; Tải .txt</button>
              <button class="btn btn-danger btn-sm" onclick="clearLogs()">Xóa log</button>
            </div>
          </div>
          <div class="card-body">
            <div id="logBox" class="code-box">Chưa có nhật ký...</div>
          </div>
        </div>
      </section>

      <!-- TRANG 7: NÂNG CẤP WEB & GITHUB OTA -->
      <section class="page" id="page-github">
        <div class="card">
          <div class="card-head">
            <h3>Nâng cấp Giao diện Web (Web UI Hot-Upgrade — không cần nạp lại firmware!)</h3>
            <span class="pill blue" id="webSourcePill">Nguồn: PROGMEM (gốc)</span>
          </div>
          <div class="card-body">
            <div class="grid-2">
              <div>
                <table class="kv" id="kvWeb"></table>
                <div class="row-inline" style="margin-top:12px">
                  <button class="btn btn-primary btn-sm" onclick="checkOta()">&#128269; Kiểm tra bản mới</button>
                  <button class="btn btn-ok btn-sm" onclick="upgradeWebFromGithub()">&#11014; Nâng cấp Web từ GitHub</button>
                  <button class="btn btn-outline btn-sm" onclick="resetWebUi()">&#8634; Về giao diện gốc</button>
                </div>
              </div>
              <div>
                <div class="form-group">
                  <label>Hoặc upload file <code>esp32_ui.html</code> trực tiếp từ máy</label>
                  <input type="file" id="webHtmlFile" accept=".html,.htm" class="form-control">
                </div>
                <button class="btn btn-primary btn-sm" onclick="uploadWebHtml()">&#11014; Tải lên &amp; Nâng cấp Web</button>
                <div class="progress"><div class="progress-bar" id="webProg"></div></div>
                <div id="webUpMsg" style="font-size:12px;color:var(--muted);margin-top:6px"></div>
              </div>
            </div>
            <div id="otaStatusBox" class="info-box">Trạng thái OTA: Chưa kiểm tra</div>
            <div style="margin-top:10px" class="row-inline">
              <button class="btn btn-ok btn-sm hidden" id="btnApplyOta" onclick="applyOta()">&#11014; Cập nhật Firmware (.bin) từ GitHub</button>
            </div>
          </div>
        </div>

        <div class="grid-2">
          <div class="card">
            <div class="card-head"><h3>Cấu hình nguồn GitHub &amp; OTA</h3></div>
            <div class="card-body">
              <div class="form-group"><label>GitHub Username</label><input id="ghOwner" class="form-control"></div>
              <div class="form-group"><label>Repository</label><input id="ghRepo" class="form-control"></div>
              <div class="form-group"><label>URL Manifest OTA (version.json)</label><input id="ghOtaUrl" class="form-control"></div>
              <div class="form-group"><label>URL File Web UI (esp32_ui.html)</label><input id="ghWebUrl" class="form-control"></div>
              <button class="btn btn-primary btn-sm" onclick="saveGithub()">Lưu cấu hình GitHub</button>
            </div>
          </div>

          <div class="card">
            <div class="card-head"><h3>Sao lưu &amp; Khôi phục cấu hình (JSON)</h3></div>
            <div class="card-body">
              <div class="row-inline" style="margin-bottom:10px">
                <button class="btn btn-primary btn-sm" onclick="exportCfg(false)">&#11015; Xuất JSON an toàn</button>
                <button class="btn btn-outline btn-sm" onclick="exportCfg(true)">Xuất kèm mật khẩu</button>
              </div>
              <div class="form-group"><label>Khôi phục từ JSON</label><textarea id="importJson" class="form-control" rows="5" placeholder='{"sta_ssid":"...","ap_ssid":"..."}'></textarea></div>
              <button class="btn btn-ok btn-sm" onclick="importCfg()">&#11014; Khôi phục cấu hình</button>
            </div>
          </div>
        </div>

        <div class="card">
          <div class="card-head"><h3>Bản ghi Cloudflare DNS cho proxyspeed.click</h3></div>
          <div class="card-body">
            <div class="code-box">Type: A      | Name: @   | Content: 185.199.108.153               | Proxy: DNS only
Type: A      | Name: @   | Content: 185.199.109.153               | Proxy: DNS only
Type: A      | Name: @   | Content: 185.199.110.153               | Proxy: DNS only
Type: A      | Name: @   | Content: 185.199.111.153               | Proxy: DNS only
Type: CNAME  | Name: www | Content: machvanthuong06-cmd.github.io | Proxy: DNS only</div>
          </div>
        </div>
      </section>

      <!-- TRANG 8: HỆ THỐNG -->
      <section class="page" id="page-system">
        <div class="grid-2">
          <div class="card">
            <div class="card-head"><h3>Đổi tài khoản quản trị</h3></div>
            <div class="card-body">
              <div class="form-group"><label>Mật khẩu hiện tại</label><input id="oldPass" class="form-control" type="password"></div>
              <div class="form-group"><label>Tên đăng nhập mới</label><input id="newUser" class="form-control" value="admin"></div>
              <div class="form-group"><label>Mật khẩu mới</label><input id="newPass" class="form-control" type="password"></div>
              <button class="btn btn-primary" onclick="changePass()">Cập nhật mật khẩu</button>
            </div>
          </div>
          <div class="card">
            <div class="card-head"><h3>Nạp Firmware cục bộ (.bin)</h3></div>
            <div class="card-body">
              <p style="font-size:13px;color:var(--muted);margin-bottom:10px">Chọn file firmware <code>.bin</code> biên dịch từ Arduino IDE để nạp trực tiếp qua trình duyệt.</p>
              <input type="file" id="fwFile" accept=".bin" class="form-control" style="margin-bottom:10px">
              <button class="btn btn-primary" onclick="uploadFirmware()">Tải lên &amp; Cập nhật</button>
              <div class="progress"><div class="progress-bar" id="fwProg"></div></div>
              <div id="fwMsg" style="font-size:12px;color:var(--muted);margin-top:6px"></div>
            </div>
          </div>
        </div>
        <div class="card">
          <div class="card-head"><h3>Điều khiển thiết bị</h3></div>
          <div class="card-body">
            <div class="row-inline">
              <button class="btn btn-outline" onclick="rebootDevice()">&#8635; Khởi động lại ESP32-C5</button>
              <button class="btn btn-danger" onclick="factoryReset()">&#9888; Khôi phục cài đặt gốc</button>
            </div>
          </div>
        </div>
      </section>
    </main>
  </div>
</div>

<div id="toast"></div>

<script>
let token = localStorage.getItem('ps_token') || '';
let lastScan = [], filteredScan = [], scanFilter = 'all';
let latestOtaUrl = '', latestWebUrl = '';
let autoRefresh = true, lastLogs = [];
const titles = {
  dashboard:'Tổng quan hệ thống', quick:'Cài đặt nhanh', sta:'Thu sóng Wi-Fi (STA)',
  ap:'Phát sóng & RF (AP)', clients:'Thiết bị kết nối', tools:'Chẩn đoán & Nhật ký',
  github:'Nâng cấp Web & GitHub', system:'Hệ thống & Bảo mật'
};

function esc(s){return String(s==null?'':s).replace(/[&<>"']/g,m=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[m]))}
function toast(msg,type='info'){
  const t=document.createElement('div');t.className='toast-msg t-'+type;t.textContent=msg;
  document.getElementById('toast').appendChild(t);setTimeout(()=>t.remove(),3800);
}
function fmtTime(sec){
  const h=Math.floor(sec/3600),m=Math.floor((sec%3600)/60),s=sec%60;
  return [h,m,s].map(v=>String(v).padStart(2,'0')).join(':');
}
function sigHtml(q){
  const cls=q>=65?'':(q>=35?'mid':'low');
  const bars=q>=80?4:q>=55?3:q>=30?2:q>0?1:0;
  let h=`<span class="sig ${cls}">`;for(let i=1;i<=4;i++) h+=`<i class="${i<=bars?'on':''}"></i>`;return h+'</span>';
}
function formBody(obj){const p=new URLSearchParams();for(const k in obj) p.append(k,obj[k]);return p;}

function toggleDark(){
  const d = document.body.classList.toggle('dark');
  localStorage.setItem('ps_dark', d ? '1' : '0');
  document.getElementById('btnDark').innerHTML = d ? '&#9728; Sáng' : '&#9790; Tối';
}
function toggleAutoRefresh(){
  autoRefresh = !autoRefresh;
  document.getElementById('btnAutoRef').textContent = 'Tự động: ' + (autoRefresh ? 'BẬT' : 'TẮT');
}

async function api(url, opts={}){
  opts.headers = opts.headers || {};
  if(token) opts.headers['X-Auth-Token'] = token;
  const res = await fetch(url, opts);
  let data = {};
  try{ data = await res.json(); }catch(e){}
  if(res.status===401 && url!=='/api/login'){ showLogin(); throw new Error(data.error||'Cần đăng nhập lại'); }
  if(!res.ok || data.ok===false) throw new Error(data.error||('Lỗi HTTP '+res.status));
  return data;
}

function showLogin(){ token=''; localStorage.removeItem('ps_token'); document.getElementById('loginScreen').classList.remove('hidden'); document.getElementById('appScreen').classList.add('hidden'); }
function showApp(){ document.getElementById('loginScreen').classList.add('hidden'); document.getElementById('appScreen').classList.remove('hidden'); }

async function doLogin(e){
  e.preventDefault();
  const errBox=document.getElementById('loginErr'); errBox.classList.add('hidden');
  try{
    const d=await api('/api/login',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
      body:formBody({username:document.getElementById('loginUser').value.trim(),password:document.getElementById('loginPass').value})});
    token=d.token; localStorage.setItem('ps_token',token); showApp(); refreshAll(); toast('Đăng nhập thành công!','ok');
  }catch(err){ errBox.textContent=err.message; errBox.classList.remove('hidden'); }
}
async function doLogout(){ try{await api('/api/logout',{method:'POST'});}catch(e){} showLogin(); }

function toggleMenu(force){
  const sb=document.getElementById('sidebar'), bd=document.getElementById('backdrop');
  const open=typeof force==='boolean'?force:!sb.classList.contains('open');
  sb.classList.toggle('open',open); bd.classList.toggle('open',open);
}
function goPage(id){
  document.querySelectorAll('.page').forEach(p=>p.classList.remove('active'));
  document.getElementById('page-'+id).classList.add('active');
  document.querySelectorAll('.nav-item').forEach(n=>n.classList.toggle('active',n.dataset.page===id));
  document.getElementById('pageTitle').textContent=titles[id]||id;
  toggleMenu(false);
  if(id==='clients') loadClients();
  if(id==='tools') loadLogs();
}

async function loadStatus(){
  try{
    const d=await api('/api/status');
    document.getElementById('sbVer').textContent=d.version;
    document.getElementById('sbWebVer').textContent=d.web?d.web.version:'1.1.0';
    document.getElementById('sbWebSrc').textContent=d.web&&d.web.custom?'LittleFS':'PROGMEM';
    document.getElementById('topBand').textContent='Band: '+d.band_label;

    const topSta=document.getElementById('topSta');
    if(d.sta.connected){ topSta.className='pill ok'; topSta.innerHTML='<i class="dot"></i>STA: '+esc(d.sta.ssid); }
    else if(d.sta.connecting){ topSta.className='pill warn'; topSta.innerHTML='<i class="dot"></i>STA: Đang kết nối...'; }
    else{ topSta.className='pill err'; topSta.innerHTML='<i class="dot"></i>STA: Chưa kết nối'; }

    document.getElementById('naptBadge').classList.toggle('hidden',!d.ap.napt_active);
    document.getElementById('topoClients').textContent=d.ap.clients+' thiết bị';
    document.getElementById('topoApIp').textContent=d.ap.ip;
    document.getElementById('topoStaSsid').textContent=d.sta.ssid||'(Chưa chọn)';
    document.getElementById('topoDomain').textContent=d.domain;
    document.getElementById('topoRssi').textContent=d.sta.connected?(d.sta.rssi+' dBm • '+d.sta.band):'Chưa kết nối';
    document.getElementById('topoStaLine').classList.toggle('up',d.sta.connected);
    document.getElementById('topoNetLine').classList.toggle('up',d.ap.napt_active);
    document.getElementById('topoNetState').textContent=d.ap.napt_active?'Internet OK':'Offline';

    document.getElementById('kpiRssi').textContent=d.sta.connected?(d.sta.rssi+' dBm'):'-- dBm';
    document.getElementById('kpiStaSub').textContent=d.sta.connected?('Chất lượng '+d.sta.quality+'% • CH '+d.sta.channel):'Chưa kết nối mạng gốc';
    document.getElementById('kpiApSsid').textContent=d.ap.ssid;
    document.getElementById('kpiApSub').textContent=d.ap.ip+' • '+d.mdns;
    document.getElementById('kpiClients').textContent=d.ap.clients;
    document.getElementById('kpiMaxConn').textContent='Tối đa '+d.ap.max_conn+' thiết bị';
    document.getElementById('kpiUptime').textContent=fmtTime(d.uptime_sec);
    document.getElementById('kpiHeap').textContent='RAM '+Math.round(d.free_heap/1024)+' KB • '+d.cpu_mhz+' MHz';

    document.getElementById('kvSta').innerHTML=`
      <tr><td>Trạng thái</td><td>${d.sta.connected?'<span class="pill ok">Đã kết nối</span>':'<span class="pill err">Chưa kết nối</span>'}</td></tr>
      <tr><td>SSID</td><td>${esc(d.sta.ssid||'-')}</td></tr>
      <tr><td>IP / Gateway</td><td>${esc(d.sta.ip)} / ${esc(d.sta.gateway)}</td></tr>
      <tr><td>DNS</td><td>${esc(d.sta.dns)}</td></tr>
      <tr><td>Băng tần / Kênh</td><td>${esc(d.sta.band)} / CH ${d.sta.channel||'-'}</td></tr>
      <tr><td>MAC</td><td>${esc(d.sta.mac)}</td></tr>`;

    document.getElementById('kvAp').innerHTML=`
      <tr><td>Tên Wi-Fi phát</td><td>${esc(d.ap.ssid)}</td></tr>
      <tr><td>IP / mDNS</td><td>${esc(d.ap.ip)} • ${esc(d.mdns)}</td></tr>
      <tr><td>NAPT</td><td>${d.ap.napt_active?'<span class="pill ok">Đang chia sẻ</span>':'<span class="pill warn">Chưa hoạt động</span>'}</td></tr>
      <tr><td>TX Power</td><td>${d.tx_power||20} dBm</td></tr>
      <tr><td>Tự khởi động lại</td><td>${d.auto_reboot_hours>0?('Mỗi '+d.auto_reboot_hours+' giờ'):'Tắt'}</td></tr>
      <tr><td>Chip</td><td>${esc(d.chip_model)}</td></tr>`;

    if(d.web){
      document.getElementById('webSourcePill').textContent='Nguồn: '+d.web.source;
      document.getElementById('kvWeb').innerHTML=`
        <tr><td>Phiên bản Web UI</td><td>v${esc(d.web.version)}</td></tr>
        <tr><td>Phiên bản Firmware</td><td>v${esc(d.version)}</td></tr>
        <tr><td>Nguồn đang chạy</td><td>${esc(d.web.source)}</td></tr>
        <tr><td>Dung lượng Web UI</td><td>${d.web.size>0?(Math.round(d.web.size/1024)+' KB'):'Nhúng sẵn'}</td></tr>
        <tr><td>Bộ nhớ LittleFS</td><td>${Math.round(d.web.fs_used/1024)} / ${Math.round(d.web.fs_total/1024)} KB</td></tr>`;
    }

    const setIfIdle=(id,val)=>{const el=document.getElementById(id);if(el&&document.activeElement!==el)el.value=val;};
    setIfIdle('apSsid',d.ap.ssid); setIfIdle('apChannel',d.ap.channel); setIfIdle('apMax',d.ap.max_conn);
    setIfIdle('apBand',d.band_mode); setIfIdle('apTxPower',d.tx_power||20); setIfIdle('apAutoReboot',d.auto_reboot_hours||0);
    setIfIdle('staBand',d.band_mode); setIfIdle('qBand',d.band_mode);
    document.getElementById('apNapt').checked=d.ap.napt_enabled;
    document.getElementById('apHidden').checked=d.ap.hidden;
    setIfIdle('ghOwner',d.github.owner); setIfIdle('ghRepo',d.github.repo);
    setIfIdle('ghOtaUrl',d.github.ota_url); setIfIdle('ghWebUrl',d.web?d.web.update_url:'');
    document.getElementById('otaStatusBox').textContent='Trạng thái OTA: '+d.github.status;
  }catch(e){}
}

function renderScanTable(mode){
  const body=document.getElementById(mode==='quick'?'quickScanBody':'staScanBody');
  filteredScan=lastScan.filter(n=>scanFilter==='all'||n.band===scanFilter).sort((a,b)=>b.rssi-a.rssi);
  if(!filteredScan.length){ body.innerHTML=`<tr><td colspan="${mode==='quick'?6:7}" style="text-align:center;color:var(--muted)">Không tìm thấy mạng Wi-Fi phù hợp</td></tr>`; return; }
  body.innerHTML=filteredScan.map((n,idx)=>{
    const bCls=n.band==='5G'?'b-5g':'b-24';
    const bssid=mode==='quick'?'':`<td style="font-family:monospace;font-size:11.5px">${esc(n.bssid)}</td>`;
    const btn=`<button class="btn btn-primary btn-sm" onclick="${mode==='quick'?'pickQuickIdx':'pickStaIdx'}(${idx})">Chọn</button>`;
    return `<tr><td><strong>${esc(n.ssid||'(Ẩn)')}</strong></td>${bssid}<td><span class="badge ${bCls}">${esc(n.band)}</span></td><td>${n.channel}</td><td>${sigHtml(n.quality)}${n.rssi} dBm</td><td><span class="badge b-sec">${n.secure?'&#128274; ':''}${esc(n.auth)}</span></td><td>${btn}</td></tr>`;
  }).join('');
}
function filterScan(f){ scanFilter=f; renderScanTable('sta'); }
async function scanNetworks(mode){
  toast('Đang quét mạng Wi-Fi 2.4G / 5G...','info');
  if(mode==='quick') document.getElementById('qScanHint').textContent='Đang quét...';
  try{
    const d=await api('/api/scan'); lastScan=d.networks||[]; renderScanTable('sta'); renderScanTable('quick');
    if(mode==='quick') document.getElementById('qScanHint').textContent='Tìm thấy '+lastScan.length+' mạng';
    toast('Tìm thấy '+lastScan.length+' mạng Wi-Fi!','ok');
  }catch(e){ toast(e.message,'err'); }
}
function pickStaIdx(idx){ const n=filteredScan[idx]; if(!n) return; document.getElementById('staSsid').value=n.ssid; document.getElementById('staPass').focus(); toast('Đã chọn: '+n.ssid,'info'); }
function pickQuickIdx(idx){ const n=filteredScan[idx]; if(!n) return; document.getElementById('qStaSsid').value=n.ssid; document.getElementById('qApSsid').value=(n.ssid+'_EXT').slice(0,32); quickSetStep(2); }
function quickSetStep(s){ for(let i=1;i<=3;i++){ document.getElementById('qPane'+i).classList.toggle('hidden',i!==s); document.getElementById('qStep'+i).className='step'+(i<s?' done':i===s?' cur':''); } }

async function submitQuickSetup(){
  try{
    const d=await api('/api/quick-setup',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
      body:formBody({sta_ssid:document.getElementById('qStaSsid').value.trim(),sta_pass:document.getElementById('qStaPass').value,ap_ssid:document.getElementById('qApSsid').value.trim(),ap_pass:document.getElementById('qApPass').value,band_mode:document.getElementById('qBand').value})});
    quickSetStep(3); toast(d.message,'ok');
  }catch(e){ toast(e.message,'err'); }
}
async function connectSta(){
  try{
    const d=await api('/api/sta/connect',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
      body:formBody({ssid:document.getElementById('staSsid').value.trim(),password:document.getElementById('staPass').value,band_mode:document.getElementById('staBand').value,auto_reconnect:document.getElementById('staAuto').checked?'1':'0'})});
    toast(d.message,'ok'); setTimeout(loadStatus,3500);
  }catch(e){ toast(e.message,'err'); }
}
async function disconnectSta(){ try{ const d=await api('/api/sta/disconnect',{method:'POST'}); toast(d.message,'info'); loadStatus(); }catch(e){ toast(e.message,'err'); } }
async function saveAp(){
  try{
    const d=await api('/api/ap/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
      body:formBody({ap_ssid:document.getElementById('apSsid').value.trim(),ap_pass:document.getElementById('apPass').value,keep_pass:'1',
        ap_channel:document.getElementById('apChannel').value,ap_max:document.getElementById('apMax').value,band_mode:document.getElementById('apBand').value,
        tx_power:document.getElementById('apTxPower').value,auto_reboot_hours:document.getElementById('apAutoReboot').value,
        ap_hidden:document.getElementById('apHidden').checked?'1':'0',napt_enabled:document.getElementById('apNapt').checked?'1':'0'})});
    toast(d.message,'ok');
  }catch(e){ toast(e.message,'err'); }
}
async function loadClients(){
  try{
    const d=await api('/api/clients'); const tb=document.getElementById('clientsBody');
    if(!d.clients.length){ tb.innerHTML='<tr><td colspan="5" style="text-align:center;color:var(--muted)">Chưa có thiết bị nào kết nối</td></tr>'; return; }
    tb.innerHTML=d.clients.map(c=>`<tr><td>${c.index}</td><td><strong>${esc(c.ip)}</strong></td><td style="font-family:monospace">${esc(c.mac)}</td><td>${sigHtml(c.quality)}${c.rssi} dBm</td><td><span class="pill ok">Online</span></td></tr>`).join('');
  }catch(e){}
}
async function runDiag(){
  const box=document.getElementById('diagResult'); box.textContent='Đang kiểm tra kết nối Internet & proxyspeed.click...';
  try{
    const d=await api('/api/diag/internet');
    box.innerHTML=`<strong>${esc(d.message)}</strong><br>Internet: ${d.internet?'OK ('+d.latency_ms+' ms)':'Lỗi'} | Domain proxyspeed.click: ${d.domain_ok?'OK (HTTP '+d.domain_http+', '+d.domain_ms+' ms)':'HTTP '+(d.domain_http||0)}<br>Gateway: ${esc(d.gateway||'-')} | DNS: ${esc(d.dns||'-')} | RSSI: ${d.rssi||0} dBm`;
    toast(d.message,d.internet?'ok':'err');
  }catch(e){ box.textContent='Lỗi: '+e.message; }
}
async function loadLogs(){
  try{
    const d=await api('/api/logs'); lastLogs=d.logs||[];
    document.getElementById('logBox').textContent=lastLogs.length?lastLogs.join('\n'):'Chưa có nhật ký.';
  }catch(e){}
}
async function clearLogs(){ try{ await api('/api/logs/clear',{method:'POST'}); loadLogs(); toast('Đã xóa nhật ký','info'); }catch(e){ toast(e.message,'err'); } }
function downloadLogs(){
  const blob=new Blob([lastLogs.join('\n')],{type:'text/plain;charset=utf-8'});
  const a=document.createElement('a'); a.href=URL.createObjectURL(blob); a.download='proxyspeed-log.txt'; a.click();
}
async function saveGithub(){
  try{
    const d=await api('/api/github/save',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
      body:formBody({github_owner:document.getElementById('ghOwner').value.trim(),github_repo:document.getElementById('ghRepo').value.trim(),ota_url:document.getElementById('ghOtaUrl').value.trim(),web_url:document.getElementById('ghWebUrl').value.trim()})});
    toast(d.message,'ok');
  }catch(e){ toast(e.message,'err'); }
}
async function checkOta(){
  document.getElementById('otaStatusBox').textContent='Đang kiểm tra bản cập nhật từ GitHub...';
  try{
    const d=await api('/api/ota/check',{method:'POST'});
    latestOtaUrl=d.firmware_url||''; latestWebUrl=d.web_ui_url||'';
    document.getElementById('otaStatusBox').innerHTML=`FW: v${esc(d.current)} &rarr; <strong>v${esc(d.latest||'-')}</strong> | Web UI: v${esc(d.current_web)} &rarr; <strong>v${esc(d.latest_web||'-')}</strong><br>${esc(d.status)}${d.notes?'<br><em>'+esc(d.notes)+'</em>':''}`;
    document.getElementById('btnApplyOta').classList.toggle('hidden',!d.has_update);
    toast(d.status, (d.has_update||d.has_web_update)?'info':'ok');
  }catch(e){ document.getElementById('otaStatusBox').textContent='Lỗi: '+e.message; toast(e.message,'err'); }
}
async function upgradeWebFromGithub(){
  if(!confirm('Tải và nâng cấp giao diện Web mới từ GitHub (proxyspeed.click)?')) return;
  toast('Đang tải Web UI mới từ GitHub...','info');
  try{
    const d=await api('/api/web/update-github',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:formBody({url:latestWebUrl||document.getElementById('ghWebUrl').value.trim()})});
    toast(d.message,'ok'); setTimeout(()=>location.reload(),1500);
  }catch(e){ toast(e.message,'err'); }
}
async function resetWebUi(){
  if(!confirm('Xóa Web UI đã nâng cấp và quay về giao diện gốc PROGMEM?')) return;
  try{ const d=await api('/api/web/reset',{method:'POST'}); toast(d.message,'info'); setTimeout(()=>location.reload(),1200); }catch(e){ toast(e.message,'err'); }
}
function uploadWebHtml(){
  const f=document.getElementById('webHtmlFile').files[0]; if(!f) return toast('Vui lòng chọn file .html','err');
  const fd=new FormData(); fd.append('webui',f);
  const xhr=new XMLHttpRequest(); xhr.open('POST','/api/web/upload',true);
  if(token) xhr.setRequestHeader('X-Auth-Token',token);
  xhr.upload.onprogress=e=>{ if(e.lengthComputable){ const p=Math.round(e.loaded*100/e.total); document.getElementById('webProg').style.width=p+'%'; document.getElementById('webUpMsg').textContent='Đang tải lên: '+p+'%'; } };
  xhr.onload=()=>{ if(xhr.status===200){ document.getElementById('webUpMsg').textContent='Thành công! Đang tải lại trang...'; toast('Nâng cấp Web UI thành công!','ok'); setTimeout(()=>location.reload(),1200); } else { document.getElementById('webUpMsg').textContent='Lỗi upload Web UI!'; toast('Thất bại','err'); } };
  xhr.send(fd);
}
async function applyOta(){
  if(!confirm('Tải và cập nhật Firmware .bin từ GitHub? Thiết bị sẽ tự khởi động lại.')) return;
  try{ const d=await api('/api/ota/apply',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:formBody({url:latestOtaUrl})}); toast(d.message,'ok'); }catch(e){ toast(e.message,'err'); }
}
function exportCfg(w){ window.location='/api/config/export?token='+encodeURIComponent(token)+'&include_secrets='+(w?'1':'0'); }
async function importCfg(){
  const txt=document.getElementById('importJson').value.trim(); if(!txt) return toast('Vui lòng dán JSON sao lưu','err');
  try{ const d=await api('/api/config/import',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:formBody({json:txt})}); toast(d.message,'ok'); }catch(e){ toast(e.message,'err'); }
}
async function changePass(){
  try{ const d=await api('/api/password',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
    body:formBody({old_password:document.getElementById('oldPass').value,new_username:document.getElementById('newUser').value.trim(),new_password:document.getElementById('newPass').value})});
    toast(d.message,'ok'); document.getElementById('oldPass').value=''; document.getElementById('newPass').value='';
  }catch(e){ toast(e.message,'err'); }
}
function uploadFirmware(){
  const f=document.getElementById('fwFile').files[0]; if(!f) return toast('Vui lòng chọn file .bin','err');
  const fd=new FormData(); fd.append('firmware',f);
  const xhr=new XMLHttpRequest(); xhr.open('POST','/api/update',true);
  if(token) xhr.setRequestHeader('X-Auth-Token',token);
  xhr.upload.onprogress=e=>{ if(e.lengthComputable){ const p=Math.round(e.loaded*100/e.total); document.getElementById('fwProg').style.width=p+'%'; document.getElementById('fwMsg').textContent='Đang tải lên: '+p+'%'; } };
  xhr.onload=()=>{ if(xhr.status===200){ document.getElementById('fwMsg').textContent='Thành công! Đang khởi động lại...'; toast('Nạp firmware thành công!','ok'); } else { document.getElementById('fwMsg').textContent='Lỗi nạp firmware!'; toast('Thất bại','err'); } };
  xhr.send(fd);
}
async function rebootDevice(){ if(!confirm('Khởi động lại ESP32-C5 ngay?')) return; try{ const d=await api('/api/reboot',{method:'POST'}); toast(d.message,'info'); }catch(e){ toast(e.message,'err'); } }
async function factoryReset(){ if(!confirm('XÓA TOÀN BỘ cấu hình và Web UI đã nâng cấp?')) return; try{ const d=await api('/api/factory-reset',{method:'POST'}); toast(d.message,'info'); }catch(e){ toast(e.message,'err'); } }
function refreshAll(){ loadStatus(); loadClients(); }

(async function init(){
  if(localStorage.getItem('ps_dark')==='1'){ document.body.classList.add('dark'); document.getElementById('btnDark').innerHTML='&#9728; Sáng'; }
  if(token){ try{ await api('/api/status'); showApp(); refreshAll(); }catch(e){ showLogin(); } } else showLogin();
  setInterval(()=>{ if(autoRefresh && token && !document.getElementById('appScreen').classList.contains('hidden')) loadStatus(); }, 5000);
})();
</script>
</body>
</html>
)rawliteral";