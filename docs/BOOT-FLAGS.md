# Boot Flags — ForbiddenItlwm-AC8260

Danh sách đầy đủ các cờ `boot-args` dành cho **Intel AC 8260 (`hal_iwm` / `ItlIwm`)** và **Intel Bluetooth 4.2 (`BTLEAdvLegacy42`)**, cùng các cờ cơ bản kế thừa từ upstream.

## Bộ cờ chuẩn hằng ngày (bắt buộc cho AC 8260 + BT 4.2)

```text
-btleadv -btlelegacy42 -iwmawdltest
```

| Cờ | Tác dụng |
| --- | --- |
| `-btleadv` | Bật các bản vá `bluetoothd` + hook HCI của `BTLEAdvFixup.kext` (thay thế `IntelBTPatcher`). |
| `-btlelegacy42` | Bật bộ dịch **BT 5.0 Extended Advertising → BT 4.2 Legacy Advertising** (`0x2035..0x203D` → `0x2005..0x200A`), giả lập capability (`0x2003`, `0x1002`, `0x1001`) và tắt bộ lọc trùng lặp khi quét (`0x200C`) cho chip Intel BT 4.2 (`8087:0A2B`). |
| `-iwmawdltest` | Bật cơ chế đồng tồn tại **AWDL/AirDrop** trên driver `hal_iwm` (`ItlIwm`) cho card Intel AC 8260 (`iwm-8000C-36.ucode`). Không có cờ này, `hal_iwm` chạy như Wi-Fi thường. |

## Cờ tinh chỉnh & tắt nhanh cho `hal_iwm` (AC 8260)

| Cờ | Giá trị | Tác dụng |
| --- | --- | --- |
| `-iwmawdloff` | *(boolean)* | Tắt hoàn toàn AWDL trên `hal_iwm` (ghi đè `-iwmawdltest`), giữ Wi-Fi 2.4/5 GHz nguyên bản để chẩn đoán. |
| `-itlawdloff` | *(boolean)* | Tắt toàn cục AWDL cho cả `hal_iwm` lẫn `hal_iwx`. |
| `-iwmawdlnoht` | *(boolean)* | Giới hạn tốc độ phát dữ liệu AWDL về tối đa **54 Mbps OFDM** (tắt HT20 1x1/2x2 SGI `65–144 Mbps`) nếu cần kiểm tra độ tương thích. |
| `iwmawdlch=<ch>` | `6`, `44`, `149` | Ép kênh xã hội AWDL (mặc định `149` trên 5 GHz, tự lùi về `6` nếu không hỗ trợ 5 GHz). |
| `iwmawdldur=<tu>` | `16`..`100` | Cố định thời lượng cửa sổ Listen Time Event (TU) thay cho chế độ thích nghi tự động (`16 / 32 / 48 / 64 / 72 TU`). |
| `-iwmmacinplaceoff` | *(boolean)* | Tắt tính năng đổi địa chỉ MAC Wi-Fi tại chỗ trên `hal_iwm` (quay lại kiểu khởi động lại firmware truyền thống khi đổi MAC riêng tư). |

## Cờ bổ sung từ `BTLEAdvFixup` & upstream

| Cờ | Tác dụng |
| --- | --- |
| `-btleadvlog` | Ghi thêm chẩn đoán quảng bá BLE vào IORegistry (`BTLEAdvAdvSets`, `BTLEAdvAdvLog`). |
| `-btleadvnoapfs` | Bỏ qua hook kiểm tra APFS trong `BTLEAdvFixup` nếu xung đột với Lilu plugin khác. |
| `-btleadvlocalkeys -btleadvirklist` | *(Thử nghiệm upstream cho Instant Hotspot)* Đọc khoá thiết bị ghép đôi từ System keychain và chuyển lệnh IRK cho controller. |
| `itlwm_cc=<CC>` | Đặt mã quốc gia báo lên macOS (ví dụ `VN`, `US`, `JP`) nếu router lân cận phát sai mã quốc gia; không thay đổi bảng LAR nội bộ của firmware. |
| `-itlwmwpa3` | Bật hỗ trợ WPA3-Personal (SAE/H2E, PMF). |
| `itlwm_lqmint=<sec>` | Giảm tần suất gửi `LqmUpdate` lên WCL (`1..60` giây trừ khi RSSI lệch `>= 3 dB`). |
| `-itlawdlanybuild` | Bỏ qua bước khoá theo số bản dựng macOS (chỉ dùng khi tự thử trên build Tahoe mới hơn `25G342`). |

## Lưu ý khi cập nhật macOS

Trước khi chạy cập nhật macOS (Software Update), hãy tạm xoá `-btleadv` và `-btlelegacy42` (cùng `-btleadvlocalkeys` / `-btleadvirklist` nếu có) khỏi `boot-args` cho 1 lần boot để quá trình cập nhật gia tăng không bị vướng `bluetoothd`.
