#pragma once
#include <algorithm>
#include <cstddef>
namespace dashboard_layout {
struct Grid { int columns, width, height, pad, gap; };
inline Grid Cards(int width, int pad, int gap, int minWidth, int height) {
    const int available = std::max(1,width-2*pad);
    int columns = std::max(1,(available+gap)/(std::max(1,minWidth)+gap));
    return {columns,std::max(1,(available-(columns-1)*gap)/columns),height,pad,gap};
}
inline int GridHeight(const Grid& g, size_t count) {
    const int rows = (static_cast<int>(count)+g.columns-1)/g.columns;
    return 2*g.pad + rows*g.height + std::max(0,rows-1)*g.gap;
}
inline int MaxScroll(int content, int viewport) { return std::max(0,content-std::max(0,viewport)); }
inline int ClampScroll(int value, int content, int viewport) { return std::clamp(value,0,MaxScroll(content,viewport)); }
inline int Zoom(int value) { return std::clamp(value,80,150); }
inline bool TwoColumns(int width, int threshold) { return width >= threshold; }
} // namespace dashboard_layout
