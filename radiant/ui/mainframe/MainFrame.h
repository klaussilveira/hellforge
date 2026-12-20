#pragma once

#include <sigc++/connection.h>

#include "icommandsystem.h"
#include "ui/imainframe.h"
#include "ui/script/ScriptMenu.h"
#include "wxutil/WindowPosition.h"

namespace ui
{

class TopLevelFrame;
class AuiLayout;
class LayoutManager;

/// Main application window implementation
class MainFrame: public IMainFrame
{
    TopLevelFrame* _topLevelWindow = nullptr;
    ScriptMenuPtr _scriptMenu;

    bool _screenUpdatesEnabled = false; // not enabled until constructed
    bool _defLoadingBlocksUpdates = false;
    bool _mapLoadingBlocksUpdates = false;

    wxutil::WindowPosition _windowPosition;

    // The current layout object
    std::shared_ptr<AuiLayout> _layout;

    std::unique_ptr<LayoutManager> _layoutManager;

    sigc::connection _mapNameChangedConn;
    sigc::connection _mapModifiedChangedConn;
    sigc::connection _scriptsReloadedConn;

    sigc::signal<void> _sigMainFrameConstructed;
    sigc::signal<void> _sigMainFrameReady;
    sigc::signal<void> _sigMainFrameShuttingDown;

    sigc::connection _defsLoadingSignal;
    sigc::connection _defsLoadedSignal;

    sigc::connection _mapEventSignal;

private:
    void construct();
    void keyChanged();
    void preDestructionCleanup();
    void updateTitle();
    void onTopLevelFrameClose(wxCloseEvent& ev);
    void addPythonControls();
    void onScriptsReloaded();

public:
    // IMainFrame implementation
    bool screenUpdatesEnabled() override;
    void enableScreenUpdates() override;
    void disableScreenUpdates() override;

    wxFrame* getWxTopLevelWindow() override;
    bool isActiveApp() override;
    wxBoxSizer* getWxMainContainer() override;
    wxToolBar* getToolbar(Toolbar type) override;

    void updateAllWindows(bool force = false) override;

    IScopedScreenUpdateBlockerPtr getScopedScreenUpdateBlocker(const std::string& title,
        const std::string& message, bool forceDisplay = false) override;

    void addControl(const std::string& controlName, const ControlSettings& defaultSettings) override;

    sigc::signal<void>& signal_MainFrameConstructed() override;
    sigc::signal<void>& signal_MainFrameReady() override;
    sigc::signal<void>& signal_MainFrameShuttingDown() override;

    // Command to toggle the current layout's camera fullscreen mode
    void toggleFullscreenCameraView(const cmd::ArgumentList& args);

    // RegisterableModule implementation
    std::string getName() const override;
    StringSet getDependencies() const override;
    void initialiseModule(const IApplicationContext& ctx) override;
    void shutdownModule() override;

private:
    void createWidgets();

    void exitCmd(const cmd::ArgumentList& args);
    void focusControl(const cmd::ArgumentList& args);
    void createControl(const cmd::ArgumentList& args);
    void toggleControl(const cmd::ArgumentList& args);
    void toggleMainControl(const cmd::ArgumentList& args);
    LayoutManager& getLayoutManager();
    void applyLayout(const cmd::ArgumentList& args);
    void saveLayout(const cmd::ArgumentList& args);
    void showLayoutManager(const cmd::ArgumentList& args);

    void removeLayout();

    // Save/Restore the window position as saved to the registry
    void saveWindowPosition();
    void restoreWindowPosition();

    // Creates the topmost application window
    void createTopLevelWindow();

    // Constructs the MainFrame and shows the Window
    void postModuleInitialisation();

#ifdef WIN32
    // Enables or disabled desktop composition, Windows-specific
    void setDesktopCompositionEnabled(bool enabled);
#endif
};

} // namespace ui
