#pragma once
#include <vector>
namespace kitchen {
enum class Ingredient { Tomato, Lettuce, Meat };
enum class State { Raw, Chopped, Cooked, Burnt };
struct IngredientData { Ingredient type; State state; bool wasChopped; };
struct PlateData { std::vector<IngredientData> ingredients; };
enum class Tile { Floor, Wall, TomatoBox };
enum class SubmitResult { Success, InvalidDish, NoMatchingOrder, NotRunning };
class KitchenWorld {
public:
    static const int Width = 10, Height = 7;
    int x() const { return x_; }
    int y() const { return y_; }
    bool holdingTomato() const { return holding_; }
    Tile tile(int x, int y) const;
    void step(int dx, int dy);
    const char* interact();
private:
    int x_ = 3, y_ = 2, dx_ = 0, dy_ = 1;
    bool holding_ = false;
};
// B's first integration fixture: one active salad order.
class GameSession {
public:
    SubmitResult submitPlate(const PlateData& plate);
    int score() const { return score_; }
    bool hasSaladOrder() const { return pending_; }
private:
    int score_ = 0;
    bool pending_ = true;
};
}
