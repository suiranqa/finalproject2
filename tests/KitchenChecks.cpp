#include "KitchenModel.h"
#include <iostream>
#include <string>
#define REQUIRE(x) do { if (!(x)) {std::cerr << "Failed line " << __LINE__ << ": " #x << '\n'; return 1;} } while(false)
int main() {
    using namespace kitchen;
    KitchenWorld world;
    world.interact(); REQUIRE(!world.holdingTomato());
    world.step(0,1); world.step(0,1);
    REQUIRE(world.x()==3 && world.y()==3);
    world.interact(); REQUIRE(world.holdingTomato());
    REQUIRE(std::string(world.interact())=="Hands full.");
    for(int i=0;i<20;++i) world.step(-1,0);
    REQUIRE(world.x()==1);
    GameSession s;
    PlateData p;
    p.ingredients.push_back({Ingredient::Lettuce,State::Chopped,true});
    REQUIRE(s.submitPlate(p)==SubmitResult::InvalidDish && s.score()==0);
    p.ingredients.push_back({Ingredient::Tomato,State::Raw,false});
    REQUIRE(s.submitPlate(p)==SubmitResult::InvalidDish && s.hasSaladOrder());
    p.ingredients[1]={Ingredient::Tomato,State::Chopped,true};
    REQUIRE(s.submitPlate(p)==SubmitResult::Success && s.score()==60);
    REQUIRE(s.submitPlate(p)==SubmitResult::NoMatchingOrder && s.score()==60);
    return 0;
}
