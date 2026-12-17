# Roadmap — ForbiddenItlwm-AC8260

Kế hoạch phát triển và kiểm chứng tiếp theo cho nhánh **`hal_iwm` (Intel AC 8260) + Intel BT 4.2 (`-btlelegacy42`)** trên macOS Tahoe.

## Đang thực hiện

- **Theo dõi sử dụng dài ngày `v1.6.7` (`7e7c9a8` — Stable):**
  - Kiểm chứng rảnh lâu (>30 phút – vài giờ) và chu kỳ Sleep / Wake lặp lại để chắc chắn không còn hiện tượng kẹt `cmdqid` hay hụt nhịp đánh thức AirDrop.

## Sắp tới

- **Xoay vòng (time-slice) quảng bá BLE trên Intel BT 4.2 (`-btlelegacy42`):**
  - Chip BT 4.2 chỉ có 1 khe phần cứng nên hiện ưu tiên cố định `AirDrop (0x05) > NearbyAction (0x0F) > Handoff/NearbyInfo (0x0C/0x10)`.
  - Nghiên cứu xoay vòng nhẹ các set Continuity đang hoạt động để cải thiện chiều **Mac → iPad** cho **Handoff** và **Universal Clipboard** mà không làm chậm nhịp đánh thức AirDrop.
- **Kiểm chứng Sleep / Wake dài hạn trên AC 8260:** đảm bảo sau khi gập/mở nắp máy, cả STA Wi-Fi, `BTLEAdvLegacy42` và AWDL tự phục hồi sạch không cần tắt/bật Wi-Fi.
- **Hỗ trợ thêm các card `hal_iwm` khác (AC 8265 / 7265 / 9260):** chờ báo cáo từ người dùng có phần cứng tương ứng.

## Không đặt mục tiêu (giới hạn phần cứng AC 8260 / Hackintosh)

- **VHT80 TX / RX Block Ack trên `iwm-8000C-36.ucode`:** đã thử nghiệm ở `v1.4` và `v1.6` — firmware `8000C-36` không hỗ trợ `FAT_EN_80MHZ` hay tắt `PROMISC` trên `GENERAL_PURPOSE STA` của AWDL; trần ổn định thực tế là **HT20 2x2 SGI `144 Mbps` PHY**.
- **Sidecar / Universal Control qua Wi-Fi & iPhone Mirroring:** giới hạn của giao thức/T2/Apple Silicon (Sidecar qua USB hoạt động bình thường).
- **Internet Sharing qua Wi-Fi:** firmware/driver không hỗ trợ phát AP.

## Đã hoàn thành gần đây

- **`v1.6.7` (`7e7c9a8` — Stable):** sửa triệt để kẹt command ring `sc->cmdqid` (`IWM_CMD_FAILED_MSK` + bỏ `handled` ngoài vòng lặp + luôn gọi `iwm_cmd_done()`), xử lý `TIME_EVENT_NOTIFICATION` `status=0` và burst đánh thức 3 giây (`qt=0`); AirDrop 2 chiều hoạt động mượt.
- **`v1.6.6` (`266a66a`):** xoá 53k lỗi RX giả (`53,368 → 12`), sửa đụng kênh `149`, chống phòng đông bật nhầm `qt=2`, giãn idle `1000/1500 ms` (0 rớt Wi-Fi, 0 `DPS Symptoms`).
- **`v1.6.5` (`094cd7b` — Stable):** thay live teardown bằng soft cooldown `5/15/30 s`, loại bỏ hoàn toàn `fw=3` và `rec=16 → off`, đạt `144M` ổn định (`err=0 rec=0 fw=0`).
- **`v1.6.4` (`31ea604`):** đưa idle quota về `128/0` (`qt=0`) ưu tiên 100% STA Wi-Fi.
- **`v1.2`–`v1.5`:** hoàn thiện AirDrop 2 chiều 130–144 Mbps, tự phục hồi lỗi TE và lá chắn Wi-Fi.
- **`v1.0`–`v1.1`:** khởi chạy thành công AirDrop thật đầu tiên trên AC 8260 + Intel BT 4.2 và sửa dứt điểm panic `commandSleep`.
