#include "KitchenView.h"

using namespace cocos2d;
using namespace kitchen;

namespace {

const Vec2 Origin(128, 32);
const Color4F Background(0.06f, 0.11f, 0.14f, 1);
const Color4F Wall(0.16f, 0.24f, 0.28f, 1);
const Color4F Highlight(1.0f, 0.88f, 0.35f, 1);
const Color4F PlayerColor(0.19f, 0.74f, 0.87f, 1);

Vec2 corner(GridPoint cell) { return Origin + Vec2(cell.x * CellSize, cell.y * CellSize); }

Label* label(Node& parent, float size, const Vec2& position, bool left = false) {
    auto result = Label::createWithSystemFont(" ", "Arial", size);
    if (left) result->setAnchorPoint(Vec2(0, 0.5f));
    result->setPosition(position);
    parent.addChild(result, 1);
    return result;
}

void change(Label& target, const std::string& text) {
    if (target.getString() != text) target.setString(text);
}

const char* ingredientName(Ingredient type) {
    switch (type) {
    case Ingredient::Tomato: return "Tomato";
    case Ingredient::Lettuce: return "Lettuce";
    case Ingredient::Meat: return "Meat";
    }
    return "?";
}

char ingredientIcon(const IngredientData& ingredient) {
    if (ingredient.state == State::Burnt) return 'X';
    return ingredientName(ingredient.type)[0];
}

const char* stateName(State state) {
    switch (state) {
    case State::Raw: return "Raw";
    case State::Chopped: return "Chopped";
    case State::Cooked: return "Cooked";
    case State::Burnt: return "Burnt";
    }
    return "";
}

std::string itemIcon(const Item& item) {
    if (item.kind == ItemKind::Ingredient) return std::string(1, ingredientIcon(item.ingredient));
    std::string icons = "[";
    for (const auto& ingredient : item.plate.ingredients) {
        if (icons.size() > 1) icons += ' ';
        icons += ingredientIcon(ingredient);
    }
    return icons + "]";
}

std::string describe(const KitchenWorld& world, const Item& item) {
    if (item.kind == ItemKind::Ingredient)
        return std::string(stateName(item.ingredient.state)) + " " + ingredientName(item.ingredient.type);
    const std::string dish = world.dishName(item.plate);
    if (!dish.empty()) return dish;
    if (item.plate.ingredients.empty()) return "Empty plate";
    return "Plate in progress";
}

const char* stationName(const StationConfig& config) {
    switch (config.type) {
    case StationType::Supply: return ingredientName(config.supply);
    case StationType::Counter: return "Counter";
    case StationType::Chop: return "Chop";
    case StationType::Heat: return "Heat";
    case StationType::Plate: return "Plating";
    case StationType::Serve: return "Serve";
    case StationType::Trash: return "Trash";
    }
    return "";
}

Color4F stationColor(const StationConfig& config) {
    switch (config.type) {
    case StationType::Supply:
        if (config.supply == Ingredient::Tomato) return Color4F(0.63f, 0.20f, 0.19f, 1);
        if (config.supply == Ingredient::Lettuce) return Color4F(0.18f, 0.42f, 0.27f, 1);
        return Color4F(0.38f, 0.23f, 0.34f, 1);
    case StationType::Chop: return Color4F(0.41f, 0.30f, 0.14f, 1);
    case StationType::Heat: return Color4F(0.55f, 0.29f, 0.15f, 1);
    case StationType::Plate: return Color4F(0.26f, 0.36f, 0.51f, 1);
    case StationType::Serve: return Color4F(0.16f, 0.41f, 0.43f, 1);
    default: return Color4F(0.25f, 0.31f, 0.35f, 1);
    }
}

const char* stageName(Process process) {
    switch (process) {
    case Process::Waiting: return "Ready";
    case Process::Chopping: return "Cutting";
    case Process::Chopped: return "Cut";
    case Process::Heating: return "Heating";
    case Process::Cooked: return "Cooked";
    case Process::Burnt: return "Burnt";
    default: return "";
    }
}

Vec2 direction(Direction facing) {
    switch (facing) {
    case Direction::Up: return Vec2(0, 1);
    case Direction::Down: return Vec2(0, -1);
    case Direction::Left: return Vec2(-1, 0);
    case Direction::Right: return Vec2(1, 0);
    }
    return Vec2::ZERO;
}

} // namespace

bool KitchenView::init() {
    if (!Node::init()) return false;
    board_ = DrawNode::create();
    addChild(board_);
    title_ = label(*this, 29, Vec2(128, 688), true);
    status_ = label(*this, 20, Vec2(128, 653), true);
    hands_ = label(*this, 18, Vec2(128, 624), true);
    label(*this, 16, Vec2(128, 17), true)->setString(
        "WASD / Arrows  Move     E  Interact     Esc  Pause     R  Reset     1 / 2  Layout");
    handIcon_ = label(*this, 13, Vec2::ZERO);
    return true;
}

void KitchenView::configure(const KitchenWorld& world) {
    for (const auto& labels : stationLabels_) {
        labels.name->removeFromParent();
        labels.item->removeFromParent();
    }
    stationLabels_.clear();
    for (const auto& station : world.stations()) {
        const auto origin = corner(station->config().cell);
        auto name = label(*this, 12, origin + Vec2(32, 48));
        name->setString(stationName(station->config()));
        stationLabels_.push_back({name, label(*this, 10, origin + Vec2(32, 27))});
    }
}

void KitchenView::render(const KitchenWorld& world, const std::string& feedback, bool paused, bool island) {
    board_->clear();
    board_->drawSolidRect(Vec2::ZERO, Vec2(1280, 720), Background);
    for (int y = 0; y < world.config().rows; ++y) {
        for (int x = 0; x < world.config().columns; ++x) {
            const Color4F floor = (x + y) % 2 ? Color4F(0.36f, 0.42f, 0.40f, 1) :
                                                Color4F(0.40f, 0.46f, 0.43f, 1);
            const Vec2 start = corner({x, y});
            board_->drawSolidRect(start + Vec2(1, 1), start + Vec2(CellSize - 1, CellSize - 1),
                                  world.isWall({x, y}) ? Wall : floor);
        }
    }

    const Station* target = world.target();
    for (std::size_t i = 0; i < world.stations().size(); ++i) {
        const auto& station = *world.stations()[i];
        const Vec2 start = corner(station.config().cell);
        board_->drawSolidRect(start + Vec2(2, 2), start + Vec2(62, 62), stationColor(station.config()));
        if (&station == target) {
            board_->drawRect(start + Vec2(2, 2), start + Vec2(62, 62), Highlight);
            board_->drawRect(start + Vec2(4, 4), start + Vec2(60, 60), Highlight);
        }
        std::string details;
        if (const auto* item = station.item()) {
            details = itemIcon(*item);
            if (*stageName(station.process())) {
                details += " ";
                details += stageName(station.process());
            } else if (item->kind == ItemKind::Ingredient) {
                details += " ";
                details += stateName(item->ingredient.state);
            }
        } else if (station.config().type == StationType::Supply) {
            details = "Supply";
        } else {
            details = "--";
        }
        change(*stationLabels_[i].item, details);
        const auto stage = station.process();
        if (stage != Process::Idle && stage != Process::Waiting) {
            board_->drawSolidRect(start + Vec2(7, 7), start + Vec2(57, 12), Background);
            board_->drawSolidRect(start + Vec2(7, 7), start + Vec2(7 + 50 * station.progress(), 12),
                                  stage == Process::Cooked ? Highlight : PlayerColor);
        }
    }

    const auto point = world.player().position();
    const Vec2 position = Origin + Vec2(point.x, point.y);
    board_->drawSolidCircle(position, PlayerRadius, 0, 24, PlayerColor);
    board_->drawSegment(position, position + direction(world.player().facing()) * 20, 3, Background);
    const auto* held = world.player().held();
    handIcon_->setVisible(held != nullptr);
    if (held) {
        handIcon_->setPosition(position + Vec2(18, 20));
        change(*handIcon_, itemIcon(*held));
    }
    std::string handText = "Hands: ";
    handText += held ? describe(world, *held) : "empty";
    if (target) {
        handText += std::string("     E: ") + stationName(target->config());
        if (const auto* item = target->item()) handText += "  |  " + describe(world, *item);
        if (target->process() == Process::Cooked) handText += "  |  Burn timer";
    }
    change(*hands_, handText);
    change(*title_, island ? "Timed Kitchen  /  2  Island kitchen" : "Timed Kitchen  /  1  Home kitchen");
    change(*status_, paused ? "PAUSED   Press Esc to continue" : feedback);
}

const char* kitchenHint(Hint hint) {
    switch (hint) {
    case Hint::NoTarget: return "Face a nearby station.";
    case Hint::NoItem: return "There is no item.";
    case Hint::HandsFull: return "Hands full.";
    case Hint::Occupied: return "The station already holds an item.";
    case Hint::PickedUp: return "Picked up.";
    case Hint::Placed: return "Placed.";
    case Hint::UnsupportedItem: return "This station cannot process that item.";
    case Hint::Started: return "Processing started.";
    case Hint::Busy: return "Processing is still in progress.";
    case Hint::PlateCreated: return "An empty plate is ready on the station.";
    case Hint::NeedsPlate: return "This action needs a plate.";
    case Hint::FullPlate: return "The plate already has two ingredients.";
    case Hint::IngredientRejected: return "That ingredient cannot be added.";
    case Hint::Added: return "Ingredient added to the plate.";
    case Hint::Discarded: return "Item discarded.";
    case Hint::Submitted: return "Dish served.";
    case Hint::InvalidDish: return "This plate does not match a recipe.";
    case Hint::NoMatchingOrder: return "No matching order.";
    case Hint::NotRunning: return "No game is running.";
    case Hint::Burnt: return "Burnt food cannot be served.";
    case Hint::IncompleteDish: return "The dish is incomplete.";
    case Hint::RulesUnavailable: return "Recipe rules are unavailable.";
    case Hint::SubmissionUnavailable: return "Serving is unavailable.";
    }
    return "";
}
