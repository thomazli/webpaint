#pragma once

#include <cstdint>
#include <sys/types.h>
#include <vector>
#include <string>

struct Cell {
    uint16_t pos {};
    std::string color {};
    uint64_t version {};

    std::string cell_to_string() const;
    void string_to_cell(const std::string& str);
};

class Canvas {
public:
    Canvas(size_t width, size_t height);

    Cell paint_cell(uint16_t pos, const std::string& color);
    bool apply_update(const Cell& new_cell);

    const Cell& get_cell(uint16_t pos) const;

private:
    std::vector<Cell> cells_;
    size_t width_;
    size_t height_;

    uint64_t clock_ {};
};