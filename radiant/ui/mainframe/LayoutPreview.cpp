#include "LayoutPreview.h"

#include <algorithm>
#include <map>
#include <tuple>

#include "ui/iusercontrol.h"

namespace ui
{

namespace layouts
{

namespace
{
    int getDirectionOrder(int direction)
    {
        switch (direction)
        {
        case wxAUI_DOCK_TOP: return 0;
        case wxAUI_DOCK_BOTTOM: return 1;
        case wxAUI_DOCK_LEFT: return 2;
        default: return 3;
        }
    }

    double getDockFraction(const LayoutDefinition& layout, int direction, int layer, int row)
    {
        for (const auto& size : layout.dockSizes)
        {
            if (size.direction == direction && size.layer == layer && size.row == row)
            {
                return size.fraction;
            }
        }

        return 0.25;
    }

    LayoutPreviewRect::Kind getPreviewKind(const LayoutPane& pane)
    {
        if (pane.controlName == UserControl::Camera) return LayoutPreviewRect::Kind::Camera;
        if (pane.controlName == UserControl::OrthoView) return LayoutPreviewRect::Kind::Ortho;
        return LayoutPreviewRect::Kind::Panel;
    }
}

std::vector<LayoutPreviewRect> calculatePreview(const LayoutDefinition& layout, const PaneLabelFunction& getLabel)
{
    using DockKey = std::tuple<int, int, int, int>;
    std::map<DockKey, std::vector<const LayoutPane*>> docks;
    const LayoutPane* center = nullptr;

    for (const auto& pane : layout.panes)
    {
        if (pane.direction == wxAUI_DOCK_CENTER)
        {
            center = &pane;
            continue;
        }

        docks[{ -pane.layer, getDirectionOrder(pane.direction), pane.row, pane.direction }].push_back(&pane);
    }

    std::vector<LayoutPreviewRect> result;
    double x = 0, y = 0, w = 1, h = 1;

    for (auto& [key, panes] : docks)
    {
        auto layer = -std::get<0>(key);
        auto row = std::get<2>(key);
        auto direction = std::get<3>(key);
        auto size = getDockFraction(layout, direction, layer, row);

        double dx = x, dy = y, dw = w, dh = h;
        bool stackVertically = direction == wxAUI_DOCK_LEFT || direction == wxAUI_DOCK_RIGHT;

        switch (direction)
        {
        case wxAUI_DOCK_TOP:
            dh = size;
            y += size; h -= size;
            break;
        case wxAUI_DOCK_BOTTOM:
            dy = y + h - size; dh = size;
            h -= size;
            break;
        case wxAUI_DOCK_LEFT:
            dw = size;
            x += size; w -= size;
            break;
        case wxAUI_DOCK_RIGHT:
            dx = x + w - size; dw = size;
            w -= size;
            break;
        }

        std::stable_sort(panes.begin(), panes.end(), [](auto a, auto b) { return a->position < b->position; });

        auto step = 1.0 / panes.size();

        for (std::size_t i = 0; i < panes.size(); ++i)
        {
            LayoutPreviewRect rect{ getPreviewKind(*panes[i]), getLabel(*panes[i]), dx, dy, dw, dh };

            if (stackVertically)
            {
                rect.y = dy + dh * step * i;
                rect.h = dh * step;
            }
            else
            {
                rect.x = dx + dw * step * i;
                rect.w = dw * step;
            }

            result.push_back(rect);
        }
    }

    if (center != nullptr)
    {
        result.push_back({ getPreviewKind(*center), getLabel(*center), x, y, w, h });
    }

    return result;
}

}

}
