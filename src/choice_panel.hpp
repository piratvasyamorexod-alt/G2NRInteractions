#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace G2Interactions {

struct Point {
    int x, y;
    bool operator==(const Point&) const = default;
};
struct Box {
    int x = 0, y = 0, w = 0, h = 0;
    bool operator==(const Box&) const = default;
    int Right() const { return x + w; }
    int Bottom() const { return y + h; }
    bool Contains(Point p) const { return x <= p.x && p.x < Right() && y <= p.y && p.y < Bottom(); }
};

// The native zoom offsets both corners toward the center of the original rectangle.
struct ChoiceZoom {
    Box anchor;
    float scale = 1.0f;

    Box Apply(Box box) const {
        if (scale >= 1.0f) return box;
        const int centerX = anchor.x + anchor.w / 2;
        const int centerY = anchor.y + anchor.h / 2;
        const auto x = [&](int value) { return centerX + static_cast<int>((value - centerX) * scale); };
        const auto y = [&](int value) { return centerY + static_cast<int>((value - centerY) * scale); };
        const int left = x(box.x), top = y(box.y);
        return {left, top, x(box.Right()) - left, y(box.Bottom()) - top};
    }
};

inline float ChoiceScale(float opening, float openDuration, float closing, float closeDuration, bool closed) {
    if (opening > 0) return openDuration > 0 ? std::clamp(opening / openDuration, 0.0f, 1.0f) : 1.0f;
    if (closing > 0) return closeDuration > 0 ? 1.0f - std::clamp(closing / closeDuration, 0.0f, 1.0f) : 0.0f;
    return closed ? 0.0f : 1.0f;
}

struct Line { int choice; std::string text; };

enum class HighlightControl { None, Close, Mining };
struct ChoiceHighlight {
    std::optional<int> row;
    HighlightControl control = HighlightControl::None;
};

struct Panel {
    bool abovePreview = false, belowPreview = false;
    Box frame, close, miningTab;
    int padding = 0, rowHeight = 0, capacity = 0;
    int offset = 0, exit = -1;
    std::vector<Line> lines;

    int MaxOffset() const { return (std::max)(0, static_cast<int>(lines.size()) - capacity); }

    Box Row(int visible) const {
        return {frame.x + padding, frame.y + padding + visible * rowHeight,
                frame.w - 2 * padding - 12 - (exit >= 0 ? rowHeight : 0), rowHeight};
    }

    std::optional<int> Hit(Point point) const {
        if (miningTab.Contains(point)) return std::nullopt;
        if (exit >= 0 && close.Contains(point)) return exit;
        for (int i = 0; i < capacity && offset + i < static_cast<int>(lines.size()); ++i) {
            if (Row(i).Contains(point)) return lines[offset + i].choice;
        }
        return std::nullopt;
    }

    ChoiceHighlight Highlight(std::optional<Point> pointer, bool keyboard, int selected) const {
        if (keyboard) return {selected};
        if (!pointer) return {};
        if (miningTab.Contains(*pointer)) return {{}, HighlightControl::Mining};
        if (exit >= 0 && close.Contains(*pointer)) return {{}, HighlightControl::Close};
        return {Hit(*pointer)};
    }

    void Follow(int selected) {
        const auto first = std::find_if(lines.begin(), lines.end(), [selected](const auto& line) {
            return line.choice == selected;
        });
        if (first == lines.end()) return;
        const int index = static_cast<int>(first - lines.begin());
        if (index < offset || index >= offset + capacity) offset = (std::min)(index, MaxOffset());
    }
};

inline bool IsMiningScript(std::string_view input, std::string_view state) {
    return input.size() == state.size() && std::equal(state.begin(), state.end(), input.begin(), [](char upper, char value) {
        if (value >= 'a' && value <= 'z') value -= 'a' - 'A';
        return upper == value;
    });
}

inline int ExitIndex(const std::vector<std::string>& choices, int nativeBye, std::string_view descriptor) {
    if (nativeBye < 0 || nativeBye >= static_cast<int>(choices.size()) || descriptor.empty()
        || choices[nativeBye] != descriptor) return -1;
    return std::count(choices.begin(), choices.end(), descriptor) == 1 ? nativeBye : -1;
}

struct SpeechLayout {
    int width, height, padding;
};

template<class Measure>
std::optional<SpeechLayout> FitSpeech(int width, int height, int fontHeight,
                                      std::string_view speaker, std::string_view text, Measure measure) {
    if (speaker.size() + text.size() > 4096) return std::nullopt;
    const int padding = std::clamp(height / 60, 8, 18);
    // ZenGin indents at the beginning of each native line and measures each word.
    const int indent = 24;
    const int extra = 2 * padding + indent;
    const int frameWidth = std::clamp((std::max)(measure(speaker), measure(text)) + extra,
                                     width / 2, width * 5 / 6);
    const int textWidth = frameWidth - extra;
    const int space = measure(" ");
    int lines = 0;
    for (auto part : {speaker, text}) {
        if (part.empty()) continue;
        ++lines;
        int used = 0;
        while (!part.empty()) {
            if (part.front() == '\r' || part.front() == '\n') {
                const bool crlf = part.starts_with("\r\n");
                part.remove_prefix(crlf ? 2 : 1);
                ++lines;
                used = 0;
                continue;
            }
            if (part.front() == ' ' || part.front() == '\t') {
                used += space;
                part.remove_prefix(1);
                continue;
            }
            const auto word = part.substr(0, part.find_first_of(" \t\r\n"));
            const int pixels = measure(word) + space;
            if (pixels > textWidth) return std::nullopt;
            if (used + pixels > textWidth) {
                ++lines;
                used = 0;
            }
            used += pixels - space;
            part.remove_prefix(word.size());
        }
    }
    const int frameHeight = (std::max)(80, (lines + 1) * fontHeight + 2 * padding);
    if (frameHeight > height / 2) return std::nullopt;
    return SpeechLayout{frameWidth, frameHeight, padding};
}

inline std::optional<int> RecipeListTop(int width, int height, int nativeBarWidth) {
    if (width < 400 || width > 16384 || height < 300 || height > 16384
        || nativeBarWidth <= 0 || nativeBarWidth > 8192) return std::nullopt;
    const int baseVirtual = (180 * 8192 + width / 2) / width;
    const int cardHeight = (200 * nativeBarWidth + baseVirtual / 2) / baseVirtual;
    const int bottom = height / 2 + (height / 4) / 2 + (cardHeight + 1) / 2;
    const int safe = bottom + std::clamp(height / 100, 8, 24) + 2;
    if (safe >= height) return std::nullopt;
    return safe;
}

inline std::optional<Box> NativePreviewCardBounds(int width, int height, int nativeBarWidth, bool upperCard = false) {
    // CraftingView creates a centered 800x200-pixel frame at its own UI
    // scale. Keep the renderer's native coordinates; position our list around it.
    if (width < 1000 || width > 16384 || height < 640 || height > 16384
        || nativeBarWidth <= 0 || nativeBarWidth > 8192) return std::nullopt;
    const int baseVirtual = (180 * 8192 + width / 2) / width;
    const int cardWidth = (800 * nativeBarWidth + baseVirtual / 2) / baseVirtual;
    const int cardHeight = (200 * nativeBarWidth + baseVirtual / 2) / baseVirtual;
    const int y = height / 2 + (upperCard ? -(height / 2) / 2 : (height / 4) / 2) - cardHeight / 2;
    const int margin = std::clamp(height / 100, 8, 24);
    if (cardWidth < 340 || cardWidth > width - 2 * margin || cardHeight < 68
        || y < margin || y + cardHeight > height - margin) return std::nullopt;
    return Box{(width - cardWidth) / 2, y, cardWidth, cardHeight};
}

inline bool MatchesPreviewCardBounds(Box native, Box expected) {
    const auto withinPreviewPixels = [](int a, int b) {
        const auto delta = static_cast<long long>(a) - b;
        return delta >= -6 && delta <= 6; // Pixel/virtual rounding, not a rescale.
    };
    return withinPreviewPixels(native.x, expected.x) && withinPreviewPixels(native.y, expected.y)
        && withinPreviewPixels(native.w, expected.w) && withinPreviewPixels(native.h, expected.h);
}

template<class Measure>
std::optional<Panel> BuildPanel(int width, int height, int fontHeight,
                                const std::vector<std::string>& choices, int exit, Measure measure,
                                int subtitleCeiling = 0, int miningTabTextWidth = 0, int previewTop = 0,
                                std::optional<Box> stackedCard = std::nullopt, bool underCard = false) {
    if (width < 400 || height < 300 || fontHeight < 6 || fontHeight > 64 || choices.empty()) return std::nullopt;
    Panel panel;
    panel.exit = exit;
    panel.padding = std::clamp(height / 100, 8, 15);
    panel.rowHeight = fontHeight + 5;
    if (stackedCard && (miningTabTextWidth || stackedCard->h < (underCard ? 68 : 190) || stackedCard->w < 340
        || stackedCard->x < 0 || stackedCard->Right() > width || stackedCard->y < 0
        || stackedCard->h <= 0 || stackedCard->Bottom() > height
        || (subtitleCeiling > 0 && subtitleCeiling < stackedCard->Bottom())))
        return std::nullopt;
    panel.abovePreview = stackedCard.has_value() && !underCard;
    panel.belowPreview = stackedCard.has_value() && underCard;
    const int panelWidth = stackedCard ? stackedCard->w : std::clamp(width * 3 / 5, 340, 820);
    const int textWidth = panelWidth - 2 * panel.padding - 22 - (exit >= 0 ? panel.rowHeight : 0);
    for (int choice = 0; choice < static_cast<int>(choices.size()); ++choice) {
        auto remaining = std::string_view(choices[choice]);
        if (remaining.empty()) return std::nullopt;
        while (!remaining.empty()) {
            const auto nl = remaining.find_first_of("\r\n");
            const auto paragraph = remaining.substr(0, nl);
            std::size_t next = 0;
            while (next < paragraph.size() && measure(paragraph.substr(0, next + 1)) <= textWidth) ++next;
            if (next < paragraph.size()) {
                const auto space = paragraph.substr(0, next).find_last_of(' ');
                if (space != paragraph.npos && space > 0) next = space;
                if (!next) return std::nullopt;
            }
            panel.lines.push_back({choice, std::string(paragraph.substr(0, next))});
            if (next == paragraph.size() && nl != remaining.npos) {
                const bool crlf = remaining[nl] == '\r' && nl + 1 < remaining.size() && remaining[nl + 1] == '\n';
                remaining.remove_prefix(next + (crlf ? 2 : 1));
            } else {
                remaining.remove_prefix(next);
                while (!remaining.empty() && remaining.front() == ' ') remaining.remove_prefix(1);
            }
        }
    }

    // Above the maximum hotbar footprint, with room for HUD and safe edges.
    int floor = height - (std::clamp(height / 18, 35, 72) + std::clamp(height / 60, 8, 28) + 32);
    if (subtitleCeiling > 0) floor = (std::min)(floor, subtitleCeiling);
    // Reserve the few pixels of virtual/pixel rounding around the native card.
    if (stackedCard && !underCard) floor = stackedCard->y - 6;
    const int usable = stackedCard ? (underCard ? floor - (stackedCard->Bottom() + 6)
        : floor - std::clamp(height / 10, 48, 120))
        : (std::min)(height / 3, floor - (std::max)(height / 2, previewTop));
    const int tabHeight = miningTabTextWidth > 0 ? panel.rowHeight + 4 : 0;
    panel.capacity = (std::min)({static_cast<int>(panel.lines.size()), stackedCard ? 12 : 9,
                                (usable - 2 * panel.padding - tabHeight) / panel.rowHeight});
    if (panel.capacity < 2 && static_cast<int>(panel.lines.size()) > panel.capacity) return std::nullopt;
    if (panel.capacity <= 0 || (stackedCard && panel.capacity < (std::min)(6, static_cast<int>(panel.lines.size()))))
        return std::nullopt;
    const int panelHeight = panel.capacity * panel.rowHeight + 2 * panel.padding;
    panel.frame = {stackedCard ? stackedCard->x : (width - panelWidth) / 2,
                   stackedCard && underCard ? stackedCard->Bottom() + 6 : floor - panelHeight, panelWidth, panelHeight};
    if (exit >= 0) {
        panel.close = {panel.frame.Right() - panel.padding - panel.rowHeight,
                       panel.frame.y + panel.padding, panel.rowHeight, panel.rowHeight};
    }
    if (tabHeight && miningTabTextWidth + 24 <= panel.frame.w - 24)
        panel.miningTab = {panel.frame.Right() - 12 - (miningTabTextWidth + 24), panel.frame.y - tabHeight + 1,
                           miningTabTextWidth + 24, tabHeight};
    return panel;
}

} // namespace G2Interactions
