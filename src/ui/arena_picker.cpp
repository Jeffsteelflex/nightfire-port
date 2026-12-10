#include "ui/arena_picker.h"

#include <algorithm>
#include <utility>

#include "engine/pc_text.h"

namespace nf::ui {

namespace {
constexpr float kWidth = 720.0f;
constexpr float kPadding = 34.0f;
constexpr float kFirstRow = 136.0f;
constexpr float kRowHeight = 62.0f;
constexpr float kBackHeight = 46.0f;

std::wstring text(PcText label) { return widen(PcText_Get(label)); }
}  // namespace

void ArenaPicker::open(std::vector<Entry> entries) {
    entries_ = std::move(entries);
    focus_ = 0;
    nav_.reset();
    open_ = !entries_.empty();
}

Rect ArenaPicker::panel(const Canvas& canvas) const {
    const float cx = (canvas.left + canvas.right) * 0.5f;
    const float cy = (canvas.top + canvas.bottom) * 0.5f;
    const float h = kFirstRow + kRowHeight * float(entries_.size()) + kBackHeight + kPadding;
    return {cx - kWidth * 0.5f, cy - h * 0.5f, cx + kWidth * 0.5f, cy + h * 0.5f};
}

Rect ArenaPicker::row(const Canvas& canvas, int index) const {
    const Rect p = panel(canvas);
    const float y = p.y0 + kFirstRow + float(index) * kRowHeight;
    return {p.x0 + kPadding, y, p.x1 - kPadding, y + kRowHeight - 5.0f};
}

Rect ArenaPicker::back(const Canvas& canvas) const {
    const Rect p = panel(canvas);
    return {p.x0 + kPadding, p.y1 - kBackHeight - kPadding * 0.5f,
            p.x0 + kPadding + 220.0f, p.y1 - kPadding * 0.5f};
}

uint32_t ArenaPicker::frame(float dt, const UiInput& in, const Canvas& canvas, const Tokens& tokens) {
    if (!open_) return 0;
    nav_.read(in, canvas, dt, tokens, true);
    const bool click = nav_.pressed && nav_.inside;
    if (nav_.fire(Nav::Back) || nav_.back || (click && back(canvas).contains(nav_.mx, nav_.my))) {
        close();
        return 0;
    }
    const int last = int(entries_.size()) - 1;
    if (nav_.fire(Nav::Up) || nav_.wheel > 0.0f) focus_ = std::max(0, focus_ - 1);
    if (nav_.fire(Nav::Down) || nav_.wheel < 0.0f) focus_ = std::min(last, focus_ + 1);
    bool chosen = nav_.fire(Nav::Select);
    if (nav_.inside && (nav_.moved || click)) {
        for (int i = 0; i <= last; ++i) {
            if (!row(canvas, i).contains(nav_.mx, nav_.my)) continue;
            focus_ = i;
            chosen = chosen || click;
            break;
        }
    }
    if (!chosen) return 0;
    close();
    return entries_[focus_].level;
}

void ArenaPicker::draw(DrawList& list, const Canvas& canvas, const Tokens& tk) const {
    const Rect p = panel(canvas);
    list.fill({canvas.left, canvas.top, canvas.right, canvas.bottom}, rgb(0x080706, 0.78f));
    list.fill(p, rgb(0x171310), 12.0f);
    list.stroke(p, tk.color.accent.with_alpha(0.45f), 1.0f, 12.0f);
    list.text({p.x0 + kPadding, p.y0 + 26.0f, p.x1 - kPadding, p.y0 + 75.0f},
              text(PcText::ArenaHeading), tk.type.title, tk.color.text);
    list.text({p.x0 + kPadding, p.y0 + 79.0f, p.x1 - kPadding, p.y0 + 111.0f},
              text(PcText::ArenaHelp), tk.type.prompt, tk.color.text_2);
    const TextStyle name{Face::Sans, 26.0f, 600};
    for (int i = 0; i < int(entries_.size()); ++i) {
        const Rect r = row(canvas, i);
        const bool selected = i == focus_;
        list.fill(r, selected ? tk.color.accent.with_alpha(0.15f) : rgb(0x241f1a), 4.0f);
        if (selected) list.fill({r.x0, r.y0 + 7.0f, r.x0 + 3.0f, r.y1 - 7.0f}, tk.color.accent);
        list.text({r.x0 + 18.0f, r.y0 + 7.0f, r.x1 - 14.0f, r.y1},
                  entries_[i].title, name, selected ? tk.color.accent_hi : tk.color.text);
    }
    const Rect button = back(canvas);
    const bool hovered = nav_.inside && button.contains(nav_.mx, nav_.my);
    list.text(button, text(PcText::ArenaBack), tk.type.prompt, hovered ? tk.color.accent_hi : tk.color.text_2);
}

}  // namespace nf::ui
