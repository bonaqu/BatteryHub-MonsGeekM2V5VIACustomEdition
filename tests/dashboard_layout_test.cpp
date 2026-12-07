#include "../src/dashboard_layout.h"
#include <cassert>
#include <cstdio>
int main() {
    using namespace dashboard_layout;
    auto g=Cards(960,14,14,350,190);
    assert(g.columns==2 && g.width==459 && GridHeight(g,5)==626);
    auto n=Cards(640,14,14,350,190);
    assert(n.columns==1 && n.width==612 && GridHeight(n,2)==422);
    assert(ClampScroll(-10,900,500)==0 && ClampScroll(900,900,500)==400);
    assert(ClampScroll(20,300,500)==0 && Zoom(20)==80 && Zoom(300)==150);
    assert(!TwoColumns(899,900) && TwoColumns(900,900));
    std::puts("Dashboard layout: responsive grid, zoom bounds and scroll limits passed.");
}
