#include "LayoutDefinition.h"
#include "LayoutPreview.h"

#include "i18n.h"
#include "ui/iusercontrol.h"
#include "ui/iuserinterface.h"

namespace ui
{

namespace layouts
{

namespace
{
    constexpr int PANEL_MIN_WIDTH = 300;
    constexpr int PANEL_MIN_HEIGHT = 160;

    LayoutPane camera(int direction, int layer = 0, int row = 0, int position = 0)
    {
        return LayoutPane{ UserControl::Camera, std::nullopt, direction, layer, row, position, {} };
    }

    LayoutPane ortho(OrthoOrientation orientation, int direction, int layer = 0, int row = 0, int position = 0)
    {
        return LayoutPane{ UserControl::OrthoView, orientation, direction, layer, row, position, {} };
    }

    LayoutPane panel(const std::string& controlName, int direction, int layer = 0, int row = 0, int position = 0)
    {
        return LayoutPane{ controlName, std::nullopt, direction, layer, row, position, {} };
    }

    std::vector<LayoutDefinition> createBuiltInLayouts()
    {
        std::vector<LayoutDefinition> list;

        {
            LayoutDefinition l;
            l.name = DEFAULT_LAYOUT;
            l.displayName = _("Hellforge Default");
            l.description = _("Camera above the property panel on the left, large 2D view in the center.");
            l.panes = {
                camera(wxAUI_DOCK_LEFT, 0, 0, 0),
                panel(PROPERTIES_PANEL, wxAUI_DOCK_LEFT, 0, 0, 1),
                ortho(OrthoOrientation::XY, wxAUI_DOCK_CENTER),
            };
            l.dockSizes = { { wxAUI_DOCK_LEFT, 0, 0, 0.30 } };
            list.push_back(std::move(l));
        }

        {
            LayoutDefinition l;
            l.name = "Split";
            l.displayName = _("Split (Unity)");
            l.description = _("Camera and 2D view side by side, media browser docked below "
                "and the property panel as an inspector to the right.");
            l.panes = {
                camera(wxAUI_DOCK_LEFT, 0),
                ortho(OrthoOrientation::XY, wxAUI_DOCK_CENTER),
                panel(UserControl::MediaBrowser, wxAUI_DOCK_BOTTOM, 0),
                panel(PROPERTIES_PANEL, wxAUI_DOCK_RIGHT, 1),
            };
            l.dockSizes = {
                { wxAUI_DOCK_LEFT, 0, 0, 0.39 },
                { wxAUI_DOCK_BOTTOM, 0, 0, 0.30, PANEL_MIN_HEIGHT },
                { wxAUI_DOCK_RIGHT, 1, 0, 0.22, PANEL_MIN_WIDTH },
            };
            l.notebookSelection = UserControl::EntityInspector;
            list.push_back(std::move(l));
        }

        {
            LayoutDefinition l;
            l.name = "FourSplit";
            l.displayName = _("4 Split");
            l.description = _("Camera, top, side and front views in a 2x2 grid with the property panel to the right.");
            l.panes = {
                camera(wxAUI_DOCK_LEFT, 1, 0, 0),
                ortho(OrthoOrientation::XZ, wxAUI_DOCK_LEFT, 1, 0, 1),
                ortho(OrthoOrientation::XY, wxAUI_DOCK_CENTER),
                ortho(OrthoOrientation::YZ, wxAUI_DOCK_BOTTOM, 0),
                panel(PROPERTIES_PANEL, wxAUI_DOCK_RIGHT, 2),
            };
            l.dockSizes = {
                { wxAUI_DOCK_LEFT, 1, 0, 0.39 },
                { wxAUI_DOCK_BOTTOM, 0, 0, 0.50 },
                { wxAUI_DOCK_RIGHT, 2, 0, 0.22, PANEL_MIN_WIDTH },
            };
            l.notebookSelection = UserControl::EntityInspector;
            list.push_back(std::move(l));
        }

        {
            LayoutDefinition l;
            l.name = "Unreal";
            l.displayName = _("Unreal");
            l.description = _("Top, side and front views with the perspective camera in the bottom right quadrant. "
                "Media browser and property panel stacked to the right, like the content browser and properties.");
            l.panes = {
                ortho(OrthoOrientation::XY, wxAUI_DOCK_LEFT, 1, 0, 0),
                ortho(OrthoOrientation::YZ, wxAUI_DOCK_LEFT, 1, 0, 1),
                ortho(OrthoOrientation::XZ, wxAUI_DOCK_CENTER),
                camera(wxAUI_DOCK_BOTTOM, 0),
                panel(UserControl::MediaBrowser, wxAUI_DOCK_RIGHT, 2, 0, 0),
                panel(PROPERTIES_PANEL, wxAUI_DOCK_RIGHT, 2, 0, 1),
            };
            l.dockSizes = {
                { wxAUI_DOCK_LEFT, 1, 0, 0.37 },
                { wxAUI_DOCK_BOTTOM, 0, 0, 0.50 },
                { wxAUI_DOCK_RIGHT, 2, 0, 0.26, PANEL_MIN_WIDTH },
            };
            l.notebookSelection = UserControl::EntityInspector;
            list.push_back(std::move(l));
        }

        {
            LayoutDefinition l;
            l.name = "Radiant";
            l.displayName = _("Radiant");
            l.description = _("Classic Radiant: camera top-left, texture browser below it, "
                "large 2D view on the right with the console underneath.");
            l.panes = {
                camera(wxAUI_DOCK_LEFT, 1, 0, 0),
                panel(PROPERTIES_PANEL, wxAUI_DOCK_LEFT, 1, 0, 1),
                ortho(OrthoOrientation::XY, wxAUI_DOCK_CENTER),
                panel(UserControl::Console, wxAUI_DOCK_BOTTOM, 0),
            };
            l.dockSizes = {
                { wxAUI_DOCK_LEFT, 1, 0, 0.36 },
                { wxAUI_DOCK_BOTTOM, 0, 0, 0.20, PANEL_MIN_HEIGHT },
            };
            l.notebookSelection = UserControl::MediaBrowser;
            list.push_back(std::move(l));
        }

        {
            LayoutDefinition l;
            l.name = "ClassicDarkRadiant";
            l.displayName = _("Classic DarkRadiant");
            l.description = _("Large 2D view on the left, camera stacked above the property notebook on the right.");
            l.panes = {
                ortho(OrthoOrientation::XY, wxAUI_DOCK_CENTER),
                camera(wxAUI_DOCK_RIGHT, 0, 0, 0),
                panel(PROPERTIES_PANEL, wxAUI_DOCK_RIGHT, 0, 0, 1),
            };
            l.dockSizes = { { wxAUI_DOCK_RIGHT, 0, 0, 0.40 } };
            l.notebookSelection = UserControl::EntityInspector;
            list.push_back(std::move(l));
        }

        for (auto& layout : list)
        {
            layout.builtIn = true;
            layout.preview = calculatePreview(layout, getPaneLabel);
        }

        return list;
    }
}

const std::vector<LayoutDefinition>& getBuiltInLayouts()
{
    static std::vector<LayoutDefinition> _layouts = createBuiltInLayouts();
    return _layouts;
}

const LayoutDefinition* findBuiltInLayout(const std::string& name)
{
    for (const auto& layout : getBuiltInLayouts())
    {
        if (layout.name == name) return &layout;
    }

    return nullptr;
}

std::string getPaneLabel(const LayoutPane& pane)
{
    if (pane.controlName == PROPERTIES_PANEL)
    {
        return _("Properties");
    }

    if (pane.controlName == UserControl::OrthoView && pane.orientation)
    {
        switch (*pane.orientation)
        {
        case OrthoOrientation::XY: return _("Top (XY)");
        case OrthoOrientation::XZ: return _("Side (XZ)");
        case OrthoOrientation::YZ: return _("Front (YZ)");
        }
    }

    if (auto control = GlobalUserInterface().findControl(pane.controlName); control)
    {
        return control->getDisplayName();
    }

    return pane.controlName;
}

}

}
