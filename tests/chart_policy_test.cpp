#include "../src/chart_policy.h"
#include <cassert>
#include <cstdio>
int main() {
    using namespace chart_policy;
    assert(Fraction(100,100,200)==0.0 && Fraction(125,100,200)==0.25);
    assert(Fraction(200,100,200)==1.0 && Fraction(99,100,200)==0.0);
    assert(Fraction(100,200,100)==0.0);
    assert(Join(100,94,1900,93));
    assert(Join(100,94,100+kMaxGapSeconds,93));
    assert(!Join(100,94,101+kMaxGapSeconds,93));
    assert(!Join(100,94,100,93) && !Join(101,94,100,93));
    assert(!Join(100,94,110,50) && !Join(100,-1,110,50) && !Join(100,50,110,101));
    std::puts("Chart policy: true timestamps, range bounds, invalid samples and gaps passed.");
}
