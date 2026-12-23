// The access point change macOS asks for with WCL_REASSOC: when Sidecar or AirPlay starts, macOS moves the Mac's
// Wi-Fi to the peer's channel ("Requesting Roam from CurInfraChannel 7 to NewInfraChannel 100"), because AWDL and
// the access point then share one channel. Bookkeeping only, so it can be tested on the host; WCL.cpp carries out
// the steps it returns and runs it under the command gate.
//
// Scan: background scan of the requested channels, still on the old access point.
// Switch: the old access point has been told, net80211 joins the new one. macOS isn't told the link is down.
// Return: that failed, so net80211 looks for the old access point again. If this fails too, macOS gets the link down.
//
// Regain isn't asked for: the access point dropped the Mac. macOS needs 7 s to join again, and meanwhile it takes
// AWDL off the Wi-Fi channel, so a Sidecar session times out (8 s). net80211 authenticates again by itself within a
// fraction of a second, so macOS is only told if that fails.
#pragma once
#include <stdint.h>
#include <string.h>

namespace AirportWCL {

struct ReassocRequest {
    uint8_t channels[32];
    uint8_t bssids[7][6];
    uint32_t bssidCount;    // 0: any access point of the network
};

// Sequoia's apple80211_reassoc (0xbc bytes): 0x00 chanspecs (uint16), 0x64 BSSIDs, 0x90 BSSID count, 0x94 chanspec
// count. Chanspec band bits 15:14 are 0 for 2.4 GHz and 3 for 5 GHz; the low byte is the channel.
inline bool decodeReassoc(const void *buffer, size_t length, ReassocRequest &out)
{
    if (!buffer || length < 0xbc)
        return false;
    const uint8_t *p = static_cast<const uint8_t *>(buffer);
    uint32_t bssids, specs;
    memcpy(&bssids, p + 0x90, 4);
    memcpy(&specs, p + 0x94, 4);
    if (bssids > 7 || specs > 50)
        return false;
    out = {};
    bool usable = false;
    for (uint32_t i = 0; i < specs; ++i) {
        const unsigned channel = p[2 * i], band = p[2 * i + 1] >> 6;
        if (!channel || channel > 196 || (channel <= 14 ? band != 0 : band != 3))
            continue;
        out.channels[channel / 8] |= uint8_t(1U << (channel % 8));
        usable = true;
    }
    for (uint32_t i = 0; i < bssids; ++i) {
        const uint8_t *bssid = p + 0x64 + 6 * i;
        uint8_t all = 0xff, any = 0;
        for (unsigned j = 0; j < 6; ++j) {
            all &= bssid[j];
            any |= bssid[j];
        }
        // An all-zero or broadcast entry names no access point.
        if (any && all != 0xff)
            memcpy(out.bssids[out.bssidCount++], bssid, 6);
    }
    return usable;
}

struct Roam {
    enum class Phase : uint8_t { Idle, Scan, Switch, Return, Regain };
    enum class Step : uint8_t { None, StartScan, ForceSwitch, GoBack, Fail, GiveUp };
    static constexpr uint32_t kTickMs = 100, kMaxScans = 5, kScanLimitMs = 6000, kForceMs = 300,
        kSwitchLimitMs = 8000, kReturnLimitMs = 10000, kBackoffMs = 60000,
        kRegainLimitMs = 5000, kRegainScanMs = 1500, kRegainQuietMs = 1000, kRegainAgainMs = 30000;
    static constexpr int kMinRssi = -82;

    struct Net {
        bool down;          // the interface is stopped
        bool scanning;      // a background scan is running
        bool onTarget;      // net80211's access point is the new one
        bool switchQueued;  // net80211 waits for the old access point's frames before it switches
        bool searching;     // net80211 is back to scanning for an access point
        bool associated;    // net80211 is associated; the keys may still be missing
    };

    Phase phase = Phase::Idle;
    ReassocRequest request = {};
    uint8_t target[6] = {};
    int targetRssi = 0;
    bool found = false;
    bool linkHeld = false;  // net80211 reported the link down and macOS wasn't told
    uint32_t phaseMs = 0, scans = 0;
    uint32_t backoffFromMs = 0;
    bool backoff = false;
    uint32_t requests = 0, done = 0, notFound = 0, returned = 0, lost = 0;
    bool regainScanned = false, regainedBefore = false;
    uint32_t regainFromMs = 0;
    uint32_t drops = 0, regained = 0, gone = 0;

    bool active() const { return phase != Phase::Idle; }
    // macOS isn't told about a link down in these phases.
    bool switching() const { return phase == Phase::Switch || phase == Phase::Return || regaining(); }
    bool regaining() const { return phase == Phase::Regain; }

    // A failed switch costs seconds of Wi-Fi and macOS repeats the request every 15 s: the next one waits a minute.
    bool refused(uint32_t now) const { return active() || (backoff && now - backoffFromMs < kBackoffMs); }

    void begin(const ReassocRequest &wanted, uint32_t now)
    {
        request = wanted;
        memset(target, 0, sizeof(target));
        targetRssi = 0;
        found = linkHeld = backoff = false;
        scans = 0;
        ++requests;
        enter(Phase::Scan, now);
    }

    // The access point dropped the Mac. True if macOS needn't know yet. An access point that keeps doing it isn't
    // hidden from macOS, which may choose another network.
    bool regain(uint32_t now)
    {
        if (active() || (regainedBefore && now - regainFromMs < kRegainAgainMs))
            return false;
        regainedBefore = true;
        regainFromMs = now;
        regainScanned = linkHeld = false;
        ++drops;
        enter(Phase::Regain, now);
        return true;
    }

    // A beacon of the same network. True if it is the best access point so far (or that one again).
    bool offer(const uint8_t *bssid, const uint8_t *current, unsigned channel, int rssi)
    {
        if (phase != Phase::Scan || channel > 255 || !(request.channels[channel / 8] & (1U << (channel % 8))) ||
            rssi < kMinRssi || !memcmp(bssid, current, 6))
            return false;
        bool wanted = !request.bssidCount;
        for (uint32_t i = 0; i < request.bssidCount; ++i)
            wanted |= !memcmp(bssid, request.bssids[i], 6);
        if (!wanted || (found && memcmp(bssid, target, 6) && rssi <= targetRssi))
            return false;
        memcpy(target, bssid, 6);
        targetRssi = rssi;
        found = true;
        return true;
    }

    // The scan ended. True if there is an access point to switch to.
    bool scanDone(uint32_t now)
    {
        if (phase != Phase::Scan || !found)
            return false;
        enter(Phase::Switch, now);
        return true;
    }

    Step tick(uint32_t now, const Net &net)
    {
        const uint32_t elapsed = now - phaseMs;
        if (phase == Phase::Idle)
            return Step::None;
        if (net.down)
            return Step::GiveUp;
        switch (phase) {
            case Phase::Scan:
                if (elapsed >= kScanLimitMs)
                    return Step::Fail;
                if (net.scanning)
                    return Step::None;
                if (scans >= kMaxScans)
                    return Step::Fail;
                ++scans;
                // net80211 forgets the access points it knows when it scans, so only this scan's count.
                found = false;
                return Step::StartScan;
            case Phase::Switch:
                if (net.switchQueued)
                    return elapsed >= kForceMs ? Step::ForceSwitch : Step::None;
                if (!net.onTarget && !linkHeld && !net.searching)
                    return Step::Fail;      // net80211 didn't take the new access point: nothing has changed
                if (net.searching || elapsed >= kSwitchLimitMs) {
                    enter(Phase::Return, now);
                    return Step::GoBack;
                }
                return Step::None;
            case Phase::Return:
                return elapsed >= kReturnLimitMs ? Step::GiveUp : Step::None;
            case Phase::Regain:
                if (!linkHeld)      // net80211 ignored it: nothing has changed
                    return elapsed >= kRegainQuietMs ? Step::Fail : Step::None;
                if (elapsed >= kRegainLimitMs)
                    return Step::GiveUp;
                if (regainScanned || net.searching || net.associated || elapsed < kRegainScanMs)
                    return Step::None;
                regainScanned = true;   // no answer to the authentication: look for the access point first
                return Step::GoBack;
            default:
                return Step::None;
        }
    }

    // The link came up on `bssid`. True if the move macOS asked for is done.
    bool arrived(const uint8_t *bssid, uint32_t now)
    {
        if (regaining()) {
            ++regained;
            finish(false, now);
            return false;
        }
        const bool moved = switching() && !memcmp(bssid, target, 6);
        if (moved)
            ++done;
        else
            ++returned;
        finish(!moved, now);
        return moved;
    }

    void finish(bool penalty, uint32_t now)
    {
        phase = Phase::Idle;
        linkHeld = false;
        backoff = penalty;
        backoffFromMs = now;
    }

private:
    void enter(Phase next, uint32_t now)
    {
        phase = next;
        phaseMs = now;
    }
};

}
