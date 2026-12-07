#pragma once
#include "KitchenModel.h"

namespace kitchen {
// Standalone fixtures for exercising A's kitchen before B supplies levels and rules.
KitchenConfig demoKitchen(bool island);
KitchenRules demoRules();
}
