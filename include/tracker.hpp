#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace partytracker {

enum class AttemptStatus {
    Completed,
    Failed,
    Abandoned,
    Interrupted
};

struct Attempt {
    std::string attemptId;
    std::string playerId;
    std::string playerName;
    std::string songKey;
    std::string songName;
    std::string startedAtUtc;
    std::optional<std::string> endedAtUtc;
    AttemptStatus status{AttemptStatus::Interrupted};
    std::optional<std::int64_t> score;
    std::optional<double> accuracy;
    std::optional<std::int32_t> maxCombo;
    std::optional<std::string> rank;
    std::optional<bool> fullCombo;
};

class Tracker {
public:
    bool addPlayer(const std::string& id, const std::string& displayName);
    bool selectPlayer(const std::string& id);
    std::optional<std::string> selectedPlayerId() const;
    std::vector<std::pair<std::string, std::string>> players() const;

    bool beginAttempt(Attempt attempt);
    bool finishAttempt(const std::string& attemptId, AttemptStatus status,
                       std::optional<std::string> endedAtUtc = std::nullopt,
                       std::optional<std::int64_t> score = std::nullopt,
                       std::optional<double> accuracy = std::nullopt,
                       std::optional<std::int32_t> maxCombo = std::nullopt,
                       std::optional<std::string> rank = std::nullopt,
                       std::optional<bool> fullCombo = std::nullopt);

    const std::vector<Attempt>& attempts() const noexcept;
    std::size_t countAttempts(const std::string& playerId,
                              const std::string& songKey) const;
    std::string toJsonLines() const;

private:
    std::vector<std::pair<std::string, std::string>> players_;
    std::optional<std::string> selectedPlayerId_;
    std::vector<Attempt> attempts_;
};

const char* toString(AttemptStatus status) noexcept;

} // namespace partytracker
