#include "ui.hpp"

#include "gameplay_hooks.hpp"
#include "tracker.hpp"
#include "main.hpp"
#include "table_row_data.hpp"

#include "bsml/shared/BSML.hpp"
#include "bsml/shared/BSML/Components/ExternalComponents.hpp"
#include "bsml/shared/BSML/Components/CustomCellListTableData.hpp"
#include "bsml/shared/BSML-Lite/Creation/Lists.hpp"
#include "bsml/shared/BSML-Lite/Creation/Settings.hpp"
#include "bsml/shared/BSML-Lite/Creation/Buttons.hpp"
#include "bsml/shared/BSML-Lite/Creation/Layout.hpp"
#include "beatsaber-hook/shared/utils/il2cpp-utils.hpp"
#include "beatsaber-hook/shared/utils/typedefs-string.hpp"
#include "TMPro/FontStyles.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/UI/LayoutElement.hpp"
#include "UnityEngine/UI/HorizontalOrVerticalLayoutGroup.hpp"
#include "HMUI/TableView.hpp"
#include "HMUI/ScrollView.hpp"
#include "HMUI/TextPageScrollView.hpp"
#include "HMUI/VerticalScrollIndicator.hpp"
#include "UnityEngine/Object.hpp"
#include "UnityEngine/Resources.hpp"
#include "GlobalNamespace/EulaDisplayViewController.hpp"
#include "System/Collections/Generic/List_1.hpp"
#include "System/Object.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <ctime>
#include <cstdio>
#include <cmath>
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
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
    std::size_t totalAttempts{0};
    std::optional<std::string> lastCompletedAtUtc;
    bool hasRecord{false};
    std::int64_t score{0};
    std::int32_t combo{0};
    std::string rank;
    std::optional<double> accuracy;
    bool fullCombo{false};
};

constexpr std::size_t kSongMaxChars = 29;
constexpr float kFontSize = 2.6f;
constexpr float kRowHeight = 5.8f;
constexpr float kTableWidth = 108.0f;
constexpr float kPlayerPanelHeight = 8.0f;

BSML::CustomCellListTableData* gTableData = nullptr;
BSML::DropdownListSetting* gPlayerDropdown = nullptr;

enum class SortMode {
    Alphabetical,
    LastPlayed
};

SortMode gSortMode = SortMode::Alphabetical;
std::string gSongFilter;

std::string Lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

std::string NormalizeSearchText(const std::string& value) {
    std::string result;
    result.reserve(value.size());

    for (unsigned char c : value) {
        if (c < 0x80) {
            if (std::isalnum(c)) {
                result.push_back(static_cast<char>(std::tolower(c)));
            }
        } else {
            // Preserve UTF-8 bytes so non-Latin names remain searchable.
            result.push_back(static_cast<char>(c));
        }
    }

    return result;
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
        if (bytes + length > value.size()) {
            length = 1;
        }
        bytes += length;
        ++chars;
    }
    if (bytes >= value.size()) {
        return value;
    }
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

std::optional<std::time_t> ParseUtcTimestamp(const std::string& value) {
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;

    if (std::sscanf(value.c_str(), "%4d-%2d-%2dT%2d:%2d:%2d",
                    &year, &month, &day, &hour, &minute, &second) != 6) {
        return std::nullopt;
    }

    std::tm utc{};
    utc.tm_year = year - 1900;
    utc.tm_mon = month - 1;
    utc.tm_mday = day;
    utc.tm_hour = hour;
    utc.tm_min = minute;
    utc.tm_sec = second;

    const std::time_t timestamp = timegm(&utc);
    if (timestamp == static_cast<std::time_t>(-1)) {
        return std::nullopt;
    }
    return timestamp;
}

std::string FormatTimeAgo(const std::optional<std::string>& timestampText) {
    if (!timestampText) {
        return "—";
    }

    const auto timestamp = ParseUtcTimestamp(*timestampText);
    if (!timestamp) {
        return "—";
    }

    const std::time_t now = std::time(nullptr);
    double elapsed = std::difftime(now, *timestamp);
    if (elapsed < 0.0) {
        elapsed = 0.0;
    }

    auto roundedUnit = [elapsed](double secondsPerUnit) -> long long {
        return std::max(1LL, static_cast<long long>(
            std::round(elapsed / secondsPerUnit)
        ));
    };

    long long amount = 0;
    const char* unit = nullptr;

    if (elapsed < 60.0 * 60.0) {
        amount = roundedUnit(60.0);
        unit = amount == 1 ? "minute" : "minutes";
    } else if (elapsed < 24.0 * 60.0 * 60.0) {
        amount = roundedUnit(60.0 * 60.0);
        unit = amount == 1 ? "hour" : "hours";
    } else if (elapsed < 30.0 * 24.0 * 60.0 * 60.0) {
        amount = roundedUnit(24.0 * 60.0 * 60.0);
        unit = amount == 1 ? "day" : "days";
    } else if (elapsed < 365.0 * 24.0 * 60.0 * 60.0) {
        amount = roundedUnit(30.0 * 24.0 * 60.0 * 60.0);
        unit = amount == 1 ? "month" : "months";
    } else {
        amount = roundedUnit(365.0 * 24.0 * 60.0 * 60.0);
        unit = amount == 1 ? "year" : "years";
    }

    return std::to_string(amount) + " " + unit + " ago";
}

std::string SelectedPlayerName() {
    const auto selected = partytracker_runtime::GetTracker().selectedPlayerId();
    if (!selected) {
        return "Hitomi";
    }
    for (const auto& player : partytracker_runtime::GetTracker().players()) {
        if (player.first == *selected) {
            return player.second;
        }
    }
    return "Hitomi";
}

void RefreshTable();

int SelectedPlayerIndex() {
    const std::string name = SelectedPlayerName();
    if (name == "Roan1001") {
        return 1;
    }
    if (name == "Anonymous" || name == "Guest") {
        return 2;
    }
    return 0;
}

void OnSortSelected(StringW value) {
    if (!value) {
        return;
    }

    const std::string mode = static_cast<std::string>(value);
    if (mode == "A-Z") {
        gSortMode = SortMode::Alphabetical;
    } else if (mode == "Latest") {
        gSortMode = SortMode::LastPlayed;
    } else {
        getLogger().warn("Ignoring unexpected sort mode '{}'", mode);
        return;
    }

    RefreshTable();
}

void OnPlayerSelected(StringW value) {
    if (!value) {
        return;
    }

    const std::string name = static_cast<std::string>(value);
    std::string id;
    if (name == "Hitomi") {
        id = "hitomi";
    } else if (name == "Roan1001") {
        id = "roan1001";
    } else if (name == "Guest") {
        id = "anonymous";
    } else {
        getLogger().warn("Ignoring unexpected player dropdown value '{}'", name);
        return;
    }

    if (!partytracker_runtime::SelectPlayer(id)) {
        getLogger().warn("Could not apply player selection '{}'", name);
    }
}

void OnSongFilterChanged(StringW value) {
    gSongFilter = value ? static_cast<std::string>(value) : "";
    RefreshTable();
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
        ++row.totalAttempts;
        ParseSongKey(attempt.songKey, row.characteristic, row.difficulty);

        if (attempt.status == partytracker::AttemptStatus::Completed) {
            ++row.wins;
            if (attempt.endedAtUtc &&
                (!row.lastCompletedAtUtc || *attempt.endedAtUtc > *row.lastCompletedAtUtc)) {
                row.lastCompletedAtUtc = attempt.endedAtUtc;
            }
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
    }

    std::vector<DisplayRow> rows;
    rows.reserve(grouped.size());
    for (auto& item : grouped) {
        rows.push_back(std::move(item.second));
    }

    std::sort(rows.begin(), rows.end(), [](const DisplayRow& a, const DisplayRow& b) {
        if (gSortMode == SortMode::LastPlayed) {
            if (a.lastCompletedAtUtc.has_value() != b.lastCompletedAtUtc.has_value()) {
                return a.lastCompletedAtUtc.has_value();
            }
            if (a.lastCompletedAtUtc && b.lastCompletedAtUtc &&
                *a.lastCompletedAtUtc != *b.lastCompletedAtUtc) {
                return *a.lastCompletedAtUtc > *b.lastCompletedAtUtc;
            }
        }

        const auto songA = Lower(a.songName);
        const auto songB = Lower(b.songName);
        if (songA != songB) {
            return songA < songB;
        }
        if (a.difficulty != b.difficulty) {
            return a.difficulty < b.difficulty;
        }
        if (a.characteristic != b.characteristic) {
            return a.characteristic < b.characteristic;
        }
        if (a.hasRecord != b.hasRecord) {
            return a.hasRecord;
        }
        if (a.hasRecord && a.score != b.score) {
            return a.score > b.score;
        }
        if (!a.hasRecord && a.totalAttempts != b.totalAttempts) {
            return a.totalAttempts > b.totalAttempts;
        }
        return Lower(a.playerName) < Lower(b.playerName);
    });
    return rows;
}

std::vector<std::array<std::string, 9>> BuildVisibleRows() {
    std::vector<std::array<std::string, 9>> result;
    const auto rows = BuildRows();
    const std::string normalizedFilter = NormalizeSearchText(gSongFilter);
    result.reserve(rows.size());

    for (const auto& row : rows) {
        if (row.totalAttempts == 0) {
            continue;
        }

        if (!normalizedFilter.empty() &&
            NormalizeSearchText(row.songName).find(normalizedFilter) == std::string::npos) {
            continue;
        }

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

        const std::string rank = row.hasRecord && !row.rank.empty() ? row.rank : "—";
        std::string gradeColor = "#55CFFF";
        if (rank == "SS" || rank == "SSS") {
            gradeColor = "#FF4040";
        } else if (rank == "S") {
            gradeColor = "#FF8C00";
        } else if (rank == "A") {
            gradeColor = "#FFD700";
        } else if (rank == "B") {
            gradeColor = "#32CD32";
        }

        result.push_back({
            song,
            DifficultyName(row.difficulty),
            row.playerName,
            row.hasRecord && row.score >= 0 ? FormatScore(row.score) : "—",
            "<color=" + gradeColor + ">" + rank + "</color>",
            "<color=" + gradeColor + ">" + accuracy + "</color>",
            !row.hasRecord ? "—" : (row.fullCombo ? "FC" : std::to_string(row.combo)),
            std::to_string(row.wins) + "/" + std::to_string(row.totalAttempts),
            FormatTimeAgo(row.lastCompletedAtUtc)
        });
    }
    return result;
}

UnityEngine::UI::LayoutElement* GetOrAddLayoutElement(UnityEngine::GameObject* object) {
    if (!object) {
        return nullptr;
    }

    auto* element = object->GetComponent<UnityEngine::UI::LayoutElement*>();
    return element ? element : object->AddComponent<UnityEngine::UI::LayoutElement*>();
}

void SetPreferredSize(UnityEngine::GameObject* object, float width, float height) {
    auto* element = GetOrAddLayoutElement(object);
    if (!element) {
        return;
    }
    element->set_preferredWidth(width);
    element->set_preferredHeight(height);
    element->set_minWidth(width);
    element->set_minHeight(height);
    element->set_flexibleWidth(0.0f);
    element->set_flexibleHeight(0.0f);
}

void SetFlexibleWidth(UnityEngine::GameObject* object, float minWidth, float preferredWidth) {
    auto* element = GetOrAddLayoutElement(object);
    if (!element) {
        return;
    }
    element->set_minWidth(minWidth);
    element->set_preferredWidth(preferredWidth);
    element->set_flexibleWidth(1.0f);
}

void RefreshTable() {
    if (!gTableData || !gTableData->tableView) {
        getLogger().warn("Cannot refresh table: CustomCellListTableData is not initialized");
        return;
    }

    const auto rows = BuildVisibleRows();
    auto data = ListW<System::Object*>::New();

    // il2cpp_utils::New<T>() returns std::optional<T>. Unwrap it only
    // after checking both the optional and the resulting IL2CPP pointer.
    const auto createRow = []() -> TableRowData* {
        auto created = il2cpp_utils::New<TableRowData*>();
        if (!created || !*created) {
            return nullptr;
        }
        return *created;
    };

    if (rows.empty()) {
        auto* emptyRow = createRow();
        if (!emptyRow) {
            getLogger().error("Could not allocate empty CustomCellList row");
            return;
        }
        emptyRow->values[0] = "No attempts recorded";
        data->Add(static_cast<System::Object*>(emptyRow));
    } else {
        for (const auto& values : rows) {
            auto* row = createRow();
            if (!row) {
                getLogger().error("Could not allocate CustomCellList row; keeping previous table data");
                return;
            }
            row->values = values;
            data->Add(static_cast<System::Object*>(row));
        }
    }

    gTableData->data = data;
    gTableData->tableView->ReloadData();

    getLogger().info("Table refreshed: {} visible rows, {} attempts",
        rows.size(), partytracker_runtime::GetTracker().attempts().size());
}

void DidActivate(UnityEngine::GameObject* self, bool firstActivation) {
    if (!self) {
        return;
    }

    if (firstActivation) {
        // Header and ScrollView are siblings. The header is pinned to the top;
        // the ScrollView fills every remaining vertical unit below it.
        auto* header = BSML::Lite::CreateHorizontalLayoutGroup(self->get_transform());
        header->set_childControlWidth(true);
        header->set_childControlHeight(true);
        header->set_childForceExpandWidth(false);
        header->set_childForceExpandHeight(false);
        header->set_childAlignment(UnityEngine::TextAnchor::MiddleCenter);
        header->set_spacing(0.8f);

        auto* headerRect = header->get_gameObject()->GetComponent<UnityEngine::RectTransform*>();
        if (headerRect) {
            headerRect->set_anchorMin(UnityEngine::Vector2{0.0f, 1.0f});
            headerRect->set_anchorMax(UnityEngine::Vector2{1.0f, 1.0f});
            headerRect->set_pivot(UnityEngine::Vector2{0.5f, 1.0f});
            headerRect->set_anchoredPosition(UnityEngine::Vector2{0.0f, 0.0f});
            headerRect->set_sizeDelta(UnityEngine::Vector2{0.0f, kPlayerPanelHeight});
        }
        SetPreferredSize(header->get_gameObject(), kTableWidth, kPlayerPanelHeight);

        // Fixed-width dropdowns keep the search field from overlapping them.
        static std::array<std::string_view, 3> playerOptions = {
            "Hitomi", "Roan1001", "Guest"
        };
        gPlayerDropdown = BSML::Lite::CreateDropdown(
            header->get_transform(),
            "",
            il2cpp_utils::newcsstr(SelectedPlayerName() == "Anonymous" ? "Guest" : SelectedPlayerName()),
            playerOptions,
            [](StringW value) { OnPlayerSelected(value); }
        );
        if (gPlayerDropdown) {
            SetPreferredSize(gPlayerDropdown->get_gameObject(), 18.0f, kPlayerPanelHeight);
        }

        // Keep a small visual gap between the player selector and search.
        auto* playerSearchGap = BSML::Lite::CreateText(
            header->get_transform(),
            "",
            TMPro::FontStyles::Normal,
            kFontSize,
            UnityEngine::Vector2{0.0f, 0.0f},
            UnityEngine::Vector2{0.0f, 0.0f}
        );
        if (playerSearchGap) {
            SetPreferredSize(playerSearchGap->get_gameObject(), 4.0f, kPlayerPanelHeight);
        }

        auto* songSearch = BSML::Lite::CreateStringSetting(
            header->get_transform(),
            il2cpp_utils::newcsstr("Search"),
            il2cpp_utils::newcsstr(""),
            [](StringW value) { OnSongFilterChanged(value); }
        );
        if (songSearch) {
            // Search expands only into the space left between fixed controls.
            SetFlexibleWidth(songSearch->get_gameObject(), 20.0f, 20.0f);
            auto* searchLayout = songSearch->get_gameObject()->GetComponent<UnityEngine::UI::LayoutElement*>();
            if (searchLayout) {
                searchLayout->set_minHeight(kPlayerPanelHeight);
                searchLayout->set_preferredHeight(kPlayerPanelHeight);
                searchLayout->set_flexibleHeight(0.0f);
            }
        }

        static std::array<std::string_view, 2> sortOptions = {
            "A-Z", "Latest"
        };
        const char* selectedSort = gSortMode == SortMode::Alphabetical ? "A-Z" : "Latest";
        auto* sortDropdown = BSML::Lite::CreateDropdown(
            header->get_transform(),
            "",
            il2cpp_utils::newcsstr(selectedSort),
            sortOptions,
            [](StringW value) { OnSortSelected(value); }
        );
        if (sortDropdown) {
            SetPreferredSize(sortDropdown->get_gameObject(), 13.0f, kPlayerPanelHeight);
        }

        // CustomCellListTableData owns the TableView and its ScrollView.
        // Each data item represents one complete nine-column table row.
        gTableData = BSML::Lite::CreateCustomSourceList<BSML::CustomCellListTableData*>(
            self->get_transform(),
            UnityEngine::Vector2{0.0f, -kPlayerPanelHeight * 0.5f},
            UnityEngine::Vector2{kTableWidth, 72.0f},
            nullptr
        );

        if (gTableData) {
            gTableData->cellSize = kRowHeight;
            gTableData->clickableCells = false;
            gTableData->reuseIdentifier = il2cpp_utils::newcsstr("PartyTrackerTableRow");
            gTableData->bsmlString =
                "<horizontal tags='row-layout'>"
                "<text tags='cell0'/>"
                "<text tags='cell1'/>"
                "<text tags='cell2'/>"
                "<text tags='cell3'/>"
                "<text tags='cell4'/>"
                "<text tags='cell5'/>"
                "<text tags='cell6'/>"
                "<text tags='cell7'/>"
                "<text tags='cell8'/>"
                "</horizontal>";

            // Keep the TableView viewport at the full width of the tab and
            // place it directly below the fixed header.
            auto* listRect = gTableData->get_gameObject()->GetComponent<UnityEngine::RectTransform*>();
            if (listRect) {
                listRect->set_anchorMin(UnityEngine::Vector2{0.5f, 1.0f});
                listRect->set_anchorMax(UnityEngine::Vector2{0.5f, 1.0f});
                listRect->set_pivot(UnityEngine::Vector2{0.5f, 1.0f});
                listRect->set_anchoredPosition(UnityEngine::Vector2{0.0f, -kPlayerPanelHeight});
                listRect->set_sizeDelta(UnityEngine::Vector2{kTableWidth, 64.0f});
            }

            // Attach the same page buttons and vertical indicator used by
            // BSML's built-in show-scrollbar option for CustomCellListTableData.
            auto eulaController = UnityEngine::Resources::FindObjectsOfTypeAll<
                GlobalNamespace::EulaDisplayViewController*
            >()->First();
            auto pageTemplate = UnityEngine::Object::Instantiate(
                eulaController->_textPageScrollView, gTableData->get_transform(), false
            );
            if (pageTemplate) {
                auto scrollView = gTableData->tableView->scrollView;
                auto pageUpButton = pageTemplate->_pageUpButton;
                auto pageDownButton = pageTemplate->_pageDownButton;
                auto scrollIndicator = pageTemplate->_verticalScrollIndicator;
                auto scrollBar = scrollIndicator->transform->parent.cast<UnityEngine::RectTransform>();

                scrollView->_pageUpButton = pageUpButton;
                scrollView->_pageDownButton = pageDownButton;
                scrollView->_verticalScrollIndicator = scrollIndicator;
                scrollBar->SetParent(gTableData->get_transform());
                UnityEngine::Object::Destroy(pageTemplate->get_gameObject());

                scrollBar->set_anchorMin(UnityEngine::Vector2{1.0f, 0.0f});
                scrollBar->set_anchorMax(UnityEngine::Vector2{1.0f, 1.0f});
                scrollBar->set_offsetMin(UnityEngine::Vector2{0.0f, 0.0f});
                scrollBar->set_offsetMax(UnityEngine::Vector2{8.0f, 0.0f});
            } else {
                getLogger().warn("Could not create CustomCellList scrollbar template");
            }
        } else {
            getLogger().error("Could not create CustomCellListTableData");
        }
    }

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
