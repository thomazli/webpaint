#pragma once

#include "canvas.hh"

class TerminalUI {
public:
    TerminalUI();

    void render(const Canvas& canvas);

    void get_input(); 
private:
    size_t cursor_pos {};
    std::string cursor_color {};
};