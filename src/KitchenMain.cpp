#include "KitchenScene.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
class KitchenApplication : public cocos2d::Application {
public:
    bool applicationDidFinishLaunching() override {
        auto director = cocos2d::Director::getInstance();
        auto view = cocos2d::GLViewImpl::createWithRect(
            "Timed Kitchen", cocos2d::Rect(0, 0, 960, 540), 1.0f, true);
        if (!view) return false;
        const cocos2d::Size monitor = view->getMonitorSize();
        const float monitorWidth = monitor.width > 0 ? monitor.width : 1280.0f;
        const float monitorHeight = monitor.height > 0 ? monitor.height : 720.0f;
        const float scale = std::min(monitorWidth / 16.0f, monitorHeight / 9.0f) * 0.85f;
        const int windowWidth = static_cast<int>(std::round(std::min(scale, 100.0f))) * 16;
        const int windowHeight = windowWidth * 9 / 16;
        view->setWindowed(windowWidth, windowHeight);
        director->setOpenGLView(view);
        view->setDesignResolutionSize(1280,720,ResolutionPolicy::SHOW_ALL);
        director->setAnimationInterval(1.0/60.0);
        auto scene=KitchenScene::create();
        if (!scene) return false;
        director->runWithScene(scene); return true;
    }
    void applicationDidEnterBackground() override {
        auto director = cocos2d::Director::getInstance();
        if (auto scene = dynamic_cast<KitchenScene*>(director->getRunningScene())) scene->clearInput();
        director->stopAnimation();
    }
    void applicationWillEnterForeground() override { cocos2d::Director::getInstance()->startAnimation(); }
};
int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int) {
    KitchenApplication app;
    return app.run();
}
