// Host unit tests for include/ItlIwmHelpers.hpp (Intel AC 8260 / hal_iwm Phase 1 & Phase 2 logic).
#include <ItlIwmHelpers.hpp>
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace ItlIwmAC8260;

int main()
{
    // 1. In-place MAC address application guards.
    {
        MacApplyInput ok = {true, kStateScan, 0, false, true};
        assert(canApplyMacInPlace(ok));

        MacApplyInput initState = {true, kStateInit, 0, false, true};
        assert(canApplyMacInPlace(initState));

        MacApplyInput off = ok;
        off.macInPlaceOff = true;
        assert(!canApplyMacInPlace(off));

        MacApplyInput noUmac = ok;
        noUmac.umacScan = false;
        assert(!canApplyMacInPlace(noUmac));

        MacApplyInput notRunning = ok;
        notRunning.running = false;
        assert(!canApplyMacInPlace(notRunning));

        MacApplyInput assoc = ok;
        assoc.icState = kStateRun;
        assert(!canApplyMacInPlace(assoc));

        const uint32_t blockers[] = {
            kFlagMacActive, kFlagStaActive, kFlagScanning, kFlagBgscan,
            kFlagHwErr, kFlagShutdown, kFlagRfkill,
        };
        for (uint32_t flag : blockers) {
            MacApplyInput blocked = ok;
            blocked.scFlags = flag;
            assert(!canApplyMacInPlace(blocked));
        }
    }

    // 2. Polite leave-BSS deauthentication & MFP protection guards.
    {
        LeaveBssInput ok = {false, true, true, true, true, true, true, 0, true, true, true};
        assert(shouldSendLeaveDeauth(ok));
        assert(shouldProtectLeaveDeauth(ok));

        LeaveBssInput noMfp = ok;
        noMfp.mfp = false;
        assert(shouldSendLeaveDeauth(noMfp));
        assert(!shouldProtectLeaveDeauth(noMfp));

        LeaveBssInput alreadyLeaving = ok;
        alreadyLeaving.leaving = true;
        assert(!shouldSendLeaveDeauth(alreadyLeaving));

        LeaveBssInput hwErr = ok;
        hwErr.scFlags = kFlagHwErr;
        assert(!shouldSendLeaveDeauth(hwErr));

        LeaveBssInput noPort = ok;
        noPort.portValid = false;
        assert(!shouldSendLeaveDeauth(noPort));

        // Superseded stop guard when a newer stop+init cycle already restarted the adapter.
        assert(shouldSkipSupersededStop(3, 4, true));
        assert(!shouldSkipSupersededStop(3, 4, false));
        assert(!shouldSkipSupersededStop(3, 3, true));
    }

    // 3. AWDL coex opt-in, kill-switches, channel selection, and listen windows.
    {
        assert(isAwdlCoexEnabled(true, false, false, true));
        assert(!isAwdlCoexEnabled(false, false, false, true));
        assert(!isAwdlCoexEnabled(true, true, false, true));
        assert(!isAwdlCoexEnabled(true, false, true, true));
        assert(!isAwdlCoexEnabled(true, false, false, false));

        {
            // Sidecar: home 44, Wi-Fi on 100, the real-time plan names 100 in 12 entries, discovery in 4.
            AwdlFollow f {};
            uint64_t t = 10000000ULL;
            assert(followStationChannel(f, 44, 44, 100, 4, t, t) == 44);
            assert(followStationChannel(f, 44, 44, 0, 12, t, t) == 44);      // not associated: never a radar channel
            assert(followStationChannel(f, 44, 44, 7, 12, t, t) == 44);      // 2.4 GHz Wi-Fi
            assert(followStationChannel(f, 44, 44, 44, 12, t, t) == 44);
            assert(followStationChannel(f, 44, 44, 100, 12, t, t) == 100);
            assert(followStationChannel(f, 44, 100, 100, 12, t + 1900000ULL, t) == 100);
            assert(followStationChannel(f, 44, 100, 100, 12, t + 3000000ULL, t + 2500000ULL) == 100);  // still heard
            assert(followStationChannel(f, 44, 100, 100, 12, t + 4500000ULL, t + 2500000ULL) == 44);   // silent
            assert(followStationChannel(f, 44, 44, 100, 12, t + 4900000ULL, t + 2500000ULL) == 44);
            assert(followStationChannel(f, 44, 44, 100, 12, t + 5000000ULL, t + 2500000ULL) == 100);   // tries again
            assert(followStationChannel(f, 44, 100, 0, 12, t + 5100000ULL, t + 5100000ULL) == 44);     // Wi-Fi left
            assert(f.arrivedUS == 0 && f.homeUntilUS == 0);
        }
        assert(selectAwdlChannel(0, true) == 149);
        assert(selectAwdlChannel(44, true) == 44);
        assert(selectAwdlChannel(6, true) == 6);
        assert(selectAwdlChannel(149, false) == 6);
        assert(selectAwdlChannel(36, true) == 149);

        assert(awdlVht80CtrlPos(149) == 0x1);
        assert(awdlVht80CtrlPos(44) == 0x4);
        assert(awdlVht80CtrlPos(6) == -1);
        assert(awdlVht80CtrlPos(0) == -1);
        assert(awdlVht80BlockStart(149) == 149);
        assert(awdlVht80BlockStart(44) == 36);
        assert(awdlVht80BlockStart(6) == 0);
        assert(awdlVht80BlockStart(165) == 0);
        // 80 MHz overlap guard: any STA channel in the same 80 MHz block (including primary 149/44) narrows AWDL to 20 MHz.
        assert(!awdlOverlapsSta80MHzBlock(149, 0));
        assert(awdlOverlapsSta80MHzBlock(149, 149));
        assert(awdlOverlapsSta80MHzBlock(149, 153));
        assert(awdlOverlapsSta80MHzBlock(149, 157));
        assert(awdlOverlapsSta80MHzBlock(149, 161));
        assert(!awdlOverlapsSta80MHzBlock(149, 36));
        assert(awdlOverlapsSta80MHzBlock(44, 36));
        assert(awdlOverlapsSta80MHzBlock(44, 44));
        assert(!awdlOverlapsSta80MHzBlock(6, 11));

        const AwdlCoexWindow idle = computeAwdlWindow(false, 0);
        const AwdlCoexWindow assocIdle = computeAwdlWindow(true, 0);
        const AwdlCoexWindow assocWeakIdle = computeAwdlWindow(true, 0, false, false, false, false, true);
        const AwdlCoexWindow assocTx = computeAwdlWindow(true, 0, false, false, false, true, true);
        const AwdlCoexWindow assocHandshake = computeAwdlWindow(true, 0, false, false, true, true, true);
        const AwdlCoexWindow active = computeAwdlWindow(true, 0, true, false, false, false, true);
        const AwdlCoexWindow bulk = computeAwdlWindow(true, 0, true, true, false, false, true);
        assert(idle.listenDurationTU == 48 && idle.tickIntervalMs == 80);
        assert(assocIdle.listenDurationTU == 16 && assocIdle.tickIntervalMs == 1000);
        assert(assocWeakIdle.listenDurationTU == 16 && assocWeakIdle.tickIntervalMs == 1500);
        assert(assocTx.listenDurationTU == 32 && assocTx.tickIntervalMs == 120);
        assert(assocHandshake.listenDurationTU == 48 && assocHandshake.tickIntervalMs == 80);
        assert(active.listenDurationTU == 64 && active.tickIntervalMs == 40);
        assert(bulk.listenDurationTU == 72 && bulk.tickIntervalMs == 28);
        assert(computeAwdlWindow(true, 60, true, true).listenDurationTU == 60);
        assert(computeAwdlWindow(true, 5).listenDurationTU == 16);
        assert(computeAwdlWindow(true, 500).listenDurationTU == 16);

        // Bulk transfer detector ignores sparse discovery mDNS (<16 frames/s) and ramps on real bursts.
        uint64_t bWin = 0, bLast = 0;
        uint32_t bCnt = 0;
        for (uint32_t n = 0; n < 15U; ++n)
            noteAwdlBulkFrame(bWin, bCnt, bLast, 1000000ULL + n * 10000ULL);
        assert(!isBulkTransferActive(bLast, 1200000ULL));
        noteAwdlBulkFrame(bWin, bCnt, bLast, 1200000ULL);
        assert(isBulkTransferActive(bLast, 2399999ULL));
        assert(!isBulkTransferActive(bLast, 2400000ULL));

        // Adaptive TIME_QUOTA split (out of IWM_MAX_QUOTA = 128, always max_duration = 0) & beacon-miss STA yield.
        const AwdlQuotaSplit qOff = computeAwdlQuota(false, false);
        const AwdlQuotaSplit qIdle = computeAwdlQuota(true, false);
        const AwdlQuotaSplit qData = computeAwdlQuota(true, true);
        assert(qOff.staQuota == 128U && qOff.awdlQuota == 0U && qOff.awdlMaxDurationTU == 0U);
        assert(qIdle.staQuota == 128U && qIdle.awdlQuota == 0U && qIdle.awdlMaxDurationTU == 0U);
        assert(qData.staQuota == 64U && qData.awdlQuota == 64U && qData.staQuota + qData.awdlQuota == 128U && qData.awdlMaxDurationTU == 0U);
        assert(awdlBmissPauseUS(0, 7) == 0ULL);
        assert(awdlBmissPauseUS(2, 7) == 0ULL);
        assert(awdlBmissPauseUS(3, 7) == 2000000ULL);
        assert(awdlBmissPauseUS(7, 7) == 2000000ULL);
        assert(awdlBmissPauseUS(8, 7) == 5000000ULL);

        // Adaptive unicast data rate_n_flags encoding (12..54M OFDM, 65M HT SISO, 78..130M HT MIMO2).
        assert(awdlRateNFlagsForStep(0, 0x3, true, true) == (5U | (1U << 14)));          // 12M Ant A
        assert(awdlRateNFlagsForStep(1, 0x3, true, true) == (9U | (1U << 14)));          // 24M Ant A
        assert(awdlRateNFlagsForStep(2, 0x2, true, true) == (11U | (2U << 14)));         // 36M Ant B
        assert(awdlRateNFlagsForStep(3, 0x3, true, true) == (3U | (1U << 14)));          // 54M Ant A
        assert(awdlRateNFlagsForStep(4, 0x3, true, true) == ((1U << 8) | 7U | (1U << 14)));   // HT MCS7 65M
        assert(awdlRateNFlagsForStep(5, 0x3, true, true) == ((1U << 8) | 12U | (0x3U << 14))); // HT MCS12 78M 2x2
        assert(awdlRateNFlagsForStep(8, 0x3, true, true) == ((1U << 8) | 15U | (0x3U << 14))); // HT MCS15 130M 2x2
        assert(awdlRateNFlagsForStep(9, 0x3, true, true) == ((1U << 8) | (1U << 13) | 15U | (0x3U << 14))); // HT20 SGI 144M
        assert(awdlRateNFlagsForStep(14, 0x3, true, true) == ((1U << 8) | (1U << 13) | 15U | (0x3U << 14))); // Clamped to 20 MHz 144M
        assert(awdlRateMbpsForStep(8) == 130U && awdlRateMbpsForStep(9) == 144U && awdlRateMbpsForStep(14) == 144U);
        // HT disabled caps at 54M OFDM; SISO or single-antenna caps HT at MCS7 (65M).
        assert(awdlRateNFlagsForStep(9, 0x3, false, true) == (3U | (1U << 14)));
        assert(awdlRateNFlagsForStep(9, 0x3, true, false) == ((1U << 8) | 7U | (1U << 14)));
        assert(awdlRateNFlagsForStep(9, 0x1, true, true) == ((1U << 8) | 7U | (1U << 14)));

        // Phase-locked AW tick alignment.
        const AwdlAlignedTick noPeer = computeAlignedTick(false, false, 50000, 20000, 80, 120);
        assert(noPeer.startNow && noPeer.delayMs == 120);

        const AwdlAlignedTick defer = computeAlignedTick(true, false, 50000, 20000, 80, 120);
        assert(!defer.startNow && defer.delayMs == 47);

        const AwdlAlignedTick inAw = computeAlignedTick(true, true, 50000, 25000, 80, 120);
        assert(inAw.startNow && inAw.delayMs == 102);

        const AwdlAlignedTick imminent = computeAlignedTick(true, false, 10000, 15000, 80, 120);
        assert(imminent.startNow && imminent.delayMs == 92);

        const AwdlAlignedTick hugeGap = computeAlignedTick(true, false, 600000, 0, 80, 120);
        assert(hugeGap.startNow && hugeGap.delayMs == 120);
    }

    // 4. AWDL Action and Data frame classifiers.
    {
        uint8_t action[44] = {};
        action[0] = 0xd0;
        memcpy(action + 16, kAwdlBssid, 6);
        action[24] = 0x7f;
        action[25] = 0x00;
        action[26] = 0x17;
        action[27] = 0xf2;
        action[28] = 0x08;
        assert(isAwdlActionFrame(action, sizeof(action)));
        assert(!isAwdlDataFrame(action, sizeof(action)));

        // Wrong OUI fails Action check.
        uint8_t badOui[44];
        memcpy(badOui, action, sizeof(action));
        badOui[27] = 0xf3;
        assert(!isAwdlActionFrame(badOui, sizeof(badOui)));
        assert(!isAwdlActionFrame(action, 28));

        // Valid AWDL QoS Data frame (NoDS, BSSID = 00:25:00:ff:94:73).
        uint8_t data[40] = {};
        data[0] = 0x88; // QoS Data (type=0x08, subtype=0x80)
        data[1] = 0x00; // NoDS
        memcpy(data + 16, kAwdlBssid, 6);
        assert(isAwdlDataFrame(data, sizeof(data)));
        assert(!isAwdlActionFrame(data, sizeof(data)));

        // Null QoS data must be excluded.
        data[0] = 0xc8;
        assert(!isAwdlDataFrame(data, sizeof(data)));

        // STA-to-AP data frame (ToDS=1) must be excluded.
        data[0] = 0x88;
        data[1] = 0x01;
        assert(!isAwdlDataFrame(data, sizeof(data)));

        // AWDL LISTENER promiscuous short control & foreign protected RX filters.
        uint8_t ctlAck[10] = {0xd4}; // ACK (type=CTL 0x04)
        uint8_t ctlBa[20] = {0x94};  // BA (type=CTL 0x04)
        uint8_t shortData[16] = {0x08};
        assert(isAwdlPromiscControlShort(ctlAck, sizeof(ctlAck)));
        assert(isAwdlPromiscControlShort(ctlBa, sizeof(ctlBa)));
        assert(!isAwdlPromiscControlShort(ctlAck, 9));
        assert(!isAwdlPromiscControlShort(shortData, sizeof(shortData)));

        const uint8_t bssid[6] = {0x30, 0xde, 0x4b, 0x28, 0x6b, 0xca};
        const uint8_t otherAp[6] = {0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
        const uint8_t myMac[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
        const uint8_t peerMac[6] = {0x12, 0x22, 0x32, 0x42, 0x52, 0x62};
        const uint8_t bcast[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
        uint8_t prot[32] = {};
        prot[0] = 0x88;
        prot[1] = 0x42; // FromDS + Protected
        memcpy(prot + 4, myMac, 6);
        memcpy(prot + 10, bssid, 6);
        assert(!isAwdlPromiscForeignProtected(prot, sizeof(prot), true, bssid, myMac)); // own AP -> us: keep
        memcpy(prot + 4, bcast, 6);
        assert(!isAwdlPromiscForeignProtected(prot, sizeof(prot), true, bssid, myMac)); // own AP -> mcast: keep
        memcpy(prot + 4, peerMac, 6);
        assert(isAwdlPromiscForeignProtected(prot, sizeof(prot), true, bssid, myMac));  // own AP -> other STA: drop
        memcpy(prot + 4, myMac, 6);
        memcpy(prot + 10, otherAp, 6);
        assert(isAwdlPromiscForeignProtected(prot, sizeof(prot), true, bssid, myMac));  // foreign AP: drop
        assert(!isAwdlPromiscForeignProtected(prot, sizeof(prot), false, bssid, myMac)); // not in RUN: keep
        prot[1] = 0x00; // unprotected AWDL frame: never dropped
        assert(!isAwdlPromiscForeignProtected(prot, sizeof(prot), true, bssid, myMac));
    }

    // 5. Management queue index selection (DQA vs legacy), TE stuck watchdog, and reply TE kick.
    assert(mgmtTxQueueIndex(true, 5, 0) == 5);
    assert(mgmtTxQueueIndex(false, 5, 0) == 0);

    // TE stuck watchdog: 1.0 s default exceeds max_delay (512 ms) + max duration (102 ms).
    assert(!isTeStuck(false, 100000ULL, 5000000ULL));
    assert(!isTeStuck(true, 0ULL, 5000000ULL));
    assert(!isTeStuck(true, 1000000ULL, 1500000ULL));
    assert(!isTeStuck(true, 1000000ULL, 2000000ULL)); // exact boundary is not stuck
    assert(isTeStuck(true, 1000000ULL, 2000001ULL));
    assert(!isTeStuck(true, 2000000ULL, 1500000ULL)); // clock rollback guard

    // Fast reply TE kick when peer frame arrives outside an active TE, suppressing background beacons on STA.
    {
        ReplyTeKickInput base = {true, false, false, false, true, true, false, false, 100000ULL, 0ULL, 0ULL, true, false};
        // Background beacons while STA is associated must never kick reply TEs.
        assert(!shouldKickReplyTe(base));

        ReplyTeKickInput blocked = base;
        blocked.fromPeer = false; blocked.hasQueuedTx = true; assert(!shouldKickReplyTe(blocked));
        blocked = base; blocked.teActive = true; blocked.hasQueuedTx = true; assert(!shouldKickReplyTe(blocked));
        blocked = base; blocked.tePending = true; blocked.hasQueuedTx = true; assert(!shouldKickReplyTe(blocked));
        blocked = base; blocked.kickPending = true; blocked.hasQueuedTx = true; assert(!shouldKickReplyTe(blocked));
        blocked = base; blocked.radioBusy = true; blocked.hasQueuedTx = true; assert(!shouldKickReplyTe(blocked));

        // Urgent MI/UMI sync / Data RX uses fast 16 ms cooldown even while STA is associated.
        ReplyTeKickInput urgentWait = base;
        urgentWait.urgentSync = true;
        urgentWait.lastTeEndUS = 100000ULL;
        urgentWait.lastSyncTxUS = 115000ULL;
        urgentWait.nowUS = 115000ULL;
        assert(!shouldKickReplyTe(urgentWait));
        urgentWait.nowUS = 116000ULL;
        assert(shouldKickReplyTe(urgentWait));

        // Unassociated STA still answers peer frames after 48 ms cooldown.
        ReplyTeKickInput unassoc = base;
        unassoc.staAssociated = false;
        unassoc.lastTeEndUS = 100000ULL;
        unassoc.nowUS = 147999ULL;
        assert(!shouldKickReplyTe(unassoc));
        unassoc.nowUS = 148000ULL;
        assert(shouldKickReplyTe(unassoc));

        // Queued AirDrop TX allows faster 16 ms STA cooldown and bypasses sync spacing.
        ReplyTeKickInput txWait = base;
        txWait.hasQueuedTx = true;
        txWait.lastTeEndUS = 100000ULL;
        txWait.lastSyncTxUS = 114000ULL;
        txWait.nowUS = 115000ULL;
        assert(!shouldKickReplyTe(txWait));
        txWait.nowUS = 116000ULL;
        assert(shouldKickReplyTe(txWait));
    }

    // Self-healing error backoff and bounded recovery cooldown.
    {
        const AwdlErrorAction e0 = computeAwdlErrorAction(0, 0);
        assert(!e0.teardown && !e0.disable && e0.delayMs == 0U);
        const AwdlErrorAction e1 = computeAwdlErrorAction(1, 0);
        const AwdlErrorAction e2 = computeAwdlErrorAction(2, 0);
        const AwdlErrorAction e3 = computeAwdlErrorAction(3, 0);
        const AwdlErrorAction e4 = computeAwdlErrorAction(4, 0);
        assert(!e1.teardown && !e1.disable && e1.delayMs == 250U);
        assert(!e2.teardown && !e2.disable && e2.delayMs == 500U);
        assert(!e3.teardown && !e3.disable && e3.delayMs == 1000U);
        assert(!e4.teardown && !e4.disable && e4.delayMs == 2000U);

        const AwdlErrorAction r0 = computeAwdlErrorAction(5, 0);
        const AwdlErrorAction r2 = computeAwdlErrorAction(5, 2);
        const AwdlErrorAction r4 = computeAwdlErrorAction(5, 4);
        const AwdlErrorAction r8 = computeAwdlErrorAction(5, 8);
        assert(r0.teardown && !r0.disable && r0.delayMs == 5000U);
        assert(r2.teardown && !r2.disable && r2.delayMs == 15000U);
        assert(r4.teardown && !r4.disable && r4.delayMs == 30000U);
        assert(r8.teardown && !r8.disable && r8.delayMs == 30000U);
    }

    // RX packet command code decoding (IWM_CMD_FAILED_MSK stripping) & TE notification status.
    {
        assert(iwmRxPacketCode(0x00, 0x29) == 0x0029U);
        assert(iwmRxPacketCode(0x40, 0x29) == 0x0029U); // failed legacy TIME_EVENT_CMD still matches 0x29
        assert(iwmRxPacketCode(0x01, 0x0c) == 0x010cU); // wide LONG_GROUP | SCAN_REQ_UMAC
        assert(iwmRxPacketCode(0x41, 0x0c) == 0x010cU); // failed wide command preserves group_id 0x01
        assert(iwmRxPacketCode(0x0b, 0x01) == 0x0b01U); // PROT_OFFLOAD_GROUP preserved

        constexpr uint32_t kStart = 1U;
        constexpr uint32_t kEnd = 2U;
        assert(!iwmTeNotifEndsActive(kStart, 1U, kStart, kEnd)); // scheduled start stays active
        assert(iwmTeNotifEndsActive(kStart, 0U, kStart, kEnd));  // unscheduled start clears immediately
        assert(iwmTeNotifEndsActive(kEnd, 1U, kStart, kEnd));    // normal end clears
        assert(iwmTeNotifEndsActive(kEnd, 0U, kStart, kEnd));    // aborted end clears
        assert(iwmTeNotifEndsActive(kStart | kEnd, 1U, kStart, kEnd));
        assert(!iwmTeNotifEndsActive(0U, 0U, kStart, kEnd));
    }

    // Command ring: an answer frees older slots only, across the wrap.
    {
        assert(commandSentBefore(9, 10, 12, 256));
        assert(commandSentBefore(200, 10, 12, 256)); // sent before the wrap
        assert(commandSentBefore(12, 10, 12, 256));  // oldest possible slot
        assert(!commandSentBefore(10, 10, 12, 256)); // the answered slot itself
        assert(!commandSentBefore(11, 10, 12, 256)); // sent after it
        assert(!commandSentBefore(5, 250, 6, 256));  // sent after it, past the wrap
        assert(commandSentBefore(6, 250, 6, 256));

        // Replay: one answer in 40 is lost. The ring must never refuse a command.
        bool pending[256] = {};
        int cur = 0;
        for (int n = 0; n < 5000; n++) {
            assert(!pending[cur]);
            const int idx = cur;
            pending[idx] = true;
            cur = (cur + 1) % 256;
            if (n % 40 == 7)
                continue;
            pending[idx] = false;
            for (int slot = 0; slot < 256; slot++)
                if (pending[slot] && commandSentBefore(slot, idx, cur, 256))
                    pending[slot] = false;
        }
    }

    puts("ItlIwmHelpers (AC 8260): MAC in-place, leave-BSS, AWDL coex, TE watchdog/kick, error recovery & classifiers: passed");
    return 0;
}
