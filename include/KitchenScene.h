#pragma once
#include "KitchenView.h"
#include "OrderSystem.h"
#include <set>

class KitchenScene : public cocos2d::Scene {
public:
    CREATE_FUNC(KitchenScene);
    bool init() override;
    void update(float dt) override;
    void onExit() override;
    void clearInput();
private:
    using Key = cocos2d::EventKeyboard::KeyCode;
    bool loadLayout(bool island);
    bool windowFocused() const;
    void press(Key key);
    void release(Key key);

    kitchen::OrderSession session_;
    KitchenView* view_ = nullptr;
    std::set<Key> pressed_;
    std::string feedback_;
    bool paused_ = false;
    bool island_ = false;
};
