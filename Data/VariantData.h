
#pragma once

#include <string>
#include "../Mechanics/Stats.h"

class VariantData {
public:
    static bool isValidClass(const std::string& className);
    static Stats getStartingStats(const std::string& className);
};
