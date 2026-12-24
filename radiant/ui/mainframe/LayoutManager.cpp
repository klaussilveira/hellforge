#include "LayoutManager.h"

#include <algorithm>
#include <fmt/format.h>

#include "i18n.h"
#include "iregistry.h"
#include "itextstream.h"
#include "ui/imainframe.h"
#include "ui/imenumanager.h"
#include "registry/registry.h"
#include "string/convert.h"
#include "command/ExecutionFailure.h"
#include "wxutil/dialog/Dialog.h"
#include "wxutil/dialog/MessageBox.h"
#include "wxutil/EntryAbortedException.h"

#include "AuiLayout.h"
#include "LayoutManagerDialog.h"
#include "LayoutPreview.h"

namespace ui
{

namespace
{
    const std::string RKEY_LAYOUTS_ROOT = "user/ui/mainFrame/layouts";
    const std::string RKEY_ACTIVE_LAYOUT = RKEY_LAYOUTS_ROOT + "/activeLayout";
    const std::string RKEY_CUSTOM_LAYOUTS = RKEY_LAYOUTS_ROOT + "/custom";

    const char* const LAYOUT_NODE = "layout";
    const char* const PANE_NODE = "pane";
    const char* const DOCK_NODE = "dock";
    const char* const PAGE_NODE = "page";
    const char* const PREVIEW_NODE = "preview";

    const char* const MENU_PATH = "main/view/layout";
    const char* const MENU_INSERT_BEFORE = "main/view/camera";

    const char* const APPLY_LAYOUT_STATEMENT_PREFIX = "ApplyLayout_";
    const char* const APPLY_CUSTOM_LAYOUT_STATEMENT_PREFIX = "ApplyCustomLayout_";

    std::string sanitise(const std::string& name)
    {
        std::string result;

        for (auto c : name)
        {
            result += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';
        }

        return result;
    }

    std::string toString(double value)
    {
        return fmt::format("{0:.4f}", value);
    }

    LayoutPreviewRect::Kind kindFromString(const std::string& kind)
    {
        if (kind == "camera") return LayoutPreviewRect::Kind::Camera;
        if (kind == "ortho") return LayoutPreviewRect::Kind::Ortho;
        return LayoutPreviewRect::Kind::Panel;
    }

    std::string kindToString(LayoutPreviewRect::Kind kind)
    {
        switch (kind)
        {
        case LayoutPreviewRect::Kind::Camera: return "camera";
        case LayoutPreviewRect::Kind::Ortho: return "ortho";
        default: return "panel";
        }
    }
}

LayoutManager::LayoutManager(AuiLayout& layout) :
    _layout(layout)
{
    if (!GlobalRegistry().keyExists(RKEY_ACTIVE_LAYOUT))
    {
        registry::setValue(RKEY_ACTIVE_LAYOUT, std::string(layouts::DEFAULT_LAYOUT));
    }

    loadCustomLayouts();
    registerStatements();
    populateMenu();
}

LayoutManager::~LayoutManager()
{
    removeMenu();
    unregisterCustomStatements();

    for (const auto& layout : layouts::getBuiltInLayouts())
    {
        GlobalCommandSystem().removeCommand(APPLY_LAYOUT_STATEMENT_PREFIX + layout.name);
    }
}

std::vector<LayoutDefinition> LayoutManager::getLayouts() const
{
    auto result = layouts::getBuiltInLayouts();
    result.insert(result.end(), _customLayouts.begin(), _customLayouts.end());
    return result;
}

const LayoutDefinition* LayoutManager::findLayout(const std::string& name) const
{
    if (auto builtIn = layouts::findBuiltInLayout(name); builtIn)
    {
        return builtIn;
    }

    auto found = std::find_if(_customLayouts.begin(), _customLayouts.end(),
        [&](const LayoutDefinition& l) { return l.name == name; });

    return found != _customLayouts.end() ? &(*found) : nullptr;
}

std::string LayoutManager::getActiveLayoutName() const
{
    return registry::getValue<std::string>(RKEY_ACTIVE_LAYOUT);
}

void LayoutManager::applyLayout(const std::string& name)
{
    auto layout = findLayout(name);

    if (!layout)
    {
        throw cmd::ExecutionFailure(fmt::format(_("Unknown layout: {0}"), name));
    }

    rMessage() << "Applying layout " << name << std::endl;

    auto definition = *layout;
    _layout.applyLayout(definition);

    registry::setValue(RKEY_ACTIVE_LAYOUT, name);
    _sigLayoutsChanged.emit();
}

bool LayoutManager::isValidCustomLayoutName(const std::string& name) const
{
    if (name.empty() || name.find_first_of("\"';\\/") != std::string::npos)
    {
        return false;
    }

    for (const auto& builtIn : layouts::getBuiltInLayouts())
    {
        if (builtIn.name == name || builtIn.displayName == name) return false;
    }

    return true;
}

void LayoutManager::saveCurrentLayout(const std::string& name)
{
    if (!isValidCustomLayoutName(name))
    {
        throw cmd::ExecutionFailure(fmt::format(_("Invalid layout name: {0}"), name));
    }

    auto layout = _layout.captureLayout(name);

    auto existing = std::find_if(_customLayouts.begin(), _customLayouts.end(),
        [&](const LayoutDefinition& l) { return l.name == name; });

    if (existing != _customLayouts.end())
    {
        *existing = std::move(layout);
    }
    else
    {
        _customLayouts.push_back(std::move(layout));
    }

    saveCustomLayouts();
    registry::setValue(RKEY_ACTIVE_LAYOUT, name);

    unregisterCustomStatements();
    registerStatements();
    populateMenu();

    _sigLayoutsChanged.emit();
}

void LayoutManager::deleteCustomLayout(const std::string& name)
{
    auto existing = std::find_if(_customLayouts.begin(), _customLayouts.end(),
        [&](const LayoutDefinition& l) { return l.name == name; });

    if (existing == _customLayouts.end()) return;

    _customLayouts.erase(existing);
    saveCustomLayouts();

    if (getActiveLayoutName() == name)
    {
        registry::setValue(RKEY_ACTIVE_LAYOUT, std::string());
    }

    unregisterCustomStatements();
    registerStatements();
    populateMenu();

    _sigLayoutsChanged.emit();
}

sigc::signal<void>& LayoutManager::signal_layoutsChanged()
{
    return _sigLayoutsChanged;
}

void LayoutManager::applyLayoutCmd(const cmd::ArgumentList& args)
{
    if (args.size() != 1)
    {
        std::string names;
        for (const auto& layout : getLayouts())
        {
            names += names.empty() ? layout.name : ", " + layout.name;
        }

        rMessage() << "Usage: ApplyLayout <LayoutName>" << std::endl;
        rMessage() << "Available layouts: " << names << std::endl;
        return;
    }

    applyLayout(args.at(0).getString());
}

void LayoutManager::saveLayoutCmd(const cmd::ArgumentList& args)
{
    if (args.size() == 1)
    {
        saveCurrentLayout(args.at(0).getString());
        return;
    }

    promptAndSaveCurrentLayout(GlobalMainFrame().getWxTopLevelWindow());
}

void LayoutManager::showDialogCmd(const cmd::ArgumentList&)
{
    LayoutManagerDialog dialog(*this);
    dialog.ShowModal();
}

std::string LayoutManager::promptAndSaveCurrentLayout(wxWindow* parent)
{
    std::string name;

    while (true)
    {
        try
        {
            name = wxutil::Dialog::TextEntryDialog(_("Save Layout"),
                _("Name of the new layout:"), name, parent);
        }
        catch (const wxutil::EntryAbortedException&)
        {
            return {};
        }

        if (!isValidCustomLayoutName(name))
        {
            wxutil::Messagebox::ShowError(
                _("Please enter a name that does not match a built-in layout and "
                  "does not contain quotes, slashes or semicolons."), parent);
            continue;
        }

        auto existing = std::find_if(_customLayouts.begin(), _customLayouts.end(),
            [&](const LayoutDefinition& l) { return l.name == name; });

        if (existing != _customLayouts.end() &&
            wxutil::Messagebox::Show(_("Replace Layout"),
                fmt::format(_("A layout named \"{0}\" already exists. Replace it?"), name),
                IDialog::MESSAGE_ASK, parent) != IDialog::RESULT_YES)
        {
            continue;
        }

        break;
    }

    saveCurrentLayout(name);
    return name;
}

void LayoutManager::loadCustomLayouts()
{
    _customLayouts.clear();

    auto rootNodes = GlobalRegistry().findXPath(RKEY_CUSTOM_LAYOUTS);
    if (rootNodes.empty()) return;

    for (const auto& node : rootNodes.front().getNamedChildren(LAYOUT_NODE))
    {
        LayoutDefinition layout;
        layout.name = node.getAttributeValue("name");
        layout.displayName = layout.name;
        layout.description = _("Custom layout");
        layout.builtIn = false;
        layout.notebookSelection = node.getAttributeValue("selection");

        if (!isValidCustomLayoutName(layout.name)) continue;

        for (const auto& paneNode : node.getNamedChildren(PANE_NODE))
        {
            LayoutPane pane;
            pane.controlName = paneNode.getAttributeValue("controlName");
            pane.direction = string::convert<int>(paneNode.getAttributeValue("direction"), wxAUI_DOCK_CENTER);
            pane.layer = string::convert<int>(paneNode.getAttributeValue("layer"));
            pane.row = string::convert<int>(paneNode.getAttributeValue("row"));
            pane.position = string::convert<int>(paneNode.getAttributeValue("position"));
            pane.serialisedInfo = paneNode.getAttributeValue("info");

            if (auto orientation = paneNode.getAttributeValue("orientation"); !orientation.empty())
            {
                pane.orientation = static_cast<OrthoOrientation>(string::convert<int>(orientation));
            }

            layout.panes.push_back(std::move(pane));
        }

        for (const auto& dockNode : node.getNamedChildren(DOCK_NODE))
        {
            layout.dockSizes.push_back(LayoutDockSize
            {
                string::convert<int>(dockNode.getAttributeValue("direction")),
                string::convert<int>(dockNode.getAttributeValue("layer")),
                string::convert<int>(dockNode.getAttributeValue("row")),
                string::convert<double>(dockNode.getAttributeValue("fraction")),
            });
        }

        std::vector<std::string> pages;
        for (const auto& pageNode : node.getNamedChildren(PAGE_NODE))
        {
            pages.push_back(pageNode.getAttributeValue("controlName"));
        }
        layout.notebookPages = std::move(pages);

        for (const auto& previewNode : node.getNamedChildren(PREVIEW_NODE))
        {
            layout.preview.push_back(LayoutPreviewRect
            {
                kindFromString(previewNode.getAttributeValue("kind")),
                previewNode.getAttributeValue("label"),
                string::convert<double>(previewNode.getAttributeValue("x")),
                string::convert<double>(previewNode.getAttributeValue("y")),
                string::convert<double>(previewNode.getAttributeValue("w")),
                string::convert<double>(previewNode.getAttributeValue("h")),
            });
        }

        if (layout.panes.empty()) continue;

        if (layout.preview.empty())
        {
            layout.preview = layouts::calculatePreview(layout, layouts::getPaneLabel);
        }

        _customLayouts.push_back(std::move(layout));
    }
}

void LayoutManager::saveCustomLayouts()
{
    GlobalRegistry().deleteXPath(RKEY_CUSTOM_LAYOUTS);
    auto root = GlobalRegistry().createKey(RKEY_CUSTOM_LAYOUTS);

    for (const auto& layout : _customLayouts)
    {
        auto node = root.createChild(LAYOUT_NODE);
        node.setAttributeValue("name", layout.name);
        node.setAttributeValue("selection", layout.notebookSelection);

        for (const auto& pane : layout.panes)
        {
            auto paneNode = node.createChild(PANE_NODE);
            paneNode.setAttributeValue("controlName", pane.controlName);
            paneNode.setAttributeValue("direction", std::to_string(pane.direction));
            paneNode.setAttributeValue("layer", std::to_string(pane.layer));
            paneNode.setAttributeValue("row", std::to_string(pane.row));
            paneNode.setAttributeValue("position", std::to_string(pane.position));
            paneNode.setAttributeValue("info", pane.serialisedInfo);

            if (pane.orientation)
            {
                paneNode.setAttributeValue("orientation", std::to_string(static_cast<int>(*pane.orientation)));
            }
        }

        for (const auto& dock : layout.dockSizes)
        {
            auto dockNode = node.createChild(DOCK_NODE);
            dockNode.setAttributeValue("direction", std::to_string(dock.direction));
            dockNode.setAttributeValue("layer", std::to_string(dock.layer));
            dockNode.setAttributeValue("row", std::to_string(dock.row));
            dockNode.setAttributeValue("fraction", toString(dock.fraction));
        }

        if (layout.notebookPages)
        {
            for (const auto& page : *layout.notebookPages)
            {
                node.createChild(PAGE_NODE).setAttributeValue("controlName", page);
            }
        }

        for (const auto& rect : layout.preview)
        {
            auto previewNode = node.createChild(PREVIEW_NODE);
            previewNode.setAttributeValue("kind", kindToString(rect.kind));
            previewNode.setAttributeValue("label", rect.label);
            previewNode.setAttributeValue("x", toString(rect.x));
            previewNode.setAttributeValue("y", toString(rect.y));
            previewNode.setAttributeValue("w", toString(rect.w));
            previewNode.setAttributeValue("h", toString(rect.h));
        }
    }
}

void LayoutManager::registerStatements()
{
    for (const auto& layout : layouts::getBuiltInLayouts())
    {
        auto statementName = APPLY_LAYOUT_STATEMENT_PREFIX + layout.name;

        if (!GlobalCommandSystem().commandExists(statementName))
        {
            GlobalCommandSystem().addStatement(statementName, fmt::format("ApplyLayout {0}", layout.name), false);
        }
    }

    for (const auto& layout : _customLayouts)
    {
        auto baseName = APPLY_CUSTOM_LAYOUT_STATEMENT_PREFIX + sanitise(layout.name);
        auto statementName = baseName;

        for (int index = 2; GlobalCommandSystem().commandExists(statementName); ++index)
        {
            statementName = fmt::format("{0}{1}", baseName, index);
        }

        GlobalCommandSystem().addStatement(statementName, fmt::format("ApplyLayout \"{0}\"", layout.name), false);
        _customLayoutStatements[layout.name] = statementName;
    }
}

void LayoutManager::unregisterCustomStatements()
{
    for (const auto& [_, statementName] : _customLayoutStatements)
    {
        GlobalCommandSystem().removeCommand(statementName);
    }

    _customLayoutStatements.clear();
}

void LayoutManager::populateMenu()
{
    auto& menuManager = GlobalMenuManager();

    removeMenu();

    menuManager.insert(MENU_INSERT_BEFORE, "layout", menu::ItemType::Folder, _("Layout"), "", "");

    for (const auto& layout : layouts::getBuiltInLayouts())
    {
        menuManager.add(MENU_PATH, "builtIn" + layout.name, menu::ItemType::Item,
            layout.displayName, "", APPLY_LAYOUT_STATEMENT_PREFIX + layout.name);
    }

    if (!_customLayouts.empty())
    {
        menuManager.add(MENU_PATH, "customSeparator", menu::ItemType::Separator, "", "", "");

        int index = 0;
        for (const auto& layout : _customLayouts)
        {
            menuManager.add(MENU_PATH, fmt::format("custom{0}", index++), menu::ItemType::Item,
                layout.displayName, "", _customLayoutStatements[layout.name]);
        }
    }

    menuManager.add(MENU_PATH, "manageSeparator", menu::ItemType::Separator, "", "", "");
    menuManager.add(MENU_PATH, "saveLayout", menu::ItemType::Item, _("Save Current Layout..."), "", "SaveLayout");
    menuManager.add(MENU_PATH, "layoutManager", menu::ItemType::Item, _("Layout Manager..."), "", "LayoutManager");
}

void LayoutManager::removeMenu()
{
    if (GlobalMenuManager().exists(MENU_PATH))
    {
        GlobalMenuManager().remove(MENU_PATH);
    }
}

}
