#include "gtest/gtest.h"

#include "wxutil/event/KeyEventFilter.h"

#include <memory>

namespace test
{

TEST(KeyEventFilterTest, CallbackMayDestroyFilter)
{
    std::unique_ptr<wxutil::KeyEventFilter> filter;
    bool callbackInvoked = false;

    filter = std::make_unique<wxutil::KeyEventFilter>(WXK_ESCAPE, [&]()
    {
        callbackInvoked = true;
        filter.reset();
        return wxutil::KeyEventFilter::Result::KeyProcessed;
    });

    auto* rawFilter = filter.get();

    wxKeyEvent keyDown(wxEVT_KEY_DOWN);
    keyDown.m_keyCode = WXK_ESCAPE;

    EXPECT_EQ(rawFilter->FilterEvent(keyDown), wxEventFilter::Event_Processed);
    EXPECT_TRUE(callbackInvoked);
    EXPECT_FALSE(filter);
}

}
