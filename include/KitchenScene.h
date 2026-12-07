#pragma once
#include "cocos2d.h"
#include "KitchenModel.h"
#include <set>
class KitchenScene : public cocos2d::Scene {
public:
    CREATE_FUNC(KitchenScene);
    bool init() override;
private:
    void paint();
    kitchen::KitchenWorld world_;
    kitchen::GameSession session_;
    cocos2d::DrawNode* board_ = nullptr;
    cocos2d::Label* status_ = nullptr;
    std::set<cocos2d::EventKeyboard::KeyCode> pressed_;
    std::string feedback_ = "Press W once, then E to pick up a tomato.";
};
