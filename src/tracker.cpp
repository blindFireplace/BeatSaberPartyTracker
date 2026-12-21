#include "tracker.hpp"
#include <iomanip>
#include <sstream>
#include <utility>

namespace partytracker {
namespace {
std::string escapeJson(const std::string& value) {
    std::ostringstream out;
    for (unsigned char c : value) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) out << "\\u" << std::hex << std::setw(4)
                                  << std::setfill('0') << static_cast<int>(c) << std::dec;
                else out << static_cast<char>(c);
        }
    }
    return out.str();
}
template <typename T>
void writeOptional(std::ostringstream& out, const std::optional<T>& value) {
    if (!value) out << "null"; else out << *value;
}
void writeOptionalString(std::ostringstream& out, const std::optional<std::string>& value) {
    if (!value) out << "null"; else out << '"' << escapeJson(*value) << '"';
}
} // namespace

const char* toString(AttemptStatus status) noexcept {
    switch (status) {
        case AttemptStatus::Completed: return "completed";
        case AttemptStatus::Failed: return "failed";
        case AttemptStatus::Abandoned: return "abandoned";
        case AttemptStatus::Interrupted: return "interrupted";
    }
    return "interrupted";
}

bool Tracker::addPlayer(const std::string& id, const std::string& displayName) {
    if (id.empty() || displayName.empty()) return false;
    for (const auto& player : players_) if (player.first == id) return false;
    players_.emplace_back(id, displayName);
    if (!selectedPlayerId_) selectedPlayerId_ = id;
    return true;
}
bool Tracker::selectPlayer(const std::string& id) {
    for (const auto& player : players_) {
        if (player.first == id) { selectedPlayerId_ = id; return true; }
    }
    return false;
}
std::optional<std::string> Tracker::selectedPlayerId() const { return selectedPlayerId_; }
std::vector<std::pair<std::string, std::string>> Tracker::players() const { return players_; }

bool Tracker::beginAttempt(Attempt attempt) {
    if (!selectedPlayerId_ || attempt.attemptId.empty() || attempt.songKey.empty()) return false;
    if (attempt.playerId.empty()) attempt.playerId = *selectedPlayerId_;
    if (attempt.playerId != *selectedPlayerId_) return false;
    for (const auto& existing : attempts_) if (existing.attemptId == attempt.attemptId) return false;
    attempt.status = AttemptStatus::Interrupted;
    attempt.endedAtUtc.reset();
    attempt.score.reset(); attempt.accuracy.reset(); attempt.maxCombo.reset();
    attempt.rank.reset(); attempt.fullCombo.reset();
    attempts_.push_back(std::move(attempt));
    return true;
}

bool Tracker::finishAttempt(const std::string& attemptId, AttemptStatus status,
                            std::optional<std::string> endedAtUtc,
                            std::optional<std::int64_t> score,
                            std::optional<double> accuracy,
                            std::optional<std::int32_t> maxCombo,
                            std::optional<std::string> rank,
                            std::optional<bool> fullCombo) {
    for (auto& attempt : attempts_) {
        if (attempt.attemptId != attemptId) continue;
        if (attempt.endedAtUtc) return false;
        attempt.status = status;
        attempt.endedAtUtc = std::move(endedAtUtc);
        attempt.score = score; attempt.accuracy = accuracy; attempt.maxCombo = maxCombo;
        attempt.rank = std::move(rank); attempt.fullCombo = fullCombo;
        return true;
    }
    return false;
}

std::size_t Tracker::recoverOpenAttempts(const std::string& recoveredAtUtc) {
    std::size_t recovered = 0;
    for (auto& attempt : attempts_) {
        if (!attempt.endedAtUtc) {
            attempt.status = AttemptStatus::Interrupted;
            attempt.endedAtUtc = recoveredAtUtc;
            ++recovered;
        }
    }
    return recovered;
}
const std::vector<Attempt>& Tracker::attempts() const noexcept { return attempts_; }

std::size_t Tracker::countAttempts(const std::string& playerId, const std::string& songKey) const {
    std::size_t count = 0;
    for (const auto& attempt : attempts_)
        if (attempt.playerId == playerId && attempt.songKey == songKey) ++count;
    return count;
}
SongStats Tracker::songStats(const std::string& playerId, const std::string& songKey) const {
    SongStats stats;
    for (const auto& a : attempts_) {
        if (a.playerId != playerId || a.songKey != songKey) continue;
        ++stats.attempts;
        switch (a.status) {
            case AttemptStatus::Completed: ++stats.completed; break;
            case AttemptStatus::Failed: ++stats.failed; break;
            case AttemptStatus::Abandoned: ++stats.abandoned; break;
            case AttemptStatus::Interrupted: ++stats.interrupted; break;
        }
    }
    return stats;
}
std::string Tracker::toJsonLines() const {
    std::ostringstream out;
    for (const auto& a : attempts_) {
        out << "{\"attemptId\":\"" << escapeJson(a.attemptId)
            << "\",\"playerId\":\"" << escapeJson(a.playerId)
            << "\",\"playerName\":\"" << escapeJson(a.playerName)
            << "\",\"songKey\":\"" << escapeJson(a.songKey)
            << "\",\"songName\":\"" << escapeJson(a.songName)
            << "\",\"startedAtUtc\":\"" << escapeJson(a.startedAtUtc)
            << "\",\"endedAtUtc\":";
        writeOptionalString(out, a.endedAtUtc);
        out << ",\"status\":\"" << toString(a.status) << "\",\"score\":";
        writeOptional(out, a.score);
        out << ",\"accuracy\":";
        if (a.accuracy) out << std::setprecision(12) << *a.accuracy; else out << "null";
        out << ",\"maxCombo\":"; writeOptional(out, a.maxCombo);
        out << ",\"rank\":"; writeOptionalString(out, a.rank);
        out << ",\"fullCombo\":";
        if (a.fullCombo) out << (*a.fullCombo ? "true" : "false"); else out << "null";
        out << "}\n";
    }
    return out.str();
}
} // namespace partytracker
