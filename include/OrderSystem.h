#pragma once

#include "KitchenModel.h"

#include <cstddef>
#include <string>
#include <vector>

namespace kitchen {

struct Recipe {
    std::string id;
    std::string displayName;
    std::vector<IngredientData> requirements;
    int score = 0;
    float orderDuration = 0.0f;
    std::string instructions;
};

class RecipeBook {
public:
    RecipeBook();

    const Recipe* find(const std::string& recipeId) const;
    const Recipe* identify(const PlateData& plate) const;
    bool canAppend(const PlateData& plate, const IngredientData& ingredient) const;

    // Returns Burnt, Success, IncompleteDish, or InvalidDish.
    SubmitResult validate(const PlateData& plate, std::string* recipeId = nullptr) const;

    const std::vector<Recipe>& recipes() const { return recipes_; }

private:
    bool fitsPartial(const PlateData& plate, const Recipe& recipe) const;
    bool exactlyMatches(const PlateData& plate, const Recipe& recipe) const;

    std::vector<Recipe> recipes_;
};

struct ActiveOrder {
    int id = 0;
    std::string recipeId;
    float remaining = 0.0f;
    bool takeaway = false;
};

class OrderManager {
public:
    bool reset(const std::vector<std::string>& initialOrders,
               const std::vector<std::string>& repeatingSequence,
               float spawnInterval,
               std::size_t maxActiveOrders,
               const RecipeBook& recipes,
               std::string& error);

    // Advances each order independently and attempts one spawn per interval.
    // stopSpawnsAtEnd prevents a spawn exactly at a level's final timestamp.
    void update(float dt, const RecipeBook& recipes, bool stopSpawnsAtEnd = false);

    // Removes the oldest live matching order. Returns its ID, or 0 if none matches.
    int fulfillOldest(const std::string& recipeId, bool packed = false);

    const std::vector<ActiveOrder>& activeOrders() const { return activeOrders_; }
    int expiredCount() const { return expiredCount_; }

private:
    void trySpawn(const RecipeBook& recipes);
    void removeExpired();

    std::vector<ActiveOrder> activeOrders_;
    std::vector<std::string> repeatingSequence_;
    std::size_t sequencePosition_ = 0;
    std::size_t maxActiveOrders_ = 0;
    float spawnInterval_ = 0.0f;
    float untilNextSpawn_ = 0.0f;
    int nextOrderId_ = 1;
    int expiredCount_ = 0;
};

struct LevelConfig {
    std::string id;
    std::string name;
    KitchenConfig kitchen;
    float durationSeconds = 0.0f;
    int targetScore = 0;
    std::vector<std::string> initialOrders;
    std::vector<std::string> repeatingOrderSequence;
    float orderSpawnInterval = 0.0f;
    std::size_t maxActiveOrders = 3;
};

enum class SessionState { NotStarted, Running, Paused, Finished };

// Connects the recipe/order rules to the kitchen model. The renderer can keep
// using world() while the session owns level timing, score, and live orders.
class OrderSession {
public:
    bool start(const LevelConfig& level, std::string& error);
    void stop();
    void pause();
    void resume();
    void update(float dt);

    KitchenWorld& world() { return world_; }
    const KitchenWorld& world() const { return world_; }
    const LevelConfig& level() const { return level_; }
    const RecipeBook& recipes() const { return recipes_; }
    const std::vector<ActiveOrder>& activeOrders() const { return orders_.activeOrders(); }
    int expiredOrderCount() const { return orders_.expiredCount(); }
    int successfulOrderCount() const { return successfulOrderCount_; }
    int score() const { return score_; }
    int comboStreak() const { return comboStreak_; }
    int comboBonusScore() const { return comboBonusScore_; }
    int takeComboReward();
    bool reachedTarget() const { return score_ >= level_.targetScore; }
    float remainingSeconds() const { return remainingSeconds_; }
    SessionState state() const { return state_; }

private:
    SubmitResult submit(const PlateData& plate);
    KitchenRules makeRules();

    KitchenWorld world_;
    RecipeBook recipes_;
    OrderManager orders_;
    LevelConfig level_;
    int score_ = 0;
    int successfulOrderCount_ = 0;
    int comboStreak_ = 0;
    int comboBonusScore_ = 0;
    int pendingComboReward_ = 0;
    float remainingSeconds_ = 0.0f;
    SessionState state_ = SessionState::NotStarted;
};

// C++ configuration data for the two required maps. No JSON parser is needed.
std::vector<LevelConfig> makeDefaultLevels();

} // namespace kitchen
