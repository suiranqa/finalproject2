#include "KitchenScene.h"

#include <algorithm>

using namespace cocos2d;

namespace {

const char* kFont = "Microsoft YaHei";
const Color4B kInk(92, 55, 35, 255);
const Color4B kCream(255, 246, 225, 245);
const Color4B kOrange(233, 132, 48, 255);

Label* makeLabel(const std::string& text, float size) {
    auto result = Label::createWithSystemFont(text, kFont, size);
    result->setTextColor(kInk);
    return result;
}

std::string requirementText(const kitchen::Recipe& recipe) {
    std::string ingredients;
    for (std::size_t i = 0; i < recipe.requirements.size(); ++i) {
        const kitchen::IngredientData& item = recipe.requirements[i];
        if (i) ingredients += " + ";
        switch (item.type) {
        case kitchen::Ingredient::Tomato: ingredients += "番茄"; break;
        case kitchen::Ingredient::Lettuce: ingredients += "生菜"; break;
        case kitchen::Ingredient::Meat: ingredients += "牛肉"; break;
        }
        ingredients += "：";
        if (item.wasChopped && item.type == kitchen::Ingredient::Meat) ingredients += "先切配，";
        switch (item.state) {
        case kitchen::State::Raw: ingredients += "生"; break;
        case kitchen::State::Chopped: ingredients += "切碎"; break;
        case kitchen::State::Pureed: ingredients += "先切配，再搅拌"; break;
        case kitchen::State::Cooked: ingredients += "加热至熟"; break;
        case kitchen::State::Burnt: ingredients += "烧焦"; break;
        }
    }
    return ingredients;
}

} // namespace

bool KitchenScene::init() {
    if (!Scene::init()) return false;
    view_ = KitchenView::create();
    if (!view_) return false;
    addChild(view_);
    view_->setVisible(false);

    auto controls = EventListenerKeyboard::create();
    controls->onKeyPressed = [this](Key key, Event*) { press(key); };
    controls->onKeyReleased = [this](Key key, Event*) { release(key); };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(controls, this);
    scheduleUpdate();
    showMainMenu();
    return true;
}

void KitchenScene::clearOverlay() {
    if (overlay_) {
        overlay_->removeFromParent();
        overlay_ = nullptr;
    }
}

void KitchenScene::addBackdrop(const std::string& title, const std::string& subtitle) {
    clearOverlay();
    const Size size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    overlay_ = Node::create();
    overlay_->setPosition(origin);
    addChild(overlay_, 20);

    auto shade = DrawNode::create();
    shade->drawSolidRect(Vec2::ZERO, Vec2(size.width, size.height), Color4F(0.17f, 0.12f, 0.09f, 0.78f));
    shade->drawSolidRect(Vec2(size.width * 0.19f, size.height * 0.10f),
                         Vec2(size.width * 0.81f, size.height * 0.90f),
                         Color4F(kCream.r / 255.0f, kCream.g / 255.0f, kCream.b / 255.0f, 0.98f));
    shade->drawRect(Vec2(size.width * 0.19f, size.height * 0.10f),
                    Vec2(size.width * 0.81f, size.height * 0.90f), Color4F(0.83f, 0.43f, 0.18f, 1.0f));
    overlay_->addChild(shade);

    auto heading = makeLabel(title, 34);
    heading->setPosition(size.width * 0.5f, size.height * 0.79f);
    overlay_->addChild(heading);
    auto caption = makeLabel(subtitle, 16);
    caption->setPosition(size.width * 0.5f, size.height * 0.71f);
    overlay_->addChild(caption);
}

MenuItemLabel* KitchenScene::makeButton(const std::string& text, const ccMenuCallback& callback) {
    const Size buttonSize(350, 54);
    auto card = Node::create();
    card->setContentSize(buttonSize);
    auto draw = DrawNode::create();
    draw->drawSolidRect(Vec2(0, 0), Vec2(buttonSize.width, buttonSize.height), Color4F(0.91f, 0.54f, 0.24f, 1));
    draw->drawRect(Vec2(1, 1), Vec2(buttonSize.width - 1, buttonSize.height - 1), Color4F(0.55f, 0.29f, 0.13f, 1));
    card->addChild(draw);
    auto textLabel = Label::createWithSystemFont(text, kFont, 19);
    textLabel->setTextColor(Color4B::WHITE);
    textLabel->setPosition(buttonSize.width * 0.5f, buttonSize.height * 0.5f);
    card->addChild(textLabel);
    return MenuItemLabel::create(card, callback);
}

void KitchenScene::showMainMenu() {
    screen_ = Screen::MainMenu;
    view_->setVisible(false);
    addBackdrop("限时餐厅", "准备好迎接忙碌又有趣的厨房挑战了吗？");
    auto menu = Menu::create(
        makeButton("开始游戏", [this](Ref*) { showLevelSelect(); }),
        makeButton("玩法说明", [this](Ref*) { showInstructions(); }), nullptr);
    menu->alignItemsVerticallyWithPadding(16);
    const Size size = Director::getInstance()->getVisibleSize();
    menu->setPosition(Vec2(size.width * 0.5f, size.height * 0.5f - 45));
    overlay_->addChild(menu);
}

void KitchenScene::showInstructions() {
    screen_ = Screen::Instructions;
    view_->setVisible(false);
    addBackdrop("玩法说明", "按照活动订单卡片制作菜品并及时出餐");
    const Size size = Director::getInstance()->getVisibleSize();
    auto instructions = makeLabel("WASD / 方向键：移动并面向工位\nE：与高亮工位交互\nEsc 或右上角按钮：暂停 / 继续\nR：重新开始本关     Ctrl+F11：全屏 / 窗口\n\n食材需按订单要求加工后再装盘。\n外带需先在打包台按 E 打包，再按一次可拆包。", 17);
    instructions->setDimensions(size.width * 0.58f, 190);
    instructions->setAlignment(TextHAlignment::CENTER);
    instructions->setPosition(size.width * 0.5f, size.height * 0.48f);
    overlay_->addChild(instructions);
    auto back = Menu::create(makeButton("返回主菜单", [this](Ref*) { showMainMenu(); }), nullptr);
    back->setPosition(size.width * 0.5f, size.height * 0.23f);
    overlay_->addChild(back);
}

void KitchenScene::showLevelSelect(const std::string& error) {
    clearInput();
    screen_ = Screen::LevelSelect;
    view_->setVisible(false);
    menuError_ = error;
    addBackdrop("选择关卡", "选择厨房，开始本轮挑战");
    const auto levels = kitchen::makeDefaultLevels();
    Vector<MenuItem*> items;
    for (std::size_t i = 0; i < levels.size(); ++i) {
        std::string caption = levels[i].name + "  |  " + std::to_string(static_cast<int>(levels[i].durationSeconds)) + "秒  |  目标 " + std::to_string(levels[i].targetScore) + "分";
        items.pushBack(makeButton(caption, [this, i](Ref*) { startLevel(i); }));
    }
    items.pushBack(makeButton("返回主菜单", [this](Ref*) { showMainMenu(); }));
    auto menu = Menu::createWithArray(items);
    menu->alignItemsVerticallyWithPadding(13);
    const Size size = Director::getInstance()->getVisibleSize();
    menu->setPosition(size.width * 0.5f, size.height * 0.48f);
    overlay_->addChild(menu);
    if (!menuError_.empty()) {
        auto errorLabel = makeLabel(menuError_, 14);
        errorLabel->setTextColor(Color4B(170, 45, 35, 255));
        errorLabel->setPosition(size.width * 0.5f, size.height * 0.17f);
        overlay_->addChild(errorLabel);
    }
}

bool KitchenScene::startLevel(std::size_t levelIndex) {
    const std::vector<kitchen::LevelConfig> levels = kitchen::makeDefaultLevels();
    if (levelIndex >= levels.size()) return false;
    clearInput();
    session_.stop();
    if (pauseMenu_) {
        pauseMenu_->removeFromParent();
        pauseMenu_ = nullptr;
    }
    std::string error;
    if (!session_.start(levels[levelIndex], error)) {
        showLevelSelect(error);
        return false;
    }
    currentLevelIndex_ = levelIndex;
    island_ = levelIndex == 1;
    paused_ = false;
    feedback_ = "请按订单制作菜品，并在过期前交单。";
    feedbackRemaining_ = 3.0f;
    clearInput();
    view_->configure(session_.world());
    view_->setVisible(true);
    clearOverlay();
    const Size visible = Director::getInstance()->getVisibleSize();
    const Size pauseSize(92, 40);
    auto pauseCard = Node::create();
    pauseCard->setContentSize(pauseSize);
    auto pauseDraw = DrawNode::create();
    pauseDraw->drawSolidRect(Vec2::ZERO, Vec2(pauseSize.width, pauseSize.height), Color4F(0.91f, 0.54f, 0.24f, 1));
    pauseDraw->drawRect(Vec2(1, 1), Vec2(pauseSize.width - 1, pauseSize.height - 1), Color4F(0.55f, 0.29f, 0.13f, 1));
    pauseCard->addChild(pauseDraw);
    auto pauseText = Label::createWithSystemFont("暂停", kFont, 18);
    pauseText->setTextColor(Color4B::WHITE);
    pauseText->setPosition(pauseSize.width * 0.5f, pauseSize.height * 0.5f);
    pauseCard->addChild(pauseText);
    auto pauseItem = MenuItemLabel::create(pauseCard, [this](Ref*) {
        if (screen_ != Screen::Playing) return;
        clearInput();
        session_.pause();
        paused_ = session_.state() == kitchen::SessionState::Paused;
        if (paused_) showPauseMenu();
    });
    pauseMenu_ = Menu::create(pauseItem, nullptr);
    pauseMenu_->setPosition(visible.width - 48, visible.height - 28);
    addChild(pauseMenu_, 10);
    screen_ = Screen::Playing;
    return true;
}

void KitchenScene::showPauseMenu() {
    screen_ = Screen::Paused;
    view_->render(session_.world(), makeHudData(), true, island_);
    addBackdrop("游戏已暂停", "游戏时间、订单和厨房加工均已暂停");
    const Size size = Director::getInstance()->getVisibleSize();
    auto menu = Menu::create(
        makeButton("继续游戏", [this](Ref*) { resumeGame(); }),
        makeButton("重新开始本关", [this](Ref*) { startLevel(currentLevelIndex_); }),
        makeButton("返回选关", [this](Ref*) { returnToLevelSelect(); }), nullptr);
    menu->alignItemsVerticallyWithPadding(14);
    menu->setPosition(size.width * 0.5f, size.height * 0.46f);
    overlay_->addChild(menu);
}

void KitchenScene::showResults() {
    screen_ = Screen::Results;
    if (pauseMenu_) {
        pauseMenu_->removeFromParent();
        pauseMenu_ = nullptr;
    }
    view_->setVisible(false);
    const bool passed = session_.reachedTarget();
    addBackdrop(passed ? "本关完成！" : "时间到", passed ? "恭喜达到目标分数" : "再练习一下，继续加油！");
    const Size size = Director::getInstance()->getVisibleSize();
    const std::string stats = "最终得分：" + std::to_string(resultScore_) + " / " +
        std::to_string(session_.level().targetScore) + "分\n成功订单：" +
        std::to_string(resultSuccesses_) + "    过期订单：" + std::to_string(resultExpired_);
    auto summary = makeLabel(stats, 20);
    summary->setPosition(size.width * 0.5f, size.height * 0.53f);
    overlay_->addChild(summary);
    auto menu = Menu::create(
        makeButton("再玩一次", [this](Ref*) { startLevel(currentLevelIndex_); }),
        makeButton("返回选关", [this](Ref*) { returnToLevelSelect(); }), nullptr);
    menu->alignItemsVerticallyWithPadding(14);
    menu->setPosition(size.width * 0.5f, size.height * 0.32f);
    overlay_->addChild(menu);
}

void KitchenScene::resumeGame() {
    clearInput();
    session_.resume();
    paused_ = session_.state() == kitchen::SessionState::Paused;
    if (!paused_) {
        screen_ = Screen::Playing;
        clearOverlay();
    }
}

void KitchenScene::returnToLevelSelect() {
    clearInput();
    session_.stop();
    paused_ = false;
    if (pauseMenu_) {
        pauseMenu_->removeFromParent();
        pauseMenu_ = nullptr;
    }
    showLevelSelect();
}

void KitchenScene::toggleFullscreen() {
    auto* view = static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
    if (!view) return;
    if (view->isFullscreen()) {
        const int width = windowedWidth_ > 0 ? windowedWidth_ : 1280;
        const int height = windowedHeight_ > 0 ? windowedHeight_ : 720;
        view->setWindowed(width, height);
    } else {
        glfwGetWindowSize(view->getWindow(), &windowedWidth_, &windowedHeight_);
        view->setFullscreen();
    }
}

KitchenHudData KitchenScene::makeHudData() const {
    KitchenHudData hud;
    hud.levelName = session_.level().name + "   连击 " + std::to_string(session_.comboStreak());
    hud.feedback = feedback_;
    hud.score = session_.score();
    hud.targetScore = session_.level().targetScore;
    hud.remaining = session_.remainingSeconds();
    for (const kitchen::ActiveOrder& order : session_.activeOrders()) {
        const kitchen::Recipe* recipe = session_.recipes().find(order.recipeId);
        if (!recipe) continue;
        KitchenHudOrder entry;
        entry.name = (order.takeaway ? "外带 · " : "堂食 · ") + recipe->displayName;
        entry.requirements = requirementText(*recipe);
        if (order.takeaway) entry.requirements += " → 打包";
        entry.remaining = order.remaining;
        entry.reward = recipe->score;
        hud.orders.push_back(entry);
    }
    return hud;
}

bool KitchenScene::windowFocused() const {
    auto view = static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
    return view && glfwGetWindowAttrib(view->getWindow(), GLFW_FOCUSED) == GLFW_TRUE;
}

void KitchenScene::press(Key key) {
    if (!windowFocused() || !pressed_.insert(key).second) return;
    if (key == Key::KEY_F11 && pressed_.count(Key::KEY_CTRL)) {
        toggleFullscreen();
        return;
    }
    if (screen_ == Screen::MainMenu) {
        if (key == Key::KEY_ENTER || key == Key::KEY_KP_ENTER || key == Key::KEY_SPACE) showLevelSelect();
        return;
    }
    if (screen_ == Screen::Instructions) {
        if (key == Key::KEY_ESCAPE) showMainMenu();
        return;
    }
    if (screen_ == Screen::LevelSelect) {
        if (key == Key::KEY_ESCAPE) showMainMenu();
        return;
    }
    if (screen_ == Screen::Paused) {
        if (key == Key::KEY_ESCAPE) resumeGame();
        return;
    }
    if (screen_ != Screen::Playing) return;
    if (key == Key::KEY_ESCAPE) {
        clearInput();
        session_.pause();
        paused_ = session_.state() == kitchen::SessionState::Paused;
        if (paused_) showPauseMenu();
        return;
    }
    if (key == Key::KEY_R) {
        startLevel(currentLevelIndex_);
        return;
    }
    if (key == Key::KEY_E && session_.state() == kitchen::SessionState::Running)
        session_.world().setInteractPressed(true);
}

void KitchenScene::release(Key key) {
    pressed_.erase(key);
    if (key == Key::KEY_E) session_.world().setInteractPressed(false);
}

void KitchenScene::update(float dt) {
    if (!windowFocused()) clearInput();
    if (screen_ == Screen::Playing && session_.state() == kitchen::SessionState::Running) {
        const auto down = [this](Key primary, Key alternative) {
            return pressed_.count(primary) || pressed_.count(alternative);
        };
        session_.world().setMovement(down(Key::KEY_D, Key::KEY_RIGHT_ARROW) - down(Key::KEY_A, Key::KEY_LEFT_ARROW),
                                     down(Key::KEY_W, Key::KEY_UP_ARROW) - down(Key::KEY_S, Key::KEY_DOWN_ARROW));
        const int expiredBefore = session_.expiredOrderCount();
        session_.update(dt);
        if (session_.expiredOrderCount() > expiredBefore) {
            feedback_ = "订单已过期，连击中断。";
            feedbackRemaining_ = 2.5f;
        }
        kitchen::InteractionResult result;
        if (session_.world().takeInteraction(result)) {
            const int comboReward = session_.takeComboReward();
            feedback_ = comboReward > 0
                ? "连续出餐 " + std::to_string(session_.comboStreak()) + " 单！+" +
                    std::to_string(comboReward) + " 分"
                : kitchenHint(result.hint);
            feedbackRemaining_ = 2.5f;
        }
        feedbackRemaining_ = std::max(0.0f, feedbackRemaining_ - dt);
        if (feedbackRemaining_ <= 0.0f) feedback_.clear();
        if (session_.state() == kitchen::SessionState::Finished) {
            resultScore_ = session_.score();
            resultSuccesses_ = session_.successfulOrderCount();
            resultExpired_ = session_.expiredOrderCount();
            clearInput();
            showResults();
        }
    }
    if (view_ && view_->isVisible() && session_.state() != kitchen::SessionState::NotStarted)
        view_->render(session_.world(), makeHudData(), paused_, island_);
}

void KitchenScene::clearInput() {
    pressed_.clear();
    if (session_.state() != kitchen::SessionState::NotStarted) session_.world().clearInput();
}

void KitchenScene::onExit() {
    clearInput();
    session_.stop();
    clearOverlay();
    Scene::onExit();
}
