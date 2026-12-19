#include "KitchenView.h"
#include <cmath>
#include <algorithm>

using namespace cocos2d;
using namespace kitchen;

namespace {

const Vec2 Origin(128, 52);
const float OrderCardWidth = 288.0f;
const Color4F Background(0.98f, 0.91f, 0.76f, 1);
const Color4F Wall(0.48f, 0.25f, 0.15f, 1);
const Color4F Highlight(1.0f, 0.83f, 0.25f, 1);
const Color4F PlayerColor(0.95f, 0.40f, 0.20f, 1);
const Color4B Ink(92, 55, 35, 255);
const char* Font = "Microsoft YaHei";

Vec2 corner(GridPoint cell) { return Origin + Vec2(cell.x * CellSize, cell.y * CellSize); }

Label* label(Node& parent, float size, const Vec2& position, bool left = false) {
    auto result = Label::createWithSystemFont(" ", Font, size);
    result->setTextColor(Ink);
    if (left) result->setAnchorPoint(Vec2(0, 0.5f));
    result->setPosition(position);
    parent.addChild(result, 2);
    return result;
}

Label* multilineLabel(Node& parent, float size, const Vec2& position, const Size& dimensions) {
    auto result = Label::createWithSystemFont(" ", Font, size, dimensions,
                                              TextHAlignment::LEFT, TextVAlignment::CENTER);
    result->setTextColor(Ink);
    result->setAnchorPoint(Vec2(0, 0.5f));
    result->setPosition(position);
    parent.addChild(result, 3);
    return result;
}

void change(Label& target, const std::string& text) {
    if (target.getString() != text) target.setString(text);
}

const char* ingredientName(Ingredient type) {
    switch (type) {
    case Ingredient::Tomato: return "番茄";
    case Ingredient::Lettuce: return "生菜";
    case Ingredient::Meat: return "牛肉";
    }
    return "?";
}

const char* ingredientIcon(const IngredientData& ingredient) {
    if (ingredient.state == State::Burnt) return "X";
    if (ingredient.state == State::Pureed) return "泥";
    switch (ingredient.type) {
    case Ingredient::Tomato: return "番";
    case Ingredient::Lettuce: return "菜";
    case Ingredient::Meat: return "肉";
    }
    return "?";
}

const char* stateName(State state) {
    switch (state) {
    case State::Raw: return "生";
    case State::Chopped: return "切碎";
    case State::Cooked: return "熟";
    case State::Pureed: return "已搅拌";
    case State::Burnt: return "烧焦";
    }
    return "";
}

std::string itemIcon(const Item& item) {
    if (item.kind == ItemKind::Ingredient) return ingredientIcon(item.ingredient);
    if (item.plate.packed) return "外带盒";
    std::string icons = "[";
    for (const auto& ingredient : item.plate.ingredients) {
        if (icons.size() > 1) icons += ' ';
        icons += ingredientIcon(ingredient);
    }
    return icons + "]";
}

std::string describe(const KitchenWorld& world, const Item& item) {
    if (item.kind == ItemKind::Ingredient) {
        if (item.ingredient.state == State::Pureed) return "番茄泥";
        return std::string(stateName(item.ingredient.state)) + " " + ingredientName(item.ingredient.type);
    }
    const std::string dish = world.dishName(item.plate);
    if (!dish.empty()) return item.plate.packed ? "已打包·" + dish : dish;
    if (item.plate.ingredients.size() == 1 && item.plate.ingredients.front().state == State::Pureed)
        return "番茄泥（已装盘）";
    if (item.plate.ingredients.empty()) return "空盘";
    return "未完成的拼盘";
}

const char* stationName(const StationConfig& config) {
    switch (config.type) {
    case StationType::Supply: return config.supply == Ingredient::Tomato ? "番茄" :
                                    config.supply == Ingredient::Lettuce ? "生菜" : "牛肉";
    case StationType::Counter: return "台面";
    case StationType::Blender: return "搅拌台";
    case StationType::Chop: return "切配";
    case StationType::Heat: return "加热";
    case StationType::Plate: return "装盘";
    case StationType::Packing: return "打包台";
    case StationType::Serve: return "出餐";
    case StationType::Trash: return "垃圾桶";
    }
    return "";
}

Color4F stationColor(const StationConfig& config) {
    switch (config.type) {
    case StationType::Supply:
        if (config.supply == Ingredient::Tomato) return Color4F(0.84f, 0.29f, 0.20f, 1);
        if (config.supply == Ingredient::Lettuce) return Color4F(0.30f, 0.59f, 0.32f, 1);
        return Color4F(0.53f, 0.35f, 0.49f, 1);
    case StationType::Blender: return Color4F(0.30f, 0.43f, 0.67f, 1);
    case StationType::Chop: return Color4F(0.72f, 0.48f, 0.22f, 1);
    case StationType::Heat: return Color4F(0.90f, 0.37f, 0.16f, 1);
    case StationType::Plate: return Color4F(0.97f, 0.79f, 0.37f, 1);
    case StationType::Packing: return Color4F(0.45f, 0.29f, 0.62f, 1);
    case StationType::Serve: return Color4F(0.22f, 0.59f, 0.54f, 1);
    case StationType::Trash: return Color4F(0.38f, 0.42f, 0.43f, 1);
    default: return Color4F(0.75f, 0.58f, 0.38f, 1);
    }
}

const char* stageName(Process process) {
    switch (process) {
    case Process::Waiting: return "待加工";
    case Process::Blending: return "搅拌中";
    case Process::Blended: return "已完成";
    case Process::Chopping: return "切配中";
    case Process::Chopped: return "已切好";
    case Process::Heating: return "加热中";
    case Process::Cooked: return "已熟";
    case Process::Burnt: return "烧焦";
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
    title_ = label(*this, 19, Vec2(25, 694), true);
    status_ = label(*this, 13, Vec2(25, 660), true);
    hands_ = label(*this, 17, Vec2(Origin.x + 10, 15), true);
    label(*this, 16, Vec2(Origin.x + 10, 36), true)->setString(
        "WASD / 方向键 移动     E 交互     Esc 暂停     R 重开");
    handIcon_ = label(*this, 13, Vec2::ZERO);
    for (int i = 0; i < 3; ++i) {
        OrderLabels card;
        card.title = label(*this, 18, Vec2::ZERO, true);
        card.requirements = multilineLabel(*this, 14, Vec2::ZERO, Size(OrderCardWidth - 20, 30));
        card.timer = label(*this, 15, Vec2::ZERO, true);
        orderLabels_.push_back(card);
    }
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
        auto name = label(*this, 13, origin + Vec2(32, 50));
        const auto type = station->config().type;
        name->setTextColor(type == StationType::Plate || type == StationType::Counter
                           ? Ink : Color4B::WHITE);
        name->setString(stationName(station->config()));
        stationLabels_.push_back({name, label(*this, 12, origin + Vec2(32, 26))});
    }
}

void KitchenView::render(const KitchenWorld& world, const KitchenHudData& hud, bool paused, bool /*island*/) {
    board_->clear();
    board_->drawSolidRect(Vec2::ZERO, Vec2(1280, 720), Background);

    // Warm checkerboard floor and dark timber walls keep the original map/collision layout intact.
    for (int y = 0; y < world.config().rows; ++y) {
        for (int x = 0; x < world.config().columns; ++x) {
            const Color4F floor = (x + y) % 2 ? Color4F(0.91f, 0.78f, 0.57f, 1) :
                                                Color4F(0.95f, 0.84f, 0.65f, 1);
            const Vec2 start = corner({x, y});
            const bool wall = world.isWall({x, y});
            board_->drawSolidRect(start + Vec2(1, 1), start + Vec2(CellSize - 1, CellSize - 1), wall ? Wall : floor);
            if (!wall) board_->drawRect(start + Vec2(3, 3), start + Vec2(CellSize - 3, CellSize - 3), Color4F(0.72f, 0.54f, 0.34f, 0.23f));
        }
    }

    const Vec2 footerMin(Origin.x, 3);
    const Vec2 footerMax(Origin.x + world.config().columns * CellSize, Origin.y - 4);
    board_->drawSolidRect(footerMin, footerMax, Color4F(1.0f, 0.97f, 0.88f, 1));
    board_->drawRect(footerMin, footerMax, Color4F(0.78f, 0.45f, 0.23f, 1));

    // HUD header and up to three independent live-order cards.
    board_->drawSolidRect(Vec2(14, 640), Vec2(245, 711), Color4F(1.0f, 0.97f, 0.88f, 0.98f));
    board_->drawRect(Vec2(14, 640), Vec2(245, 711), Color4F(0.78f, 0.45f, 0.23f, 1));
    change(*title_, hud.levelName);
    const int seconds = static_cast<int>(std::ceil(hud.remaining));
    change(*status_, "得分 " + std::to_string(hud.score) + " / " + std::to_string(hud.targetScore) +
                     "       剩余 " + std::to_string(seconds) + "秒" + (paused ? "   已暂停" : ""));
    if (seconds <= 20) status_->setTextColor(Color4B(188, 52, 36, 255));
    else status_->setTextColor(Ink);

    const float cardGap = 12.0f;
    const float firstX = 266.0f;
    const float cardBottom = 640.0f;
    for (std::size_t i = 0; i < orderLabels_.size(); ++i) {
        OrderLabels& labels = orderLabels_[i];
        const bool visible = i < hud.orders.size();
        labels.title->setVisible(visible);
        labels.requirements->setVisible(visible);
        labels.timer->setVisible(visible);
        if (!visible) continue;
        const KitchenHudOrder& order = hud.orders[i];
        const float left = firstX + static_cast<float>(i) * (OrderCardWidth + cardGap);
        const bool urgent = order.remaining < 10.0f;
        const Color4F cardColor = urgent ? Color4F(1.0f, 0.82f, 0.72f, 1) : Color4F(1.0f, 0.97f, 0.88f, 1);
        board_->drawSolidRect(Vec2(left, cardBottom), Vec2(left + OrderCardWidth, 711), cardColor);
        board_->drawRect(Vec2(left, cardBottom), Vec2(left + OrderCardWidth, 711),
                         urgent ? Color4F(0.86f, 0.16f, 0.12f, 1) : Color4F(0.78f, 0.45f, 0.23f, 1));
        labels.title->setPosition(left + 10, 696);
        labels.requirements->setPosition(left + 10, 672);
        labels.timer->setPosition(left + 10, 650);
        change(*labels.title, order.name);
        change(*labels.requirements, order.requirements);
        change(*labels.timer, "奖励 +" + std::to_string(order.reward) + "分     剩 " +
                             std::to_string(static_cast<int>(std::ceil(order.remaining))) + "秒");
        labels.timer->setTextColor(urgent ? Color4B(190, 36, 28, 255) : Ink);
        labels.title->setTextColor(urgent ? Color4B(150, 34, 24, 255) : Ink);
    }

    const Station* target = world.target();
    for (std::size_t i = 0; i < world.stations().size(); ++i) {
        const auto& station = *world.stations()[i];
        const Vec2 start = corner(station.config().cell);
        board_->drawSolidRect(start + Vec2(2, 2), start + Vec2(62, 62), stationColor(station.config()));
        board_->drawRect(start + Vec2(2, 2), start + Vec2(62, 62), Color4F(0.41f, 0.23f, 0.13f, 1));
        // Keep the status readable across both light and dark station colors.
        board_->drawSolidRect(start + Vec2(5, 16), start + Vec2(59, 36),
                              Color4F(1.0f, 0.97f, 0.88f, 0.95f));
        if (&station == target) {
            board_->drawRect(start + Vec2(1, 1), start + Vec2(63, 63), Highlight);
            board_->drawRect(start + Vec2(4, 4), start + Vec2(60, 60), Highlight);
        }
        std::string details;
        if (const auto* item = station.item()) {
            details = itemIcon(*item);
            if (*stageName(station.process())) details += std::string(" ") + stageName(station.process());
            else if (item->kind == ItemKind::Ingredient) details += std::string(" ") + stateName(item->ingredient.state);
        } else if (station.config().type == StationType::Supply) details = "可取用";
        else if (station.config().type == StationType::Packing)
            details = world.player().held() && world.player().held()->plate.packed ? "拆包" : "打包";
        else details = "空";
        auto& caption = *stationLabels_[i].item;
        change(caption, details);
        caption.setScale(52.0f / std::max(52.0f, caption.getContentSize().width));
        const auto stage = station.process();
        if (stage != Process::Idle && stage != Process::Waiting) {
            board_->drawSolidRect(start + Vec2(7, 7), start + Vec2(57, 12), Color4F(0.32f, 0.19f, 0.12f, 1));
            board_->drawSolidRect(start + Vec2(7, 7), start + Vec2(7 + 50 * station.progress(), 12),
                                  stage == Process::Cooked ? Highlight : Color4F(0.97f, 0.65f, 0.22f, 1));
        }
    }

    const auto point = world.player().position();
    const Vec2 position = Origin + Vec2(point.x, point.y);
    board_->drawSolidCircle(position + Vec2(0, -3), PlayerRadius + 2, 0, 24, Color4F(0.35f, 0.19f, 0.13f, 0.6f));
    board_->drawSolidCircle(position, PlayerRadius, 0, 24, PlayerColor);
    board_->drawSolidCircle(position + Vec2(0, 8), 7, 0, 18, Color4F(1.0f, 0.91f, 0.74f, 1));
    board_->drawSegment(position, position + direction(world.player().facing()) * 20, 3, Color4F(0.32f, 0.18f, 0.12f, 1));
    const auto* held = world.player().held();
    handIcon_->setVisible(held != nullptr);
    if (held) {
        handIcon_->setPosition(position + Vec2(18, 20));
        change(*handIcon_, itemIcon(*held));
    }
    std::string handText = "手持：";
    handText += held ? describe(world, *held) : "空手";
    if (target) {
        handText += std::string("     E：") + stationName(target->config());
        if (const auto* item = target->item()) handText += "  |  " + describe(world, *item);
        if (target->config().type == StationType::Blender) {
            switch (target->process()) {
            case Process::Idle: handText += "  |  放入切好的番茄"; break;
            case Process::Waiting: handText += "  |  按 E 开始搅拌"; break;
            case Process::Blending: handText += "  |  搅拌中"; break;
            case Process::Blended: handText += "  |  按 E 取出番茄泥"; break;
            default: break;
            }
        }
        if (target->process() == Process::Cooked) handText += "  |  注意焦糊";
    }
    if (!hud.feedback.empty()) handText += "     |     " + hud.feedback;
    change(*hands_, handText);
    hands_->setScale(1000.0f / std::max(1000.0f, hands_->getContentSize().width));
}

const char* kitchenHint(Hint hint) {
    switch (hint) {
    case Hint::Packed: return "已打包，送到出餐口。";
    case Hint::Unpacked: return "已拆包，可交堂食单。";
    case Hint::NeedsPacking: return "外带需先到紫色打包台按 E。";
    case Hint::NeedsUnpacking: return "请到打包台按 E 拆包。";
    case Hint::NoTarget: return "请面向附近的工位。";
    case Hint::NoItem: return "这里没有物品。";
    case Hint::HandsFull: return "手上已经拿着物品。";
    case Hint::Occupied: return "台面上已有物品。";
    case Hint::PickedUp: return "已拿起。";
    case Hint::Placed: return "已放下。";
    case Hint::UnsupportedItem: return "这个工位无法加工该物品。";
    case Hint::Started: return "开始加工。";
    case Hint::ChopTomatoFirst: return "请先切配番茄。";
    case Hint::Busy: return "加工尚未完成。";
    case Hint::PlateCreated: return "空盘已放到装盘台。";
    case Hint::NeedsPlate: return "需餐盘，空手在装盘台按 E 取盘。";
    case Hint::FullPlate: return "餐盘已装满。";
    case Hint::IngredientRejected: return "该食材不符合菜谱要求。";
    case Hint::Added: return "食材已装盘。";
    case Hint::Discarded: return "物品已丢弃。";
    case Hint::Submitted: return "菜品已出餐！";
    case Hint::InvalidDish: return "菜品与现有菜谱不符。";
    case Hint::NoMatchingOrder: return "当前没有匹配的活动订单。";
    case Hint::NotRunning: return "当前游戏未在进行。";
    case Hint::Burnt: return "烧焦的食物不能出餐。";
    case Hint::IncompleteDish: return "菜品还没有制作完成。";
    case Hint::RulesUnavailable: return "菜谱规则不可用。";
    case Hint::SubmissionUnavailable: return "当前无法出餐。";
    }
    return "";
}
