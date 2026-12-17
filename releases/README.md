# ForbiddenItlwm-AC8260 — Release Archive (macOS 26 Tahoe)

Kho lưu trữ toàn bộ các phiên bản kext (`ForbiddenItlwm.kext` + `BTLEAdvFixup.kext`) cho **Dell Latitude 5410 — Intel Dual Band Wireless-AC 8260 (`8086:24F3` / `iwm-8000C-36.ucode`) + Intel Bluetooth 4.2 (`8087:0A2B`)** chạy **macOS 26.7.3 (Tahoe, `25G342`)**, chia rõ 2 thư mục:

- **[`stable/`](stable/)** — Các bản **chạy ổn định** (đã kiểm chứng trên phần cứng thật, ưu tiên dùng hằng ngày / khôi phục nhanh).
- **[`unstable/`](unstable/)** — Các bản **chưa ổn định / thử nghiệm / đang chờ test phần cứng** (lưu đủ cả các bản vá bé để tra cứu & so sánh).

> Mỗi file `.zip` giải nén **1 lần** là có ngay `ForbiddenItlwm.kext`, `BTLEAdvFixup.kext`, `SHA256SUMS.txt` và `BOOT-ARGS-AC8260.txt` (không chứa `config.plist` hay SMBIOS cá nhân).

---

## 1. Bản chạy ổn định (`releases/stable/`)

| Phiên bản | File | Commit | Dung lượng | Trạng thái & Thay đổi chính |
| --- | --- | --- | ---: | --- |
| **v0.0 (Gốc)** | [`v0.0-original-stock-tahoe.zip`](stable/v0.0-original-stock-tahoe.zip) | Upstream stock (`0.6.0` + `0.9.11`) | 14.52 MB | Bản gốc ổn định trước khi mod AC 8260 (Wi-Fi 2.4/5 GHz + BT hoạt động bình thường, chưa có AirDrop/AWDL trên `iwm`). |
| **v1.1** | [`v1.1-airdrop-nopanic-cd570eb.zip`](stable/v1.1-airdrop-nopanic-cd570eb.zip) | `cd570eb` | 14.66 MB | Sửa triệt để panic `commandSleep` trên `hal_iwm`; AirDrop iPad → Mac ổn định không đơ (6 Mbps). |
| **v1.2** | [`v1.2-airdrop-full-44cb6e7.zip`](stable/v1.2-airdrop-full-44cb6e7.zip) | `44cb6e7` | 14.66 MB | Chạy đủ 2 chiều iPad ↔ Mac trên SSD: lặp mDNS 64 TU, UMI/MI-first, ưu tiên BLE `0x05`, HT20 2x2 MIMO lên **130 Mbps** (>600 MB @ 98.78% ACK). |
| **v1.3** | [`v1.3-airdrop-selfheal-6cf6cf9.zip`](stable/v1.3-airdrop-selfheal-6cf6cf9.zip) | `6cf6cf9` | 14.66 MB | Sửa lỗi `err=5` tự tắt vĩnh viễn AWDL: backoff lũy thừa, chờ gỡ TE, tự phục hồi có cooldown và tự bật lại khi tắt/bật Wi-Fi. |
| **v1.5** | [`v1.5-wifi-shield-59ce3c0.zip`](stable/v1.5-wifi-shield-59ce3c0.zip) | `59ce3c0` | 14.66 MB | Hoàn nguyên `v1.4`, thêm lá chắn Wi-Fi (quota thích nghi `104/24`, idle TE nhẹ, nhường scan/bmiss); AirDrop 2 chiều ổn định không crash. |
| **v1.6.5** | [`v1.6.5-soft-cooldown-094cd7b.zip`](stable/v1.6.5-soft-cooldown-094cd7b.zip) | `094cd7b` | 14.66 MB | Bỏ live teardown gây crash firmware, dùng soft cooldown 5/15/30s (`fw=0 err=0 rec=0`); AirDrop đạt **144 Mbps** HT20 SGI (`99.9%` RX / `99.6%` TX ACK), Wi-Fi chạy liền 20+ phút không rớt. |
| **v1.6.7 (Khuyên dùng hiện tại)** | [`v1.6.7-fix-cmdqid-wedge-7e7c9a8.zip`](stable/v1.6.7-fix-cmdqid-wedge-7e7c9a8.zip) | `7e7c9a8` *(CI `6acea23`)* | 14.66 MB | Gồm trọn cải tiến `v1.6.6` (`ItlwmRxErrors` 53k → 12, `r=144M`, 0 rớt Wi-Fi) + sửa triệt để kẹt `cmdqid` `commandPending` sau ~10p rỗi, xử lý `TIME_EVENT_NOTIFICATION` `status=0` và burst đánh thức AirDrop 3s (vẫn giữ `qt=0`). AirDrop 2 chiều ổn định. |

---

## 2. Bản chưa ổn định / Thử nghiệm (`releases/unstable/`)

| Phiên bản | File | Commit | Dung lượng | Trạng thái & Ghi chú lỗi / thử nghiệm |
| --- | --- | --- | ---: | --- |
| **v1.0** | [`v1.0-airdrop-working-3cec9ef.zip`](unstable/v1.0-airdrop-working-3cec9ef.zip) | `3cec9ef` | 14.66 MB | Mốc đầu tiên chạy được AirDrop trên AC 8260 + BT 4.2 (6 Mbps), nhưng dính lỗi panic `commandSleep` sau khi truyền (đã sửa ở `v1.1`). |
| **v1.4** | [`v1.4-airdrop-turbo-3cf434e.zip`](unstable/v1.4-airdrop-turbo-3cf434e.zip) | `3cf434e` | 14.66 MB | Thử nghiệm RX Block Ack + VHT80 780M, nhưng tắt `PROMISC` / bật `FAT_EN_80MHZ` làm AC 8260 mất AirDrop (đã hoàn nguyên ở `v1.5`). |
| **v1.6** | [`v1.6-safe-turbo-88d2a65.zip`](unstable/v1.6-safe-turbo-88d2a65.zip) | `88d2a65` | 14.66 MB | Thử nghiệm ép tốc độ VHT80 qua `TX_CMD` (tới 866M) trên nền `v1.5`; gửi được 1 lần rồi mất hút do STA 20 MHz đụng VHT80. |
| **v1.6.1** | [`v1.6.1-ht20-sgi-144m-f86a798.zip`](unstable/v1.6.1-ht20-sgi-144m-f86a798.zip) | `f86a798` | 14.66 MB | Bỏ VHT80 giữ **144M HT20 SGI** + guard trùng block 80 MHz, nhưng `FRAG_DUAL`/`SF_INIT_OFF`/`max_duration` gây vòng lặp rớt Wi-Fi mỗi 2.5s (`err=18`). |
| **v1.6.2** | [`v1.6.2-fix-dj-loop-2f237ef.zip`](unstable/v1.6.2-fix-dj-loop-2f237ef.zip) | `2f237ef` | 14.66 MB | Sửa vòng lặp DJ 2.5s của `v1.6.1` (bỏ `FRAG_DUAL`/`SF_INIT_OFF`/`max_duration`), nhưng quota idle `112/16` chưa nâng sớm làm AirDrop bị khựng (`rxA=6`). |
| **v1.6.3** | [`v1.6.3-peer-boost-f2c554a.zip`](unstable/v1.6.3-peer-boost-f2c554a.zip) | `f2c554a` | 14.66 MB | Nâng quota `64/64` ngay khi thấy `peerRecent`, nhưng beacon nền làm kẹt `qt=2` → nghẽn sóng 2.4 GHz & treo card (`quạt xám !`). |
| **v1.6.4** | [`v1.6.4-idle-128-0-31ea604.zip`](unstable/v1.6.4-idle-128-0-31ea604.zip) | `31ea604` | 14.66 MB | Hạ idle về `128/0` (`qt=0`) cứu hoàn toàn Wi-Fi 2.4 GHz, nhưng live teardown khi gặp lỗi vẫn gây `fw=3` và `rec=16 → off` (đã sửa ở `v1.6.5`). |
| **v1.6.6** | [`v1.6.6-clean-rx-coex-266a66a.zip`](unstable/v1.6.6-clean-rx-coex-266a66a.zip) | `266a66a` | 14.66 MB | Xoá 53k lỗi RX giả (`53,368 → 12`), 0 rớt Wi-Fi, AirDrop `144M` (`99.96%` RX / `99.87%` TX ACK), nhưng dính kẹt `cmdqid` sau ~10p rỗi làm mất AirDrop (`te` đứng im, `err=60→65`, `bgfail=1` — đã sửa ở `v1.6.7`). |

---

## Boot-args & Cấu hình OpenCore khuyến nghị (`v1.2`–`v1.6.7`)

- **Thứ tự `Kernel → Add`:** `Lilu.kext` → `IntelBluetoothFirmware.kext` → `BlueToolFixup.kext` → `BTLEAdvFixup.kext` (tắt `IntelBTPatcher.kext`) → `ForbiddenItlwm.kext`.
- **`Kernel → Quirks → PowerTimeoutKernelPanic`:** `false` (tránh `pf` chặn `enable_netagent` / QUIC AirDrop trên Tahoe).
- **`boot-args` dùng hằng ngày (logo Táo sạch):**
  ```text
  debug=0x100 keepsyms=1 -igfxblt -vi2c-force-polling -btleadv -btlelegacy42 -iwmawdltest
  ```
- **Các cờ tắt nhanh khi cần test (chỉ thêm vào `boot-args`):**
  - `-iwmawdlnoht`: giới hạn tốc độ phát về tối đa 54 Mbps OFDM (`v1.2`+)
  - `-iwmawdloff`: tắt hoàn toàn AWDL, chỉ chạy Wi-Fi thường

---

## SHA-256 Checksums

### `stable/`
```text
6C76DEE865E707B6A1382CF99D4F5A61C725A95315891E2AEB50551FF9A63B90  stable/v0.0-original-stock-tahoe.zip
8873CFF7865BAC3CFC9E1A3988B78B76644A7914788AA8DF4B3AB9AC4BE885E3  stable/v1.1-airdrop-nopanic-cd570eb.zip
A64805AD07121DF9D8C67C17A1D7C2B9F370FAFB3ABA7FC16409AE7D9DD28E8E  stable/v1.2-airdrop-full-44cb6e7.zip
8C1D4EBCD88F472A7F8323AA092501063858F2AD155D91933E3D3C42E5BE95A1  stable/v1.3-airdrop-selfheal-6cf6cf9.zip
4FEB7E74628CBA82FC34A70EF1C478B3C7D4D51A325C4B5DC011C3BF351DA4C5  stable/v1.5-wifi-shield-59ce3c0.zip
9818898794DF016FB1B19CB54189872499638793240F4175A9C93622AF795D49  stable/v1.6.5-soft-cooldown-094cd7b.zip
21E54B82D23788B59153BA52F24334072E1DFAC7A9CC2F240A49CC88E2710C37  stable/v1.6.7-fix-cmdqid-wedge-7e7c9a8.zip
```

### `unstable/`
```text
6A4B319045C887172BE97EEA10843D6DEBC5C42A4678CDE00D33C5EB61CCEA1F  unstable/v1.0-airdrop-working-3cec9ef.zip
88B788793C26D9C505DAEFD57735CB61133D805B1FFD233C9A10544D78D0BDA9  unstable/v1.4-airdrop-turbo-3cf434e.zip
2545103CC872CB2073DF98AC0C41A3AA2F9372580C578966DE4891FEAA8B3A29  unstable/v1.6-safe-turbo-88d2a65.zip
301168FF528A85E16141E360E9604D6022095A5A447D8E4ECF3089D92E1DA51B  unstable/v1.6.1-ht20-sgi-144m-f86a798.zip
62B7C3DDAEF0D2FC31CFDC372E08F93E0A57AF25A8DE4079E468B56034C3CC15  unstable/v1.6.2-fix-dj-loop-2f237ef.zip
AA2BCC2DA3F6E23FDDB83851145CA5042F9F21571935C0362ACDDF8AA75036B5  unstable/v1.6.3-peer-boost-f2c554a.zip
C64F25741984DCE35E954974A45B7C1DDF5547C3371CE3361911F8A36F67E441  unstable/v1.6.4-idle-128-0-31ea604.zip
F26742085AA0B7674063E9C76817AD39E0FE456AAFBC34701584483731B020FB  unstable/v1.6.6-clean-rx-coex-266a66a.zip
```
