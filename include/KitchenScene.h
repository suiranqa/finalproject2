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
    enum class Screen { MainMenu, Instructions, LevelSelect, Playing, Paused, Results };
    bool startLevel(std::size_t levelIndex);
    void showMainMenu();
    void showInstructions();
    void showLevelSelect(const std::string& error = std::string{});
    void showPauseMenu();
    void showResults();
    void clearOverlay();
    void addBackdrop(const std::string& title, const std::string& subtitle);
    cocos2d::MenuItemLabel* makeButton(const std::string& text,
                                       const cocos2d::ccMenuCallback& callback);
    void resumeGame();
    void toggleFullscreen();
    void returnToLevelSelect();
    KitchenHudData makeHudData() const;
    bool windowFocused() const;
    void press(Key key);
    void release(Key key);

    kitchen::OrderSession session_;
    KitchenView* view_ = nullptr;
    std::set<Key> pressed_;
    std::string feedback_;
    std::string menuError_;
    Screen screen_ = Screen::MainMenu;
    cocos2d::Node* overlay_ = nullptr;
    cocos2d::Menu* pauseMenu_ = nullptr;
    bool paused_ = false;
    bool island_ = false;
    std::size_t currentLevelIndex_ = 0;
    float feedbackRemaining_ = 0.0f;
    int resultScore_ = 0;
    int resultSuccesses_ = 0;
    int resultExpired_ = 0;
    int windowedWidth_ = 0;
    int windowedHeight_ = 0;
};
