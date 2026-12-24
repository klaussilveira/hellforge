#include "gtest/gtest.h"

#include "ui/iusercontrol.h"
#include "ui/mainframe/LayoutPreview.h"

namespace test
{

using namespace ui;

namespace
{

LayoutPane makePane(const std::string& controlName, int direction, int layer = 0, int row = 0, int position = 0)
{
    LayoutPane pane;
    pane.controlName = controlName;
    pane.direction = direction;
    pane.layer = layer;
    pane.row = row;
    pane.position = position;
    return pane;
}

std::vector<LayoutPreviewRect> calculate(const LayoutDefinition& layout)
{
    return layouts::calculatePreview(layout, [](const LayoutPane& pane) { return pane.controlName; });
}

const LayoutPreviewRect& findRect(const std::vector<LayoutPreviewRect>& rects, const std::string& label)
{
    auto found = std::find_if(rects.begin(), rects.end(), [&](const LayoutPreviewRect& r) { return r.label == label; });
    EXPECT_NE(found, rects.end()) << "No preview rectangle labelled " << label;
    return *found;
}

void expectRect(const LayoutPreviewRect& rect, double x, double y, double w, double h)
{
    EXPECT_NEAR(rect.x, x, 1e-9) << rect.label;
    EXPECT_NEAR(rect.y, y, 1e-9) << rect.label;
    EXPECT_NEAR(rect.w, w, 1e-9) << rect.label;
    EXPECT_NEAR(rect.h, h, 1e-9) << rect.label;
}

}

TEST(LayoutPreview, CenterPaneFillsEmptyLayout)
{
    LayoutDefinition layout;
    layout.panes = { makePane(UserControl::OrthoView, wxAUI_DOCK_CENTER) };

    auto rects = calculate(layout);

    ASSERT_EQ(rects.size(), 1);
    EXPECT_EQ(rects[0].kind, LayoutPreviewRect::Kind::Ortho);
    expectRect(rects[0], 0, 0, 1, 1);
}

TEST(LayoutPreview, PanesInDockAreSplitEvenlyByPosition)
{
    LayoutDefinition layout;
    layout.panes = {
        makePane(PROPERTIES_PANEL, wxAUI_DOCK_LEFT, 0, 0, 1),
        makePane(UserControl::Camera, wxAUI_DOCK_LEFT, 0, 0, 0),
        makePane(UserControl::OrthoView, wxAUI_DOCK_CENTER),
    };
    layout.dockSizes = { { wxAUI_DOCK_LEFT, 0, 0, 0.4 } };

    auto rects = calculate(layout);

    ASSERT_EQ(rects.size(), 3);
    expectRect(findRect(rects, UserControl::Camera), 0, 0, 0.4, 0.5);
    expectRect(findRect(rects, PROPERTIES_PANEL), 0, 0.5, 0.4, 0.5);
    expectRect(findRect(rects, UserControl::OrthoView), 0.4, 0, 0.6, 1);
    EXPECT_EQ(findRect(rects, UserControl::Camera).kind, LayoutPreviewRect::Kind::Camera);
    EXPECT_EQ(findRect(rects, PROPERTIES_PANEL).kind, LayoutPreviewRect::Kind::Panel);
}

TEST(LayoutPreview, TopAndBottomDocksSpanFullWidthOfTheirLayer)
{
    LayoutDefinition layout;
    layout.panes = {
        makePane(UserControl::Camera, wxAUI_DOCK_LEFT),
        makePane(UserControl::OrthoView, wxAUI_DOCK_CENTER),
        makePane(UserControl::Console, wxAUI_DOCK_BOTTOM),
    };
    layout.dockSizes = {
        { wxAUI_DOCK_LEFT, 0, 0, 0.3 },
        { wxAUI_DOCK_BOTTOM, 0, 0, 0.2 },
    };

    auto rects = calculate(layout);

    expectRect(findRect(rects, UserControl::Console), 0, 0.8, 1, 0.2);
    expectRect(findRect(rects, UserControl::Camera), 0, 0, 0.3, 0.8);
    expectRect(findRect(rects, UserControl::OrthoView), 0.3, 0, 0.7, 0.8);
}

TEST(LayoutPreview, HigherLayersAreOutside)
{
    LayoutDefinition layout;
    layout.panes = {
        makePane(UserControl::Camera, wxAUI_DOCK_LEFT, 1),
        makePane(UserControl::OrthoView, wxAUI_DOCK_CENTER),
        makePane(UserControl::Console, wxAUI_DOCK_BOTTOM, 0),
        makePane(PROPERTIES_PANEL, wxAUI_DOCK_RIGHT, 2),
    };
    layout.dockSizes = {
        { wxAUI_DOCK_LEFT, 1, 0, 0.3 },
        { wxAUI_DOCK_BOTTOM, 0, 0, 0.5 },
        { wxAUI_DOCK_RIGHT, 2, 0, 0.2 },
    };

    auto rects = calculate(layout);

    expectRect(findRect(rects, PROPERTIES_PANEL), 0.8, 0, 0.2, 1);
    expectRect(findRect(rects, UserControl::Camera), 0, 0, 0.3, 1);
    expectRect(findRect(rects, UserControl::Console), 0.3, 0.5, 0.5, 0.5);
    expectRect(findRect(rects, UserControl::OrthoView), 0.3, 0, 0.5, 0.5);
}

TEST(LayoutPreview, RowZeroIsAtTheEdge)
{
    LayoutDefinition layout;
    layout.panes = {
        makePane(UserControl::Console, wxAUI_DOCK_RIGHT, 0, 1),
        makePane(PROPERTIES_PANEL, wxAUI_DOCK_RIGHT, 0, 0),
        makePane(UserControl::OrthoView, wxAUI_DOCK_CENTER),
    };
    layout.dockSizes = {
        { wxAUI_DOCK_RIGHT, 0, 0, 0.2 },
        { wxAUI_DOCK_RIGHT, 0, 1, 0.1 },
    };

    auto rects = calculate(layout);

    expectRect(findRect(rects, PROPERTIES_PANEL), 0.8, 0, 0.2, 1);
    expectRect(findRect(rects, UserControl::Console), 0.7, 0, 0.1, 1);
    expectRect(findRect(rects, UserControl::OrthoView), 0, 0, 0.7, 1);
}

TEST(LayoutPreview, MissingDockSizeFallsBackToQuarter)
{
    LayoutDefinition layout;
    layout.panes = {
        makePane(UserControl::Camera, wxAUI_DOCK_TOP),
        makePane(UserControl::OrthoView, wxAUI_DOCK_CENTER),
    };

    auto rects = calculate(layout);

    expectRect(findRect(rects, UserControl::Camera), 0, 0, 1, 0.25);
    expectRect(findRect(rects, UserControl::OrthoView), 0, 0.25, 1, 0.75);
}

TEST(LayoutPreview, LayoutWithoutCenterPaneHasNoCenterRect)
{
    LayoutDefinition layout;
    layout.panes = { makePane(UserControl::Camera, wxAUI_DOCK_LEFT) };
    layout.dockSizes = { { wxAUI_DOCK_LEFT, 0, 0, 0.5 } };

    auto rects = calculate(layout);

    ASSERT_EQ(rects.size(), 1);
    expectRect(rects[0], 0, 0, 0.5, 1);
}

TEST(LayoutPreview, LabelsComeFromTheCallback)
{
    LayoutDefinition layout;
    layout.panes = { makePane(UserControl::OrthoView, wxAUI_DOCK_CENTER) };

    auto rects = layouts::calculatePreview(layout, [](const LayoutPane&) { return std::string("Custom"); });

    ASSERT_EQ(rects.size(), 1);
    EXPECT_EQ(rects[0].label, "Custom");
}

}
