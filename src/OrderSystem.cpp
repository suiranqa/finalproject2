#include "OrderSystem.h"

#include <algorithm>
#include <cmath>

namespace kitchen {
namespace {

const float kTimeEpsilon = 0.000001f;

// Level entries use "to-go/" to request a packed version of an existing dish.
ActiveOrder decodeOrder(const std::string& key) {
    ActiveOrder order;
    order.takeaway = key.compare(0, 6, "to-go/") == 0;
    order.recipeId = order.takeaway ? key.substr(6) : key;
    return order;
}

bool sameIngredient(const IngredientData& actual, const IngredientData& required) {
    if (actual.type != required.type || actual.state != required.state) {
        return false;
    }

    // Only meat recipes distinguish whether the meat was chopped beforehand.
    return actual.type != Ingredient::Meat || actual.wasChopped == required.wasChopped;
}

KitchenConfig makeHomeKitchen() {
    KitchenConfig kitchen;
    using S = StationType;
    using I = Ingredient;
    kitchen.spawn = {7, 2};
    kitchen.stations = {
        {1, S::Supply, {2, 7}, I::Tomato}, {2, S::Supply, {4, 7}, I::Lettuce},
        {3, S::Supply, {6, 7}, I::Meat}, {4, S::Chop, {8, 7}},
        {5, S::Heat, {10, 7}}, {6, S::Plate, {12, 7}},
        {7, S::Serve, {13, 4}}, {8, S::Trash, {2, 2}},
        {9, S::Counter, {6, 4}}, {10, S::Counter, {7, 4}},
        {11, S::Blender, {9, 4}}
    };
    return kitchen;
}

KitchenConfig makeIslandKitchen() {
    KitchenConfig kitchen;
    using S = StationType;
    using I = Ingredient;
    kitchen.spawn = {3, 2};
    kitchen.walls = {{7, 3}, {8, 3}, {7, 4}, {8, 4}, {7, 5}, {8, 5}};
    kitchen.stations = {
        {1, S::Supply, {2, 7}, I::Tomato}, {2, S::Supply, {3, 7}, I::Lettuce},
        {3, S::Supply, {13, 7}, I::Meat}, {4, S::Chop, {4, 7}},
        {5, S::Heat, {13, 5}}, {6, S::Plate, {10, 2}},
        {7, S::Serve, {13, 2}}, {8, S::Trash, {2, 3}},
        {9, S::Counter, {10, 4}}, {10, S::Counter, {11, 4}},
        {12, S::Packing, {12, 2}}
    };
    return kitchen;
}

} // namespace

RecipeBook::RecipeBook() {
    recipes_.push_back({
        "salad", "番茄生菜沙拉",
        {{Ingredient::Tomato, State::Chopped, true},
         {Ingredient::Lettuce, State::Chopped, true}},
        60, 60.0f, "番茄和生菜分别切碎后装盘。"
    });
    recipes_.push_back({
        "steak", "煎牛排",
        {{Ingredient::Meat, State::Cooked, false}},
        50, 55.0f, "未切配的牛肉直接加热至熟。"
    });
    recipes_.push_back({
        "tomato_meat", "番茄牛肉拼盘",
        {{Ingredient::Tomato, State::Chopped, true},
         {Ingredient::Meat, State::Cooked, true}},
        90, 80.0f, "番茄切碎；牛肉先切配再加热。"
    });
    recipes_.push_back({
        "tomato_puree_soup", "番茄泥浓汤",
        {{Ingredient::Tomato, State::Pureed, true}},
        70, 60.0f, "番茄先切配，再放入搅拌台加工成番茄泥并装盘。"
    });
}

const Recipe* RecipeBook::find(const std::string& recipeId) const {
    for (const Recipe& recipe : recipes_) {
        if (recipe.id == recipeId) {
            return &recipe;
        }
    }
    return nullptr;
}

bool RecipeBook::fitsPartial(const PlateData& plate, const Recipe& recipe) const {
    if (plate.ingredients.size() > recipe.requirements.size()) {
        return false;
    }

    std::vector<bool> used(recipe.requirements.size(), false);
    for (const IngredientData& ingredient : plate.ingredients) {
        bool found = false;
        for (std::size_t i = 0; i < recipe.requirements.size(); ++i) {
            if (!used[i] && sameIngredient(ingredient, recipe.requirements[i])) {
                used[i] = true;
                found = true;
                break;
            }
        }
        if (!found) {
            return false;
        }
    }
    return true;
}

bool RecipeBook::exactlyMatches(const PlateData& plate, const Recipe& recipe) const {
    return plate.ingredients.size() == recipe.requirements.size() &&
           fitsPartial(plate, recipe);
}

const Recipe* RecipeBook::identify(const PlateData& plate) const {
    for (const Recipe& recipe : recipes_) {
        if (exactlyMatches(plate, recipe)) {
            return &recipe;
        }
    }
    return nullptr;
}

bool RecipeBook::canAppend(const PlateData& plate, const IngredientData& ingredient) const {
    if (ingredient.state == State::Burnt) {
        return false;
    }

    PlateData candidate = plate;
    candidate.ingredients.push_back(ingredient);
    for (const Recipe& recipe : recipes_) {
        if (candidate.ingredients.size() < recipe.requirements.size() &&
            fitsPartial(candidate, recipe)) {
            return true;
        }
        if (exactlyMatches(candidate, recipe)) {
            return true;
        }
    }
    return false;
}

SubmitResult RecipeBook::validate(const PlateData& plate, std::string* recipeId) const {
    for (const IngredientData& ingredient : plate.ingredients) {
        if (ingredient.state == State::Burnt) {
            return SubmitResult::Burnt;
        }
    }

    if (const Recipe* recipe = identify(plate)) {
        if (recipeId) {
            *recipeId = recipe->id;
        }
        return SubmitResult::Success;
    }

    for (const Recipe& recipe : recipes_) {
        if (!plate.ingredients.empty() && fitsPartial(plate, recipe)) {
            return SubmitResult::IncompleteDish;
        }
    }
    return SubmitResult::InvalidDish;
}

bool OrderManager::reset(const std::vector<std::string>& initialOrders,
                         const std::vector<std::string>& repeatingSequence,
                         float spawnInterval,
                         std::size_t maxActiveOrders,
                         const RecipeBook& recipes,
                         std::string& error) {
    if (maxActiveOrders == 0) {
        error = "Maximum active orders must be greater than zero.";
        return false;
    }
    if (!repeatingSequence.empty() && (!std::isfinite(spawnInterval) || spawnInterval <= kTimeEpsilon)) {
        error = "Order spawn interval must be greater than zero.";
        return false;
    }
    if (initialOrders.size() > maxActiveOrders) {
        error = "Initial order count exceeds the active order limit.";
        return false;
    }

    for (const std::string& id : initialOrders) {
        if (!recipes.find(decodeOrder(id).recipeId)) {
            error = "Unknown initial recipe ID: " + id;
            return false;
        }
    }
    for (const std::string& id : repeatingSequence) {
        if (!recipes.find(decodeOrder(id).recipeId)) {
            error = "Unknown repeating recipe ID: " + id;
            return false;
        }
    }

    activeOrders_.clear();
    repeatingSequence_ = repeatingSequence;
    sequencePosition_ = 0;
    maxActiveOrders_ = maxActiveOrders;
    spawnInterval_ = spawnInterval;
    untilNextSpawn_ = spawnInterval;
    nextOrderId_ = 1;
    expiredCount_ = 0;
    error.clear();

    for (const std::string& id : initialOrders) {
        ActiveOrder order = decodeOrder(id);
        order.id = nextOrderId_++;
        order.remaining = recipes.find(order.recipeId)->orderDuration;
        activeOrders_.push_back(order);
    }
    return true;
}

void OrderManager::removeExpired() {
    for (std::vector<ActiveOrder>::iterator it = activeOrders_.begin();
         it != activeOrders_.end();) {
        if (it->remaining <= kTimeEpsilon) {
            it = activeOrders_.erase(it);
            ++expiredCount_;
        } else {
            ++it;
        }
    }
}

void OrderManager::trySpawn(const RecipeBook& recipes) {
    if (repeatingSequence_.empty() || activeOrders_.size() >= maxActiveOrders_) {
        return;
    }

    ActiveOrder order = decodeOrder(repeatingSequence_[sequencePosition_]);
    const auto& recipeId = order.recipeId;
    const Recipe* recipe = recipes.find(recipeId);
    if (!recipe) {
        return;
    }

    order.id = nextOrderId_++;
    order.remaining = recipe->orderDuration;
    activeOrders_.push_back(order);
    sequencePosition_ = (sequencePosition_ + 1) % repeatingSequence_.size();
}

void OrderManager::update(float dt, const RecipeBook& recipes, bool stopSpawnsAtEnd) {
    float timeLeft = std::max(0.0f, dt);
    if (repeatingSequence_.empty()) {
        for (ActiveOrder& order : activeOrders_) {
            order.remaining -= timeLeft;
        }
        removeExpired();
        return;
    }
    while (timeLeft > kTimeEpsilon) {
        removeExpired();

        float step = std::min(timeLeft, untilNextSpawn_);
        for (const ActiveOrder& order : activeOrders_) {
            step = std::min(step, order.remaining);
        }
        if (step <= kTimeEpsilon) {
            removeExpired();
            if (untilNextSpawn_ <= kTimeEpsilon) {
                if (!(stopSpawnsAtEnd && timeLeft <= kTimeEpsilon)) trySpawn(recipes);
                untilNextSpawn_ = spawnInterval_;
                continue;
            }
            break;
        }

        for (ActiveOrder& order : activeOrders_) {
            order.remaining -= step;
        }
        untilNextSpawn_ -= step;
        timeLeft -= step;

        // At a shared event time, expire orders before attempting to spawn.
        removeExpired();
        if (untilNextSpawn_ <= kTimeEpsilon) {
            if (!(stopSpawnsAtEnd && timeLeft <= kTimeEpsilon)) trySpawn(recipes);
            untilNextSpawn_ = spawnInterval_;
        }
    }
}

int OrderManager::fulfillOldest(const std::string& recipeId, bool packed) {
    for (std::vector<ActiveOrder>::iterator it = activeOrders_.begin();
         it != activeOrders_.end(); ++it) {
        if (it->recipeId == recipeId && it->takeaway == packed && it->remaining > kTimeEpsilon) {
            const int fulfilledId = it->id;
            activeOrders_.erase(it);
            return fulfilledId;
        }
    }
    return 0;
}

KitchenRules OrderSession::makeRules() {
    KitchenRules rules;
    rules.canAppend = [this](const PlateData& plate, const IngredientData& ingredient) {
        return recipes_.canAppend(plate, ingredient);
    };
    rules.identify = [this](const PlateData& plate) {
        const Recipe* recipe = recipes_.identify(plate);
        return recipe ? recipe->displayName : std::string{};
    };
    rules.submit = [this](const PlateData& plate) {
        return submit(plate);
    };
    return rules;
}

bool OrderSession::start(const LevelConfig& level, std::string& error) {
    if (level.durationSeconds <= 0.0f) {
        error = "Level duration must be greater than zero.";
        return false;
    }
    if (level.targetScore < 0) {
        error = "Target score cannot be negative.";
        return false;
    }

    const auto isTakeaway = [](const std::string& key) { return decodeOrder(key).takeaway; };
    if ((std::any_of(level.initialOrders.begin(), level.initialOrders.end(), isTakeaway) ||
         std::any_of(level.repeatingOrderSequence.begin(), level.repeatingOrderSequence.end(), isTakeaway)) &&
        std::none_of(level.kitchen.stations.begin(), level.kitchen.stations.end(),
                     [](const StationConfig& s) { return s.type == StationType::Packing; })) {
        error = "Takeaway orders require a packing station.";
        return false;
    }

    OrderManager newOrders;
    if (!newOrders.reset(level.initialOrders, level.repeatingOrderSequence,
                         level.orderSpawnInterval, level.maxActiveOrders,
                         recipes_, error)) {
        return false;
    }
    if (!world_.load(level.kitchen, error)) {
        return false;
    }

    level_ = level;
    orders_ = newOrders;
    score_ = 0;
    successfulOrderCount_ = 0;
    comboStreak_ = 0;
    comboBonusScore_ = 0;
    pendingComboReward_ = 0;
    remainingSeconds_ = level.durationSeconds;
    state_ = SessionState::Running;
    world_.bindRules(makeRules());
    error.clear();
    return true;
}

void OrderSession::stop() {
    world_.stop();
    state_ = SessionState::NotStarted;
}

void OrderSession::pause() {
    if (state_ != SessionState::Running) return;
    world_.setPaused(true);
    state_ = SessionState::Paused;
}

void OrderSession::resume() {
    if (state_ != SessionState::Paused) return;
    world_.setPaused(false);
    state_ = SessionState::Running;
}

void OrderSession::update(float dt) {
    if (state_ != SessionState::Running) {
        return;
    }

    const float frameTime = std::max(0.0f, dt);
    if (frameTime <= kTimeEpsilon) return;

    const bool reachesLevelEnd = frameTime >= remainingSeconds_;
    const float elapsed = std::min(frameTime, remainingSeconds_);
    const int expiredBefore = orders_.expiredCount();
    orders_.update(elapsed, recipes_, reachesLevelEnd);
    if (orders_.expiredCount() > expiredBefore) {
        comboStreak_ = 0;
        pendingComboReward_ = 0;
    }
    remainingSeconds_ = std::max(0.0f, remainingSeconds_ - elapsed);

    if (reachesLevelEnd) {
        // Advance only the playable part of this frame and discard queued input.
        world_.finish(elapsed);
        state_ = SessionState::Finished;
        return;
    }

    world_.update(elapsed);
}

SubmitResult OrderSession::submit(const PlateData& plate) {
    if (state_ != SessionState::Running) {
        return SubmitResult::NotRunning;
    }

    std::string recipeId;
    const SubmitResult validation = recipes_.validate(plate, &recipeId);
    if (validation != SubmitResult::Success) {
        comboStreak_ = 0;
        pendingComboReward_ = 0;
        return validation;
    }

    const int orderId = orders_.fulfillOldest(recipeId, plate.packed);
    if (orderId == 0) {
        comboStreak_ = 0;
        pendingComboReward_ = 0;
        for (const auto& order : orders_.activeOrders()) {
            if (order.recipeId == recipeId)
                return plate.packed ? SubmitResult::NeedsUnpacking : SubmitResult::NeedsPacking;
        }
        return SubmitResult::NoMatchingOrder;
    }

    const Recipe* recipe = recipes_.find(recipeId);
    if (!recipe) {
        return SubmitResult::InvalidDish;
    }
    score_ += recipe->score;
    ++successfulOrderCount_;
    ++comboStreak_;
    if (comboStreak_ % 3 == 0) {
        score_ += 20;
        comboBonusScore_ += 20;
        pendingComboReward_ += 20;
    }
    return SubmitResult::Success;
}

int OrderSession::takeComboReward() {
    const int reward = pendingComboReward_;
    pendingComboReward_ = 0;
    return reward;
}

std::vector<LevelConfig> makeDefaultLevels() {
    std::vector<LevelConfig> levels;

    LevelConfig home;
    home.id = "home_kitchen";
    home.name = "家用厨房";
    home.kitchen = makeHomeKitchen();
    home.durationSeconds = 180.0f;
    home.targetScore = 240;
    home.initialOrders = {"salad", "steak", "tomato_puree_soup"};
    home.repeatingOrderSequence = {"salad", "steak", "tomato_meat", "tomato_puree_soup"};
    home.orderSpawnInterval = 18.0f;
    home.maxActiveOrders = 3;
    levels.push_back(home);

    LevelConfig island;
    island.id = "island_kitchen";
    island.name = "岛屿厨房";
    island.kitchen = makeIslandKitchen();
    island.durationSeconds = 210.0f;
    island.targetScore = 330;
    island.initialOrders = {"tomato_meat", "to-go/salad"};
    island.repeatingOrderSequence = {"tomato_meat", "salad", "to-go/steak", "to-go/salad"};
    island.orderSpawnInterval = 15.0f;
    island.maxActiveOrders = 3;
    levels.push_back(island);

    return levels;
}

} // namespace kitchen

