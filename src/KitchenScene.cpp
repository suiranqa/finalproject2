#include "KitchenScene.h"
using namespace cocos2d;
bool KitchenScene::init() {
    if (!Scene::init()) return false;
    board_ = DrawNode::create(); addChild(board_);
    status_ = Label::createWithSystemFont("", "Arial", 23);
    status_->setAnchorPoint(Vec2(0,1)); status_->setPosition(50,680); addChild(status_);
    auto controls = EventListenerKeyboard::create();
    typedef EventKeyboard::KeyCode Key;
    controls->onKeyPressed = [this](Key key, Event*) {
        if (!pressed_.insert(key).second) return;
        switch(key) {
        case Key::KEY_W: case Key::KEY_UP_ARROW: world_.step(0,1); break;
        case Key::KEY_S: case Key::KEY_DOWN_ARROW: world_.step(0,-1); break;
        case Key::KEY_A: case Key::KEY_LEFT_ARROW: world_.step(-1,0); break;
        case Key::KEY_D: case Key::KEY_RIGHT_ARROW: world_.step(1,0); break;
        case Key::KEY_E: feedback_ = world_.interact(); break;
        case Key::KEY_R: world_=kitchen::KitchenWorld(); session_=kitchen::GameSession(); feedback_="Kitchen reset."; break;
        default: return;
        }
        paint();
    };
    controls->onKeyReleased = [this](Key key, Event*) { pressed_.erase(key); };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(controls,this);
    paint(); return true;
}
void KitchenScene::paint() {
    board_->clear();
    const float cell=60, left=330, base=70;
    for(int y=0;y<world_.Height;++y) for(int x=0;x<world_.Width;++x) {
        const kitchen::Tile t=world_.tile(x,y);
        const Color4F c=t==kitchen::Tile::Wall ? Color4F(.2f,.3f,.35f,1) :
            t==kitchen::Tile::TomatoBox ? Color4F(.88f,.27f,.21f,1) : Color4F(.79f,.83f,.71f,1);
        Vec2 p(left+x*cell,base+y*cell);
        board_->drawSolidRect(p+Vec2(1,1),p+Vec2(cell-1,cell-1),c);
    }
    Vec2 pos(left+(world_.x()+.5f)*cell,base+(world_.y()+.5f)*cell);
    board_->drawSolidCircle(pos,19,0,32,Color4F(.12f,.47f,.8f,1));
    if(world_.holdingTomato()) board_->drawSolidCircle(pos+Vec2(14,12),8,0,20,Color4F(1,.22f,.16f,1));
    status_->setString(std::string("TIMED KITCHEN   |   Starter room\nOrder: Salad  (chopped tomato + chopped lettuce)   |   Score: ")+
        std::to_string(session_.score())+"\nWASD / arrows: step     E: interact     R: reset\n"+feedback_);
}
