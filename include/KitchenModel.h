#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace kitchen {

constexpr int CellSize = 64;
constexpr int MaxColumns = 16;
constexpr int MaxRows = 9;
constexpr float PlayerRadius = 16.0f;
constexpr float MoveSpeed = 180.0f;
constexpr float Reach = 64.0f;

struct GridPoint { int x; int y; };
struct Position { float x; float y; };
enum class Ingredient { Tomato, Lettuce, Meat };
enum class State { Raw, Chopped, Cooked, Burnt, Pureed };
struct IngredientData { Ingredient type; State state; bool wasChopped; };
struct PlateData { std::vector<IngredientData> ingredients; bool packed = false; };
enum class ItemKind { Ingredient, Plate };

class Item {
public:
    Item() = default; // An empty plate.
    explicit Item(Ingredient type) : kind(ItemKind::Ingredient), ingredient{type, State::Raw, false} {}
    ItemKind kind = ItemKind::Plate;
    IngredientData ingredient{Ingredient::Tomato, State::Raw, false};
    PlateData plate;
};

enum class SubmitResult {
    Success, InvalidDish, NoMatchingOrder, NotRunning, NotPlate, NeedsPacking, NeedsUnpacking, Burnt, IncompleteDish
};
enum class Hint {
    NoTarget, NoItem, HandsFull, Occupied, PickedUp, Placed, UnsupportedItem, Started,
    Busy, PlateCreated, NeedsPlate, FullPlate, IngredientRejected, Added, Discarded,
    Submitted, InvalidDish, NoMatchingOrder, NotRunning, Burnt, IncompleteDish,
    RulesUnavailable, SubmissionUnavailable, ChopTomatoFirst, Packed, Unpacked, NeedsPacking, NeedsUnpacking
};
struct InteractionResult { bool success; Hint hint; };
enum class Direction { Up, Down, Left, Right };
enum class StationType { Supply, Counter, Chop, Heat, Plate, Serve, Trash, Blender, Packing };
enum class Process { Idle, Waiting, Chopping, Chopped, Heating, Cooked, Burnt, Blending, Blended };

struct StationConfig {
    int id;
    StationType type;
    GridPoint cell;
    Ingredient supply = Ingredient::Tomato;
    StationConfig(int id, StationType type, GridPoint cell, Ingredient supply = Ingredient::Tomato)
        : id(id), type(type), cell(cell), supply(supply) {}
};

struct ProcessingTimes {
    float tomatoChop = 2.0f;
    float lettuceChop = 2.0f;
    float meatChop = 3.0f;
    float meatHeat = 5.0f;
    float meatBurn = 4.0f;
    float tomatoBlend = 3.0f;
};

// B can populate this kitchen portion of its LevelConfig without depending on the renderer.
struct KitchenConfig {
    int columns = MaxColumns;
    int rows = MaxRows;
    GridPoint spawn{7, 2};
    std::vector<GridPoint> walls;
    std::vector<StationConfig> stations;
    ProcessingTimes times;
};

struct KitchenRules {
    std::function<bool(const PlateData&, const IngredientData&)> canAppend;
    std::function<std::string(const PlateData&)> identify;
    std::function<SubmitResult(const PlateData&)> submit;
};

class PlayerController {
public:
    Position position() const { return position_; }
    Direction facing() const { return facing_; }
    const Item* held() const { return held_.get(); }
private:
    friend class KitchenWorld;
    Position position_{0.0f, 0.0f};
    Direction facing_ = Direction::Up;
    std::unique_ptr<Item> held_;
    int horizontal_ = 0;
    int vertical_ = 0;
    bool interactPressed_ = false;
    bool pendingInteract_ = false;
};

class Station {
public:
    explicit Station(const StationConfig& config) : config_(config) {}
    virtual ~Station() = default;
    const StationConfig& config() const { return config_; }
    const Item* item() const { return item_.get(); }
    Process process() const { return process_; }
    float progress() const { return duration_ > 0.0f ? elapsed_ / duration_ : 0.0f; }
protected:
    std::unique_ptr<Item> item_;
    Process process_ = Process::Idle;
    float elapsed_ = 0.0f;
    float duration_ = 0.0f;
private:
    friend class KitchenWorld;
    virtual InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules& rules) = 0;
    virtual void update(float) {}
    StationConfig config_;
};

class KitchenWorld {
public:
    bool load(const KitchenConfig& config, std::string& error);
    void reset();
    void bindRules(KitchenRules rules);
    void setMovement(int horizontal, int vertical);
    void setInteractPressed(bool pressed);
    void clearInput();
    void setPaused(bool paused);
    // The session supplies only the remaining playable time on the final frame.
    void finish(float remainingDt = 0.0f);
    void stop();
    void update(float dt);
    InteractionResult handleInteract();
    bool takeInteraction(InteractionResult& result);

    const KitchenConfig& config() const { return config_; }
    const PlayerController& player() const { return player_; }
    const std::vector<std::unique_ptr<Station>>& stations() const { return stations_; }
    const Station* target() const { return findTarget(); }
    bool isWall(GridPoint cell) const;
    std::string dishName(const PlateData& plate) const;
private:
    bool blocked(GridPoint cell) const;
    Station* findTarget() const;
    bool collides(Position position) const;
    bool visible(Position from, const Station& station) const;
    void move(float dt);

    KitchenConfig config_;
    KitchenRules rules_;
    PlayerController player_;
    std::vector<std::unique_ptr<Station>> stations_;
    std::vector<bool> walls_;
    std::vector<bool> blocked_;
    enum class Phase { Empty, Running, Paused, Finished, Stopped };
    Phase phase_ = Phase::Empty;
    void advance(float dt);
    bool interacting_ = false;
    bool hasInteraction_ = false;
    InteractionResult lastInteraction_{false, Hint::NoTarget};
};

// The initial B-side one-order fixture remains available to existing test callers.
class GameSession {
public:
    SubmitResult submitPlate(const PlateData& plate);
    int score() const { return score_; }
    bool hasSaladOrder() const { return pending_; }
private:
    int score_ = 0;
    bool pending_ = true;
};

} // namespace kitchen
