
#include "slotted_page.h"
#include "disk_manager.h"

#include <cassert>
#include <iostream>
#include <vector>
#include <filesystem>
#include <string>

using namespace nucleus;

int main() {

    std::cout << "Testing nucleusDB SlottedPage...\n";

    SlottedPage page(1);

    // 1. Initialization
    assert(page.slotCount() == 0);
    assert(page.freeSpace() == 4080);

    // 2. Insert three records
    std::vector<char> ram(1000, 'R');
    std::vector<char> pranav(1000, 'P');
    std::vector<char> alex(1000, 'A');

    auto id0 = page.insert(ram);
    auto id1 = page.insert(pranav);
    auto id2 = page.insert(alex);

    assert(id0 == 0);
    assert(id1 == 1);
    assert(id2 == 2);

    assert(page.slotCount() == 3);

    // 3. Verify retrieval
    assert(page.get(0).value() == ram);
    assert(page.get(1).value() == pranav);
    assert(page.get(2).value() == alex);

    // 4. Delete middle record
    assert(page.remove(1));

    assert(!page.get(1).has_value());

    // Other records must remain accessible.
    assert(page.get(0).value() == ram);
    assert(page.get(2).value() == alex);

    // 5. Cannot delete an already deleted record.
    assert(!page.remove(1));

    // 6. Insert a larger record.
    // This requires compaction.
    std::vector<char> new_record(1500, 'N');

    auto new_id = page.insert(new_record);

    assert(new_id.has_value());

    // Deleted slot should be reused.
    assert(new_id.value() == 1);

    // 7. Verify everything after compaction.
    assert(page.get(0).value() == ram);
    assert(page.get(1).value() == new_record);
    assert(page.get(2).value() == alex);

    // 8. Invalid operations.
    assert(!page.get(100).has_value());
    assert(!page.remove(100));

    // 9. Empty records are rejected.
    std::vector<char> empty_record;

    assert(!page.insert(empty_record).has_value());

    std::cout << "All SlottedPage tests passed!\n";

    std::cout << "\nTesting nucleusDB DiskManager...\n";

    const std::string db_path = "build/test_nucleus.db";

    std::filesystem::remove(db_path);

    DiskManager disk(db_path);

    assert(disk.open());
    assert(disk.isOpen());

    std::cout << "DiskManager opened successfully!\n";

    auto page0 = disk.allocatePage();
    auto page1 = disk.allocatePage();
    auto page2 = disk.allocatePage();

    assert(page0.has_value());
    assert(page1.has_value());
    assert(page2.has_value());

    assert(page0.value() == 0);
    assert(page1.value() == 1);
    assert(page2.value() == 2);

    std::cout << "Page allocation tests passed!\n";

    Page disk_page;
    disk_page.reset();

    disk_page.data()[0] = 'N';
    disk_page.data()[1] = 'U';
    disk_page.data()[2] = 'C';
    disk_page.data()[3] = 'L';

    assert(disk.writePage(1, disk_page));

    Page loaded_page;

    assert(disk.readPage(1, loaded_page));

    assert(loaded_page.data()[0] == 'N');
    assert(loaded_page.data()[1] == 'U');
    assert(loaded_page.data()[2] == 'C');
    assert(loaded_page.data()[3] == 'L');

    std::cout << "Page read/write tests passed!\n";

    disk.close();
    assert(!disk.isOpen());

    DiskManager reopened_disk(db_path);

    assert(reopened_disk.open());

    Page persistent_page;

    assert(reopened_disk.readPage(1, persistent_page));

    assert(persistent_page.data()[0] == 'N');
    assert(persistent_page.data()[1] == 'U');
    assert(persistent_page.data()[2] == 'C');
    assert(persistent_page.data()[3] == 'L');

    std::cout << "Persistence tests passed!\n";

    reopened_disk.close();
    return 0;
}
