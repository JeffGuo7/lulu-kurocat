#pragma once
#include <cstdint>

// Some Windows desktops only report the time of the latest activity. This
// drives a visual beat, never a key event, key label, sound or statistics.
class LuluActivity {
    uint32_t stamp_ = 0;
    bool ready_ = false;
    double candidate_ = -1, previous_ = -10, blockedUntil_ = -1;
public:
    bool tick(double now, uint32_t stamp, uint32_t age, bool suppressed,
              bool pointer, bool precise) {
        const bool changed = ready_ && stamp != stamp_;
        ready_ = true;
        stamp_ = stamp;
        if (suppressed) blockedUntil_ = now+.22;
        if (now < blockedUntil_ || pointer || precise) {
            candidate_ = -1;
            return false;
        }
        // Give the exact key path (including its 40 ms merge interval) priority.
        const bool due = candidate_ >= 0 && now-candidate_ >= .063;
        if (due) candidate_ = -1;
        if (changed && age < 180 && candidate_ < 0) candidate_=now;
        if (!due || now-previous_ < .085) return false;
        previous_ = now;
        return true;
    }
};
