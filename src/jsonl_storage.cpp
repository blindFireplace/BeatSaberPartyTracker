#include "jsonl_storage.hpp"
#include <fstream>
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
const std::string& JsonlStorage::path() const noexcept { return filePath_; }
} // namespace partytracker
