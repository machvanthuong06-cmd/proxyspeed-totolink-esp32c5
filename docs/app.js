// ProxySpeed TOTOLINK-OS — Interactive Portal for proxyspeed.click (GitHub Pages)

const state = {
  staConnected: true,
  staSsid: 'VNPT_Fiber_5G',
  staIp: '192.168.1.48',
  staGateway: '192.168.1.1',
  staDns: '8.8.8.8',
  staRssi: -54,
  staChannel: 36,
  staBand: '5G',
  apSsid: 'TOTOLINK_ProxySpeed_C5',
  apIp: '192.168.4.1',
  apChannel: 1,
  apMax: 8,
  naptEnabled: true,
  bandMode: 0,
  uptimeSec: 8325,
  freeHeapKb: 248,
  scanFilter: 'all',
  networks: [
    { ssid: 'VNPT_Fiber_5G', bssid: 'C4:70:0B:1A:42:50', band: '5G', channel: 36, rssi: -54, quality: 92, auth: 'WPA2', secure: true },
    { ssid: 'VNPT_Fiber_2.4G', bssid: 'C4:70:0B:1A:42:4E', band: '2.4G', channel: 6, rssi: -47, quality: 100, auth: 'WPA2', secure: true },
    { ssid: 'FPT_Home_WiFi6', bssid: 'A0:36:BC:91:22:18', band: '5G', channel: 149, rssi: -68, quality: 64, auth: 'WPA2/WPA3', secure: true },
    { ssid: 'Viettel_Tang2', bssid: 'D8:47:32:88:11:9A', band: '2.4G', channel: 11, rssi: -73, quality: 54, auth: 'WPA2', secure: true },
    { ssid: 'Cafe_GocPho_Free', bssid: '5C:A6:E6:44:01:2B', band: '2.4G', channel: 1, rssi: -81, quality: 38, auth: 'OPEN', secure: false }
  ],
  clients: [
    { index: 1, ip: '192.168.4.2', mac: '48:E7:29:5A:11:C4', rssi: -48, quality: 100 },
    { index: 2, ip: '192.168.4.3', mac: '9C:5C:8E:12:4D:91', rssi: -61, quality: 78 },
    { index: 3, ip: '192.168.4.4', mac: 'B4:2E:99:30:F1:08', rssi: -67, quality: 66 }
  ]
};

const pageTitles = {
  dashboard: 'Tổng quan hệ thống',
  quick: 'Cài đặt nhanh',
  sta: 'Thu sóng Wi-Fi (STA)',
  ap: 'Phát sóng Wi-Fi (AP)',
  clients: 'Thiết bị kết nối',
  domain: 'Tên miền & GitHub',
  arduino: 'Nạp code Arduino IDE'
};

function esc(s) {
  return String(s == null ? '' : s).replace(/[&<>"']/g, m => ({
    '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'
  }[m]));
}

function toast(msg, type = 'info') {
  const el = document.createElement('div');
  el.className = 'toast-msg t-' + type;
  el.textContent = msg;
  document.getElementById('toast').appendChild(el);
  setTimeout(() => el.remove(), 3600);
}

function fmtTime(sec) {
  const h = Math.floor(sec / 3600);
  const m = Math.floor((sec % 3600) / 60);
  const s = sec % 60;
  return [h, m, s].map(v => String(v).padStart(2, '0')).join(':');
}

function sigHtml(q) {
  const cls = q >= 65 ? '' : (q >= 35 ? 'mid' : 'low');
  const bars = q >= 80 ? 4 : q >= 55 ? 3 : q >= 30 ? 2 : q > 0 ? 1 : 0;
  let html = `<span class="sig ${cls}">`;
  for (let i = 1; i <= 4; i++) html += `<i class="${i <= bars ? 'on' : ''}"></i>`;
  return html + '</span>';
}

function bandLabel(bm) {
  return bm == 1 ? '2.4 GHz' : bm == 2 ? '5 GHz' : 'Auto (2.4G / 5G)';
}

function toggleMenu(force) {
  const sb = document.getElementById('sidebar');
  const bd = document.getElementById('backdrop');
  const open = typeof force === 'boolean' ? force : !sb.classList.contains('open');
  sb.classList.toggle('open', open);
  bd.classList.toggle('open', open);
}

function goPage(id) {
  document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));
  document.getElementById('page-' + id).classList.add('active');
  document.querySelectorAll('.nav-item').forEach(n => n.classList.toggle('active', n.dataset.page === id));
  document.getElementById('pageTitle').textContent = pageTitles[id] || id;
  toggleMenu(false);
}

function renderDashboard() {
  const topSta = document.getElementById('topSta');
  if (state.staConnected) {
    topSta.className = 'pill ok';
    topSta.innerHTML = '<i class="dot"></i>STA: ' + esc(state.staSsid);
  } else {
    topSta.className = 'pill err';
    topSta.innerHTML = '<i class="dot"></i>STA: Chưa kết nối';
  }

  const naptUp = state.staConnected && state.naptEnabled;
  document.getElementById('naptBadge').classList.toggle('hidden', !naptUp);
  document.getElementById('topoClients').textContent = state.clients.length + ' thiết bị';
  document.getElementById('topoApIp').textContent = state.apIp;
  document.getElementById('topoStaSsid').textContent = state.staConnected ? state.staSsid : '(Chưa chọn)';
  document.getElementById('topoRssi').textContent = state.staConnected ? `${state.staRssi} dBm • ${state.staBand}` : 'Chưa kết nối';
  document.getElementById('topoStaLine').classList.toggle('up', state.staConnected);
  document.getElementById('topoNetLine').classList.toggle('up', naptUp);
  document.getElementById('topoNetState').textContent = naptUp ? 'Internet OK' : 'Offline';

  document.getElementById('kpiRssi').textContent = state.staConnected ? `${state.staRssi} dBm` : '-- dBm';
  document.getElementById('kpiStaSub').textContent = state.staConnected ? `Kênh ${state.staChannel} • ${state.staBand}` : 'Chưa kết nối mạng gốc';
  document.getElementById('kpiApSsid').textContent = state.apSsid;
  document.getElementById('kpiClients').textContent = state.clients.length;
  document.getElementById('kpiMaxConn').textContent = `Tối đa ${state.apMax} thiết bị`;
  document.getElementById('kpiUptime').textContent = fmtTime(state.uptimeSec);
  document.getElementById('kpiHeap').textContent = `RAM trống ${state.freeHeapKb} KB • 240 MHz`;

  document.getElementById('kvSta').innerHTML = `
    <tr><td>Trạng thái</td><td>${state.staConnected ? '<span class="pill ok">Đã kết nối</span>' : '<span class="pill err">Chưa kết nối</span>'}</td></tr>
    <tr><td>Tên mạng (SSID)</td><td>${esc(state.staConnected ? state.staSsid : '-')}</td></tr>
    <tr><td>Địa chỉ IP</td><td>${esc(state.staConnected ? state.staIp : '0.0.0.0')}</td></tr>
    <tr><td>Gateway</td><td>${esc(state.staConnected ? state.staGateway : '0.0.0.0')}</td></tr>
    <tr><td>DNS</td><td>${esc(state.staConnected ? state.staDns : '0.0.0.0')}</td></tr>
    <tr><td>Băng tần / Kênh</td><td>${esc(state.staConnected ? state.staBand + ' / CH ' + state.staChannel : '-')}</td></tr>`;

  document.getElementById('kvAp').innerHTML = `
    <tr><td>Tên Wi-Fi phát (AP)</td><td>${esc(state.apSsid)}</td></tr>
    <tr><td>IP quản trị</td><td>${esc(state.apIp)}</td></tr>
    <tr><td>mDNS nội bộ</td><td>http://proxyspeed.local</td></tr>
    <tr><td>Chế độ NAPT</td><td>${naptUp ? '<span class="pill ok">Đang chia sẻ Internet</span>' : '<span class="pill warn">Chưa hoạt động</span>'}</td></tr>
    <tr><td>Chế độ băng tần</td><td>${esc(bandLabel(state.bandMode))}</td></tr>
    <tr><td>Chip xử lý</td><td>ESP32-C5 (Wi-Fi 6 Dual-Band)</td></tr>`;
}

let filteredNetworks = [];
function renderScanTables() {
  filteredNetworks = state.networks
    .filter(n => state.scanFilter === 'all' || n.band === state.scanFilter)
    .sort((a, b) => b.rssi - a.rssi);

  const quickBody = document.getElementById('quickScanBody');
  const staBody = document.getElementById('staScanBody');

  quickBody.innerHTML = filteredNetworks.map((n, idx) => `
    <tr>
      <td><strong>${esc(n.ssid)}</strong></td>
      <td><span class="badge ${n.band === '5G' ? 'b-5g' : 'b-24'}">${n.band}</span></td>
      <td>${n.channel}</td>
      <td>${sigHtml(n.quality)}${n.rssi} dBm</td>
      <td><span class="badge b-sec">${n.secure ? '&#128274; ' : ''}${n.auth}</span></td>
      <td><button class="btn btn-primary btn-sm" onclick="pickQuick(${idx})">Chọn</button></td>
    </tr>`).join('');

  staBody.innerHTML = filteredNetworks.map((n, idx) => `
    <tr>
      <td><strong>${esc(n.ssid)}</strong></td>
      <td style="font-family:monospace;font-size:11.5px">${n.bssid}</td>
      <td><span class="badge ${n.band === '5G' ? 'b-5g' : 'b-24'}">${n.band}</span></td>
      <td>${n.channel}</td>
      <td>${sigHtml(n.quality)}${n.rssi} dBm</td>
      <td><span class="badge b-sec">${n.secure ? '&#128274; ' : ''}${n.auth}</span></td>
      <td><button class="btn btn-primary btn-sm" onclick="pickSta(${idx})">Chọn</button></td>
    </tr>`).join('');
}

function filterScan(f) {
  state.scanFilter = f;
  renderScanTables();
}

function scanNetworks(mode) {
  renderScanTables();
  if (mode === 'quick') {
    document.getElementById('qScanHint').textContent = `Tìm thấy ${state.networks.length} mạng (Demo)`;
  }
  toast(`Đã quét thấy ${state.networks.length} mạng 2.4G / 5G (mô phỏng)`, 'ok');
}

function pickQuick(idx) {
  const n = filteredNetworks[idx];
  if (!n) return;
  document.getElementById('qStaSsid').value = n.ssid;
  document.getElementById('qApSsid').value = (n.ssid + '_EXT').slice(0, 32);
  quickSetStep(2);
}

function pickSta(idx) {
  const n = filteredNetworks[idx];
  if (!n) return;
  document.getElementById('staSsid').value = n.ssid;
  document.getElementById('staPass').focus();
  toast('Đã chọn mạng: ' + n.ssid, 'info');
}

function quickSetStep(s) {
  for (let i = 1; i <= 3; i++) {
    document.getElementById('qPane' + i).classList.toggle('hidden', i !== s);
    document.getElementById('qStep' + i).className = 'step' + (i < s ? ' done' : i === s ? ' cur' : '');
  }
}

function submitQuickSetup() {
  const ssid = document.getElementById('qStaSsid').value.trim();
  const apSsid = document.getElementById('qApSsid').value.trim();
  const bm = Number(document.getElementById('qBand').value);
  const net = state.networks.find(n => n.ssid === ssid);
  state.staConnected = true;
  state.staSsid = ssid || state.staSsid;
  if (net) {
    state.staRssi = net.rssi;
    state.staChannel = net.channel;
    state.staBand = net.band;
  }
  state.apSsid = apSsid || state.apSsid;
  state.bandMode = bm;
  state.naptEnabled = true;
  document.getElementById('apSsid').value = state.apSsid;
  renderDashboard();
  quickSetStep(3);
  toast('Đã áp dụng cấu hình mô phỏng thành công!', 'ok');
}

function connectStaDemo() {
  const ssid = document.getElementById('staSsid').value.trim();
  if (!ssid) return toast('Vui lòng nhập tên Wi-Fi (SSID)', 'err');
  const net = state.networks.find(n => n.ssid === ssid);
  state.staConnected = true;
  state.staSsid = ssid;
  state.staRssi = net ? net.rssi : -60;
  state.staChannel = net ? net.channel : 6;
  state.staBand = net ? net.band : '2.4G';
  state.bandMode = Number(document.getElementById('staBand').value);
  renderDashboard();
  toast('Đã kết nối mô phỏng tới ' + ssid, 'ok');
}

function disconnectStaDemo() {
  state.staConnected = false;
  renderDashboard();
  toast('Đã ngắt kết nối STA (Demo)', 'info');
}

function saveApDemo() {
  state.apSsid = document.getElementById('apSsid').value.trim() || state.apSsid;
  state.apChannel = Number(document.getElementById('apChannel').value) || 1;
  state.apMax = Math.min(10, Math.max(1, Number(document.getElementById('apMax').value) || 8));
  state.naptEnabled = document.getElementById('apNapt').checked;
  renderDashboard();
  toast('Đã lưu cấu hình AP (Demo)', 'ok');
}

function renderClients() {
  const tb = document.getElementById('clientsBody');
  tb.innerHTML = state.clients.map(c => `
    <tr>
      <td>${c.index}</td>
      <td><strong>${c.ip}</strong></td>
      <td style="font-family:monospace">${c.mac}</td>
      <td>${sigHtml(c.quality)}${c.rssi} dBm</td>
      <td><span class="pill ok">Online</span></td>
    </tr>`).join('');
}

function copyDnsRecords() {
  const txt = [
    'A     @    185.199.108.153  (DNS only)',
    'A     @    185.199.109.153  (DNS only)',
    'A     @    185.199.110.153  (DNS only)',
    'A     @    185.199.111.153  (DNS only)',
    'CNAME www  machvanthuong06-cmd.github.io  (DNS only)'
  ].join('\n');
  navigator.clipboard.writeText(txt).then(
    () => toast('Đã sao chép bản ghi Cloudflare DNS!', 'ok'),
    () => toast('Không thể sao chép tự động — hãy copy trực tiếp từ bảng.', 'err')
  );
}

async function checkLiveManifest() {
  const out = document.getElementById('manifestOut');
  out.textContent = 'Đang tải version.json...';
  try {
    const res = await fetch('version.json', { cache: 'no-store' });
    const text = await res.text();
    out.textContent = text;
    toast('Đã đọc version.json thành công!', 'ok');
  } catch (e) {
    out.textContent = 'Không tải được version.json (có thể đang mở file cục bộ qua file://).';
  }
}

function refreshAll() {
  renderDashboard();
  renderScanTables();
  renderClients();
  toast('Đã làm mới dữ liệu giao diện', 'info');
}

// Init
renderDashboard();
renderScanTables();
renderClients();
setInterval(() => {
  state.uptimeSec++;
  const el = document.getElementById('kpiUptime');
  if (el) el.textContent = fmtTime(state.uptimeSec);
}, 1000);
