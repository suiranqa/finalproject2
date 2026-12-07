#pragma once

#include "KitchenModel.h"
#include "cocos2d.h"

class KitchenView : public cocos2d::Node {
public:
    CREATE_FUNC(KitchenView);
    bool init() override;
    void configure(const kitchen::KitchenWorld& world);
    void render(const kitchen::KitchenWorld& world, const std::string& feedback, bool paused, bool island);
private:
    struct StationLabels {
        cocos2d::Label* name;
        cocos2d::Label* item;
    };
    cocos2d::DrawNode* board_ = nullptr;
    cocos2d::Label* title_ = nullptr;
    cocos2d::Label* status_ = nullptr;
    cocos2d::Label* hands_ = nullptr;
    cocos2d::Label* handIcon_ = nullptr;
    std::vector<StationLabels> stationLabels_;
};

const char* kitchenHint(kitchen::Hint hint);
