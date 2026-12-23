#pragma once

#include "custom-types/shared/macros.hpp"
#include "bsml/shared/BSML/Components/CustomCellListTableData.hpp"
#include "System/Object.hpp"

#include <array>
#include <string>

DECLARE_CLASS_CODEGEN(partytracker_ui, TableRowData, System::Object) {
    DECLARE_INSTANCE_METHOD(void, Setup, BSML::CustomCellTableCell* cell);
    DECLARE_INSTANCE_METHOD(void, Reused, BSML::CustomCellTableCell* cell);
    DECLARE_INSTANCE_METHOD(void, Select, BSML::CustomCellTableCell* cell);
    DECLARE_CTOR(ctor);
    DECLARE_SIMPLE_DTOR();

    public:
    void Apply(BSML::CustomCellTableCell* cell);
    std::array<std::string, 9> values;
};
