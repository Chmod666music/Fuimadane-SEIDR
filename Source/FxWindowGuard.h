#pragma once
namespace GranularLab {
struct FxWindowGuard {
    enum class Action { wait, repair, remember };
    int bad = 0, good = 0, attempts = 0;
    Action observe(bool active, int w, int h, int outerW, int outerH) noexcept {
        if (!active) { bad = good = 0; return Action::wait; }
        if (w < 480 || h < 360 || outerW < 480 || outerH < 360) {
            good = 0;
            if (attempts < 3 && ++bad >= (attempts == 0 ? 4 : 30)) {
                ++attempts;
                bad = 0;
                return Action::repair;
            }
            return Action::wait;
        }
        bad = 0;
        if (good < 60) ++good;
        if (good >= 60) attempts = 0;
        return good >= 6 && w >= 960 && w <= 1400 && h >= 720 && h <= 1000
                ? Action::remember : Action::wait;
    }
};
}
