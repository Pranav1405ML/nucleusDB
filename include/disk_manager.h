
#pragma once

#include "page.h"

#include <cstdint>
#include <fstream>
#include <optional>
#include <string>

namespace nucleus {

class DiskManager {
private:
    std::string file_path_;
    std::fstream file_;

public:
    explicit DiskManager(const std::string& file_path);

    ~DiskManager();

    bool open();
    void close();

    bool isOpen() const;

    bool readPage(uint32_t page_id, Page& page);
    bool writePage(uint32_t page_id, const Page& page);

    std::optional<uint32_t> allocatePage();
};

}
