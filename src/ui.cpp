#include "ui.hpp"

#include "gameplay_hooks.hpp"
#include "tracker.hpp"
#include "main.hpp"

#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML/Components/ExternalComponents.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "TMPro/FontStyles.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/Resources.hpp"
#include "UnityEngine/UI/LayoutElement.hpp"
#include "UnityEngine/UI/HorizontalOrVerticalLayoutGroup.hpp"
#include "GlobalNamespace/BeatmapLevelsModel.hpp"
#include "GlobalNamespace/LevelSelectionFlowCoordinator.hpp"
#include "GlobalNamespace/LevelSelectionFlowCoordinator_State.hpp"
#include "GlobalNamespace/SoloFreePlayFlowCoordinator.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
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

constexpr std::size_t kSongMaxChars = 19;
constexpr float kFontSize = 2.6f;
constexpr float kRowHeight = 7.0f;
constexpr float kTableWidth = 108.0f;

// Bring Difficulty closer to Song; give the reclaimed width to Player.
// Total table width remains 108 units.
constexpr float kColumnWidths[8] = {
    29.0f, 9.0f, 31.0f, 10.0f, 5.0f, 7.0f, 7.0f, 10.0f
};

struct TableRowUI {
    UnityEngine::GameObject* rowObject{nullptr};
    UnityEngine::UI::Button* songButton{nullptr};
    HMUI::CurvedTextMeshPro* cells[7]{};
};

std::vector<TableRowUI> gRowUIs;
std::vector<std::string> gVisibleSongKeys;
UnityEngine::Transform* gContentTransform = nullptr;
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
        case 0: return "Ez";
        case 1: return "N";
        case 2: return "H";
        case 3: return "E";
        case 4: return "E+";
        default: return "?";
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

void SelectSongInMenu(const std::string& songKey) {
    const auto separator = songKey.find('|');
    if (separator == std::string::npos || separator == 0) {
        getLogger().warn("Cannot select song: invalid song key {}", songKey);
        return;
    }

    const std::string levelId = songKey.substr(0, separator);
    auto models = UnityEngine::Resources::FindObjectsOfTypeAll<GlobalNamespace::BeatmapLevelsModel*>();
    if (models.size() == 0 || !models[0]) {
        getLogger().warn("Cannot select song {}: BeatmapLevelsModel not found", levelId);
        return;
    }

    auto* model = models[0];
    auto* preview = model->GetLevelPreviewForLevelId(il2cpp_utils::newcsstr(levelId));
    auto* pack = model->GetLevelPackForLevelId(il2cpp_utils::newcsstr(levelId));
    if (!preview || !pack) {
        getLogger().warn("Cannot select song {}: level or pack not found", levelId);
        return;
    }

    auto flows = UnityEngine::Resources::FindObjectsOfTypeAll<GlobalNamespace::SoloFreePlayFlowCoordinator*>();
    GlobalNamespace::SoloFreePlayFlowCoordinator* soloFlow = nullptr;
    for (std::size_t i = 0; i < flows.size(); ++i) {
        auto* flow = flows[i];
        if (flow && flow->get_isActiveAndEnabled()) {
            soloFlow = flow;
            break;
        }
    }
    if (!soloFlow) {
        getLogger().warn("Cannot select song {}: SoloFreePlayFlowCoordinator not found", levelId);
        return;
    }

    auto* state = GlobalNamespace::LevelSelectionFlowCoordinator::State::New_ctor(pack, preview);
    if (!state) {
        getLogger().warn("Cannot select song {}: could not create selection state", levelId);
        return;
    }

    // Setup selects the level in the browser; it does not start gameplay.
    soloFlow->Setup(state);
    getLogger().info("Selected song in level menu: {}", levelId);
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

std::vector<std::array<std::string, 8>> BuildVisibleRows() {
    std::vector<std::array<std::string, 8>> result;
    const auto rows = BuildRows();
    result.reserve(rows.size());
    gVisibleSongKeys.clear();

    for (const auto& row : rows) {
        // Hide interrupted/abandoned-only entries (they otherwise appear as 0/0).
        if (row.wins == 0 && row.fails == 0) continue;
        if (gFilterIndex > 0 &&
            row.playerId != gPlayers[gFilterIndex - 1].first) continue;

        std::string song = row.songName;
        if (!row.characteristic.empty() &&
            row.characteristic != "Standard" &&
            row.characteristic != "Solo") {
            song += " [" + row.characteristic + "]";
        }
        song = TruncateUtf8(song, kSongMaxChars);

        std::string accuracy = "—";
        if (row.hasRecord && row.accuracy) {
            std::ostringstream value;
            value << std::fixed << std::setprecision(2) << *row.accuracy << "%";
            accuracy = value.str();
        }

        result.push_back({
            song,
            DifficultyName(row.difficulty),
            row.playerName,
            row.hasRecord && row.score >= 0 ? FormatScore(row.score) : "—",
            "<color=#FF7043>" + (row.hasRecord && !row.rank.empty() ? row.rank : "—") + "</color>",
            "<color=#FF8A50>" + accuracy + "</color>",
            !row.hasRecord ? "—" : (row.fullCombo ? "FC" : std::to_string(row.combo)),
            std::to_string(row.wins) + "/" + std::to_string(row.fails)
        });
        gVisibleSongKeys.push_back(row.songKey);
    }
    return result;
}

void SetPreferredSize(UnityEngine::GameObject* object, float width, float height) {
    if (!object) return;
    auto* element = object->AddComponent<UnityEngine::UI::LayoutElement*>();
    element->set_preferredWidth(width);
    element->set_preferredHeight(height);
    element->set_minWidth(width);
    element->set_minHeight(height);
}

void EnsureRowUI(std::size_t count) {
    while (gRowUIs.size() < count) {
        const std::size_t rowIndex = gRowUIs.size();
        TableRowUI ui;
        auto* rowLayout = BSML::Lite::CreateHorizontalLayoutGroup(gContentTransform);
        UnityEngine::GameObject* rowObject = rowLayout->get_gameObject();
        ui.rowObject = rowObject;
        rowLayout->set_childControlWidth(true);
        rowLayout->set_childControlHeight(true);
        rowLayout->set_childForceExpandWidth(false);
        rowLayout->set_childForceExpandHeight(false);
        rowLayout->set_childAlignment(UnityEngine::TextAnchor::MiddleLeft);
        SetPreferredSize(rowObject, kTableWidth, kRowHeight);

        ui.songButton = BSML::Lite::CreateUIButton(
            rowLayout->get_transform(),
            "",
            UnityEngine::Vector2{0.0f, 0.0f},
            UnityEngine::Vector2{kColumnWidths[0], kRowHeight},
            [rowIndex]() {
                if (rowIndex < gVisibleSongKeys.size())
                    SelectSongInMenu(gVisibleSongKeys[rowIndex]);
            }
        );
        for (std::size_t col = 1; col < 8; ++col) {
            auto* text = BSML::Lite::CreateText(
                rowLayout->get_transform(),
                "",
                TMPro::FontStyles::Normal,
                kFontSize,
                UnityEngine::Vector2{0.0f, 0.0f},
                UnityEngine::Vector2{0.0f, 0.0f}
            );
            ui.cells[col - 1] = text;
            SetPreferredSize(text->get_gameObject(), kColumnWidths[col], kRowHeight);
        }

        gRowUIs.push_back(ui);
    }
}

void RefreshTable() {
    const auto rows = BuildVisibleRows();
    EnsureRowUI(rows.size());

    for (std::size_t i = 0; i < gRowUIs.size(); ++i) {
        const bool visible = i < rows.size();
        auto& ui = gRowUIs[i];
        if (ui.rowObject) ui.rowObject->SetActive(visible);
        if (!visible) continue;

        if (ui.songButton) {
            BSML::Lite::SetButtonText(ui.songButton, il2cpp_utils::newcsstr(rows[i][0]));
            ui.songButton->set_interactable(true);
        }
        for (std::size_t col = 1; col < 8; ++col) {
            ui.cells[col - 1]->set_text(il2cpp_utils::newcsstr(rows[i][col]));
        }
    }

    if (rows.empty() && gRowUIs.empty()) {
        EnsureRowUI(1);
        auto& ui = gRowUIs[0];
        if (ui.songButton) {
            BSML::Lite::SetButtonText(ui.songButton, il2cpp_utils::newcsstr("No attempts recorded"));
            ui.songButton->set_interactable(false);
        }
        for (auto* cell : ui.cells) cell->set_text(il2cpp_utils::newcsstr(""));
    } else if (rows.empty() && !gRowUIs.empty()) {
        auto& ui = gRowUIs[0];
        ui.rowObject->SetActive(true);
        if (ui.songButton) {
            BSML::Lite::SetButtonText(ui.songButton, il2cpp_utils::newcsstr("No attempts recorded"));
            ui.songButton->set_interactable(false);
        }
        for (auto* cell : ui.cells) cell->set_text(il2cpp_utils::newcsstr(""));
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
    gRowUIs.clear();
    gVisibleSongKeys.clear();

    auto* container = BSML::Lite::CreateScrollableSettingsContainer(self->get_transform());

    // BSML initially insets the scroll viewport by 20 units vertically.
    // Reducing that inset to 6 expands the visible viewport without changing
    // row height or font size.
    auto* externalComponents = container->GetComponent<BSML::ExternalComponents*>();
    if (externalComponents) {
        auto* scrollTransform = externalComponents->Get<UnityEngine::RectTransform*>();
        if (scrollTransform)
            scrollTransform->set_sizeDelta(UnityEngine::Vector2{0.0f, -6.0f});
    }

    gContentTransform = container->get_transform();

    auto* layout = container->GetComponent<UnityEngine::UI::HorizontalOrVerticalLayoutGroup*>();
    if (layout) {
        layout->set_childControlWidth(true);
        layout->set_childControlHeight(false);
        layout->set_childForceExpandWidth(false);
        layout->set_childForceExpandHeight(false);
        layout->set_childAlignment(UnityEngine::TextAnchor::UpperLeft);
    }

    gPlayerButton = BSML::Lite::CreateUIButton(
        container->get_transform(),
        il2cpp_utils::newcsstr(PlayerFilterLabel()),
        "PracticeButton",
        UnityEngine::Vector2{0.0f, 36.0f},
        UnityEngine::Vector2{70.0f, 8.0f},
        CyclePlayerFilter
    );

    RefreshTable();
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
