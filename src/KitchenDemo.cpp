#include "KitchenDemo.h"

namespace kitchen {
namespace {

struct Recipe {
    const char* name;
    std::vector<IngredientData> ingredients;
};

const Recipe recipes[] = {
    {"Salad", {{Ingredient::Tomato, State::Chopped, true}, {Ingredient::Lettuce, State::Chopped, true}}},
    {"Steak", {{Ingredient::Meat, State::Cooked, false}}},
    {"Tomato & meat", {{Ingredient::Tomato, State::Chopped, true}, {Ingredient::Meat, State::Cooked, true}}}
};

bool matches(const IngredientData& actual, const IngredientData& expected) {
    return actual.type == expected.type && actual.state == expected.state &&
           (actual.type != Ingredient::Meat || actual.wasChopped == expected.wasChopped);
}

bool fits(const PlateData& plate, const Recipe& recipe) {
    if (plate.ingredients.size() > recipe.ingredients.size()) return false;
    bool used[2] = {};
    for (const auto& ingredient : plate.ingredients) {
        bool found = false;
        for (std::size_t i = 0; i < recipe.ingredients.size(); ++i) {
            if (!used[i] && matches(ingredient, recipe.ingredients[i])) {
                used[i] = found = true;
                break;
            }
        }
        if (!found) return false;
    }
    return true;
}

const Recipe* identify(const PlateData& plate) {
    for (const auto& recipe : recipes) {
        if (plate.ingredients.size() == recipe.ingredients.size() && fits(plate, recipe)) return &recipe;
    }
    return nullptr;
}

} // namespace

KitchenConfig demoKitchen(bool island) {
    KitchenConfig config;
    using S = StationType;
    using I = Ingredient;
    if (!island) {
        config.stations = {
            {1, S::Supply, {2, 7}, I::Tomato}, {2, S::Supply, {4, 7}, I::Lettuce},
            {3, S::Supply, {6, 7}, I::Meat}, {4, S::Chop, {8, 7}}, {5, S::Heat, {10, 7}},
            {6, S::Plate, {12, 7}}, {7, S::Serve, {13, 4}}, {8, S::Trash, {2, 2}},
            {9, S::Counter, {6, 4}}, {10, S::Counter, {7, 4}}
        };
    } else {
        config.spawn = {3, 2};
        config.walls = {{7, 3}, {8, 3}, {7, 4}, {8, 4}, {7, 5}, {8, 5}};
        config.stations = {
            {1, S::Supply, {2, 7}, I::Tomato}, {2, S::Supply, {3, 7}, I::Lettuce},
            {3, S::Supply, {13, 7}, I::Meat}, {4, S::Chop, {4, 7}}, {5, S::Heat, {13, 5}},
            {6, S::Plate, {10, 2}}, {7, S::Serve, {13, 2}}, {8, S::Trash, {2, 3}},
            {9, S::Counter, {10, 4}}, {10, S::Counter, {11, 4}}
        };
    }
    return config;
}

KitchenRules demoRules() {
    KitchenRules rules;
    rules.canAppend = [](const PlateData& plate, const IngredientData& ingredient) {
        PlateData candidate = plate;
        candidate.ingredients.push_back(ingredient);
        for (const auto& recipe : recipes) {
            if (fits(candidate, recipe)) return true;
        }
        return false;
    };
    rules.identify = [](const PlateData& plate) {
        const auto* recipe = identify(plate);
        return recipe ? std::string(recipe->name) : std::string{};
    };
    rules.submit = [](const PlateData& plate) {
        for (const auto& ingredient : plate.ingredients) {
            if (ingredient.state == State::Burnt) return SubmitResult::Burnt;
        }
        if (identify(plate)) return SubmitResult::Success;
        for (const auto& recipe : recipes) {
            if (fits(plate, recipe)) return SubmitResult::IncompleteDish;
        }
        return SubmitResult::InvalidDish;
    };
    return rules;
}

} // namespace kitchen
