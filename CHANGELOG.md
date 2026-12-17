# Changelog — ForbiddenItlwm-AC8260

Lịch sử đầy đủ tất cả các phiên bản và bản vá của nhánh **`ac8260-tahoe`** dành cho **Intel Dual Band Wireless-AC 8260 (`8086:24F3` / `hal_iwm` / `iwm-8000C-36.ucode`) + Intel Bluetooth 4.2 (`8087:0A2B`)** trên **macOS 26.7.3 Tahoe (`25G342`)**.

> **Phân loại kho lưu trữ:**
> - **Ổn định (`Stable`):** lưu tại [`releases/stable/`](releases/stable/) (`v0.0`, `v1.1`, `v1.2`, `v1.3`, `v1.5`, `v1.6.5`, `v1.6.7`).
> - **Chưa ổn định / Thử nghiệm (`Unstable`):** lưu tại [`releases/unstable/`](releases/unstable/) (`v1.0`, `v1.4`, `v1.6`, `v1.6.1`, `v1.6.2`, `v1.6.3`, `v1.6.4`, `v1.6.6`).

---

## v1.6.7 — `7e7c9a8` *(Stable — Bản ổn định khuyến nghị hiện tại; build CI `6acea23`)*
**Tải về:** [`releases/stable/v1.6.7-fix-cmdqid-wedge-7e7c9a8.zip`](releases/stable/v1.6.7-fix-cmdqid-wedge-7e7c9a8.zip)

Sửa dứt điểm lỗi kẹt hàng đợi lệnh firmware (`sc->cmdqid`) làm AirDrop mất sau ~10 phút để rỗi (bắt được từ log thực tế 17 phút trên `v1.6.6`):
- **Triệt tận gốc rò slot `commandPending` trên command ring (`sc->cmdqid`, 256 slot):**
  - `include/ItlIwmHelpers.hpp` & `itlwm/hal_iwm/rx.cpp`: thêm `iwmRxPacketCode()` lọc bit `IWM_CMD_FAILED_MSK` (`0x40`) trước khi `switch (code)` (giúp phản hồi lệnh lỗi khớp đúng `case` và nhánh kiểm tra `IWM_CMD_FAILED_MSK` hoạt động đúng thay vì rơi vào `default:`); bỏ biến `handled` bị khai báo ngoài vòng `while` (gây bỏ sót `iwm_cmd_done()` khi gói thông báo lạ ghép chung buffer RX 4 KB với ACK lệnh); luôn gọi `iwm_cmd_done()` với mọi phản hồi `!(qid & 0x80)` (kèm giải phóng `sc_cmd_resp_pkt[idx]` nếu rơi vào `default:`).
  - Khắc phục hoàn toàn hiện tượng sau 256 lệnh thì `phy.cpp` trả `ENOSPC` cho mọi lệnh host (`te` đứng im tại bội số `256`, `err` tăng +5 mỗi chu kỳ cooldown, `bgfail=1`).
- **Xử lý sạch `TIME_EVENT_NOTIFICATION` có `status == 0`:**
  - `include/ItlIwmHelpers.hpp`, `itlwm/hal_iwm/rx.cpp` & `itlwm/hal_iwm/iwm_awdl.cpp`: thêm `iwmTeNotifEndsActive()` và truyền `notif->status` vào `iwm_awdl_time_event_notif()` (kể cả khi thông báo đến sớm lúc `te_pending`), nhả ngay `te_active` nếu firmware không xếp lịch được TE thay vì chờ 1 giây để gửi `ACTION_REMOVE` thừa.
- **Đánh thức AirDrop nhanh hơn từ trạng thái rỗi mà vẫn giữ `qt=0` cho Wi-Fi:**
  - `itlwm/hal_iwm/iwm_awdl.cpp` & `if_iwmvar.h`: khi macOS bật lại `awdl0` (`want_awdl_prev`: `0 → 1`) hoặc đổi MI service template (`urgentSync`), mở burst discovery `32 TU / 120 ms` trong 3 giây trong khi vẫn giữ `TIME_QUOTA 128/0` (`qt=0`).
- **CI & Kiểm thử:**
  - Thêm unit test cho `iwmRxPacketCode` và `iwmTeNotifEndsActive` trong `tests/iwm_ac8260_helpers.cpp`, thêm `static_assert` khớp `IWM_CMD_FAILED_MSK` ở `ItlIwm.cpp`.
  - Cập nhật runner GitHub Actions sang `macos-26` (`6acea23`); CI run `49826138679` xanh đủ 11/11 bước.
- **Kết quả kiểm chứng thực tế trên SSD (Dell Latitude 5410, macOS 26.7.3):**
  - AirDrop 2 chiều iPad ↔ Mac hoạt động mượt (để rỗi rồi AirDrop lại không còn bị mất hút).
  - Độ trễ ~1–2 giây khi bật AirDrop từ lúc đang rỗi là chủ đích thiết kế (`16 TU / 1000–1500 ms`, `qt=0`) để giữ Wi-Fi ổn định tuyệt đối.

---

## v1.6.6 — `266a66a` *(Unstable — Đã nâng cấp lên `v1.6.7`)*
**Tải về:** [`releases/unstable/v1.6.6-clean-rx-coex-266a66a.zip`](releases/unstable/v1.6.6-clean-rx-coex-266a66a.zip)

Sửa đồng thời 4 nguyên nhân gốc tìm thấy từ log thực tế trên `v1.6.5` (cả ở nhà sóng 5 GHz yếu `-85 dBm` lẫn phòng đông 8 thiết bị Apple):
- **Xoá ~53,000 lỗi RX giả (`en1` `inputErrors`):**
  - `itlwm/hal_iwm/mac80211.cpp`: trên AC 8260 (`sc_mqrx_supported == 0`), bỏ gọi `iwm_ccmp_decap()` trước `ieee80211_inputm()` để `ieee80211_input_ba()` xếp lại thứ tự A-MPDU và loại gói phát lại trước, sau đó `ieee80211_input_hwdecrypt()` kiểm tra ExtIV + replay CCMP (đồng thời sửa bug bộ đếm replay cho khung quản lý bảo vệ 11w/MFP). Khắc phục `29,143` lỗi `CCMP replay` giả.
  - `itlwm/hal_iwm/rx.cpp`: khi AWDL bật, thả êm các gói Control `10–23` byte (ACK/CTS/RTS/BA lọt qua `CONTROL_AND_MGMT | PROMISC` của MAC `LISTENER`) trước kiểm tra `is_rx_tooshort`, và thả êm các gói `PROTECTED` thuộc BSSID hàng xóm hoặc unicast cho máy khác trên cùng AP trước `iwm_rx_hwdecrypt()` (khớp thiết kế của `ItlIwx`). Khắc phục `22,888` lỗi `too short` + ~`900` lỗi giải mã hàng xóm.
- **Sửa xung đột độ rộng kênh khi STA trùng đúng kênh `149` (hoặc `44`):**
  - `include/ItlIwmHelpers.hpp`: bỏ điều kiện `staChannel != awdlChannel` trong `awdlOverlapsSta80MHzBlock()`, giúp PHY #1 luôn hạ về `20 MHz` khi STA ở bất kỳ kênh nào trong block `149..161` (kể cả `149/20 MHz` như log phòng đông `err=93, rec=18`), trong khi tốc độ AirDrop vẫn giữ nguyên tối đa `144 Mbps` HT20 2x2 SGI.
- **Chống phòng đông bật nhầm `qt=2` (`64/64`) khi không dùng AirDrop:**
  - `itlwm/hal_iwm/iwm_awdl.cpp`: chỉ gói **unicast** AWDL gửi đúng tới địa chỉ `awdl_addr` của Mac mới kích hoạt `last_data_us`, `bulk` và `TIME_QUOTA 64/64`; gói multicast mDNS nền hay truyền AirDrop giữa hai máy lạ vẫn chuyển lên `awdl0` (với multicast) nhưng không chiếm sóng Wi-Fi. Không để `urgentSync` (làm mới MI template nền) hay `handshakeActive` đẩy `TIME_QUOTA` sang `64/64`; tắt phase-lock `320 ms` lúc hoàn toàn rỗi.
- **Giảm nhảy kênh lúc rỗi khi Wi-Fi sóng yếu (`SlowWiFiDnsFailure` / `DPS Symptoms`):**
  - `include/ItlIwmHelpers.hpp` & `itlwm/hal_iwm/iwm_awdl.cpp`: tăng chu kỳ AWDL rỗi từ `500 ms` lên `1000 ms`, và tự giãn thành `1500 ms` khi STA RSSI `< -78 dBm` (`~1.1%` airtime). Khi vừa mở AirDrop / có BLE wake, lập tức bật lại nhịp nhanh `28–120 ms`.
- **Kiểm thử & Kết quả đo 17 phút trên SSD:**
  - Unit test bổ sung cho `isAwdlPromiscControlShort`, `isAwdlPromiscForeignProtected`, trùng kênh `149/44` và `weakStaRssi` (CI `49790044047` xanh 11/11 bước).
  - Đo thực tế 17 phút (`ch=149`, RSSI `-71..-84 dBm`): `ItlwmRxErrors` giảm **4,447×** từ `53,368` xuống **`12`** / `157,326` gói (`CCMP replay = 0`, `too short = 0`, `wrong BSS = 0`), 0 lần rớt Wi-Fi, 0 `DPS Symptoms`, AirDrop `r=144M` (`99.96%` RX / `99.87%` TX ACK).
  - **Vấn đề phát hiện (đã sửa ở `v1.6.7`):** sau khi truyền AirDrop xong và để rỗi ~10 phút, rò slot `commandPending` trên `sc->cmdqid` làm `te` đóng băng tại `1536/1525` (`err=60→65`, `bgfail=1`), khiến AirDrop không hiện lại cho tới khi tắt/bật Wi-Fi.

---

## v1.6.5 — `094cd7b` *(Stable)*
**Tải về:** [`releases/stable/v1.6.5-soft-cooldown-094cd7b.zip`](releases/stable/v1.6.5-soft-cooldown-094cd7b.zip)

- **Xoá hoàn toàn crash firmware `fw=3` và tự tắt vĩnh viễn AWDL (`rec=16 → off`):**
  - Gỡ bỏ chuỗi teardown nóng bất đồng bộ (`SCD_QUEUE_CFG` / `REMOVE_STA` / `BINDING_REMOVE` / `MAC_REMOVE`) khi gặp lỗi TE tạm thời — nguyên nhân gây `SYSASSERT / SW_ERR` trên `iwm-8000C-36.ucode`.
  - Thay bằng **soft cooldown**: dừng TE hiện tại (`iwm_awdl_stop_listen_te`), trả quota về `128/0` cho Wi-Fi và nghỉ theo bậc `5 s → 15 s → 30 s` mà vẫn giữ nguyên ngữ cảnh firmware đang sống.
- **Kết quả đo thực tế (29 phút liên tục trên macOS 26.7.3):**
  - `te=4038/4038 err=0 rec=0 bp=0 fw=0`, scan `19/19` thành công (`timeout=0`, `notready=0`).
  - AirDrop đạt tối đa **`r=144M`** (`6096/6101` RX = `99.9%`, `5452/5472` TX ACK = `99.6%`).
  - Wi-Fi giữ kết nối ổn định 20+ phút liền không rớt; chỉ còn các lỗi RX giả và bật nhầm `qt=2` trong phòng đông (đã xử lý ở `v1.6.6`).

---

## v1.6.4 — `31ea604` *(Unstable)*
**Tải về:** [`releases/unstable/v1.6.4-idle-128-0-31ea604.zip`](releases/unstable/v1.6.4-idle-128-0-31ea604.zip)

- Hạ `TIME_QUOTA` khi rỗi về chuẩn **`128/0`** (`qt=0`, 100% ưu tiên STA Wi-Fi) thay vì `112/16`, cứu dứt điểm lỗi Wi-Fi 2.4 GHz bị chấm than / mất kết nối của `v1.6.3`.
- Chặn beacon nền kích `qt=2` và reply-TE storm; chỉ nâng quota `64/64` khi có handshake/data AirDrop.
- **Vấn đề còn lại (đã sửa ở `v1.6.5`):** vẫn giữ live teardown khi gặp 5 lỗi TE liên tiếp nên sinh `fw=3` và tự tắt AWDL sau `rec=16`.

---

## v1.6.3 — `f2c554a` *(Unstable)*
**Tải về:** [`releases/unstable/v1.6.3-peer-boost-f2c554a.zip`](releases/unstable/v1.6.3-peer-boost-f2c554a.zip)

- Sửa lỗi AirDrop bị khựng ở `v1.6.2` bằng cách nâng quota lên `64/64` và `48 TU / 80 ms` ngay khi thấy `peerRecent`.
- **Vấn đề phát sinh (đã sửa ở `v1.6.4`):** beacon nền từ các thiết bị Apple xung quanh khiến `peerRecent` luôn đúng → kẹt `qt=2`, làm nghẽn Wi-Fi 2.4 GHz (biểu tượng quạt xám `!`) và từng gây kẹt trạng thái card Wi-Fi/BT.

---

## v1.6.2 — `2f237ef` *(Unstable)*
**Tải về:** [`releases/unstable/v1.6.2-fix-dj-loop-2f237ef.zip`](releases/unstable/v1.6.2-fix-dj-loop-2f237ef.zip)

- Dập tắt vòng lặp rớt Wi-Fi mỗi 2.5 giây của `v1.6.1`: hoàn nguyên `FRAG_DUAL`, `SF_INIT_OFF`, `max_duration != 0` và `PROBE_REQ` trong tick; thêm bộ đếm `fw=%u` trong `ItlIwmAWDLState`.
- Hạ quota rỗi `112/16` + TE `16 TU / 400 ms` để dập bão mDNS khi `peer=0`.
- **Vấn đề phát sinh (đã sửa ở `v1.6.3`–`v1.6.4`):** không nâng quota đủ sớm khi peer bắt đầu kết nối nên AirDrop bị đứng (`rxA=6, qt=1`).

---

## v1.6.1 — `f86a798` *(Unstable)*
**Tải về:** [`releases/unstable/v1.6.1-ht20-sgi-144m-f86a798.zip`](releases/unstable/v1.6.1-ht20-sgi-144m-f86a798.zip)

- Gỡ VHT80 trên `TX_CMD` gây rớt sau 1 lần truyền ở `v1.6`, chốt mốc tốc độ an toàn **HT20 2x2 SGI `144 Mbps` PHY**, `72 TU / 28 ms` khi truyền bulk, vòng TX 48 gói và thêm bảo vệ trùng block 80 MHz (`awdlOverlapsSta80MHzBlock`).
- **Vấn đề phát sinh (đã sửa ở `v1.6.2`):** thử bật `FRAG_DUAL`, `SF_INIT_OFF`, `max_duration != 0` và `PROBE_REQ` gây vòng lặp rớt Wi-Fi mỗi 2.5s (`err=18`, `notready=41`).

---

## v1.6 — `88d2a65` *(Unstable)*
**Tải về:** [`releases/unstable/v1.6-safe-turbo-88d2a65.zip`](releases/unstable/v1.6-safe-turbo-88d2a65.zip)

- Thử nghiệm tăng tốc TX lên HT20 SGI `144M` và VHT80 tối đa `866M` chỉ qua `TX_CMD` (không đụng `FAT_EN_80MHZ` của STA) với vòng TX 64 gói và cửa sổ bulk `80 TU / 18 ms` trên nền lá chắn Wi-Fi của `v1.5`.
- **Vấn đề phát sinh (đã sửa ở `v1.6.1`):** phát VHT80 trên `GENERAL_PURPOSE STA` 20 MHz chỉ gửi được 1 lần rồi mất hút AirDrop.

---

## v1.5 — `59ce3c0` *(Stable)*
**Tải về:** [`releases/stable/v1.5-wifi-shield-59ce3c0.zip`](releases/stable/v1.5-wifi-shield-59ce3c0.zip)

- Hoàn nguyên các thử nghiệm gây mất AirDrop của `v1.4` (`FAT_EN_80MHZ`, tắt `PROMISC`, RX BA).
- Thêm lớp bảo vệ Wi-Fi sau khi truyền AirDrop: `TIME_QUOTA` thích nghi (`104/24` rỗi → `64/64` khi truyền), TE rỗi nhẹ hơn và tự nhường sóng khi STA scan hoặc bị beacon-miss (`awdlBmissPauseUS`).
- AirDrop 2 chiều chạy ổn định trở lại, không crash.

---

## v1.4 — `3cf434e` *(Unstable — Turbo thử nghiệm)*
**Tải về:** [`releases/unstable/v1.4-airdrop-turbo-3cf434e.zip`](releases/unstable/v1.4-airdrop-turbo-3cf434e.zip)

- Thử nghiệm bật RX Block Ack (A-MPDU receive), phát VHT80 2x2 MIMO tới `780 Mbps PHY`, TE `96 TU` + re-arm `10 ms` + vòng TX 64 gói.
- **Vấn đề phát sinh (đã hoàn nguyên ở `v1.5`):** AC 8260 (`iwm-8000C-36`) không nhận được AirDrop khi tắt `PROMISC` và đổi `FAT_EN_80MHZ`.

---

## v1.3 — `6cf6cf9` *(Stable)*
**Tải về:** [`releases/stable/v1.3-airdrop-selfheal-6cf6cf9.zip`](releases/stable/v1.3-airdrop-selfheal-6cf6cf9.zip)

- Sửa lỗi `err=5` tự tắt vĩnh viễn AWDL sau khi truyền file lớn (>200–800 MB): thêm backoff lũy thừa (`250 → 500 → 1000 → 2000 ms`), chờ gỡ TE trong cùng tick, cooldown tự phục hồi và tự khởi động lại AWDL khi tắt/bật Wi-Fi (`iwm_awdl_on_hw_up`).

---

## v1.2 — `44cb6e7` *(Stable)*
**Tải về:** [`releases/stable/v1.2-airdrop-full-44cb6e7.zip`](releases/stable/v1.2-airdrop-full-44cb6e7.zip)

- **Mốc hoàn chỉnh AirDrop 2 chiều iPad ↔ Mac trên SSD:**
  - Tăng tốc thích nghi **12 → 130 Mbps PHY** (HT20 2x2 MIMO), cửa sổ data `64 TU` + tự bơm tiếp trên `TX_DONE`.
  - Lặp mDNS 64 TU kèm bản sao unicast + UMI/MI-first giúp chiều Mac → iPad hiện iPad nhanh và ổn định.
  - Ưu tiên gói BLE AirDrop (`0x05`) trong `BTLEAdvLegacy42` + chẩn đoán bộ đếm BLE.
  - Thực nghiệm vượt mốc >600 MB truyền file ở `98.78%` ACK.

---

## v1.1 — `cd570eb` *(Stable)*
**Tải về:** [`releases/stable/v1.1-airdrop-nopanic-cd570eb.zip`](releases/stable/v1.1-airdrop-nopanic-cd570eb.zip)

- Sửa triệt để lỗi kernel panic `commandSleep` (gọi ngoài command gate trong `iwm_leave_bss` / `iwm_stop`) và tuần tự hoá các tác vụ `hal_iwm` dưới gate.
- AirDrop iPad → Mac chạy ổn định không còn đơ cứng sau khi gửi (tốc độ nền 6 Mbps).

---

## v1.0 — `3cec9ef` *(Unstable — Mốc lịch sử đầu tiên)*
**Tải về:** [`releases/unstable/v1.0-airdrop-working-3cec9ef.zip`](releases/unstable/v1.0-airdrop-working-3cec9ef.zip)

- Phiên bản đầu tiên truyền thành công file AirDrop thật trên Intel AC 8260 (`hal_iwm`) + Intel BT 4.2 (`8087:0A2B`) với tốc độ 6 Mbps.
- Bao gồm chuỗi bản vá nền (`1acc74f` → `6ea342b` → `02c3dcb` → `3cec9ef`):
  - Kiến trúc 2 MAC trên PHY #1: `P2P_DEVICE` (MAC #1) giữ `IWM_AWDL_STA_ID` để phát qua `TXQ #2` trong Listen Time Event + `LISTENER` (MAC #2) chia sẻ binding để nhận khung Data/Action AWDL.
  - Đồng bộ election/clock, dịch lệnh BT 5.0 Extended Advertising sang BT 4.2 Legacy Advertising (`-btlelegacy42`), giả lập capability BT 4.2 (`0x2003` / `0x1002` / `0x1001`), tắt duplicate filter quét BLE (`0x200C`) và khơi thông vòng TX `awdl0` qua `itlAWDLServiceTransmit`.
- **Vấn đề còn lại (đã sửa ở `v1.1`):** dính kernel panic `commandSleep` sau khi truyền xong.

---

## Giai đoạn nền tảng (trước `v1.0`: `c8b4c0a` → `02c3dcb`)
- `c8b4c0a`: Triển khai Phase 1 (Wi-Fi parity: đổi MAC tại chỗ, polite leave-BSS deauth cho `ItlIwm`), Phase 2 (khung AWDL coex cho `hal_iwm` dưới `-iwmawdltest`), Phase 3 (bộ dịch `BTLEAdvLegacy42` cho Intel BT 4.2) và workflow CI GitHub Actions cho Tahoe.
- `f055ba8`: Khắc phục 9 lỗi rà soát code (`iwm_nic_lock`, non-DQA TXQ, khoá/bảo mật/ưu tiên trong `BTLEAdvLegacy42`, circuit breaker).
- `1acc74f` → `6ea342b`: Hoàn thiện mở khoá kênh `149` sau khi nạp NVM, kẹp khoảng thời gian `ADV_NONCONN_IND >= 0x00A0`, đồng bộ `LISTENER` MAC #2 và xử lý vòng TX/RX.

---

## v0.0 — `fe3e05c` *(Stable — Bản gốc Upstream)*
**Tải về:** [`releases/stable/v0.0-original-stock-tahoe.zip`](releases/stable/v0.0-original-stock-tahoe.zip)

- Bản gốc từ [retropineaple/ForbiddenItlwm](https://github.com/retropineaple/ForbiddenItlwm) (`5271d05e22` — `0.6.0` / `0.7.0-beta.3` + `BTLEAdvFixup 0.9.11`–`0.9.12`) trước khi thêm hỗ trợ AWDL cho `hal_iwm` (AC 8260) và BT 4.2.
- Wi-Fi 2.4/5 GHz + Bluetooth hoạt động ổn định, chưa có AirDrop trên AC 8260.
- Lịch sử chi tiết các thay đổi upstream từ `0.1.0` đến `0.7.0-beta.3` xem tại [retropineaple/ForbiddenItlwm/blob/main/CHANGELOG.md](https://github.com/retropineaple/ForbiddenItlwm/blob/main/CHANGELOG.md).
