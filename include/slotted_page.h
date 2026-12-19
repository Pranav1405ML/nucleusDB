
#pragma once

#include "page.h"

#include <cstdint>
#include <vector>
#include <optional>

namespace nucleus {

struct PageHeader {
    uint32_t page_id;
    uint16_t slot_count;
    uint16_t free_space_start;
    uint16_t free_space_end;
    uint16_t flags;
    uint32_t reserved;
};

struct Slot {
    uint16_t offset;
    uint16_t length;
};

class SlottedPage {
private:
    Page page_;

    PageHeader getHeader() const;
    void setHeader(const PageHeader& header);

    Slot getSlot(uint16_t slot_id) const;
    void setSlot(uint16_t slot_id, const Slot& slot);

    void compact();

public:
    explicit SlottedPage(uint32_t page_id = 0);		// 'explicit' prevents implicit conversions from int to SlottedPage

    std::optional<uint16_t> insert(const std::vector<char>& record);	// 'optional' allows insert to return something which is not uint16_t when insert fails  

    std::optional<std::vector<char>> get(uint16_t slot_id) const;

    bool remove(uint16_t slot_id);

    uint16_t slotCount() const;

    std::size_t freeSpace() const;
};

}
