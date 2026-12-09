#include "KitchenScene.h"

using namespace cocos2d;

bool KitchenScene::init() {
    if (!Scene::init()) return false;
    view_ = KitchenView::create();
    if (!view_) return false;
    addChild(view_);
    if (!loadLayout(false)) return false;

    auto controls = EventListenerKeyboard::create();
    controls->onKeyPressed = [this](Key key, Event*) { press(key); };
    controls->onKeyReleased = [this](Key key, Event*) { release(key); };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(controls, this);
    scheduleUpdate();
    return true;
}

bool KitchenScene::loadLayout(bool island) {
    std::string error;
    const std::vector<kitchen::LevelConfig> levels = kitchen::makeDefaultLevels();
    const std::size_t levelIndex = island ? 1 : 0;
    if (levelIndex >= levels.size() || !session_.start(levels[levelIndex], error)) {
        feedback_ = error;
        CCLOG("%s", error.c_str());
        return false;
    }
    clearInput();
    island_ = island;
    paused_ = false;
    feedback_ = "Prepare dishes requested by the active orders.";
    view_->configure(session_.world());
    view_->render(session_.world(), feedback_, paused_, island_);
    return true;
}

bool KitchenScene::windowFocused() const {
    auto view = static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
    return view && glfwGetWindowAttrib(view->getWindow(), GLFW_FOCUSED) == GLFW_TRUE;
}

void KitchenScene::press(Key key) {
    if (!windowFocused() || !pressed_.insert(key).second) return;
    switch (key) {
    case Key::KEY_ESCAPE:
        if (paused_) session_.resume();
        else session_.pause();
        paused_ = session_.state() == kitchen::SessionState::Paused;
        clearInput();
        break;
    case Key::KEY_1: loadLayout(false); break;
    case Key::KEY_2: loadLayout(true); break;
    case Key::KEY_R: loadLayout(island_); break;
    case Key::KEY_E:
        if (!paused_ && session_.state() == kitchen::SessionState::Running)
            session_.world().setInteractPressed(true);
        break;
    default: break;
    }
}

void KitchenScene::release(Key key) {
    pressed_.erase(key);
    if (key == Key::KEY_E) session_.world().setInteractPressed(false);
}

void KitchenScene::update(float dt) {
    if (!windowFocused()) clearInput();
    else if (!paused_) {
        const auto down = [this](Key primary, Key alternative) {
            return pressed_.count(primary) || pressed_.count(alternative);
        };
        if (session_.state() == kitchen::SessionState::Running) {
            session_.world().setMovement(down(Key::KEY_D, Key::KEY_RIGHT_ARROW) - down(Key::KEY_A, Key::KEY_LEFT_ARROW),
                                         down(Key::KEY_W, Key::KEY_UP_ARROW) - down(Key::KEY_S, Key::KEY_DOWN_ARROW));
        }
        session_.update(dt);
        kitchen::InteractionResult result;
        if (session_.world().takeInteraction(result)) feedback_ = kitchenHint(result.hint);
    }

    std::string status = feedback_;
    if (session_.state() == kitchen::SessionState::Running) {
        status = "Score " + std::to_string(session_.score()) + "/" +
                 std::to_string(session_.level().targetScore) + "  Time " +
                 std::to_string(static_cast<int>(session_.remainingSeconds() + 0.5f)) + "s  Orders:";
        for (const kitchen::ActiveOrder& order : session_.activeOrders()) {
            const kitchen::Recipe* recipe = session_.recipes().find(order.recipeId);
            if (recipe) status += " " + recipe->displayName;
        }
        if (!feedback_.empty()) status += "  |  " + feedback_;
    } else if (session_.state() == kitchen::SessionState::Finished) {
        status = std::string("Time is up.  ") +
                 (session_.reachedTarget() ? "Target reached.  " : "Target not reached.  ") +
                 "Score " + std::to_string(session_.score()) + ". Press R to retry.";
    }
    view_->render(session_.world(), status, paused_, island_);
}

void KitchenScene::clearInput() {
    pressed_.clear();
    session_.world().clearInput();
}

void KitchenScene::onExit() {
    clearInput();
    session_.stop();
    Scene::onExit();
}
