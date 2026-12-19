#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace nucleus {

constexpr std::size_t PAGE_SIZE = 4096;

class Page {
private:
    std::array<char, PAGE_SIZE> data_{};

public:
    char* data();
    const char* data() const;

    std::size_t size() const;
    void reset();
};

}
