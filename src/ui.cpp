#include "ui.hpp"

#include "gameplay_hooks.hpp"
#include "tracker.hpp"
#include "main.hpp"

#include "bsml/shared/BSML.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "TMPro/FontStyles.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace partytracker_ui {
namespace {
struct DisplayRow {
    std::string songKey;
    std::string songName;
    std::string playerId;
    std::string playerName;
    int difficulty{0};
    std::string characteristic;
    std::size_t wins{0};
    std::size_t fails{0};
    bool hasRecord{false};
    std::int64_t score{0};
    std::int32_t combo{0};
    std::string rank;
    std::optional<double> accuracy;
    bool fullCombo{false};
};

constexpr std::size_t kSongMaxChars = 24;
constexpr float kFontSize = 2.6f;

// Separate TMP objects keep each column aligned while sharing the scroll container.
HMUI::CurvedTextMeshPro* gColumns[8]{};
UnityEngine::UI::Button* gPlayerButton = nullptr;
std::size_t gFilterIndex = 0;
std::vector<std::pair<std::string, std::string>> gPlayers;

std::string Lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

std::string DifficultyName(int value) {
    switch (value) {
        case 0: return "Easy";
        case 1: return "Normal";
        case 2: return "Hard";
        case 3: return "Expert";
        case 4: return "Expert+";
        default: return "Unknown";
    }
}

void ParseSongKey(const std::string& key, std::string& characteristic, int& difficulty) {
    const auto last = key.rfind('|');
    if (last == std::string::npos) {
        characteristic.clear();
        difficulty = -1;
        return;
    }
    const auto previous = key.rfind('|', last - 1);
    characteristic = previous == std::string::npos
        ? key.substr(0, last)
        : key.substr(previous + 1, last - previous - 1);
    try {
        difficulty = std::stoi(key.substr(last + 1));
    } catch (...) {
        difficulty = -1;
    }
}

std::string TruncateUtf8(const std::string& value, std::size_t maxChars) {
    std::size_t chars = 0;
    std::size_t bytes = 0;
    while (bytes < value.size() && chars < maxChars) {
        const unsigned char c = static_cast<unsigned char>(value[bytes]);
        std::size_t length = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 :
                             (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 1;
        if (bytes + length > value.size()) length = 1;
        bytes += length;
        ++chars;
    }
    if (bytes >= value.size()) return value;
    return value.substr(0, bytes) + "...";
}

std::string FormatScore(std::int64_t score) {
    std::string digits = std::to_string(score);
    const bool negative = !digits.empty() && digits.front() == '-';
    const std::size_t first = negative ? 1 : 0;
    for (std::size_t pos = digits.size(); pos > first + 3; pos -= 3) {
        digits.insert(pos - 3, " ");
    }
    return digits;
}

std::vector<DisplayRow> BuildRows() {
    const auto& tracker = partytracker_runtime::GetTracker();
    std::map<std::pair<std::string, std::string>, DisplayRow> grouped;

    for (const auto& attempt : tracker.attempts()) {
        auto key = std::make_pair(attempt.songKey, attempt.playerId);
        auto& row = grouped[key];
        row.songKey = attempt.songKey;
        row.songName = attempt.songName;
        row.playerId = attempt.playerId;
        row.playerName = attempt.playerName;
        ParseSongKey(attempt.songKey, row.characteristic, row.difficulty);

        if (attempt.status == partytracker::AttemptStatus::Failed) {
            ++row.fails;
        } else if (attempt.status == partytracker::AttemptStatus::Completed) {
            ++row.wins;
            const auto candidateScore = attempt.score.value_or(-1);
            const auto currentScore = row.hasRecord ? row.score : -1;
            if (!row.hasRecord || candidateScore > currentScore ||
                (candidateScore == currentScore &&
                 attempt.maxCombo.value_or(0) > row.combo)) {
                row.hasRecord = true;
                row.score = candidateScore;
                row.combo = attempt.maxCombo.value_or(0);
                row.rank = attempt.rank.value_or("");
                row.accuracy = attempt.accuracy;
                row.fullCombo = attempt.fullCombo.value_or(false);
            }
        }
        // Abandoned and interrupted attempts intentionally do not affect wins/fails.
    }

    std::vector<DisplayRow> rows;
    rows.reserve(grouped.size());
    for (auto& item : grouped) rows.push_back(std::move(item.second));

    std::sort(rows.begin(), rows.end(), [](const DisplayRow& a, const DisplayRow& b) {
        const auto songA = Lower(a.songName);
        const auto songB = Lower(b.songName);
        if (songA != songB) return songA < songB;
        if (a.difficulty != b.difficulty) return a.difficulty < b.difficulty;
        if (a.characteristic != b.characteristic) return a.characteristic < b.characteristic;
        if (a.hasRecord != b.hasRecord) return a.hasRecord;
        if (a.hasRecord && a.score != b.score) return a.score > b.score;
        if (!a.hasRecord && a.fails != b.fails) return a.fails > b.fails;
        return Lower(a.playerName) < Lower(b.playerName);
    });
    return rows;
}

std::string PlayerFilterLabel() {
    if (gFilterIndex == 0) return "Player: All";
    const auto index = gFilterIndex - 1;
    if (index >= gPlayers.size()) return "Player: All";
    return "Player: " + gPlayers[index].second;
}

std::vector<std::string> BuildColumnTexts() {
    std::vector<std::string> columns(8);
    const auto rows = BuildRows();
    std::size_t visible = 0;

    for (const auto& row : rows) {
        if (gFilterIndex > 0 &&
            row.playerId != gPlayers[gFilterIndex - 1].first) continue;

        std::string song = row.songName;
        if (!row.characteristic.empty() &&
            row.characteristic != "Standard" &&
            row.characteristic != "Solo") {
            song += " [" + row.characteristic + "]";
        }
        song = TruncateUtf8(song, kSongMaxChars);

        const std::string score = row.hasRecord && row.score >= 0
            ? FormatScore(row.score) : "—";
        const std::string rank = row.hasRecord && !row.rank.empty()
            ? row.rank : "—";
        std::string accuracy = "—";
        if (row.hasRecord && row.accuracy) {
            std::ostringstream value;
            value << std::fixed << std::setprecision(2) << *row.accuracy << "%";
            accuracy = value.str();
        }
        const std::string combo = !row.hasRecord ? "—" :
            (row.fullCombo ? "FC" : std::to_string(row.combo));

        const std::string values[] = {
            song, DifficultyName(row.difficulty), row.playerName, score,
            "<color=#FF7043>" + rank + "</color>",
            "<color=#FF8A50>" + accuracy + "</color>",
            combo, std::to_string(row.wins) + "/" + std::to_string(row.fails)
        };
        for (std::size_t i = 0; i < columns.size(); ++i) {
            if (visible > 0) columns[i] += "\n";
            columns[i] += values[i];
        }
        ++visible;
    }

    if (visible == 0) {
        columns[0] = "No attempts recorded";
        columns[7] = "0/0";
    }
    return columns;
}

void RefreshTable() {
    const auto columns = BuildColumnTexts();
    for (std::size_t i = 0; i < columns.size(); ++i) {
        if (gColumns[i]) gColumns[i]->set_text(il2cpp_utils::newcsstr(columns[i]));
    }
    if (gPlayerButton) BSML::Lite::SetButtonText(gPlayerButton,
        il2cpp_utils::newcsstr(PlayerFilterLabel()));
}

void CyclePlayerFilter() {
    if (gPlayers.empty()) {
        gFilterIndex = 0;
    } else {
        gFilterIndex = (gFilterIndex + 1) % (gPlayers.size() + 1);
    }
    RefreshTable();
}

void DidActivate(UnityEngine::GameObject* self, bool firstActivation) {
    if (!self || !firstActivation) return;

    gPlayers = partytracker_runtime::GetTracker().players();
    gFilterIndex = 0;

    auto* container = BSML::Lite::CreateScrollableSettingsContainer(self->get_transform());
    gPlayerButton = BSML::Lite::CreateUIButton(
        container->get_transform(),
        il2cpp_utils::newcsstr(PlayerFilterLabel()),
        "PracticeButton",
        UnityEngine::Vector2{0.0f, 36.0f},
        UnityEngine::Vector2{70.0f, 8.0f},
        CyclePlayerFilter
    );

    // Fixed column positions and identical line spacing keep values aligned.
    const float xPositions[8] = {-48.0f, -20.0f, -7.0f, 11.0f, 25.0f, 34.0f, 44.0f, 54.0f};
    const float widths[8] = {28.0f, 13.0f, 18.0f, 14.0f, 9.0f, 10.0f, 10.0f, 8.0f};
    const auto columns = BuildColumnTexts();
    for (std::size_t i = 0; i < 8; ++i) {
        gColumns[i] = BSML::Lite::CreateText(
            container->get_transform(),
            il2cpp_utils::newcsstr(columns[i]),
            TMPro::FontStyles::Normal,
            kFontSize,
            UnityEngine::Vector2{xPositions[i], -12.0f},
            UnityEngine::Vector2{110.0f - widths[i], 0.0f}
        );
    }
}
} // namespace

void RegisterGameplaySetupTab() {
    BSML::Register::RegisterGameplaySetupTab(
        "Party Tracker",
        DidActivate,
        BSML::MenuType::Solo
    );
}
} // namespace partytracker_ui
