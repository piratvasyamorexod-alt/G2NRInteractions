#pragma once

#include <cstdint>
#include <optional>

namespace G2Interactions {

class ChoiceHandoff {
public:
    enum class Phase { Idle, Pending, Confirmed, NativeOnly };
    enum class Outcome { Unchanged, Complete, MissingCallback, Replaced, Stalled };
private:
    Phase phase = Phase::Idle;
    std::uint64_t started = 0;
    std::uint64_t timeout = 1500;
    std::optional<std::uint64_t> suspendedAt;

public:
    Phase State() const { return phase; }
    bool OwnsUI() const { return phase == Phase::Idle; }
    void Reset() {
        phase = Phase::Idle;
        suspendedAt.reset();
    }

    void Suspend(std::uint64_t now) {
        if (phase == Phase::Pending || phase == Phase::Confirmed) {
            if (!suspendedAt) suspendedAt = now;
        }
    }

    void Resume(std::uint64_t now) {
        if (!suspendedAt) return;
        started += now - *suspendedAt;
        suspendedAt.reset();
    }

    void Begin(std::uint64_t now, std::uint64_t limit = 1500) {
        suspendedAt.reset();
        started = now;
        timeout = limit;
        phase = Phase::Pending;
    }

    void Confirm() {
        if (phase == Phase::Pending) phase = Phase::Confirmed;
    }

    void Cancel() {
        phase = Phase::NativeOnly;
        suspendedAt.reset();
    }

    Outcome Observe(std::uint64_t now, bool rebuilt, bool ready) {
        if (suspendedAt) return Outcome::Unchanged;
        if (phase == Phase::Pending) {
            if (rebuilt && ready) {
                Cancel();
                return Outcome::Replaced;
            }
            if (now - started >= timeout) {
                Cancel();
                return Outcome::MissingCallback;
            }
        } else if (phase == Phase::Confirmed) {
            if (ready) {
                Reset();
                return Outcome::Complete;
            }
            if (now - started >= timeout) {
                Cancel();
                return Outcome::Stalled;
            }
        }
        return Outcome::Unchanged;
    }
};

} // namespace G2Interactions
