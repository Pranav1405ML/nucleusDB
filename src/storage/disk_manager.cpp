
#include "disk_manager.h"

#include <filesystem>
#include <limits>

namespace nucleus {

DiskManager::DiskManager(const std::string& file_path)
    : file_path_(file_path) {
}

DiskManager::~DiskManager() {
    close();
}

bool DiskManager::open() {
    if (file_.is_open()) {
        return true;
    }

    // Create parent directories if necessary.
    std::filesystem::path path(file_path_);

    if (!path.parent_path().empty()) {
        std::error_code ec;
        std::filesystem::create_directories(
            path.parent_path(), ec
        );

        if (ec) {
            return false;
        }
    }

    // Try opening an existing database file.
    file_.open(
        file_path_,
        std::ios::in | std::ios::out | std::ios::binary
    );

    // If it doesn't exist, create it.
    if (!file_.is_open()) {
        file_.clear();

        std::ofstream create_file(
            file_path_,
            std::ios::binary
        );

        if (!create_file.is_open()) {
            return false;
        }

        create_file.close();

        file_.open(
            file_path_,
            std::ios::in | std::ios::out | std::ios::binary
        );
    }

    return file_.is_open();
}

void DiskManager::close() {
    if (file_.is_open()) {
        file_.close();
    }
}

bool DiskManager::isOpen() const {
    return file_.is_open();
}

bool DiskManager::readPage(
    uint32_t page_id,
    Page& page
) {
    if (!file_.is_open()) {
        return false;
    }

    const uint64_t offset =
        static_cast<uint64_t>(page_id) * PAGE_SIZE;

    // Find the end of the file.
    file_.clear();
    file_.seekg(0, std::ios::end);

    std::streampos file_size = file_.tellg();

    if (file_size < 0) {
        return false;
    }

    // Ensure the requested page exists completely.
    if (offset + PAGE_SIZE >
        static_cast<uint64_t>(file_size)) {
        return false;
    }

    // Move to the requested page.
    file_.clear();
    file_.seekg(
        static_cast<std::streamoff>(offset),
        std::ios::beg
    );

    if (!file_) {
        return false;
    }

    // Read exactly one page.
    file_.read(
        page.data(),
        static_cast<std::streamsize>(PAGE_SIZE)
    );

    return file_.gcount() ==
           static_cast<std::streamsize>(PAGE_SIZE);
}

bool DiskManager::writePage(
    uint32_t page_id,
    const Page& page
) {
    if (!file_.is_open()) {
        return false;
    }

    const uint64_t offset =
        static_cast<uint64_t>(page_id) * PAGE_SIZE;

    file_.clear();

    file_.seekp(
        static_cast<std::streamoff>(offset),
        std::ios::beg
    );

    if (!file_) {
        return false;
    }

    file_.write(
        page.data(),
        static_cast<std::streamsize>(PAGE_SIZE)
    );

    if (!file_) {
        return false;
    }

    file_.flush();

    return static_cast<bool>(file_);
}

std::optional<uint32_t> DiskManager::allocatePage() {
    if (!file_.is_open()) {
        return std::nullopt;
    }

    file_.clear();
    file_.seekg(0, std::ios::end);

    std::streampos file_size = file_.tellg();

    if (file_size < 0) {
        return std::nullopt;
    }

    uint64_t size =
        static_cast<uint64_t>(file_size);

    // Database files must contain complete pages.
    if (size % PAGE_SIZE != 0) {
        return std::nullopt;
    }

    uint64_t next_page_id = size / PAGE_SIZE;

    if (next_page_id >
        std::numeric_limits<uint32_t>::max()) {
        return std::nullopt;
    }

    uint32_t page_id =
        static_cast<uint32_t>(next_page_id);

    // Create a zero-initialized page.
    Page new_page;
    new_page.reset();

    if (!writePage(page_id, new_page)) {
        return std::nullopt;
    }

    return page_id;
}

}
