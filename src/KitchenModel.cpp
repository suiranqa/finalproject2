#include "KitchenModel.h"
namespace kitchen {
Tile KitchenWorld::tile(int x, int y) const {
    if (x <= 0 || x >= Width-1 || y <= 0 || y >= Height-1) return Tile::Wall;
    return (x == 3 && y == 4) ? Tile::TomatoBox : Tile::Floor;
}
void KitchenWorld::step(int dx, int dy) {
    if (!((dx == 0 && (dy == 1 || dy == -1)) ||
          (dy == 0 && (dx == 1 || dx == -1)))) return;
    dx_ = dx; dy_ = dy;
    if (tile(x_+dx, y_+dy) == Tile::Floor) { x_ += dx; y_ += dy; }
}
const char* KitchenWorld::interact() {
    if (tile(x_+dx_, y_+dy_) != Tile::TomatoBox) return "Face the tomato box.";
    if (holding_) return "Hands full.";
    holding_ = true;
    return "Picked up one raw tomato.";
}
SubmitResult GameSession::submitPlate(const PlateData& plate) {
    if (plate.ingredients.size() != 2) return SubmitResult::InvalidDish;
    int tomato = 0, lettuce = 0;
    for (const IngredientData& i : plate.ingredients) {
        if (i.state != State::Chopped) return SubmitResult::InvalidDish;
        if (i.type == Ingredient::Tomato) ++tomato;
        if (i.type == Ingredient::Lettuce) ++lettuce;
    }
    if (tomato != 1 || lettuce != 1) return SubmitResult::InvalidDish;
    if (!pending_) return SubmitResult::NoMatchingOrder;
    pending_ = false; score_ += 60;
    return SubmitResult::Success;
}
}
