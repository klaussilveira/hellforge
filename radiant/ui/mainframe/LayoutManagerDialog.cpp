#include "LayoutManagerDialog.h"

#include <algorithm>
#include <memory>

#include <wx/button.h>
#include <wx/dcbuffer.h>
#include <wx/dcgraph.h>
#include <wx/graphics.h>
#include <wx/scrolwin.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#include <fmt/format.h>

#include "i18n.h"
#include "ui/idialogmanager.h"
#include "wxutil/dialog/MessageBox.h"

#include "LayoutManager.h"

namespace ui
{

namespace
{
    const wxSize PREVIEW_SIZE(208, 128);
    constexpr int CARD_PADDING = 8;
    constexpr int COLUMNS = 3;
    constexpr int VISIBLE_ROWS = 2;

    struct PreviewPalette
    {
        wxColour camera;
        wxColour ortho;
        wxColour panel;
        wxColour paneBorder;
        wxColour paneText;
        wxColour frame;
    };

    PreviewPalette getPalette(const wxColour& background)
    {
        if (background.GetLuminance() < 0.5)
        {
            return { wxColour(58, 104, 160), wxColour(78, 80, 88), wxColour(112, 90, 52),
                     wxColour(24, 24, 26), wxColour(228, 228, 228), wxColour(36, 36, 40) };
        }

        return { wxColour(152, 192, 236), wxColour(208, 210, 216), wxColour(238, 214, 160),
                 wxColour(118, 120, 128), wxColour(32, 32, 32), wxColour(244, 244, 246) };
    }
}

LayoutPreviewCard::LayoutPreviewCard(wxWindow* parent, const LayoutDefinition& layout, bool isActive) :
    wxWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS | wxFULL_REPAINT_ON_RESIZE),
    _layout(layout),
    _active(isActive)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    SetToolTip(_layout.description);
    SetName(_layout.name);

    Bind(wxEVT_PAINT, &LayoutPreviewCard::onPaint, this);
    Bind(wxEVT_LEFT_DOWN, &LayoutPreviewCard::onLeftDown, this);
    Bind(wxEVT_LEFT_DCLICK, &LayoutPreviewCard::onLeftDoubleClick, this);
    Bind(wxEVT_KEY_DOWN, &LayoutPreviewCard::onKeyDown, this);
    Bind(wxEVT_SET_FOCUS, &LayoutPreviewCard::onFocusChanged, this);
    Bind(wxEVT_KILL_FOCUS, &LayoutPreviewCard::onFocusChanged, this);
    Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& ev) { _hovered = true; Refresh(); ev.Skip(); });
    Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& ev) { _hovered = false; Refresh(); ev.Skip(); });
}

wxSize LayoutPreviewCard::DoGetBestClientSize() const
{
    auto preview = FromDIP(PREVIEW_SIZE);
    auto padding = FromDIP(CARD_PADDING);
    auto lineHeight = GetCharHeight();

    return wxSize(preview.x + 2 * padding, preview.y + 3 * padding + lineHeight);
}

void LayoutPreviewCard::setSelected(bool selected)
{
    if (_selected == selected) return;

    _selected = selected;
    Refresh();
}

void LayoutPreviewCard::onPaint(wxPaintEvent&)
{
    wxAutoBufferedPaintDC paintDC(this);

    std::unique_ptr<wxGCDC> gcdc;
    if (auto context = wxGraphicsContext::CreateFromUnknownDC(paintDC); context)
    {
        gcdc = std::make_unique<wxGCDC>(context);
    }
    wxDC& dc = gcdc ? static_cast<wxDC&>(*gcdc) : static_cast<wxDC&>(paintDC);

    auto background = GetParent()->GetBackgroundColour();
    auto palette = getPalette(background);
    auto highlight = wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT);
    auto text = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);

    auto clientRect = GetClientRect();
    auto padding = FromDIP(CARD_PADDING);
    auto radius = FromDIP(5);

    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.SetBrush(wxBrush(background));
    dc.DrawRectangle(clientRect);

    if (_selected || _hovered)
    {
        auto tint = _selected ? highlight : text;
        auto alpha = _selected ? 60 : 24;
        dc.SetBrush(wxBrush(wxColour(tint.Red(), tint.Green(), tint.Blue(), alpha)));
        dc.SetPen(_selected ? wxPen(highlight, FromDIP(2)) : *wxTRANSPARENT_PEN);
        dc.DrawRoundedRectangle(clientRect.Deflate(FromDIP(1)), radius);
    }

    wxRect frame(clientRect.x + padding, clientRect.y + padding,
        clientRect.width - 2 * padding, FromDIP(PREVIEW_SIZE).y);

    dc.SetBrush(wxBrush(palette.frame));
    dc.SetPen(wxPen(palette.paneBorder));
    dc.DrawRectangle(frame);

    wxFont smallFont = GetFont().Smaller();
    dc.SetFont(smallFont);
    dc.SetTextForeground(palette.paneText);

    auto gap = FromDIP(2);

    for (const auto& rect : _layout.preview)
    {
        wxRect paneRect(
            frame.x + static_cast<int>(rect.x * frame.width + 0.5),
            frame.y + static_cast<int>(rect.y * frame.height + 0.5),
            static_cast<int>(rect.w * frame.width + 0.5),
            static_cast<int>(rect.h * frame.height + 0.5));
        paneRect.Deflate(gap);

        if (paneRect.width <= 0 || paneRect.height <= 0) continue;

        const auto& fill = rect.kind == LayoutPreviewRect::Kind::Camera ? palette.camera :
            rect.kind == LayoutPreviewRect::Kind::Ortho ? palette.ortho : palette.panel;

        dc.SetBrush(wxBrush(fill));
        dc.SetPen(wxPen(palette.paneBorder));
        dc.DrawRoundedRectangle(paneRect, FromDIP(2));

        auto label = wxControl::Ellipsize(rect.label, dc, wxELLIPSIZE_END, paneRect.width - 2 * gap);
        auto extent = dc.GetTextExtent(label);

        if (!label.empty() && extent.y <= paneRect.height - gap)
        {
            dc.DrawText(label, paneRect.x + (paneRect.width - extent.x) / 2,
                paneRect.y + (paneRect.height - extent.y) / 2);
        }
    }

    dc.SetFont(GetFont());
    dc.SetTextForeground(text);

    auto captionY = frame.GetBottom() + padding;
    wxString activeLabel = _active ? _("Active") : wxString();
    auto activeExtent = activeLabel.empty() ? wxSize(0, 0) : dc.GetTextExtent(activeLabel);

    auto caption = wxControl::Ellipsize(_layout.displayName, dc, wxELLIPSIZE_END,
        frame.width - activeExtent.x - (activeLabel.empty() ? 0 : padding));
    dc.DrawText(caption, frame.x, captionY);

    if (!activeLabel.empty())
    {
        dc.SetTextForeground(_selected ? text : highlight);
        dc.DrawText(activeLabel, frame.GetRight() - activeExtent.x, captionY);
    }

    if (HasFocus())
    {
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.SetPen(wxPen(text, 1, wxPENSTYLE_DOT));
        dc.DrawRoundedRectangle(clientRect.Deflate(FromDIP(3)), radius);
    }
}

void LayoutPreviewCard::onLeftDown(wxMouseEvent& ev)
{
    SetFocus();

    if (_onSelect) _onSelect(*this);

    ev.Skip();
}

void LayoutPreviewCard::onLeftDoubleClick(wxMouseEvent&)
{
    if (_onSelect) _onSelect(*this);
    if (_onActivate) _onActivate(*this);
}

void LayoutPreviewCard::onKeyDown(wxKeyEvent& ev)
{
    switch (ev.GetKeyCode())
    {
    case WXK_RETURN:
    case WXK_NUMPAD_ENTER:
        if (_onSelect) _onSelect(*this);
        if (_onActivate) _onActivate(*this);
        return;

    case WXK_SPACE:
        if (_onSelect) _onSelect(*this);
        return;

    case WXK_LEFT:
    case WXK_UP:
        if (_onNavigate) _onNavigate(*this, ev.GetKeyCode() == WXK_UP ? -COLUMNS : -1);
        return;

    case WXK_RIGHT:
    case WXK_DOWN:
        if (_onNavigate) _onNavigate(*this, ev.GetKeyCode() == WXK_DOWN ? COLUMNS : 1);
        return;

    case WXK_TAB:
        Navigate(ev.ShiftDown() ? wxNavigationKeyEvent::IsBackward : wxNavigationKeyEvent::IsForward);
        return;

    default:
        ev.Skip();
    }
}

void LayoutPreviewCard::onFocusChanged(wxFocusEvent& ev)
{
    Refresh();
    ev.Skip();
}

LayoutManagerDialog::LayoutManagerDialog(LayoutManager& manager) :
    DialogBase(_("Layout Manager")),
    _manager(manager)
{
    auto border = FromDIP(12);
    auto spacing = FromDIP(6);

    auto mainSizer = new wxBoxSizer(wxVERTICAL);

    auto intro = new wxStaticText(this, wxID_ANY,
        _("Choose a layout for the main window of the editor:"));
    mainSizer->Add(intro, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT | wxTOP, border));

    _cardArea = new wxScrolledWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxVSCROLL | wxBORDER_THEME);
    _cardArea->SetScrollRate(0, FromDIP(12));
    _cardArea->SetSizer(new wxFlexGridSizer(COLUMNS, spacing, spacing));
    mainSizer->Add(_cardArea, wxSizerFlags(1).Expand().Border(wxALL, border));

    auto infoSizer = new wxBoxSizer(wxVERTICAL);

    _title = new wxStaticText(this, wxID_ANY, wxString());
    _title->SetFont(_title->GetFont().Bold());
    infoSizer->Add(_title, wxSizerFlags().Expand());
    infoSizer->AddSpacer(spacing / 2);

    _description = new wxStaticText(this, wxID_ANY, wxString(), wxDefaultPosition, wxDefaultSize, wxST_NO_AUTORESIZE);
    infoSizer->Add(_description, wxSizerFlags().Expand());

    mainSizer->Add(infoSizer, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT, border));

    auto buttonSizer = new wxBoxSizer(wxHORIZONTAL);

    auto saveButton = new wxButton(this, wxID_ANY, _("Save Current Layout..."));
    saveButton->SetToolTip(_("Store the current arrangement of the main window as a custom layout"));
    _deleteButton = new wxButton(this, wxID_DELETE);
    _applyButton = new wxButton(this, wxID_APPLY);
    auto closeButton = new wxButton(this, wxID_CLOSE);

    buttonSizer->Add(saveButton, wxSizerFlags().Border(wxRIGHT, spacing));
    buttonSizer->Add(_deleteButton);
    buttonSizer->AddStretchSpacer();
    buttonSizer->Add(_applyButton, wxSizerFlags().Border(wxRIGHT, spacing));
    buttonSizer->Add(closeButton);

    mainSizer->Add(buttonSizer, wxSizerFlags().Expand().Border(wxALL, border));

    saveButton->Bind(wxEVT_BUTTON, &LayoutManagerDialog::onSave, this);
    _deleteButton->Bind(wxEVT_BUTTON, &LayoutManagerDialog::onDelete, this);
    _applyButton->Bind(wxEVT_BUTTON, &LayoutManagerDialog::onApply, this);

    SetEscapeId(wxID_CLOSE);
    SetAffirmativeId(wxID_CLOSE);
    _applyButton->SetDefault();

    populateCards(_manager.getActiveLayoutName());

    SetSizer(mainSizer);

    auto cardSize = _cards.empty() ? wxSize(FromDIP(224), FromDIP(170)) : _cards.front()->GetBestSize();
    auto scrollbarWidth = wxSystemSettings::GetMetric(wxSYS_VSCROLL_X, this);
    _cardArea->SetMinSize(wxSize(
        COLUMNS * cardSize.x + (COLUMNS - 1) * spacing + scrollbarWidth + FromDIP(4),
        VISIBLE_ROWS * cardSize.y + (VISIBLE_ROWS - 1) * spacing + FromDIP(4)));

    _description->SetMinSize(wxSize(-1, 2 * _description->GetCharHeight()));

    updateControls();

    Layout();
    Fit();
    SetMinSize(GetSize());
    CenterOnParent();

    Bind(wxEVT_INIT_DIALOG, [this](wxInitDialogEvent& ev)
    {
        ev.Skip();
        CenterOnParent();
        CallAfter([this]() { focusSelectedCard(); });
    });

    Bind(wxEVT_SIZE, [this](wxSizeEvent& ev)
    {
        ev.Skip();
        CallAfter([this]() { wrapDescription(); Layout(); });
    });

    _layoutsChangedConn = _manager.signal_layoutsChanged().connect(
        sigc::mem_fun(*this, &LayoutManagerDialog::onLayoutsChanged));
}

LayoutManagerDialog::~LayoutManagerDialog()
{
    _layoutsChangedConn.disconnect();
}

void LayoutManagerDialog::populateCards(const std::string& selection)
{
    auto sizer = _cardArea->GetSizer();

    sizer->Clear(true);
    _cards.clear();

    auto activeName = _manager.getActiveLayoutName();

    for (const auto& layout : _manager.getLayouts())
    {
        auto card = new LayoutPreviewCard(_cardArea, layout, layout.name == activeName);

        card->setSelectCallback([this](LayoutPreviewCard& c) { selectCard(c); });
        card->setActivateCallback([this](LayoutPreviewCard&) { applySelected(true); });
        card->setNavigateCallback([this](LayoutPreviewCard& c, int offset)
        {
            auto index = std::find(_cards.begin(), _cards.end(), &c) - _cards.begin();
            auto target = index + offset;

            if (target >= 0 && target < static_cast<long>(_cards.size()))
            {
                _cards[target]->SetFocus();
                selectCard(*_cards[target]);
            }
        });

        sizer->Add(card);
        _cards.push_back(card);
    }

    _cardArea->FitInside();
    _cardArea->Layout();

    LayoutPreviewCard* toSelect = _cards.empty() ? nullptr : _cards.front();

    for (auto card : _cards)
    {
        if (card->getLayout().name == selection)
        {
            toSelect = card;
            break;
        }
    }

    if (toSelect)
    {
        selectCard(*toSelect);

        if (IsShown())
        {
            focusSelectedCard();
        }
    }
    else
    {
        updateControls();
    }
}

void LayoutManagerDialog::selectCard(LayoutPreviewCard& card)
{
    for (auto c : _cards)
    {
        c->setSelected(c == &card);
    }

    int scrollUnitY = 1;
    _cardArea->GetScrollPixelsPerUnit(nullptr, &scrollUnitY);
    auto cardRect = card.GetRect();
    auto viewStart = _cardArea->GetViewStart();
    auto clientHeight = _cardArea->GetClientSize().y;

    if (scrollUnitY > 0)
    {
        if (cardRect.y < 0)
        {
            _cardArea->Scroll(-1, viewStart.y + cardRect.y / scrollUnitY);
        }
        else if (cardRect.GetBottom() > clientHeight)
        {
            _cardArea->Scroll(-1, viewStart.y + (cardRect.GetBottom() - clientHeight) / scrollUnitY + 1);
        }
    }

    updateControls();
}

void LayoutManagerDialog::focusSelectedCard()
{
    if (auto card = getSelectedCard(); card)
    {
        card->SetFocus();
    }
}

LayoutPreviewCard* LayoutManagerDialog::getSelectedCard()
{
    for (auto card : _cards)
    {
        if (card->isSelected()) return card;
    }

    return nullptr;
}

void LayoutManagerDialog::updateControls()
{
    auto card = getSelectedCard();

    _applyButton->Enable(card != nullptr);
    _deleteButton->Enable(card != nullptr && !card->getLayout().builtIn);

    _title->SetLabel(card ? card->getLayout().displayName : std::string());
    _descriptionText = card ? card->getLayout().description : std::string();
    wrapDescription();

    Layout();
}

void LayoutManagerDialog::wrapDescription()
{
    auto width = std::max(_cardArea->GetSize().x, _cardArea->GetMinSize().x);

    _description->SetLabel(_descriptionText);

    if (width > 0)
    {
        _description->Wrap(width);
    }
}

void LayoutManagerDialog::applySelected(bool closeDialog)
{
    auto card = getSelectedCard();
    if (!card) return;

    auto name = card->getLayout().name;

    _manager.applyLayout(name);

    if (closeDialog)
    {
        EndModal(wxID_CLOSE);
    }
}

void LayoutManagerDialog::onApply(wxCommandEvent&)
{
    applySelected(false);
}

void LayoutManagerDialog::onSave(wxCommandEvent&)
{
    _manager.promptAndSaveCurrentLayout(this);
}

void LayoutManagerDialog::onDelete(wxCommandEvent&)
{
    auto card = getSelectedCard();
    if (!card || card->getLayout().builtIn) return;

    auto name = card->getLayout().name;

    if (wxutil::Messagebox::Show(_("Delete Layout"),
        fmt::format(_("Delete the layout \"{0}\"?"), name), IDialog::MESSAGE_ASK, this) != IDialog::RESULT_YES)
    {
        return;
    }

    _manager.deleteCustomLayout(name);
}

void LayoutManagerDialog::onLayoutsChanged()
{
    auto selection = _manager.getActiveLayoutName();

    if (selection.empty())
    {
        auto card = getSelectedCard();
        selection = card ? card->getLayout().name : std::string();
    }

    CallAfter([this, selection]()
    {
        populateCards(selection);
    });
}

}
