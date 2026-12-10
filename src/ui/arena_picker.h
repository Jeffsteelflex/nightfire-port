#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "ui/modern_input.h"

namespace nf::ui {

class ArenaPicker {
public:
    struct Entry {
        uint32_t level;
        std::wstring title;
    };

    void open(std::vector<Entry> entries);
    void close() { open_ = false; }
    bool active() const { return open_; }
    size_t count() const { return entries_.size(); }
    // Devolve o hash da arena escolhida neste quadro, ou zero.
    uint32_t frame(float dt, const UiInput& in, const Canvas& canvas, const Tokens& tokens);
    void draw(DrawList& list, const Canvas& canvas, const Tokens& tokens) const;

private:
    Rect panel(const Canvas& canvas) const;
    Rect row(const Canvas& canvas, int index) const;
    Rect back(const Canvas& canvas) const;

    std::vector<Entry> entries_;
    NavState nav_;
    int focus_ = 0;
    bool open_ = false;
};

}  // namespace nf::ui
