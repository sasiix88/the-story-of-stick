
#include "VariantData.h"
#include <stdexcept>

bool VariantData::isValidClass(
    const std::string& className) {

    return className == "Warrior"
        || className == "Mage"
        || className == "Archer";
}

Stats VariantData::getStartingStats(
    const std::string& className) {

    if (className == "Warrior")
        return Stats(8, 140, 8,4);

    if (className == "Mage")
        return Stats(12, 85, 3,6);

    if (className == "Archer")
        return Stats(9, 105, 5,11);

    throw std::invalid_argument("Unknown class");
}
