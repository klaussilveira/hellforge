#pragma once

#include <map>
#include <string>
#include <vector>

#include <sigc++/signal.h>

#include "icommandsystem.h"
#include "LayoutDefinition.h"

namespace ui
{

class AuiLayout;

class LayoutManager
{
private:
    AuiLayout& _layout;

    std::vector<LayoutDefinition> _customLayouts;

    std::map<std::string, std::string> _customLayoutStatements;

    sigc::signal<void> _sigLayoutsChanged;

public:
    LayoutManager(AuiLayout& layout);
    ~LayoutManager();

    std::vector<LayoutDefinition> getLayouts() const;

    const LayoutDefinition* findLayout(const std::string& name) const;

    std::string getActiveLayoutName() const;

    void applyLayout(const std::string& name);

    void saveCurrentLayout(const std::string& name);

    void deleteCustomLayout(const std::string& name);

    bool isValidCustomLayoutName(const std::string& name) const;

    sigc::signal<void>& signal_layoutsChanged();

    void applyLayoutCmd(const cmd::ArgumentList& args);
    void saveLayoutCmd(const cmd::ArgumentList& args);
    void showDialogCmd(const cmd::ArgumentList& args);

    std::string promptAndSaveCurrentLayout(wxWindow* parent);

private:
    void loadCustomLayouts();
    void saveCustomLayouts();

    void registerStatements();
    void unregisterCustomStatements();
    void populateMenu();
    void removeMenu();
};

}
