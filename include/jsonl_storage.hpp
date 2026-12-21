#pragma once
#include <string>

namespace partytracker {
// Snapshot persistence adapter. The caller supplies a writable path inside
// the mod's persistent data folder.
class JsonlStorage {
public:
    explicit JsonlStorage(std::string filePath);
    bool saveSnapshot(const std::string& jsonLines) const;
    bool loadSnapshot(std::string& jsonLines) const;
    const std::string& path() const noexcept;
private:
    std::string filePath_;
};
} // namespace partytracker
