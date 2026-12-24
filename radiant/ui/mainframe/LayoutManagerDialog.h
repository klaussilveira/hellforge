#pragma once

#include <functional>
#include <vector>

#include <sigc++/connection.h>
#include <wx/window.h>

#include "wxutil/dialog/DialogBase.h"
#include "LayoutDefinition.h"

class wxButton;
class wxScrolledWindow;
class wxStaticText;

namespace ui
{

class LayoutManager;

class LayoutPreviewCard : public wxWindow
{
private:
    LayoutDefinition _layout;
    bool _selected = false;
    bool _active = false;
    bool _hovered = false;

    std::function<void(LayoutPreviewCard&)> _onSelect;
    std::function<void(LayoutPreviewCard&)> _onActivate;
    std::function<void(LayoutPreviewCard&, int)> _onNavigate;

public:
    LayoutPreviewCard(wxWindow* parent, const LayoutDefinition& layout, bool isActive);

    const LayoutDefinition& getLayout() const { return _layout; }

    void setSelected(bool selected);
    bool isSelected() const { return _selected; }

    void setSelectCallback(const std::function<void(LayoutPreviewCard&)>& callback) { _onSelect = callback; }
    void setActivateCallback(const std::function<void(LayoutPreviewCard&)>& callback) { _onActivate = callback; }
    void setNavigateCallback(const std::function<void(LayoutPreviewCard&, int)>& callback) { _onNavigate = callback; }

    bool AcceptsFocus() const override { return true; }

protected:
    wxSize DoGetBestClientSize() const override;

private:
    void onPaint(wxPaintEvent& ev);
    void onLeftDown(wxMouseEvent& ev);
    void onLeftDoubleClick(wxMouseEvent& ev);
    void onKeyDown(wxKeyEvent& ev);
    void onFocusChanged(wxFocusEvent& ev);
};

class LayoutManagerDialog : public wxutil::DialogBase
{
private:
    LayoutManager& _manager;

    wxScrolledWindow* _cardArea;
    wxStaticText* _title;
    wxStaticText* _description;
    std::string _descriptionText;
    wxButton* _applyButton;
    wxButton* _deleteButton;

    std::vector<LayoutPreviewCard*> _cards;

    sigc::connection _layoutsChangedConn;

public:
    LayoutManagerDialog(LayoutManager& manager);
    ~LayoutManagerDialog() override;

private:
    void populateCards(const std::string& selection);
    void selectCard(LayoutPreviewCard& card);
    LayoutPreviewCard* getSelectedCard();
    void focusSelectedCard();
    void updateControls();
    void wrapDescription();

    void applySelected(bool closeDialog);

    void onApply(wxCommandEvent& ev);
    void onSave(wxCommandEvent& ev);
    void onDelete(wxCommandEvent& ev);
    void onLayoutsChanged();
};

}
