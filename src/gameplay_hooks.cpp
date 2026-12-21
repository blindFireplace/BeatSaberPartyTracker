#include "gameplay_hooks.hpp"
#include "main.hpp"

#include "tracker.hpp"
#include "jsonl_storage.hpp"

#include "beatsaber-hook/shared/config/config-utils.hpp"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/typedefs-string.hpp"

#include "GlobalNamespace/BeatmapKey.hpp"
#include "GlobalNamespace/BeatmapLevel.hpp"
#include "GlobalNamespace/BeatmapCharacteristicSO.hpp"
#include "GlobalNamespace/GameplayCoreInstaller.hpp"
#include "GlobalNamespace/GameplayCoreSceneSetupData.hpp"
#include "GlobalNamespace/GameSongController.hpp"
#include "GlobalNamespace/LevelCompletionResults.hpp"
#include "GlobalNamespace/RankModel.hpp"
#include "GlobalNamespace/ScoreModel.hpp"
#include "GlobalNamespace/StandardLevelScenesTransitionSetupDataSO.hpp"

#include <chrono>
#include <cmath>
#include <ctime>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>

// NOTE: This file is a targeted compile fix for the current 0.4.0 source.
// The remaining gameplay hook signatures still require validation on Quest.

namespace partytracker_runtime {
namespace {
constexpr char kDefaultPlayerId[] = "player-1";
constexpr char kDefaultPlayerName[] = "Player 1";

partytracker::Tracker gTracker;
std::unique_ptr<partytracker::JsonlStorage> gStorage;
std::string gActiveAttemptId;

struct PendingSong {
    bool valid{false};
    std::string songKey;
    std::string songName;
    std::int64_t maxPossibleScore{0};
};
PendingSong gPendingSong;

std::string UtcNow() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t value = std::chrono::system_clock::to_time_t(now);
    std::tm utc{};
    gmtime_r(&value, &utc);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buffer;
}

std::string NewAttemptId() {
    static std::uint64_t sequence = 0;
    const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    std::ostringstream out;
    out << ticks << "-" << ++sequence;
    return out.str();
}

std::string ToUtf8(const StringW& value) {
    if (!value) return {};
    return static_cast<std::string>(value);
}

const char* RankName(std::int32_t rank) {
    switch (rank) {
        case 0: return "E";
        case 1: return "D";
        case 2: return "C";
        case 3: return "B";
        case 4: return "A";
        case 5: return "S";
        case 6: return "SS";
        case 7: return "SSS";
        default: return "";
    }
}

partytracker::AttemptStatus ParseStatus(const char* value) {
    if (!value) return partytracker::AttemptStatus::Interrupted;
    const std::string status(value);
    if (status == "completed") return partytracker::AttemptStatus::Completed;
    if (status == "failed") return partytracker::AttemptStatus::Failed;
    if (status == "abandoned") return partytracker::AttemptStatus::Abandoned;
    return partytracker::AttemptStatus::Interrupted;
}

void SaveSnapshot() {
    if (!gStorage) return;
    if (!gStorage->saveSnapshot(gTracker.toJsonLines())) {
        getLogger().error("Could not write attempt data to {}", gStorage->path());
    }
}

void LoadSnapshot() {
    if (!gStorage) return;

    std::string contents;
    if (!gStorage->loadSnapshot(contents)) {
        getLogger().info("No previous attempts file found; starting with an empty history");
        return;
    }

    std::istringstream input(contents);
    std::string line;
    std::size_t loaded = 0;

    while (std::getline(input, line)) {
        if (line.empty()) continue;

        rapidjson::Document document;
        document.Parse(line.c_str());
        if (document.HasParseError() || !document.IsObject()) {
            getLogger().warn("Skipping malformed attempt record in local history");
            continue;
        }

        auto readString = [&document](const char* key) -> std::string {
            auto it = document.FindMember(key);
            if (it == document.MemberEnd() || !it->value.IsString()) return {};
            return it->value.GetString();
        };
        auto readOptionalString = [&document](const char* key) -> std::optional<std::string> {
            auto it = document.FindMember(key);
            if (it == document.MemberEnd() || it->value.IsNull() || !it->value.IsString()) return std::nullopt;
            return std::string(it->value.GetString());
        };

        partytracker::Attempt attempt;
        attempt.attemptId = readString("attemptId");
        attempt.playerId = readString("playerId");
        attempt.playerName = readString("playerName");
        attempt.songKey = readString("songKey");
        attempt.songName = readString("songName");
        attempt.startedAtUtc = readString("startedAtUtc");

        if (attempt.attemptId.empty() || attempt.songKey.empty()) continue;
        if (attempt.playerId.empty()) attempt.playerId = kDefaultPlayerId;
        if (attempt.playerName.empty()) attempt.playerName = kDefaultPlayerName;

        if (!gTracker.selectPlayer(attempt.playerId)) {
            gTracker.addPlayer(attempt.playerId, attempt.playerName);
            gTracker.selectPlayer(attempt.playerId);
        }

        if (!gTracker.beginAttempt(attempt)) continue;

        const auto endedAt = readOptionalString("endedAtUtc");
        if (endedAt) {
            const auto status = ParseStatus(readString("status").c_str());
            std::optional<std::int64_t> score;
            std::optional<double> accuracy;
            std::optional<std::int32_t> maxCombo;
            std::optional<std::string> rank;
            std::optional<bool> fullCombo;

            auto scoreIt = document.FindMember("score");
            if (scoreIt != document.MemberEnd() && scoreIt->value.IsInt64()) score = scoreIt->value.GetInt64();
            auto accuracyIt = document.FindMember("accuracy");
            if (accuracyIt != document.MemberEnd() && accuracyIt->value.IsNumber()) accuracy = accuracyIt->value.GetDouble();
            auto comboIt = document.FindMember("maxCombo");
            if (comboIt != document.MemberEnd() && comboIt->value.IsInt()) maxCombo = comboIt->value.GetInt();
            rank = readOptionalString("rank");
            auto fcIt = document.FindMember("fullCombo");
            if (fcIt != document.MemberEnd() && fcIt->value.IsBool()) fullCombo = fcIt->value.GetBool();

            gTracker.finishAttempt(attempt.attemptId, status, endedAt, score, accuracy, maxCombo, rank, fullCombo);
        }
        ++loaded;
    }

    gTracker.selectPlayer(kDefaultPlayerId);
    const auto recovered = gTracker.recoverOpenAttempts(UtcNow());
    if (recovered > 0) {
        getLogger().warn("Recovered {} attempt(s) left open by an earlier game exit", recovered);
    }
    getLogger().info("Loaded {} previous attempt(s)", loaded);
}

void CapturePendingSong(GlobalNamespace::GameplayCoreInstaller* installer) {
    if (!installer || !installer->_sceneSetupData) {
        gPendingSong.valid = false;
        gPendingSong.maxPossibleScore = 0;
        return;
    }

    auto* setup = installer->_sceneSetupData;
    gPendingSong.maxPossibleScore = 0;

    // Accuracy is the multiplied score divided by the beatmap's maximum
    // multiplied score. Calculate the denominator from the transformed map
    // used by the active gameplay session.
    if (setup->transformedBeatmapData) {
        const auto maxScore =
            GlobalNamespace::ScoreModel::ComputeMaxMultipliedScoreForBeatmap(
                setup->transformedBeatmapData
            );
        if (maxScore > 0) {
            gPendingSong.maxPossibleScore = static_cast<std::int64_t>(maxScore);
        }
    }

    const auto key = setup->beatmapKey;
    auto* level = setup->beatmapLevel;
    if (!key.levelId || !key.beatmapCharacteristic || !level) {
        gPendingSong.valid = false;
        getLogger().warn("Gameplay setup did not provide a complete beatmap key");
        return;
    }

    const std::string levelId = ToUtf8(key.levelId);
    auto characteristic = key.beatmapCharacteristic;
    const std::string characteristicName = ToUtf8(characteristic->get_serializedName());
    const std::string songName = ToUtf8(level->songName);
    const auto difficulty = static_cast<std::int32_t>(key.difficulty.value__);

    if (levelId.empty() || characteristicName.empty()) {
        gPendingSong.valid = false;
        getLogger().warn("Could not convert beatmap identity to UTF-8");
        return;
    }

    gPendingSong.songKey = levelId + "|" + characteristicName + "|" + std::to_string(difficulty);
    gPendingSong.songName = songName.empty() ? levelId : songName;
    gPendingSong.valid = true;

    if (gPendingSong.maxPossibleScore <= 0) {
        getLogger().warn("Maximum multiplied score unavailable; accuracy will not be recorded for {}",
                         gPendingSong.songKey);
    }
}

void BeginActiveAttempt() {
    if (!gPendingSong.valid) {
        getLogger().warn("Song start observed without pending beatmap metadata; attempt not recorded");
        return;
    }

    // A second StartSong for the same scene must not create a duplicate attempt.
    if (!gActiveAttemptId.empty()) return;

    auto selected = gTracker.selectedPlayerId();
    if (!selected) {
        if (!gTracker.addPlayer(kDefaultPlayerId, kDefaultPlayerName)) {
            getLogger().error("Could not create the default local player");
            return;
        }
        selected = gTracker.selectedPlayerId();
    }

    std::string playerName = kDefaultPlayerName;
    for (const auto& player : gTracker.players()) {
        if (player.first == *selected) {
            playerName = player.second;
            break;
        }
    }

    partytracker::Attempt attempt;
    attempt.attemptId = NewAttemptId();
    attempt.playerId = *selected;
    attempt.playerName = playerName;
    attempt.songKey = gPendingSong.songKey;
    attempt.songName = gPendingSong.songName;
    attempt.startedAtUtc = UtcNow();

    if (!gTracker.beginAttempt(attempt)) {
        getLogger().error("Could not begin local attempt for {}", attempt.songKey);
        return;
    }

    gActiveAttemptId = attempt.attemptId;
    SaveSnapshot(); // Persist the open record immediately for crash recovery.
    getLogger().info("Attempt started: {} ({})", attempt.songName, playerName);
}

void FinishActiveAttempt(GlobalNamespace::LevelCompletionResults* results) {
    if (!results || gActiveAttemptId.empty()) return;

    partytracker::AttemptStatus status = partytracker::AttemptStatus::Abandoned;
    switch (static_cast<std::int32_t>(results->levelEndStateType.value__)) {
        case 1: status = partytracker::AttemptStatus::Completed; break;
        case 2: status = partytracker::AttemptStatus::Failed; break;
        default: status = partytracker::AttemptStatus::Abandoned; break;
    }

    const std::int32_t rankValue = static_cast<std::int32_t>(results->rank.value__);
    const char* rankText = RankName(rankValue);
    std::optional<std::string> rank;
    if (*rankText) rank = rankText;

    const auto score = static_cast<std::int64_t>(results->multipliedScore);
    const auto maxCombo = static_cast<std::int32_t>(results->maxCombo);
    const auto fullCombo = results->fullCombo;

    std::optional<double> accuracy;
    if (gPendingSong.maxPossibleScore > 0) {
        const double calculated =
            (static_cast<double>(results->multipliedScore) /
             static_cast<double>(gPendingSong.maxPossibleScore)) * 100.0;
        if (std::isfinite(calculated) && calculated >= 0.0) {
            accuracy = calculated;
        }
    }

    const bool updated = gTracker.finishAttempt(
        gActiveAttemptId,
        status,
        UtcNow(),
        score,
        accuracy,
        maxCombo,
        rank,
        fullCombo
    );

    if (updated) {
        SaveSnapshot();
        if (accuracy) {
            getLogger().info("Attempt finished: status={} score={} rank={} accuracy={:.2f}%",
                             partytracker::toString(status),
                             score,
                             rankText,
                             *accuracy);
        } else {
            getLogger().info("Attempt finished: status={} score={} rank={} accuracy=unavailable",
                             partytracker::toString(status),
                             score,
                             rankText);
        }
    } else {
        getLogger().warn("Could not finalize active attempt {}", gActiveAttemptId);
    }

    gActiveAttemptId.clear();
    gPendingSong.valid = false;
    gPendingSong.maxPossibleScore = 0;
}
} // namespace

void InitializeTracker() {
    gTracker.addPlayer(kDefaultPlayerId, kDefaultPlayerName);

    const std::string dataDirectory = getDataDir(std::string_view("beatsaber-party-tracker"));
    std::error_code ec;
    std::filesystem::create_directories(dataDirectory, ec);
    if (ec) {
        getLogger().error("Could not create mod data directory: {}", ec.message());
        return;
    }

    gStorage = std::make_unique<partytracker::JsonlStorage>(
        (std::filesystem::path(dataDirectory) / "attempts.jsonl").string()
    );

    LoadSnapshot();
    SaveSnapshot();
}

MAKE_HOOK_MATCH(
    GameplayCoreInstaller_InstallBindings,
    &GlobalNamespace::GameplayCoreInstaller::InstallBindings,
    void,
    GlobalNamespace::GameplayCoreInstaller* self
) {
    GameplayCoreInstaller_InstallBindings(self);
    CapturePendingSong(self);
}

MAKE_HOOK_MATCH(
    GameSongController_StartSong,
    &GlobalNamespace::GameSongController::StartSong,
    void,
    GlobalNamespace::GameSongController* self,
    float songTimeOffset
) {
    GameSongController_StartSong(self, songTimeOffset);
    BeginActiveAttempt();
}

MAKE_HOOK_MATCH(
    StandardLevelScenesTransitionSetupDataSO_Finish,
    static_cast<void (GlobalNamespace::StandardLevelScenesTransitionSetupDataSO::*)(
        GlobalNamespace::LevelCompletionResults*
    )>(&GlobalNamespace::StandardLevelScenesTransitionSetupDataSO::Finish),
    void,
    GlobalNamespace::StandardLevelScenesTransitionSetupDataSO* self,
    GlobalNamespace::LevelCompletionResults* results
) {
    FinishActiveAttempt(results);
    StandardLevelScenesTransitionSetupDataSO_Finish(self, results);
}

void InstallGameplayHooks() {
    INSTALL_HOOK(getLogger(), GameplayCoreInstaller_InstallBindings);
    INSTALL_HOOK(getLogger(), GameSongController_StartSong);
    INSTALL_HOOK(getLogger(), StandardLevelScenesTransitionSetupDataSO_Finish);
    getLogger().info("Gameplay hooks installed");
}

const partytracker::Tracker& GetTracker() noexcept {
    return gTracker;
}

} // namespace partytracker_runtime
