# Phần cứng & Kết quả kiểm chứng (Tested Hardware)

Toàn bộ kết quả đo đạc của nhánh **`ForbiddenItlwm-AC8260`** được thực hiện trực tiếp trên máy thật dưới đây.

## Cấu hình máy thử nghiệm

| Thành phần | Chi tiết |
| --- | --- |
| **Laptop** | Dell Latitude 5410 |
| **CPU** | Intel Core i5-10310U (Comet Lake-U) |
| **Wi-Fi** | Intel Dual Band Wireless-AC 8260 (`8086:24F3`), firmware `iwm-8000C-36.ucode` (`hal_iwm`, `sc_mqrx_supported == 0`) |
| **Bluetooth** | Intel Wireless Bluetooth 4.2 USB (`8087:0A2B`) |
| **macOS** | macOS 26.7.3 Tahoe (`25G342`) |
| **Bootloader** | OpenCore `1.0.9` (`PowerTimeoutKernelPanic = false`, logo Táo sạch không `-v`) |
| **Thiết bị đối ứng** | iPad (AirDrop hai chiều, thử cả ảnh nhỏ, chùm nhiều ảnh & file >200–600 MB) |

## Bảng tổng hợp kết quả theo phiên bản

| Phiên bản | Commit | Thư mục | Tốc độ AirDrop (PHY) | Độ ổn định Wi-Fi & AirDrop |
| --- | --- | --- | --- | --- |
| **v0.0** | Upstream | `stable/` | Không có AWDL | Wi-Fi 2.4/5 GHz + BT ổn định tuyệt đối (bản gốc dự phòng). |
| **v1.0** | `3cec9ef` | `unstable/` | `6 Mbps` | Lần đầu truyền được AirDrop thật trên AC 8260 + BT 4.2; bị panic `commandSleep` sau khi truyền. |
| **v1.1** | `cd570eb` | `stable/` | `6 Mbps` | Hết panic `commandSleep`; iPad → Mac ổn định không đơ. |
| **v1.2** | `44cb6e7` | `stable/` | Tới **`130 Mbps`** (HT20 2x2 LGI) | Đủ 2 chiều iPad ↔ Mac trên SSD; đã test >600 MB đạt `98.78%` ACK (`rxD=142,344`). |
| **v1.3** | `6cf6cf9` | `stable/` | Tới **`130 Mbps`** | Thêm tự phục hồi lỗi `err=5` + re-arm khi tắt/bật Wi-Fi. |
| **v1.4** | `3cf434e` | `unstable/` | Thử VHT80 `780M` | Mất AirDrop do AC 8260 không tương thích `FAT_EN_80MHZ` / tắt `PROMISC`. |
| **v1.5** | `59ce3c0` | `stable/` | Tới **`130 Mbps`** | Hoàn nguyên `v1.4` + Wi-Fi shield; AirDrop 2 chiều ổn định trở lại. |
| **v1.6** | `88d2a65` | `unstable/` | Thử VHT80 `TX_CMD` | Gửi được 1 lần rồi mất hút do VHT80 đụng STA 20 MHz. |
| **v1.6.1** | `f86a798` | `unstable/` | **`144 Mbps`** (HT20 SGI) | Vòng lặp rớt Wi-Fi mỗi 2.5s (`err=18`) do `FRAG_DUAL` / `SF_INIT_OFF` / `max_duration`. |
| **v1.6.2** | `2f237ef` | `unstable/` | **`144 Mbps`** | Hết DJ 2.5s nhưng AirDrop khựng (`rxA=6, qt=1`) do quota idle thấp. |
| **v1.6.3** | `f2c554a` | `unstable/` | **`144 Mbps`** | Kẹt `qt=2` do beacon nền → nghẽn 2.4 GHz / treo card (`quạt xám !`). |
| **v1.6.4** | `31ea604` | `unstable/` | **`144 Mbps`** | Wi-Fi 2.4 GHz ổn nhờ `128/0` idle, nhưng live teardown gây `fw=3` và `rec=16 → off`. |
| **v1.6.5** | `094cd7b` | `stable/` | **`144 Mbps`** | **Đo thực tế 29 phút:** `te=4038/4038 err=0 rec=0 bp=0 fw=0`, scan `19/19`, AirDrop `99.9%` RX / `99.6%` TX ACK, 20+ phút liền không rớt Wi-Fi. |
| **v1.6.6** | `266a66a` | `unstable/` | **`144 Mbps`** | **Đo thực tế 17 phút:** `ItlwmRxErrors` giảm `53,368 → 12` (`CCMP replay=0`, `too short=0`), 0 rớt Wi-Fi, AirDrop `99.96%` RX / `99.87%` TX ACK; phát hiện kẹt `cmdqid` sau ~10p rỗi (`te=1536/1525`, `err=60→65`, `bgfail=1`). |
| **v1.6.7** | `7e7c9a8` *(CI `6acea23`)* | `stable/` *(khuyên dùng)* | **`144 Mbps`** | **Đang dùng hằng ngày trên SSD:** sửa triệt để kẹt `cmdqid` + `TIME_EVENT_NOTIFICATION` `status=0` + burst đánh thức 3s (`qt=0`); AirDrop 2 chiều mượt (trễ ~1–2 s lúc rỗi do ưu tiên Wi-Fi), tiếp tục theo dõi dài ngày. |

## Khả năng mở rộng sang các card `hal_iwm` khác

Các card Intel 8000-series dùng chung `hal_iwm` (ví dụ AC 8265) hoặc 7000/9000-series có thể dùng chung kiến trúc `-iwmawdltest` (và `-btlelegacy42` nếu đi kèm BT 4.2), nhưng hiện tại **chưa được kiểm chứng ngoài AC 8260 (`8086:24F3`)**.
