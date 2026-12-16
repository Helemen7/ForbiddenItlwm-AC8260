# Hướng dẫn cài đặt ForbiddenItlwm-AC8260 (macOS 26 Tahoe)

Hướng dẫn dành riêng cho máy dùng **Intel Dual Band Wireless-AC 8260 (`8086:24F3` / `hal_iwm`) + Intel Bluetooth 4.2 (`8087:0A2B`)** trên **macOS 26.7.3 Tahoe (`25G342`)** với **OpenCore**.

## Trước khi bắt đầu

1. **Kiểm tra đúng bản macOS:** `sw_vers -buildVersion` (đã xác thực trên Tahoe `26.7.3` — `25G342`).
2. **Gỡ toàn bộ bản vá Wi-Fi của OCLP ("Modern Wireless")** nếu trước đây có dùng `AirportItlwm` cũ: bỏ `IOSkywalkFamily.kext` / `IO80211FamilyLegacy.kext` và mục `Kernel → Block` chặn `com.apple.iokit.IOSkywalkFamily`.
3. **Luôn sao lưu EFI hiện tại & test bằng USB trước:** chép EFI đang boot ổn định ra USB để thử nghiệm, giữ nguyên EFI trên SSD cho đến khi xác nhận chạy mượt.
4. **Không nạp trùng kext:**
   - Tắt / xoá `AirportItlwm.kext` và `itlwm.kext` khi dùng `ForbiddenItlwm.kext`.
   - **Bắt buộc tắt `IntelBTPatcher.kext`** khi dùng `BTLEAdvFixup.kext` (cả hai cùng hook một hàm USB của Bluetooth; nạp song song sẽ gây panic).

## Bộ kext cần thiết

| Thứ tự `Kernel → Add` | Kext | Ghi chú |
| :---: | --- | --- |
| 1 | `Lilu.kext` | Đã test với `1.7.2` |
| 2 | `IntelBluetoothFirmware.kext` | Nạp firmware cho Intel BT 4.2 (`8087:0A2B`) |
| 3 | `BlueToolFixup.kext` | `MinKernel`: `21.0.0` |
| 4 | `BTLEAdvFixup.kext` | Lấy từ [`releases/stable/`](../releases/stable/) hoặc [`releases/unstable/`](../releases/unstable/). `MinKernel`: `25.0.0`, `MaxKernel`: `25.99.99`. **Phải đứng sau `BlueToolFixup.kext`**. |
| 5 | `ForbiddenItlwm.kext` | Lấy cùng gói với `BTLEAdvFixup.kext`. `MinKernel`: `25.0.0`, `MaxKernel`: `25.99.99`. |

## Cấu hình `config.plist` bắt buộc

1. **`Kernel → Quirks → PowerTimeoutKernelPanic` = `false`**
   - Bắt buộc trên macOS Tahoe: nếu để `true`, firewall `pf` sẽ chặn `net.link.generic.system.enable_netagent` và làm AirDrop QUIC không kết nối được.
2. **`NVRAM → Add → 7C436110-AB2A-4BBB-A880-FE41995C9F82 → boot-args`:**
   Thêm 3 cờ cốt lõi sau vào `boot-args` hiện có của bạn (và đảm bảo `boot-args` có mặt trong mục `NVRAM → Delete` cùng GUID):
   ```text
   -btleadv -btlelegacy42 -iwmawdltest
   ```
   - Ví dụ `boot-args` hoàn chỉnh (logo Táo sạch, không `-v`) trên Dell Latitude 5410:
     ```text
     debug=0x100 keepsyms=1 -igfxblt -vi2c-force-polling -btleadv -btlelegacy42 -iwmawdltest
     ```
3. **Kiểm tra hợp lệ bằng `ocvalidate`:**
   ```bash
   ocvalidate /path/to/EFI/OC/config.plist
   ```
   Phải báo `No issues found.` trước khi reboot.

## Tự build từ mã nguồn

### Cách 1: Build tự động qua GitHub Actions (khuyên dùng)
Workflow [`.github/workflows/build-tahoe.yml`](../.github/workflows/build-tahoe.yml) tự động:
1. Chạy toàn bộ host C++ unit tests (`tests/iwm_ac8260_helpers.cpp`, `tests/btleadv_legacy42.cpp`, v.v.) và bộ test Python.
2. Tải `MacKernelSDK` và `Lilu` DEBUG SDK.
3. Build `ForbiddenItlwm.kext` + `BTLEAdvFixup.kext` cho Tahoe, đóng gói kèm `SHA256SUMS.txt` và tải lên mục Artifacts.

### Cách 2: Build cục bộ trên macOS (cần Xcode Command Line Tools)
```bash
git clone https://github.com/acidanthera/MacKernelSDK
python3 tools/build.py --out build
# Tạo thư mục chứa MacKernelSDK và Lilu.kext (bản DEBUG), sau đó:
python3 tools/build_btleadv.py --out build/btleadv --tree /path/to/sdk-tree
```

## Kiểm tra sau khi boot lần đầu

1. Kết nối vào mạng Wi-Fi 2.4 GHz hoặc 5 GHz và bật Bluetooth.
2. Chạy lệnh kiểm tra nhanh trong Terminal:
   ```bash
   ioreg -l -w0 | grep -E '"(ItlIwmAWDLState|BTLEAdvLegacy42|ItlwmRxErrors|ItlwmScanStats)"'
   ```
3. Thử gửi 1 ảnh từ iPad → Mac và 1 ảnh từ Mac → iPad.
4. Nếu cần khôi phục nhanh về bản gốc không mod AWDL, chỉ cần thêm `-iwmawdloff` vào `boot-args` hoặc chép lại bản [`v0.0-original-stock-tahoe.zip`](../releases/stable/v0.0-original-stock-tahoe.zip).
