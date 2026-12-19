
#include "slotted_page.h"

#include <cassert>
#include <iostream>
#include <vector>

using namespace nucleus;

int main() {

    std::cout << "Testing nucleusDB SlottedPage...\n";

    SlottedPage page(1);

    // Test initialization
    assert(page.slotCount() == 0);
    assert(page.freeSpace() == 4080);

    // Test insertion
    std::vector<char> record = {
        'P', 'r', 'a', 'n', 'a', 'v'
    };

    auto slot_id = page.insert(record);

    assert(slot_id.has_value());
    assert(slot_id.value() == 0);

    // Test retrieval
    auto retrieved = page.get(0);

    assert(retrieved.has_value());
    assert(retrieved.value() == record);

    // Test metadata
    assert(page.slotCount() == 1);
    assert(page.freeSpace() == 4070);

    // Test second insertion
    std::vector<char> second = {'D', 'B'};

    auto second_id = page.insert(second);

    assert(second_id.has_value());
    assert(second_id.value() == 1);

    assert(page.get(1).value() == second);

    // Test invalid slot
    assert(!page.get(100).has_value());

    std::cout << "All SlottedPage tests passed!\n";

    return 0;
}
