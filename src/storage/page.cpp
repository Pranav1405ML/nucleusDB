#include "page.h"

namespace nucleus {

char* Page::data() {
    return data_.data();
}

const char* Page::data() const {
    return data_.data();
}

std::size_t Page::size() const {
    return PAGE_SIZE;
}

void Page::reset() {
    data_.fill(0);
}

}
