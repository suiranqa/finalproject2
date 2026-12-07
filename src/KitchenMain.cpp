#include "KitchenScene.h"
#include <windows.h>
class KitchenApplication : public cocos2d::Application {
public:
    bool applicationDidFinishLaunching() override {
        auto director = cocos2d::Director::getInstance();
        auto view = cocos2d::GLViewImpl::createWithRect("Timed Kitchen", cocos2d::Rect(0,0,960,540));
        if (!view) return false;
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
int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int) { KitchenApplication app; return app.run(); }
