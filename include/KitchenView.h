#pragma once

#include "KitchenModel.h"
#include "cocos2d.h"

struct KitchenHudOrder {
    std::string name;
    std::string requirements;
    float remaining = 0.0f;
    int reward = 0;
};

struct KitchenHudData {
    std::string levelName;
    std::string feedback;
    int score = 0;
    int targetScore = 0;
    float remaining = 0.0f;
    std::vector<KitchenHudOrder> orders;
};

class KitchenView : public cocos2d::Node {
public:
    CREATE_FUNC(KitchenView);
    bool init() override;
    void configure(const kitchen::KitchenWorld& world);
    void render(const kitchen::KitchenWorld& world, const KitchenHudData& hud, bool paused, bool island);
private:
    struct StationLabels {
        cocos2d::Label* name;
        cocos2d::Label* item;
    };
    struct OrderLabels {
        cocos2d::Label* title;
        cocos2d::Label* requirements;
        cocos2d::Label* timer;
    };
    cocos2d::DrawNode* board_ = nullptr;
    cocos2d::Label* title_ = nullptr;
    cocos2d::Label* status_ = nullptr;
    cocos2d::Label* hands_ = nullptr;
    cocos2d::Label* handIcon_ = nullptr;
    std::vector<StationLabels> stationLabels_;
    std::vector<OrderLabels> orderLabels_;
};

const char* kitchenHint(kitchen::Hint hint);
