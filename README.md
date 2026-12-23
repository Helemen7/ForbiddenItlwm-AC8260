<p align="center"><img src="docs/images/icon-512.png" alt="ForbiddenItlwm-AC8260 logo" width="180"></p>

<h1 align="center">ForbiddenItlwm-AC8260</h1>

<p align="center"><em>AirDrop hai chiều (AWDL) & Wi-Fi 2.4/5 GHz cho Intel Dual Band Wireless-AC 8260 (<code>hal_iwm</code>) + Intel Bluetooth 4.2 trên macOS 26 Tahoe.</em></p>

> [!NOTE]
> **This fork adds wireless Sidecar on Intel 8265 (`hal_iwm`) under macOS Sequoia, without root patches.** What works, what doesn't and what was never exercised: [docs/SIDECAR-INTEL-8265.md](docs/SIDECAR-INTEL-8265.md). The rest of this README is upstream's ([xSiwy/ForbiddenItlwm-AC8260](https://github.com/xSiwy/ForbiddenItlwm-AC8260)); the kexts in `releases/` don't contain these changes.

**ForbiddenItlwm-AC8260** là bản fork chuyên biệt từ [retropineaple/ForbiddenItlwm](https://github.com/retropineaple/ForbiddenItlwm) nhằm mang **AWDL / AirDrop hai chiều** lên dòng card Intel 8000-series đời cũ (`hal_iwm` / `ItlIwm`, firmware `iwm-8000C-36.ucode`) và bộ điều khiển **Intel Bluetooth 4.2** (`8087:0A2B`) — vốn không được nhánh gốc (chỉ hỗ trợ AX200/AX210 `hal_iwx` + BT 5.0+) hỗ trợ.

> **Bản ổn định mới nhất (Stable):** [`v1.6.7` (`7e7c9a8`)](releases/stable/v1.6.7-fix-cmdqid-wedge-7e7c9a8.zip) — AirDrop 2 chiều đạt **144 Mbps PHY** (HT20 2x2 SGI), giảm lỗi RX giả `53,368 → 12` (`CCMP replay = 0`, `too short = 0`), sửa dứt điểm kẹt command ring (`cmdqid`) sau ~10 phút rỗi và đánh thức nhanh khi mở lại AirDrop (trễ ~1–2 s lúc rỗi để giữ `qt=0` ưu tiên 100% Wi-Fi).
>
> Xem toàn bộ kho bản build chia sẵn **[`releases/stable/`](releases/stable/)** & **[`releases/unstable/`](releases/unstable/)** và lịch sử thay đổi chi tiết tại **[CHANGELOG.md](CHANGELOG.md)**.

## ⚠️ Đọc kỹ trước khi dùng

> [!WARNING]
> **Sử dụng có cân nhắc.** Kext chạy trực tiếp trong nhân macOS (kernel space). Lỗi có thể gây kernel panic, mất Wi-Fi/Bluetooth hoặc không boot được từ EFI đó. Luôn giữ sẵn một USB boot EFI gốc ổn định trước khi thử bản mới.

> [!IMPORTANT]
> **Dự án được phát triển & kiểm chứng cùng AI trên phần cứng thật.** Toàn bộ các thay đổi cho `hal_iwm` (AC 8260) và `BTLEAdvLegacy42` (Intel BT 4.2) đều kèm unit test C++ chạy tự động trên GitHub Actions và được test thực tế trên Dell Latitude 5410 + iPad, nhưng vẫn mang tính thử nghiệm cho cấu hình phần cứng đời cũ.

- Luôn test trước trên **USB EFI** hoặc sao lưu EFI hiện tại trước khi ghi lên SSD.
- Không nạp chung `AirportItlwm.kext`, `itlwm.kext` hay `IntelBTPatcher.kext` cùng với `ForbiddenItlwm.kext` + `BTLEAdvFixup.kext`.
- Không dùng các bản vá Wi-Fi OCLP ("Modern Wireless") — `ForbiddenItlwm` dùng thẳng Wi-Fi stack gốc của macOS.
- **Trước khi cập nhật macOS:** boot 1 lần bỏ `-btleadv` (và `-btlelegacy42`) để tránh lỗi cập nhật gia tăng.

## Tính năng hoạt động thực tế (AC 8260 + Intel BT 4.2, macOS 26.7.3 Tahoe)

| Tính năng | Trạng thái | Kết quả đo / ghi chú thực tế |
| --- | --- | --- |
| **AirDrop iPad → Mac** | **Hoạt động** | Ổn định, tối đa **144 Mbps PHY** (HT20 2x2 SGI, `99.96%` RX delivered), không panic sau khi truyền. |
| **AirDrop Mac → iPad** | **Hoạt động** | Ổn định 2 chiều (`99.87%` TX ACK), lặp mDNS 64 TU, bản sao unicast mDNS & UMI/MI-first; từ trạng thái rỗi chờ ~1–2 s để đánh thức AWDL. |
| **Wi-Fi 2.4 GHz & 5 GHz (song song AWDL)** | **Hoạt động** | Chạy chung 1 bộ thu phát (single radio, non-SDB), ưu tiên Wi-Fi `128/0` (`qt=0`) lúc rỗi, tự hạ AWDL về 20 MHz khi trùng block 80 MHz với router. |
| **Apple Push (`apsd`) qua Wi-Fi** | **Hoạt động** | Báo `LinkQuality` (`10`/`50`/`100`) đầy đủ qua WCL để `apsd` nhận push over Wi-Fi. |
| **iMessage / FaceTime qua Wi-Fi** | **Hoạt động** | Phụ thuộc thêm cấu hình Hackintosh chuẩn (`en0` built-in, SMBIOS/Serial/MLB/`ROM` hợp lệ). |
| **Universal Clipboard** | **Hoạt động (một phần)** | Nền tảng BLE Continuity + AWDL đã có (cùng Apple ID + bật Handoff); chiều iPad → Mac thuận lợi hơn chiều ngược lại. |
| **Handoff** | **Một phần** | Intel BT 4.2 chỉ có **1 khe phát BLE** nên khi macOS bật nhiều set quảng bá cùng lúc, AirDrop (`0x05`) / NearbyAction (`0x0F`) được ưu tiên hơn Handoff (`0x0C`). |
| **Sidecar / Universal Control (Wi-Fi)** | **Chưa hỗ trợ** | Chưa hỗ trợ AWDL traffic registration. Sidecar qua cáp USB hoạt động bình thường. |
| **Internet Sharing qua Wi-Fi** | **Chưa hỗ trợ** | Driver không chạy chế độ Access Point. |

## Phần cứng & Hệ điều hành mục tiêu

- **Máy thử nghiệm chính:** Dell Latitude 5410 (`Core i5-10310U`), OpenCore `1.0.9`.
- **Wi-Fi:** Intel Dual Band Wireless-AC 8260 (`8086:24F3`), firmware `iwm-8000C-36.ucode` (`hal_iwm` / `ItlIwm`, `sc_mqrx_supported == 0`).
- **Bluetooth:** Intel Wireless Bluetooth 4.2 (`8087:0A2B`), chạy kèm `BTLEAdvFixup.kext` với bộ dịch `-btlelegacy42` (dịch lệnh BT 5.0 Extended Advertising `0x2035`–`0x203D` sang BT 4.2 Legacy Advertising `0x2005`–`0x200A`).
- **macOS:** macOS 26.7.3 Tahoe (`25G342`).
- **Thiết bị đối ứng:** iPad (AirDrop hai chiều, thử truyền cả ảnh lẻ lẫn file dung lượng lớn >200–600 MB).

Chi tiết đầy đủ xem tại [docs/TESTED-HARDWARE.md](docs/TESTED-HARDWARE.md).

## Cài đặt nhanh

1. Tải bản kext dựng sẵn trong **[`releases/stable/`](releases/stable/)** (khuyên dùng **`v1.6.7`**). Giải nén **1 lần** là có `ForbiddenItlwm.kext` và `BTLEAdvFixup.kext`.
2. Trong OpenCore `config.plist` → **`Kernel → Add`**, giữ đúng thứ tự:
   1. `Lilu.kext`
   2. `IntelBluetoothFirmware.kext`
   3. `BlueToolFixup.kext` (`MinKernel` `21.0.0`)
   4. `BTLEAdvFixup.kext` (`MinKernel` `25.0.0`, `MaxKernel` `25.99.99`) — **tắt `IntelBTPatcher.kext`**
   5. `ForbiddenItlwm.kext` (`MinKernel` `25.0.0`, `MaxKernel` `25.99.99`) — **tắt `AirportItlwm.kext` / `itlwm.kext`**
3. Đặt **`Kernel → Quirks → PowerTimeoutKernelPanic = false`** (bắt buộc để tránh `pf` khóa `enable_netagent` và chặn QUIC AirDrop trên Tahoe).
4. Thêm vào **`boot-args`**:
   ```text
   -btleadv -btlelegacy42 -iwmawdltest
   ```
   *(Bộ `boot-args` logo Táo sạch đang dùng trên Latitude 5410: `debug=0x100 keepsyms=1 -igfxblt -vi2c-force-polling -btleadv -btlelegacy42 -iwmawdltest`.)*

Hướng dẫn chi tiết & cách tự build xem tại [docs/INSTALL.md](docs/INSTALL.md) và [docs/BOOT-FLAGS.md](docs/BOOT-FLAGS.md).

## Kiểm tra nhanh sau khi boot macOS

```bash
ioreg -l -w0 | grep -E '"(ItlIwmAWDLState|BTLEAdvLegacy42|ItlwmRxErrors|ItlwmScanStats|ItlwmAWDLDataDelivered|ItlwmAWDLTxCompleted)"'
```

- `ItlIwmAWDLState`: phải có `on ch=149 ... mac=1 ls=1 bind=1 sta=1 ... err=0 rec=0 fw=0`, lúc rỗi `qt=0`, lúc truyền AirDrop nhảy `qt=2` và `r=104M..144M`.
- `BTLEAdvLegacy42Active = 1`, `BTLEAdvHookRouted = 1`, `BTLEAdvLegacy42CapsPatched = 7`.
- `ItlwmRxErrors` (`v1.6.6`+): `CCMP replay` và `too short` rất thấp (gần `0`).

Nếu gặp trục trặc, xem [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).

## Tài liệu

| Tài liệu | Nội dung |
| --- | --- |
| [releases/README.md](releases/README.md) | Danh sách toàn bộ 15 bản dựng sẵn (`stable/` & `unstable/`) + SHA-256 |
| [CHANGELOG.md](CHANGELOG.md) | Lịch sử đầy đủ từng phiên bản và bản vá (`v0.0` → `v1.6.7`) |
| [docs/INSTALL.md](docs/INSTALL.md) | Hướng dẫn cài OpenCore, build trên CI / máy Mac, sao lưu & khôi phục |
| [docs/BOOT-FLAGS.md](docs/BOOT-FLAGS.md) | Toàn bộ cờ `boot-args` cho AC 8260 (`hal_iwm`) & Intel BT 4.2 (`-btlelegacy42`) |
| [docs/TESTED-HARDWARE.md](docs/TESTED-HARDWARE.md) | Cấu hình thử nghiệm thực tế & bảng đối chiếu kết quả các phiên bản |
| [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) | Chẩn đoán lỗi Wi-Fi, AirDrop, BT 4.2, `pf` & cách khôi phục |
| [docs/ROADMAP.md](docs/ROADMAP.md) | Kế hoạch hoàn thiện tiếp theo cho dòng `hal_iwm` / BT 4.2 |
| [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) | Kiến trúc kỹ thuật AWDL & BTLEAdvFixup (tài liệu nền từ upstream) |

## Ghi công (Credits)

Fork này xây dựng trực tiếp trên công trình của cộng đồng nguồn mở:

- **[retropineaple/ForbiddenItlwm](https://github.com/retropineaple/ForbiddenItlwm)** (base snapshot `5271d05e22`): kiến trúc native AWDL Skywalk, `ItlAWDLInterface`, `BTLEAdvFixup` và toàn bộ bộ test/tooling nền tảng.
- **[OpenIntelWireless/itlwm](https://github.com/OpenIntelWireless/itlwm)** (zxystd & cộng tác viên): driver Intel Wi-Fi cho macOS.
- **laobamac** & **kgp-macPro/AirportItlwm-Tahoe**: nền tảng WCL / Skywalk cho macOS Tahoe & Sequoia.
- **[OpenBSD](https://www.openbsd.org)**: `net80211`, `if_iwm` và `if_iwx`.
- **[Linux iwlwifi](https://wireless.wiki.kernel.org/en/users/drivers/iwlwifi)** & **Intel**: tài liệu tham khảo & firmware `iwm-8000C-36.ucode`.
- **[Acidanthera](https://github.com/acidanthera)**: `Lilu`, `MacKernelSDK` và `BlueToolFixup`.
- **[OpenIntelWireless/IntelBluetoothFirmware](https://github.com/OpenIntelWireless/IntelBluetoothFirmware)**: firmware & tham khảo HCI hook cho Bluetooth Intel.

Dự án không liên kết hay được Apple hoặc Intel bảo trợ. AirDrop là thương hiệu của Apple Inc.

## Giấy phép (License)

- **Wi-Fi driver (`ForbiddenItlwm`):** GPL-2.0 — xem [LICENSE](LICENSE). Các tệp nguồn từ OpenBSD giữ nguyên thông báo bản quyền ISC/BSD.
- **`BTLEAdvFixup`:** GPL-3.0-only — xem [BTLEAdvFixup/LICENSE](BTLEAdvFixup/LICENSE).
- **Intel firmware** trong `itlwm/firmware`: tuân theo giấy phép phân phối lại của Intel — xem [iwlwifi-firmware-license](iwlwifi-firmware-license).
