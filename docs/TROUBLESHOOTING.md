# Chẩn đoán & Xử lý sự cố (Troubleshooting — AC 8260 / Tahoe)

## Lệnh thu thập chẩn đoán tổng hợp (chạy trong Terminal macOS)

```bash
(date; echo "=== WIFI ==="; for i in en0 en1; do echo "[$i]"; ipconfig getsummary $i 2>/dev/null | grep -iE 'SSID|BSSID|Channel|RSSI|LinkStatus'; done; echo "=== IOREG ==="; ioreg -l -w0 | grep -E '"(ItlIwmAWDLState|BTLEAdvLegacy42|ItlwmScanStats|ItlwmRxErrors|ITLInfraStats|ItlwmWCLTrace|ITLAWDLPeerCache|ItlwmAWDLDataDelivered|ItlwmAWDLTxCompleted)"'; echo "=== KERNEL (6m) ==="; /usr/bin/log show --last 6m --predicate 'processID == 0' --style compact | grep -iE 'iwm|awdl|deauth|disassoc|leave|bmiss|fatal|reset|txq|quota|cooldown' | tail -n 30; echo "=== AIRPORTD (6m) ==="; /usr/bin/log show --last 6m --predicate 'process == "airportd"' --style compact | grep -iE 'disassoc|deauth|reason|roam|lqm|channel|join|assoc|fail|error|awdl' | tail -n 30)
```

---

## Các tình huống thường gặp

### 1. Không thấy AirDrop / không gửi được dù Wi-Fi & BT đều bật
- Kiểm tra `sysctl net.filter_state net.link.generic.system.enable_netagent`:
  - Nếu `net.filter_state: pf` và `enable_netagent: 0` → đặt **`PowerTimeoutKernelPanic = false`** trong `config.plist` (`Kernel → Quirks`) rồi reboot.
- Kiểm tra `ioreg` phải có:
  - `BTLEAdvHookRouted = 1`, `BTLEAdvLegacy42Active = 1`, `BTLEAdvLegacy42CapsPatched = 7`.
  - `ItlIwmAWDLActive = 1` và `ItlIwmAWDLState` bắt đầu bằng `on ch=149 ... mac=1 ls=1 bind=1 sta=1`.
- Đảm bảo **Wi-Fi đang kết nối một mạng** (AWDL trên driver này chạy song song cùng kết nối STA) và cả 2 máy đang mở AirDrop chế độ *Mọi người trong 10 phút* khi test lần đầu.
- Khi máy đang rỗi hoàn toàn, chờ **1–2 giây** để AWDL thức dậy từ chế độ tiết kiệm sóng (`16 TU / 1000–1500 ms`, `qt=0`) là bình thường.
- Nếu AirDrop chạy được 1 lần rồi sau ~10 phút rỗi bị mất hút kèm `te` đứng im (bội `256`), `err` tăng đều `+5` và `bgfail > 0` (lỗi `cmdqid` trên `v1.6.6`) → cập nhật lên **`v1.6.7`** trong `releases/stable/`.
- Kiểm tra không bật VPN / Proxy chạy chế độ TUN chặn dải `fe80::/10` (`awdl0`).

### 2. Wi-Fi chập chờn / `SlowWiFiDnsFailure` / rớt ở phòng đông máy Apple
- Nâng lên **`v1.6.7`** (trong `releases/stable/`).
- Kiểm tra `ItlwmRxErrors`:
  - Nếu `CCMP replay` và `too short` tăng vọt hàng chục nghìn (bản `<= v1.6.5`) → cập nhật lên **`v1.6.7`** để xoá lỗi RX giả.
- Kiểm tra `ItlIwmAWDLState`:
  - Khi không AirDrop, phải thấy `qt=0` (`128/0` cho Wi-Fi) và `err=0 rec=0 fw=0`.
  - Nếu Wi-Fi 5 GHz ở mức yếu (`RSSI < -80 dBm`, `LinkQuality = 10`), `v1.6.6`+ tự giãn chu kỳ rỗi lên `1500 ms` để hạn chế rớt gói DNS.

### 3. Biểu tượng Wi-Fi quạt xám dấu `!` hoặc mất Bluetooth khi sang Windows
- Tránh các bản thử nghiệm cũ `v1.6.3` (kẹt `qt=2`) hoặc `v1.6.4` (live teardown gây `fw=3`).
- Nếu card AC 8260 bị kẹt trạng thái phần cứng sau crash firmware cũ: **tắt hẳn nguồn (Shutdown, không chỉ Restart)**, rút sạc 15 giây để xả tụ PCIe/USB của card, sau đó bật lại máy và dùng **`v1.6.7`**.

### 4. Muốn tắt nhanh AWDL để dùng Wi-Fi thuần hoặc khôi phục
- **Tắt nhanh bằng `boot-args`:** thêm `-iwmawdloff` vào `boot-args` (hoặc thay kext về [`releases/stable/v0.0-original-stock-tahoe.zip`](../releases/stable/v0.0-original-stock-tahoe.zip)).

### 5. Giải nghĩa chuỗi `ItlIwmAWDLState`
Ví dụ: `on ch=149 w=20(6) mac=1 ls=1 bind=1 sta=1 qt=0 txq=1 addr=1 peer=1 el=0/0/0 r=144M te=4038/4038 err=0 rec=0 bp=0 fw=0 rxA=1154 rxD=6101 rxO=127 tx=7704/7640/64 q=0`
- `ch=149 w=20(6)`: kênh AWDL `149`, băng thông PHY #1 `20 MHz` (lý do `6`: trùng block 80 MHz với STA nên tự hạ `20 MHz` tránh đụng kênh).
- `mac=1 ls=1 bind=1 sta=1 txq=1`: đủ ngữ cảnh `P2P_DEVICE` (MAC #1), `LISTENER` (MAC #2), binding PHY #1, STA & TXQ #2.
- `qt=0` / `qt=2`: `0` = `128/0` (100% Wi-Fi lúc rỗi), `2` = `64/64` (chia 50/50 khi đang truyền AirDrop).
- `r=144M`: tốc độ phát unicast hiện tại (`12M..54M` OFDM, `65M` HT 1x1, `78M..144M` HT20 2x2 MIMO/SGI).
- `te=starts/ends err= rec= bp= fw=`: số lần Time Event, lỗi TE, lần soft cooldown, lần nhường Wi-Fi do beacon-miss và lỗi firmware (`0` là sạch hoàn toàn).
- `rxA / rxD / tx=sent/ok/fail`: số khung AWDL Action nhận, Data nhận, và phát thành công/thất bại.
