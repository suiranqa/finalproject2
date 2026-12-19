#include "KitchenModel.h"
#include "KitchenStations.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <utility>

namespace kitchen {
namespace {

int index(GridPoint cell, int columns) { return cell.y * columns + cell.x; }

bool inside(GridPoint cell, const KitchenConfig& config) {
    return cell.x >= 0 && cell.x < config.columns && cell.y >= 0 && cell.y < config.rows;
}

Position center(GridPoint cell) {
    return {(cell.x + 0.5f) * CellSize, (cell.y + 0.5f) * CellSize};
}

bool positive(float value) { return std::isfinite(value) && value > 0.0f; }

std::string at(GridPoint cell) {
    return "(" + std::to_string(cell.x) + ", " + std::to_string(cell.y) + ")";
}

bool invalid(std::string& error, const std::string& reason) {
    error = reason;
    return false;
}

bool clipAxis(float origin, float delta, float low, float high, float& enter, float& leave) {
    if (delta == 0.0f) return origin >= low && origin <= high;
    const float a = (low - origin) / delta;
    const float b = (high - origin) / delta;
    enter = std::max(enter, std::min(a, b));
    leave = std::min(leave, std::max(a, b));
    return enter <= leave;
}

bool crossesCell(Position from, Position to, GridPoint cell) {
    float enter = 0.0f;
    float leave = 1.0f;
    return clipAxis(from.x, to.x - from.x, cell.x * CellSize, (cell.x + 1) * CellSize, enter, leave) &&
           clipAxis(from.y, to.y - from.y, cell.y * CellSize, (cell.y + 1) * CellSize, enter, leave);
}

Position forward(Direction direction) {
    switch (direction) {
    case Direction::Up: return {0, 1};
    case Direction::Down: return {0, -1};
    case Direction::Left: return {-1, 0};
    case Direction::Right: return {1, 0};
    }
    return {0, 1};
}

} // namespace

bool KitchenWorld::load(const KitchenConfig& config, std::string& error) {
    if (interacting_) return invalid(error, "Cannot load a kitchen during interaction.");
    if (config.columns < 3 || config.columns > MaxColumns || config.rows < 3 || config.rows > MaxRows)
        return invalid(error, "Kitchen dimensions must fit the 16 x 9 board.");
    const auto& times = config.times;
    if (!positive(times.tomatoChop) || !positive(times.lettuceChop) || !positive(times.meatChop) ||
        !positive(times.meatHeat) || !positive(times.meatBurn) || !positive(times.tomatoBlend))
        return invalid(error, "Processing times must be finite and positive.");

    std::vector<bool> walls(config.columns * config.rows);
    for (int y = 0; y < config.rows; ++y) {
        for (int x = 0; x < config.columns; ++x) {
            walls[index({x, y}, config.columns)] =
                x == 0 || y == 0 || x == config.columns - 1 || y == config.rows - 1;
        }
    }
    for (const auto cell : config.walls) {
        if (!inside(cell, config)) return invalid(error, "Wall outside the kitchen at " + at(cell));
        walls[index(cell, config.columns)] = true;
    }

    auto occupied = walls;
    std::set<int> ids;
    std::set<StationType> types;
    std::set<Ingredient> supplies;
    std::vector<std::unique_ptr<Station>> stations;
    for (const auto& stationConfig : config.stations) {
        const auto cell = stationConfig.cell;
        if (!inside(cell, config)) return invalid(error, "Station outside the kitchen at " + at(cell));
        const auto tile = index(cell, config.columns);
        if (occupied[tile]) return invalid(error, "Station overlaps a wall or another station at " + at(cell));
        if (!ids.insert(stationConfig.id).second) return invalid(error, "Duplicate station ID.");
        auto station = makeStation(stationConfig, times);
        if (!station) return invalid(error, "Unknown station type at " + at(cell));
        if (stationConfig.type == StationType::Supply) {
            const auto ingredient = stationConfig.supply;
            if (ingredient != Ingredient::Tomato && ingredient != Ingredient::Lettuce &&
                ingredient != Ingredient::Meat)
                return invalid(error, "Unknown supply ingredient at " + at(cell));
            supplies.insert(ingredient);
        }
        types.insert(stationConfig.type);
        occupied[tile] = true;
        stations.push_back(std::move(station));
    }
    if (!inside(config.spawn, config) || occupied[index(config.spawn, config.columns)])
        return invalid(error, "Player spawn is outside the kitchen or blocked at " + at(config.spawn));
    if (supplies.size() != 3 || !types.count(StationType::Counter) || !types.count(StationType::Chop) ||
        !types.count(StationType::Heat) || !types.count(StationType::Plate) ||
        !types.count(StationType::Serve) || !types.count(StationType::Trash))
        return invalid(error, "Kitchen requires all three supply boxes, counter, chop, heat, plating, serving and trash.");

    config_ = config;
    player_ = PlayerController{};
    player_.position_ = center(config.spawn);
    walls_ = std::move(walls);
    blocked_ = std::move(occupied);
    stations_ = std::move(stations);
    phase_ = Phase::Running;
    hasInteraction_ = false;
    error.clear();
    return true;
}

void KitchenWorld::reset() {
    if (phase_ == Phase::Empty || interacting_) return;
    std::string error;
    load(config_, error);
}

void KitchenWorld::bindRules(KitchenRules rules) {
    if (!interacting_) rules_ = std::move(rules);
}

void KitchenWorld::setMovement(int horizontal, int vertical) {
    if (phase_ != Phase::Running) return;
    player_.horizontal_ = (horizontal > 0) - (horizontal < 0);
    player_.vertical_ = (vertical > 0) - (vertical < 0);
}

void KitchenWorld::setInteractPressed(bool pressed) {
    if (phase_ != Phase::Running) return;
    if (pressed && !player_.interactPressed_) player_.pendingInteract_ = true;
    player_.interactPressed_ = pressed;
}

void KitchenWorld::clearInput() {
    player_.horizontal_ = player_.vertical_ = 0;
    player_.interactPressed_ = false;
    player_.pendingInteract_ = false;
    hasInteraction_ = false;
}

void KitchenWorld::setPaused(bool paused) {
    if (interacting_ || phase_ != (paused ? Phase::Running : Phase::Paused)) return;
    clearInput();
    phase_ = paused ? Phase::Paused : Phase::Running;
}

void KitchenWorld::advance(float dt) {
    move(dt);
    for (const auto& station : stations_) station->update(dt);
}

void KitchenWorld::finish(float remainingDt) {
    if (interacting_ || phase_ != Phase::Running) return;
    // Advance the final fraction of a second without dispatching a queued E.
    if (positive(remainingDt)) advance(remainingDt);
    clearInput();
    phase_ = Phase::Finished;
}

void KitchenWorld::stop() {
    if (interacting_) return;
    clearInput();
    rules_ = {};
    if (phase_ != Phase::Empty) phase_ = Phase::Stopped;
}

void KitchenWorld::update(float dt) {
    if (phase_ != Phase::Running || interacting_ || !positive(dt)) return;
    advance(dt);
    if (player_.pendingInteract_) {
        player_.pendingInteract_ = false;
        lastInteraction_ = handleInteract();
        hasInteraction_ = true;
    }
}

bool KitchenWorld::takeInteraction(InteractionResult& result) {
    if (!hasInteraction_) return false;
    result = lastInteraction_;
    hasInteraction_ = false;
    return true;
}

InteractionResult KitchenWorld::handleInteract() {
    if (interacting_) return {false, Hint::Busy};
    if (phase_ != Phase::Running) return {false, Hint::NotRunning};
    auto station = findTarget();
    if (!station) return {false, Hint::NoTarget};
    struct Guard {
        explicit Guard(bool& running) : running(running) { running = true; }
        ~Guard() { running = false; }
        bool& running;
    } guard(interacting_);
    return station->interact(player_.held_, rules_);
}

std::string KitchenWorld::dishName(const PlateData& plate) const {
    return rules_.identify ? rules_.identify(plate) : std::string{};
}

bool KitchenWorld::isWall(GridPoint cell) const {
    return phase_ == Phase::Empty || !inside(cell, config_) || walls_[index(cell, config_.columns)];
}

bool KitchenWorld::blocked(GridPoint cell) const {
    return phase_ == Phase::Empty || !inside(cell, config_) || blocked_[index(cell, config_.columns)];
}

bool KitchenWorld::collides(Position position) const {
    for (int y = static_cast<int>(std::floor((position.y - PlayerRadius) / CellSize));
         y * CellSize < position.y + PlayerRadius; ++y) {
        for (int x = static_cast<int>(std::floor((position.x - PlayerRadius) / CellSize));
             x * CellSize < position.x + PlayerRadius; ++x) {
            if (blocked({x, y})) return true;
        }
    }
    return false;
}

void KitchenWorld::move(float dt) {
    const int x = player_.horizontal_;
    const int y = player_.vertical_;
    if (x == 0 && y == 0) return;

    // Beyond this distance either axis has already reached a boundary.
    const float distance = std::min(dt, 2.0f * MaxColumns * CellSize / MoveSpeed) * MoveSpeed;
    const float scale = x && y ? distance / std::sqrt(2.0f) : distance;
    const int increments = std::max(1, static_cast<int>(std::ceil(scale / PlayerRadius)));
    const float stride = scale / increments;
    bool movedX = false;
    bool movedY = false;
    auto& p = player_.position_;
    for (int i = 0; i < increments; ++i) {
        if (x && !collides({p.x + x * stride, p.y})) {
            p.x += x * stride;
            movedX = true;
        }
        if (y && !collides({p.x, p.y + y * stride})) {
            p.y += y * stride;
            movedY = true;
        }
    }
    if (movedX && movedY) {
        const auto f = forward(player_.facing_);
        if (f.x * x + f.y * y > 0.0f) return;
    }
    if (movedY) player_.facing_ = y > 0 ? Direction::Up : Direction::Down;
    else if (movedX) player_.facing_ = x > 0 ? Direction::Right : Direction::Left;
}

bool KitchenWorld::visible(Position from, const Station& station) const {
    const auto end = station.config().cell;
    const auto to = center(end);
    const int firstX = std::min(static_cast<int>(from.x) / CellSize, end.x);
    const int firstY = std::min(static_cast<int>(from.y) / CellSize, end.y);
    const int lastX = std::max(static_cast<int>(from.x) / CellSize, end.x);
    const int lastY = std::max(static_cast<int>(from.y) / CellSize, end.y);
    for (int y = firstY; y <= lastY; ++y) {
        for (int x = firstX; x <= lastX; ++x) {
            if ((x != end.x || y != end.y) && blocked({x, y}) && crossesCell(from, to, {x, y}))
                return false;
        }
    }
    return true;
}

Station* KitchenWorld::findTarget() const {
    const Position from = player_.position_;
    const Position direction = forward(player_.facing_);
    Station* nearest = nullptr;
    float nearestDistance = std::numeric_limits<float>::infinity();
    for (const auto& station : stations_) {
        const Position to = center(station->config().cell);
        const float dx = to.x - from.x;
        const float dy = to.y - from.y;
        const float ahead = dx * direction.x + dy * direction.y;
        const float across = std::abs(dx * direction.y - dy * direction.x);
        if (ahead <= 0.0f || across > ahead) continue;
        const float xGap = std::max(0.0f, std::abs(dx) - CellSize / 2 - PlayerRadius);
        const float yGap = std::max(0.0f, std::abs(dy) - CellSize / 2 - PlayerRadius);
        const float distance = xGap * xGap + yGap * yGap;
        if (distance > Reach * Reach || distance > nearestDistance || !visible(from, *station))
            continue;
        if (!nearest || distance < nearestDistance || station->config().id < nearest->config().id) {
            nearest = station.get();
            nearestDistance = distance;
        }
    }
    return nearest;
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
    pending_ = false;
    score_ += 60;
    return SubmitResult::Success;
}

} // namespace kitchen
