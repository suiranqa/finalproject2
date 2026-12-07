#pragma once
#include "KitchenModel.h"

namespace kitchen {
std::unique_ptr<Station> makeStation(const StationConfig& config, const ProcessingTimes& times);
}
