#pragma once

#include <optional>

namespace G2Interactions {

struct MiningSite {
    const void* world;
    const void* player;
    const void* mob;
    int production;
    int instance;
    int action;
    bool operator==(const MiningSite&) const = default;
};

class MiningRun {
    enum class Phase { Queued, Executing, Finished };

    std::optional<MiningSite> site;
    Phase phase = Phase::Queued;

public:
    bool Active() const { return site.has_value(); }
    bool ObservedAction() const { return site && phase != Phase::Queued; }
    void Stop() { site.reset(); }

    bool Start(const MiningSite& target) {
        if (site) return false;
        site = target;
        phase = Phase::Queued;
        return true;
    }

    bool Check(const MiningSite& target) {
        if (site && *site != target) Stop();
        return Active();
    }

    bool BeginAction(int instance, int action) {
        if (!site) return false;
        if (phase != Phase::Queued || instance != site->instance || action != site->action) {
            Stop();
            return false;
        }
        phase = Phase::Executing;
        return true;
    }

    void CompleteAction(bool sameProduction) {
        if (!site || phase != Phase::Executing) return;
        if (sameProduction) phase = Phase::Finished;
        else Stop();
    }

    bool Next(const MiningSite& target) {
        if (!Check(target)) return false;
        if (phase != Phase::Finished) {
            Stop();
            return false;
        }
        phase = Phase::Queued;
        return true;
    }
};

} // namespace G2Interactions
