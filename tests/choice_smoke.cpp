#include "../src/choice_panel.hpp"
#include "../src/choice_handoff.hpp"

#include <cassert>

using namespace G2Interactions;

int main() {
    const auto measure = [](std::string_view text) { return static_cast<int>(text.size()) * 9; };
    const std::vector<std::string> options{
        "First",
        "This native option needs wrapping at the smaller supported resolution, and clicking any wrapped line selects the same option.",
        "Mine manually",
        "Leave"
    };
    assert(ExitIndex(options, 3, "Leave") == 3);
    assert(ExitIndex(options, 2, "Leave") == -1);
    assert(ExitIndex({"Leave", "Leave"}, 1, "Leave") == -1);
    assert(IsMiningScript("Goldhacken", "GOLDHACKEN") && IsMiningScript("GOLDHACKEN", "GOLDHACKEN"));
    assert(!IsMiningScript("ERZHACKEN", "GOLDHACKEN") && !IsMiningScript("GOLDHACKEN_EXTRA", "GOLDHACKEN"));
    for (const int width : {480, 1920}) {
        const int height = width == 480 ? 360 : 1080;
        auto panel = BuildPanel(width, height, 16, options, 3, measure);
        assert(panel && panel->frame.Bottom() < height - 60);
        const Point close{panel->close.x, panel->close.y};
        const Point first{panel->Row(0).x, panel->Row(0).y};
        assert(panel->Highlight(close, false, 1).control == HighlightControl::Close);
        assert(!panel->Highlight(close, false, 1).row);
        assert(panel->Highlight(first, false, 1).row == 0);
        assert(panel->Highlight(first, true, 1).row == 1);
        assert(panel->Hit(close) == 3);
        assert(!panel->Hit({panel->Row(0).Right(), panel->Row(0).y}));
        panel->Follow(3);
        assert(panel->offset <= panel->MaxOffset());
        if (width == 480) assert(panel->MaxOffset() > 0);
        for (int i = 0; i < panel->capacity; ++i) {
            assert(panel->Hit({panel->Row(i).x, panel->Row(i).y}) == panel->lines[panel->offset + i].choice);
        }
    }

    using Outcome = ChoiceHandoff::Outcome;
    ChoiceHandoff handoff;
    handoff.Begin(100);
    assert(!handoff.OwnsUI() && handoff.Observe(101, false, true) == Outcome::Unchanged);
    assert(handoff.Observe(1600, false, true) == Outcome::MissingCallback);
    handoff.Confirm();
    assert(handoff.Observe(1601, false, true) == Outcome::Unchanged && !handoff.OwnsUI());
    handoff.Reset();
    handoff.Begin(1000);
    handoff.Suspend(1100);
    handoff.Suspend(2000);
    assert(handoff.Observe(8000, false, false) == Outcome::Unchanged);
    handoff.Resume(8000);
    assert(handoff.Observe(8100, false, false) == Outcome::Unchanged);
    handoff.Confirm();
    assert(handoff.Observe(8101, true, true) == Outcome::Complete);
    handoff.Begin(2000);
    assert(handoff.Observe(2010, true, true) == Outcome::Replaced && !handoff.OwnsUI());
    handoff.Reset();
    handoff.Begin(3000);
    handoff.Confirm();
    assert(handoff.Observe(3100, true, false) == Outcome::Unchanged && !handoff.OwnsUI());
    assert(handoff.Observe(4500, true, false) == Outcome::Stalled && !handoff.OwnsUI());
    handoff.Reset();
    handoff.Begin(5000);
    handoff.Confirm();
    assert(handoff.Observe(5200, true, true) == Outcome::Complete && handoff.OwnsUI());
}
