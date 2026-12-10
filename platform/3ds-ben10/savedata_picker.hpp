#pragma once
#include <cstddef>
#include <optional>

namespace psp_compat {
// Host-owned slot picker. No guest graphics or save payload is needed.
struct SavedataPicker {
    bool visible = false;
    std::size_t focus = 0;
    struct Update {
        bool redraw = false;
        std::optional<int> choice;
    };
    Update step(bool pending, std::size_t count, std::size_t initial,
                bool up, bool down, bool accept, bool cancel) {
        if (!pending) {
            const bool changed = visible;
            visible = false;
            focus = 0;
            return {changed, std::nullopt};
        }
        if (!visible) {
            visible = true;
            focus = count && initial < count ? initial : 0;
            // A button that opened the dialog cannot also confirm it.
            return {true, std::nullopt};
        }
        if (focus >= count) focus = 0;
        if (cancel) return {false, -1};
        if (accept && count) return {false, static_cast<int>(focus)};
        if (count && up != down) {
            focus = up ? (focus ? focus - 1 : count - 1)
                       : (focus + 1 == count ? 0 : focus + 1);
            return {true, std::nullopt};
        }
        return {};
    }
};
} // namespace psp_compat
