#include "jsonl_storage.hpp"
#include <fstream>
#include <iterator>
#include <utility>

namespace partytracker {
JsonlStorage::JsonlStorage(std::string filePath) : filePath_(std::move(filePath)) {}

bool JsonlStorage::saveSnapshot(const std::string& jsonLines) const {
    if (filePath_.empty()) return false;
    std::ofstream file(filePath_, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!file.is_open()) return false;
    file.write(jsonLines.data(), static_cast<std::streamsize>(jsonLines.size()));
    file.flush();
    return file.good();
}

bool JsonlStorage::loadSnapshot(std::string& jsonLines) const {
    if (filePath_.empty()) return false;
    std::ifstream file(filePath_, std::ios::in | std::ios::binary);
    if (!file.is_open()) return false;
    jsonLines.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return file.good() || file.eof();
}

const std::string& JsonlStorage::path() const noexcept { return filePath_; }
} // namespace partytracker
