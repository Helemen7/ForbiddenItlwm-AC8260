# Wireless Sidecar on Intel 8265

Experimental. Based on xSiwy/ForbiddenItlwm-AC8260 at `412577b` (v1.6.7).

Tested on one laptop only: Intel 8265 (`8086:24FD`, `hal_iwm`), macOS Sequoia 15.7.3 (24G419), one iPad (`iPad12,1`),
SIP enabled, no root patches. Only the Sequoia target was built. Tahoe, Sonoma and other cards are untested.

## What changed

- `llw0`, the low-latency interface Sidecar streams over. The class and most of its integration come from
  [retropineaple/ForbiddenItlwm](https://github.com/retropineaple/ForbiddenItlwm) (commits `8d10afc` and `17f4868`),
  adapted here to `hal_iwm`.
- `hal_iwm` reports the start and end of AWDL availability windows. Without them macOS never sends the unicast master
  indication, traffic registration times out after 3 seconds and Sidecar shows "disconnect other mirroring and AirPlay
  sessions".
- The AWDL radio follows a 5 GHz Wi-Fi channel while a real-time session runs.
- AWDL frames the driver doesn't recognise no longer reach net80211, which took a peer's Block Ack request for the
  router's. Block Ack is declined for AWDL peers.
- The firmware command ring recovers when an answer is lost, and restarts the firmware if it is full.
- `WCL_REASSOC`: macOS's request to move Wi-Fi to the peer's channel when Sidecar starts (`include/ItlWclRoam.hpp`).
- When the access point drops the Mac, the driver joins it again before telling macOS, so the AWDL radio stays on the
  Wi-Fi channel. macOS sees the link go down only if that fails within 5 seconds, or on a second loss within
  30 seconds. It doesn't apply to 802.1X networks.

## State

- Sidecar connects and streams. The longest session so far was about 50 minutes.
- That session was interrupted about 15 seconds after another program (`system_profiler`) started a full Wi-Fi scan,
  and macOS reconnected it by itself in about 8 seconds. The scan is the likely cause, not a proven one.
- Joining again after a lost link passes its host test (`tests/wcl_roam.cpp`) but has never run on hardware: Wi-Fi
  hasn't dropped since it was added. Before it, a drop ended the session with "The device timed out".
- `WCL_REASSOC` passes its host test (`tests/wcl_roam.cpp`) but has never run on hardware: in every session that
  worked, the Mac was already on the iPad's channel. It doesn't support 802.1X networks.
- On the test laptop the Intel UHD 620 froze twice during Sidecar. The driver isn't in the backtraces.
  `forceRenderStandby=0` (WhateverGreen) is being tried against it; it hasn't frozen since, in about an hour of streaming, which is
  too little to call it a fix.

## Reading the state

No root needed:

```
ioreg -l -w0 | grep -E 'ItlIwmAWDLFollow|ItlIwmAWDLState|ItlIwmCommandRing|ItlwmWCLRoam|ItlwmLinkLoss'
```
