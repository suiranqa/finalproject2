#include "KitchenScene.h"
#include "KitchenDemo.h"

using namespace cocos2d;

bool KitchenScene::init() {
    if (!Scene::init()) return false;
    view_ = KitchenView::create();
    if (!view_) return false;
    addChild(view_);
    world_.bindRules(kitchen::demoRules());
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
    if (!world_.load(kitchen::demoKitchen(island), error)) {
        feedback_ = error;
        CCLOG("%s", error.c_str());
        return false;
    }
    clearInput();
    island_ = island;
    paused_ = false;
    feedback_ = "Collect ingredients, use the workstations, then take a dish to Serve.";
    view_->configure(world_);
    view_->render(world_, feedback_, paused_, island_);
    return true;
}

bool KitchenScene::windowFocused() const {
    auto view = static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView());
    return view && glfwGetWindowAttrib(view->getWindow(), GLFW_FOCUSED) == GLFW_TRUE;
}

void KitchenScene::press(Key key) {
    if (!windowFocused() || !pressed_.insert(key).second) return;
    if (paused_ && key != Key::KEY_ESCAPE) return;
    switch (key) {
    case Key::KEY_ESCAPE:
        paused_ = !paused_;
        world_.setPaused(paused_);
        clearInput();
        break;
    case Key::KEY_1: loadLayout(false); break;
    case Key::KEY_2: loadLayout(true); break;
    case Key::KEY_R: loadLayout(island_); break;
    case Key::KEY_E:
        if (!paused_) world_.setInteractPressed(true);
        break;
    default: break;
    }
}

void KitchenScene::release(Key key) {
    pressed_.erase(key);
    if (key == Key::KEY_E) world_.setInteractPressed(false);
}

void KitchenScene::update(float dt) {
    if (!windowFocused()) clearInput();
    else if (!paused_) {
        const auto down = [this](Key primary, Key alternative) {
            return pressed_.count(primary) || pressed_.count(alternative);
        };
        world_.setMovement(down(Key::KEY_D, Key::KEY_RIGHT_ARROW) - down(Key::KEY_A, Key::KEY_LEFT_ARROW),
                           down(Key::KEY_W, Key::KEY_UP_ARROW) - down(Key::KEY_S, Key::KEY_DOWN_ARROW));
        world_.update(dt);
        kitchen::InteractionResult result;
        if (world_.takeInteraction(result)) feedback_ = kitchenHint(result.hint);
    }
    view_->render(world_, feedback_, paused_, island_);
}

void KitchenScene::clearInput() {
    pressed_.clear();
    world_.clearInput();
}

void KitchenScene::onExit() {
    clearInput();
    world_.stop();
    Scene::onExit();
}
