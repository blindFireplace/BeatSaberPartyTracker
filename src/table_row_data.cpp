#include "table_row_data.hpp"

#include "HMUI/CurvedTextMeshPro.hpp"
#include "UnityEngine/UI/HorizontalLayoutGroup.hpp"
#include "UnityEngine/UI/LayoutElement.hpp"
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/TextAnchor.hpp"
#include "beatsaber-hook/shared/utils/typedefs-string.hpp"

#include <array>
#include <string>

DEFINE_TYPE(partytracker_ui, TableRowData);

namespace {
constexpr float kRowHeight = 5.8f;
constexpr float kTableWidth = 108.0f;
constexpr float kFontSize = 2.6f;
constexpr float kTimeFontSize = 1.8f;
constexpr float kColumnWidths[9] = {
    39.0f, 7.0f, 13.0f, 10.0f, 5.0f, 8.0f, 5.0f, 6.0f, 10.0f
};

UnityEngine::UI::LayoutElement* GetOrAddLayoutElement(UnityEngine::GameObject* object) {
    if (!object) return nullptr;
    auto* element = object->GetComponent<UnityEngine::UI::LayoutElement*>();
    return element ? element : object->AddComponent<UnityEngine::UI::LayoutElement*>();
}

void ConfigureCellLayout(BSML::CustomCellTableCell* cell) {
    if (!cell || !cell->parserParams) return;

    const auto rowObjects = cell->parserParams->GetObjectsWithTag("row-layout");
    if (!rowObjects.empty()) {
        auto* rowObject = rowObjects.front();
        auto* layout = rowObject->GetComponent<UnityEngine::UI::HorizontalLayoutGroup*>();
        if (layout) {
            layout->set_childControlWidth(true);
            layout->set_childControlHeight(true);
            layout->set_childForceExpandWidth(false);
            layout->set_childForceExpandHeight(false);
            layout->set_childAlignment(UnityEngine::TextAnchor::MiddleLeft);
            layout->set_spacing(0.3f);
        }

        auto* rowElement = GetOrAddLayoutElement(rowObject);
        if (rowElement) {
            rowElement->set_minWidth(kTableWidth);
            rowElement->set_preferredWidth(kTableWidth);
            rowElement->set_flexibleWidth(1.0f);
            rowElement->set_minHeight(kRowHeight);
            rowElement->set_preferredHeight(kRowHeight);
            rowElement->set_flexibleHeight(0.0f);
        }

        auto* rowRect = rowObject->GetComponent<UnityEngine::RectTransform*>();
        if (rowRect) {
            rowRect->set_anchorMin({0.0f, 0.0f});
            rowRect->set_anchorMax({1.0f, 1.0f});
            rowRect->set_pivot({0.0f, 0.5f});
            rowRect->set_sizeDelta({0.0f, kRowHeight});
        }

        const auto hoverObjects = cell->parserParams->GetObjectsWithTag("hovered");
        if (!hoverObjects.empty()) {
            auto* hoverObject = hoverObjects.front();

            auto* hoverElement = GetOrAddLayoutElement(hoverObject);
            if (hoverElement) {
                hoverElement->set_ignoreLayout(true);
            }

            auto* hoverRect = hoverObject->GetComponent<UnityEngine::RectTransform*>();
            if (hoverRect) {
                hoverRect->set_anchorMin({0.0f, 0.0f});
                hoverRect->set_anchorMax({1.0f, 1.0f});
                hoverRect->set_offsetMin({0.0f, 0.0f});
                hoverRect->set_offsetMax({0.0f, 0.0f});
            }
        }
    }

    // Component/layout setup is performed only once when this cell is created.
    for (std::size_t i = 0; i < 9; ++i) {
        const auto objects = cell->parserParams->GetObjectsWithTag("cell" + std::to_string(i));
        if (objects.empty()) continue;

        auto* object = objects.front();
        auto* text = object->GetComponent<HMUI::CurvedTextMeshPro*>();
        if (text) {
            text->set_fontSize(i == 8 ? kTimeFontSize : kFontSize);
        }

        auto* element = GetOrAddLayoutElement(object);
        if (element) {
            element->set_minWidth(kColumnWidths[i]);
            element->set_preferredWidth(kColumnWidths[i]);
            element->set_flexibleWidth(0.0f);
            element->set_minHeight(kRowHeight);
            element->set_preferredHeight(kRowHeight);
            element->set_flexibleHeight(0.0f);
        }
    }
}

void UpdateCellValues(
    BSML::CustomCellTableCell* cell,
    const std::array<std::string, 9>& values
) {
    if (!cell || !cell->parserParams) return;

    // Reused cells only receive new text. Their layout and components stay intact.
    for (std::size_t i = 0; i < values.size(); ++i) {
        const auto objects = cell->parserParams->GetObjectsWithTag("cell" + std::to_string(i));
        if (objects.empty()) continue;

        auto* text = objects.front()->GetComponent<HMUI::CurvedTextMeshPro*>();
        if (!text) continue;

        text->set_text(il2cpp_utils::newcsstr(values[i]));
    }
}
}

void partytracker_ui::TableRowData::ctor() {
    INVOKE_BASE_CTOR(classof(System::Object*));
    INVOKE_CTOR();
}

void partytracker_ui::TableRowData::Setup(BSML::CustomCellTableCell* cell) {
    ConfigureCellLayout(cell);
    UpdateCellValues(cell, values);
}

void partytracker_ui::TableRowData::Reused(BSML::CustomCellTableCell* cell) {
    UpdateCellValues(cell, values);
}

// Retained as a convenience for any existing internal call sites.
void partytracker_ui::TableRowData::Apply(BSML::CustomCellTableCell* cell) {
    ConfigureCellLayout(cell);
    UpdateCellValues(cell, values);
}

void partytracker_ui::TableRowData::Select(BSML::CustomCellTableCell* cell) {
    // Reserved for future song selection in the main menu.
}