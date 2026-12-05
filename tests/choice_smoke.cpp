#include "../src/choice_panel.hpp"
#include "../src/mining.hpp"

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
    assert(IsMiningScript("Goldhacken") && IsMiningScript("ERZHACKEN"));
    assert(!IsMiningScript("SMITHING") && !IsMiningScript("ERZHACKEN_EXTRA"));
    for (const int width : {480, 1920}) {
        const int height = width == 480 ? 360 : 1080;
        const auto dialog = BuildPanel(width, height, 16, options, 3, measure);
        assert(dialog && !dialog->miningTab.w && dialog->frame.Bottom() < height - 60);
        auto mine = BuildPanel(width, height, 16, options, 3, measure, 144);
        assert(mine && mine->miningTab.w && mine->miningTab.Bottom() == mine->frame.y + 1);
        assert(mine->miningTab.Right() == mine->frame.Right() - 12);
        assert(mine->miningTab.Bottom() <= mine->close.y);
        assert(!mine->Hit({mine->miningTab.x + 1, mine->miningTab.y + 1}));
        assert(mine->Hit({mine->close.x, mine->close.y}) == 3);
        assert(mine->Hit({mine->Row(0).x, mine->Row(0).y}) == 0);
        assert(!mine->Hit({mine->Row(0).Right(), mine->Row(0).y}));
        mine->Follow(3);
        assert(mine->offset <= mine->MaxOffset());
        if (width == 480) assert(mine->MaxOffset() > 0);
        for (int i = 0; i < mine->capacity; ++i) {
            assert(mine->Hit({mine->Row(i).x, mine->Row(i).y}) == mine->lines[mine->offset + i].choice);
        }
    }

    int world, player, ore, other;
    const MiningSite same{&world, &player, &ore, 6, 200, 201};
    const MiningSite different{&world, &player, &other, 6, 200, 201};
    MiningRun run;
    assert(run.Start(same) && !run.Start(same));
    for (int i = 0; i < 3; ++i) {
        assert(run.BeginAction(200, 201));
        run.CompleteAction(true);
        assert(run.Next(same));
    }
    assert(run.BeginAction(200, 201));
    run.CompleteAction(false); // The scripted terminal action no longer owns the production session.
    assert(!run.Active() && !run.Next(same));
    assert(run.Start(same) && !run.Next(same)); // Native callback was never observed.
    assert(run.Start(same) && !run.Check(different));
    assert(run.Start(same) && !run.BeginAction(200, 999));
    assert(run.Start(same));
    run.Stop();
    assert(!run.Next(same));

    ClickLatch click;
    click.SuppressHeld(true);
    assert(!click.Press());
    click.Poll(false);
    assert(click.Press() && !click.Press() && click.Blocks());
    click.Poll(true);
    assert(click.Blocks());
    click.Poll(false);
    assert(!click.Blocks());
}
