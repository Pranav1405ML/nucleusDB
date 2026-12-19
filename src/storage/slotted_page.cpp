
#include "slotted_page.h"

#include <cstring>
#include <stdexcept>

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


std::optional<uint16_t> SlottedPage::insert(
    const std::vector<char>& record
) {
    // Empty records are not supported in v1.
    if (record.empty()) {
        return std::nullopt;
    }

    // Slot length is stored in uint16_t.
    if (record.size() > UINT16_MAX) {
        return std::nullopt;
    }

    PageHeader header = getHeader();

    // Check whether a new slot and the record can fit.
    std::size_t required =
        SLOT_SIZE + record.size();

    std::size_t available =
        header.free_space_end - header.free_space_start;

    if (required > available) {
        return std::nullopt;
    }

    // Find the next slot ID.
    uint16_t slot_id = header.slot_count;

    // Reserve space for the record at the end of the page.
    uint16_t record_offset =
        header.free_space_end - record.size();

    // Copy record bytes into page memory.
    std::memcpy(
        page_.data() + record_offset,
        record.data(),
        record.size()
    );

    // Store the record's location in the slot directory.
    Slot slot{
        record_offset,
        static_cast<uint16_t>(record.size())
    };

    setSlot(slot_id, slot);

    // Update page metadata.
    header.slot_count++;
    header.free_space_start += SLOT_SIZE;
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

}

