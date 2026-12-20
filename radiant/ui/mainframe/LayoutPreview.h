#pragma once

#include <functional>
#include <string>
#include <vector>

#include "LayoutDefinition.h"

namespace ui
{

namespace layouts
{

using PaneLabelFunction = std::function<std::string(const LayoutPane&)>;

std::vector<LayoutPreviewRect> calculatePreview(const LayoutDefinition& layout, const PaneLabelFunction& getLabel);

}

}
