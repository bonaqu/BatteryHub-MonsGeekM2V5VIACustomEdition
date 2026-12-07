#include "../src/brands.h"
#include <cassert>
#include <cstdio>
int main() {
    int count=0; const auto* palette=CustomColors(count);
    assert(count==8);
    for(int i=0;i<count;++i) {
        assert(IsCustomAccent(palette[i].accent));
        auto dark=AccentColor(palette[i].accent,false),light=AccentColor(palette[i].accent,true);
        assert(dark.r==palette[i].dark.r && dark.g==palette[i].dark.g && dark.b==palette[i].dark.b);
        assert(light.r==palette[i].light.r && light.g==palette[i].light.g && light.b==palette[i].light.b);
        DeviceStatus d; d.name=palette[i].name;
        assert(!IsCustomAccent(BrandOf(d)));
    }
    assert(!IsCustomAccent(Accent::None) && !IsCustomAccent((Accent)999));
    std::puts("Custom colors: all eight palettes and independent brand detection passed.");
}
