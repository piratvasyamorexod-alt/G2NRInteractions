#pragma once

#include <cstdint>

namespace G2Interactions {

class ChoiceHandoff {
public:
    enum class Phase { Idle, Pending, Confirmed, NativeOnly };
    enum class Outcome { Unchanged, Complete, MissingCallback, Replaced, Stalled };
private:
    Phase phase = Phase::Idle;
    std::uint64_t started = 0;

public:
    Phase State() const { return phase; }
    bool OwnsUI() const { return phase == Phase::Idle; }
    void Reset() { phase = Phase::Idle; }

    void Begin(std::uint64_t now) {
        started = now;
        phase = Phase::Pending;
    }

    void Confirm() {
        if (phase == Phase::Pending) phase = Phase::Confirmed;
    }

    void Cancel() { phase = Phase::NativeOnly; }

    Outcome Observe(std::uint64_t now, bool rebuilt, bool ready) {
        if (phase == Phase::Pending) {
            if (rebuilt) {
                Cancel();
                return Outcome::Replaced;
            }
            if (now - started >= 1500) {
                Cancel();
                return Outcome::MissingCallback;
            }
        } else if (phase == Phase::Confirmed) {
            if (ready) {
                Reset();
                return Outcome::Complete;
            }
            if (now - started >= 1500) {
                Cancel();
                return Outcome::Stalled;
            }
        }
        return Outcome::Unchanged;
    }
};

} // namespace G2Interactions
