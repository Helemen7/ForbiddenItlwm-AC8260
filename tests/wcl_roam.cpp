// The access point change macOS asks for when Sidecar starts (include/ItlWclRoam.hpp).
#include <ItlWclRoam.hpp>
#include <cassert>
#include <cstdio>
using namespace AirportWCL;
using Step = Roam::Step;
using Phase = Roam::Phase;

static const uint8_t kOld[6] = {2, 0, 0, 0, 0, 7}, kNew[6] = {2, 0, 0, 0, 0, 100}, kOther[6] = {2, 0, 0, 0, 0, 101};
static const Roam::Net kQuiet = {}, kScanning = {false, true}, kOnTarget = {false, false, true},
    kQueued = {false, true, false, true}, kSearching = {false, false, false, false, true}, kDown = {true};

static ReassocRequest request(uint16_t spec, const uint8_t *bssid)
{
    uint8_t raw[0xbc] = {};
    raw[0] = uint8_t(spec);
    raw[1] = uint8_t(spec >> 8);
    if (bssid)
        memcpy(raw + 0x64, bssid, 6);
    raw[0x90] = raw[0x94] = 1;
    ReassocRequest out;
    assert(decodeReassoc(raw, sizeof(raw), out));
    return out;
}

static void decode()
{
    uint8_t raw[0xbc] = {};
    ReassocRequest out;
    assert(!decodeReassoc(nullptr, 0xbc, out) && !decodeReassoc(raw, 0xbb, out));
    assert(!decodeReassoc(raw, sizeof(raw), out));              // no channel
    raw[0] = 100; raw[1] = 0xc0; raw[0x94] = 1;
    assert(decodeReassoc(raw, sizeof(raw), out) && out.channels[12] == 0x10 && !out.bssidCount);
    raw[1] = 0x80;                                              // 6 GHz band
    assert(!decodeReassoc(raw, sizeof(raw), out));
    raw[0] = 7; raw[1] = 0x10;
    assert(decodeReassoc(raw, sizeof(raw), out) && out.channels[0] == 0x80);
    raw[0x94] = 51;
    assert(!decodeReassoc(raw, sizeof(raw), out));
    raw[0x94] = 1; raw[0x90] = 8;
    assert(!decodeReassoc(raw, sizeof(raw), out));
    raw[0x90] = 3;                                              // zero, broadcast, a real one
    memset(raw + 0x6a, 0xff, 6);
    memcpy(raw + 0x70, kNew, 6);
    assert(decodeReassoc(raw, sizeof(raw), out) && out.bssidCount == 1 && !memcmp(out.bssids[0], kNew, 6));
}

static void success()
{
    Roam r;
    r.begin(request(0xc064, nullptr), 1000);
    assert(r.active() && !r.switching() && r.refused(1000));
    assert(r.tick(1000, kQuiet) == Step::StartScan);
    assert(r.tick(1100, kScanning) == Step::None);
    assert(!r.offer(kOld, kOld, 100, -50) && !r.offer(kNew, kOld, 7, -50) && !r.offer(kNew, kOld, 100, -90));
    assert(!r.scanDone(1200));                                  // nothing heard: scan again
    assert(r.tick(1300, kQuiet) == Step::StartScan);
    assert(r.offer(kNew, kOld, 100, -70) && !r.offer(kOther, kOld, 100, -75) && r.offer(kNew, kOld, 100, -72));
    assert(r.scanDone(1400) && r.phase == Phase::Switch);
    assert(r.tick(1500, kQueued) == Step::None && r.tick(1700, kQueued) == Step::ForceSwitch);
    r.linkHeld = true;
    assert(r.tick(1800, kOnTarget) == Step::None);
    assert(r.arrived(kNew, 2000) && !r.active() && !r.linkHeld && !r.refused(2001) && r.done == 1);
}

static void namedAccessPoint()
{
    Roam r;
    r.begin(request(0xc064, kNew), 0);
    assert(!r.offer(kOther, kOld, 100, -40) && r.offer(kNew, kOld, 100, -70));
}

static void nothingFound()
{
    Roam r;
    r.begin(request(0xc064, nullptr), 0);
    for (unsigned i = 0; i < Roam::kMaxScans; ++i)
        assert(r.tick(i, kQuiet) == Step::StartScan);
    assert(r.tick(10, kQuiet) == Step::Fail);
    Roam stuck;
    stuck.begin(request(0xc064, nullptr), 0);
    assert(stuck.tick(Roam::kScanLimitMs - 1, kScanning) == Step::None);
    assert(stuck.tick(Roam::kScanLimitMs, kScanning) == Step::Fail);
}

static void switchNotTaken()
{
    Roam r;
    r.begin(request(0xc064, nullptr), 0);
    r.offer(kNew, kOld, 100, -70);
    r.scanDone(1);
    assert(r.tick(2, kQuiet) == Step::Fail);
}

static void comesBack(const Roam::Net &net, uint32_t when)
{
    Roam r;
    r.begin(request(0xc064, nullptr), 0);
    r.offer(kNew, kOld, 100, -70);
    r.scanDone(0);
    r.linkHeld = true;
    assert(when < 1 || r.tick(when - 1, kOnTarget) == Step::None);
    assert(r.tick(when, net) == Step::GoBack && r.phase == Phase::Return && r.linkHeld);
    assert(r.tick(when + 1, kSearching) == Step::None);
    assert(!r.arrived(kOld, when + 3000) && r.returned == 1);
    assert(r.refused(when + 3000 + Roam::kBackoffMs - 1) && !r.refused(when + 3000 + Roam::kBackoffMs));
}

static void givesUp()
{
    Roam r;
    r.begin(request(0xc064, nullptr), 0);
    r.offer(kNew, kOld, 100, -70);
    r.scanDone(0);
    r.linkHeld = true;
    assert(r.tick(1, kSearching) == Step::GoBack);
    assert(r.tick(Roam::kReturnLimitMs, kSearching) == Step::None);
    assert(r.tick(1 + Roam::kReturnLimitMs, kSearching) == Step::GiveUp);
    assert(r.tick(5, kDown) == Step::GiveUp);
    // The clock wraps after 49 days.
    Roam late;
    late.begin(request(0xc064, nullptr), 0xffffff00U);
    assert(late.tick(0x10, kScanning) == Step::None);
}

static void regains()
{
    Roam r;
    const Roam::Net authenticating = {}, associated = {false, false, false, false, false, true};
    assert(r.regain(1000) && r.switching() && r.regaining() && r.refused(1001) && !r.regain(1001));
    r.linkHeld = true;
    assert(r.tick(1100, authenticating) == Step::None && r.tick(1200, associated) == Step::None);
    assert(!r.arrived(kOld, 1300) && !r.active() && !r.linkHeld && r.regained == 1 && r.returned == 0);
    assert(!r.refused(1301));                                   // macOS may still ask for a move
    assert(!r.regain(1000 + Roam::kRegainAgainMs - 1) && r.regain(1000 + Roam::kRegainAgainMs));
}

static void regainScansOnceThenGivesUp()
{
    Roam r;
    const Roam::Net authenticating = {};
    assert(r.regain(0));
    r.linkHeld = true;
    assert(r.tick(Roam::kRegainScanMs - 1, authenticating) == Step::None);
    assert(r.tick(Roam::kRegainScanMs, authenticating) == Step::GoBack && r.regaining());
    assert(r.tick(Roam::kRegainScanMs + 100, authenticating) == Step::None);
    assert(r.tick(Roam::kRegainLimitMs - 1, kSearching) == Step::None);
    assert(r.tick(Roam::kRegainLimitMs, kSearching) == Step::GiveUp);
    assert(r.tick(10, kDown) == Step::GiveUp);
    Roam ignored;                                               // net80211 kept the link
    assert(ignored.regain(0) && ignored.tick(Roam::kRegainQuietMs - 1, authenticating) == Step::None);
    assert(ignored.tick(Roam::kRegainQuietMs, authenticating) == Step::Fail);
}

int main()
{
    decode();
    success();
    namedAccessPoint();
    nothingFound();
    switchNotTaken();
    comesBack(kSearching, 5);
    comesBack(kOnTarget, Roam::kSwitchLimitMs);
    givesUp();
    regains();
    regainScansOnceThenGivesUp();
    std::puts("WCL roam (request decoding, scan, switch, way back, back-off, lost link): passed");
    return 0;
}
