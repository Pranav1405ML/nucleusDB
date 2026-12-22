#include "slotted_page.h"
#include <cstring>
#include <limits>

namespace nucleus {

namespace {

constexpr std::size_t HEADER_SIZE = 16;

// Header field offsets inside the page
constexpr std::size_t PAGE_ID_OFFSET = 0;
constexpr std::size_t SLOT_COUNT_OFFSET = 4;
constexpr std::size_t FREE_START_OFFSET = 6;
constexpr std::size_t FREE_END_OFFSET = 8;
constexpr std::size_t FLAGS_OFFSET = 10;
constexpr std::size_t RESERVED_OFFSET = 12;

}

// Constructor
SlottedPage::SlottedPage(uint32_t page_id) {

    PageHeader header{};

    header.page_id = page_id;
    header.slot_count = 0;
    header.free_space_start = HEADER_SIZE;
    header.free_space_end = PAGE_SIZE;
    header.flags = 0;
    header.reserved = 0;

    setHeader(header);
}

// Read header from page memory
PageHeader SlottedPage::getHeader() const {

    PageHeader header{};

    const char* data = page_.data();

    std::memcpy(&header.page_id,
                data + PAGE_ID_OFFSET,
                sizeof(header.page_id));

    std::memcpy(&header.slot_count,
                data + SLOT_COUNT_OFFSET,
                sizeof(header.slot_count));

    std::memcpy(&header.free_space_start,
                data + FREE_START_OFFSET,
                sizeof(header.free_space_start));

    std::memcpy(&header.free_space_end,
                data + FREE_END_OFFSET,
                sizeof(header.free_space_end));

    std::memcpy(&header.flags,
                data + FLAGS_OFFSET,
                sizeof(header.flags));

    std::memcpy(&header.reserved,
                data + RESERVED_OFFSET,
                sizeof(header.reserved));

    return header;
}

// Write header into page memory
void SlottedPage::setHeader(const PageHeader& header) {

    char* data = page_.data();

    std::memcpy(data + PAGE_ID_OFFSET,
                &header.page_id,
                sizeof(header.page_id));

    std::memcpy(data + SLOT_COUNT_OFFSET,
                &header.slot_count,
                sizeof(header.slot_count));

    std::memcpy(data + FREE_START_OFFSET,
                &header.free_space_start,
                sizeof(header.free_space_start));

    std::memcpy(data + FREE_END_OFFSET,
                &header.free_space_end,
                sizeof(header.free_space_end));

    std::memcpy(data + FLAGS_OFFSET,
                &header.flags,
                sizeof(header.flags));

    std::memcpy(data + RESERVED_OFFSET,
                &header.reserved,
                sizeof(header.reserved));
}

constexpr std::size_t SLOT_SIZE = 4;
constexpr std::size_t SLOT_DIRECTORY_OFFSET = 16;

Slot SlottedPage::getSlot(uint16_t slot_id) const {

    const char* data = page_.data();

    std::size_t offset =
        SLOT_DIRECTORY_OFFSET + slot_id * SLOT_SIZE;

    Slot slot{};

    std::memcpy(
        &slot.offset,
        data + offset,
        sizeof(slot.offset)
    );

    std::memcpy(
        &slot.length,
        data + offset + sizeof(slot.offset),
        sizeof(slot.length)
    );

    return slot;
}

void SlottedPage::setSlot(
    uint16_t slot_id,
    const Slot& slot
) {

    char* data = page_.data();

    std::size_t offset =
        SLOT_DIRECTORY_OFFSET + slot_id * SLOT_SIZE;

    std::memcpy(
        data + offset,
        &slot.offset,
        sizeof(slot.offset)
    );

    std::memcpy(
        data + offset + sizeof(slot.offset),
        &slot.length,
        sizeof(slot.length)
    );
}


std::optional<uint16_t> SlottedPage::insert(const std::vector<char>& record) {
    if (record.empty()) {
        return std::nullopt;
    }

    if (record.size() > UINT16_MAX) {
        return std::nullopt;
    }

    PageHeader header = getHeader();

    // Reuse a deleted slot if one exists.
    std::optional<uint16_t> reusable_slot;

    for (uint16_t i = 0; i < header.slot_count; i++) {
        Slot slot = getSlot(i);

        if (slot.length == 0) {
            reusable_slot = i;
            break;
        }
    }

    bool needs_new_slot = !reusable_slot.has_value();

    // Avoid slot-count overflow.
    if (needs_new_slot && header.slot_count == UINT16_MAX) {
        return std::nullopt;
    }

    // Calculate total available space, including fragmented space.
    std::size_t live_bytes = 0;

    for (uint16_t i = 0; i < header.slot_count; i++) {
        Slot slot = getSlot(i);

        if (slot.length != 0) {
            live_bytes += slot.length;
        }
    }

    std::size_t total_available =
        PAGE_SIZE - header.free_space_start - live_bytes;

    std::size_t required =
        record.size() + (needs_new_slot ? SLOT_SIZE : 0);

    if (required > total_available) {
        return std::nullopt;
    }

    // Compact if contiguous free space is insufficient.
    if (required > freeSpace()) {
        compact();
        header = getHeader();
    }

    // Choose an existing deleted slot or allocate a new one.
    uint16_t slot_id = reusable_slot.has_value()
        ? reusable_slot.value()
        : header.slot_count;

    // Allocate record space from the end of the page.
    uint16_t record_offset =
        header.free_space_end - record.size();

    std::memcpy(
        page_.data() + record_offset,
        record.data(),
        record.size()
    );

    Slot slot{
        record_offset,
        static_cast<uint16_t>(record.size())
    };

    setSlot(slot_id, slot);

    if (needs_new_slot) {
        header.slot_count++;
        header.free_space_start += SLOT_SIZE;
    }

    header.free_space_end = record_offset;

    setHeader(header);

    return slot_id;
}


std::optional<std::vector<char>> SlottedPage::get(
    uint16_t slot_id
) const {

    PageHeader header = getHeader();

    // Validate slot ID.
    if (slot_id >= header.slot_count) {
        return std::nullopt;
    }

    Slot slot = getSlot(slot_id);

    // A zero-length slot represents a deleted record.
    if (slot.length == 0) {
        return std::nullopt;
    }

    // Validate record boundaries.
    std::size_t end =
        static_cast<std::size_t>(slot.offset) + slot.length;

    if (slot.offset < header.free_space_end ||
        end > PAGE_SIZE) {
        return std::nullopt;
    }

    // Copy the record from page memory into a vector.
    const char* source = page_.data() + slot.offset;

    return std::vector<char>(
        source,
        source + slot.length
    );
}


uint16_t SlottedPage::slotCount() const {
    return getHeader().slot_count;
}

std::size_t SlottedPage::freeSpace() const {
    PageHeader header = getHeader();

    return header.free_space_end -
           header.free_space_start;
}


bool SlottedPage::remove(uint16_t slot_id) {

    PageHeader header = getHeader();

    // Does this slot exist?
    if (slot_id >= header.slot_count) {
        return false;
    }

    Slot slot = getSlot(slot_id);

    // Already deleted?
    if (slot.length == 0) {
        return false;
    }

    // Mark the slot as deleted.
    slot.offset = 0;
    slot.length = 0;

    setSlot(slot_id, slot);

    return true;
}


void SlottedPage::compact() {

    PageHeader header = getHeader();

    // Temporarily preserve all live records.
    std::vector<std::vector<char>> records(
        header.slot_count
    );

    for (uint16_t i = 0; i < header.slot_count; i++) {

        Slot slot = getSlot(i);

        if (slot.length == 0) {
            continue;
        }

        const char* start =
            page_.data() + slot.offset;

        records[i] = std::vector<char>(
            start,
            start + slot.length
        );
    }

    // Repack records from the end of the page.
    uint16_t new_free_end = PAGE_SIZE;

    for (uint16_t i = 0; i < header.slot_count; i++) {

        if (records[i].empty()) {
            continue;
        }

        uint16_t length =
            static_cast<uint16_t>(records[i].size());

        new_free_end -= length;

        std::memcpy(
            page_.data() + new_free_end,
            records[i].data(),
            length
        );

        // Update offset, preserve slot ID.
        Slot slot{
            new_free_end,
            length
        };

        setSlot(i, slot);
    }

    header.free_space_end = new_free_end;

    setHeader(header);
}

}

