#include "../src/adaptive_poll.h"
#include <cassert>
#include <cstdio>
using namespace adaptive_poll;
int main() {
    assert(Delay(60000,0)==60000 && Delay(60000,1)==120000 && Delay(60000,2)==240000);
    assert(Delay(60000,3)==300000 && Delay(3600000,8)==3600000);
    IdlePolicy idle;
    assert(idle.Observe({},60000)==120000);
    assert(idle.Observe({},60000)==240000);
    assert(idle.Observe({},60000)==300000);
    DeviceStatus s; s.key=L"test"; s.percent=94;
    assert(idle.Observe({s},60000)==60000);
    s.asleep=true;
    assert(idle.Observe({s},60000)==120000);
    s.asleep=false;
    ReceiverPolicy r;
    r.Observe(false,1000); assert(r.Due(1001,60000,false));
    r.Observe(false,2000); assert(!r.Due(2001,60000,false));
    assert(r.Due(2001,60000,true) && r.Due(242000,60000,false));
    r.Observe(true,242000); assert(r.Due(242001,60000,false));
    assert(NeedsRetry({L"test"},{}));
    s.percent=-1;
    assert(NeedsRetry({L"test"},{s}));
    s.pollDeferred=true; assert(!NeedsRetry({L"test"},{s}) && !Active(s));
    s.pollDeferred=false; s.asleep=true;
    assert(!NeedsRetry({L"test"},{s}));
    s.asleep=false; s.percent=94; s.cachedReading=true;
    assert(!Active(s));
    s.cachedReading=false; assert(ActiveKeys({s})==std::set<std::wstring>{L"test"});
    std::puts("Adaptive polling: bounded delays, manual bypass, active recovery and no deferred retries passed.");
}
