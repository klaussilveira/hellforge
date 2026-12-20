#pragma once

#include <optional>
#include <string>
#include <vector>

#include <wx/aui/framemanager.h>

#include "iorthoview.h"

namespace ui
{

constexpr const char* const PROPERTIES_PANEL = "PropertiesPanel";

struct LayoutPane
{
    std::string controlName;

    std::optional<OrthoOrientation> orientation;

    int direction = wxAUI_DOCK_CENTER;
    int layer = 0;
    int row = 0;
    int position = 0;

    std::string serialisedInfo;

    bool isCenter() const { return direction == wxAUI_DOCK_CENTER; }
};

struct LayoutDockSize
{
    int direction;
    int layer;
    int row;
    double fraction;

    int minimumSize = 0;
};

struct LayoutPreviewRect
{
    enum class Kind
    {
        Camera,
        Ortho,
        Panel,
    };

    Kind kind;
    std::string label;
    double x, y, w, h;
};

struct LayoutDefinition
{
    std::string name;

    std::string displayName;
    std::string description;

    bool builtIn = true;

    std::vector<LayoutPane> panes;
    std::vector<LayoutDockSize> dockSizes;

    std::optional<std::vector<std::string>> notebookPages;

    std::string notebookSelection;

    std::vector<LayoutPreviewRect> preview;
};

namespace layouts
{

constexpr const char* const DEFAULT_LAYOUT = "Default";

const std::vector<LayoutDefinition>& getBuiltInLayouts();

const LayoutDefinition* findBuiltInLayout(const std::string& name);

std::string getPaneLabel(const LayoutPane& pane);

}

}
