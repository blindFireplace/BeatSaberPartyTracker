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

HMUI::CurvedTextMeshPro* gTableText = nullptr;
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
    if (gFilterIndex == 0) return "Игрок: все";
    const auto index = gFilterIndex - 1;
    if (index >= gPlayers.size()) return "Игрок: все";
    return "Игрок: " + gPlayers[index].second;
}

std::string BuildTableText() {
    auto rows = BuildRows();
    std::ostringstream out;
    out << "ПЕСНЯ | СЛОЖН. | ИГРОК | КОМБО | ОЧКИ | ОЦЕНКА | ТОЧНОСТЬ | ПОПЫТКИ\n";
    out << "--------------------------------------------------------------------------\n";

    std::size_t visible = 0;
    for (const auto& row : rows) {
        if (gFilterIndex > 0 &&
            row.playerId != gPlayers[gFilterIndex - 1].first) continue;

        std::string songLabel = row.songName;
        if (!row.characteristic.empty() &&
            row.characteristic != "Standard" &&
            row.characteristic != "Solo") {
            songLabel += " [" + row.characteristic + "]";
        }

        const std::string combo = !row.hasRecord ? "—" :
            (row.fullCombo ? "FC" : std::to_string(row.combo));
        const std::string score = row.hasRecord && row.score >= 0
            ? std::to_string(row.score) : "—";
        const std::string rank = row.hasRecord && !row.rank.empty()
            ? row.rank : "—";
        std::string accuracy = "—";
        if (row.hasRecord && row.accuracy) {
            std::ostringstream value;
            value << std::fixed << std::setprecision(2) << *row.accuracy;
            accuracy = value.str();
        }

        out << songLabel << " | " << DifficultyName(row.difficulty)
            << " | " << row.playerName
            << " | " << combo
            << " | " << score
            << " | " << rank
            << " | " << accuracy
            << " | " << row.wins << "/" << row.fails << "\n";
        ++visible;
    }

    if (visible == 0) out << "Пока нет записанных попыток.\n";
    out << "\nПопытки: успешные/неудачные. Выходы и прерывания не учитываются.";
    return out.str();
}

void RefreshTable() {
    if (gTableText) gTableText->set_text(il2cpp_utils::newcsstr(BuildTableText()));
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

    gTableText = BSML::Lite::CreateText(
        container->get_transform(),
        il2cpp_utils::newcsstr(BuildTableText()),
        TMPro::FontStyles::Normal,
        2.6f,
        UnityEngine::Vector2{0.0f, -12.0f},
        UnityEngine::Vector2{110.0f, 0.0f}
    );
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
