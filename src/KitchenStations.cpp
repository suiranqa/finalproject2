#include "KitchenStations.h"

#include <algorithm>
#include <utility>

namespace kitchen {
namespace {

InteractionResult ok(Hint hint) { return {true, hint}; }
InteractionResult reject(Hint hint) { return {false, hint}; }

class Supply final : public Station {
public:
    using Station::Station;
    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules&) override {
        if (held) return reject(Hint::HandsFull);
        held.reset(new Item(config().supply));
        return ok(Hint::PickedUp);
    }
};

class Counter final : public Station {
public:
    using Station::Station;
    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules&) override {
        if (held && item_) return reject(Hint::Occupied);
        if (held) {
            item_ = std::move(held);
            return ok(Hint::Placed);
        }
        if (!item_) return reject(Hint::NoItem);
        held = std::move(item_);
        return ok(Hint::PickedUp);
    }
};

class ProcessingStation : public Station {
public:
    using Station::Station;
protected:
    void start(Process process, float duration) {
        process_ = process;
        elapsed_ = 0.0f;
        duration_ = duration;
    }

    InteractionResult take(std::unique_ptr<Item>& held) {
        held = std::move(item_);
        start(Process::Idle, 0.0f);
        return ok(Hint::PickedUp);
    }

    bool advance(float& dt) {
        const float used = std::min(dt, duration_ - elapsed_);
        elapsed_ += used;
        dt -= used;
        return elapsed_ >= duration_;
    }
};

class Chop final : public ProcessingStation {
public:
    Chop(const StationConfig& config, const ProcessingTimes& times)
        : ProcessingStation(config), times_(times) {}

    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules&) override {
        if (process_ == Process::Chopping) return reject(Hint::Busy);
        if (held) {
            if (item_) return reject(Hint::Occupied);
            if (held->kind != ItemKind::Ingredient || held->ingredient.state != State::Raw)
                return reject(Hint::UnsupportedItem);
            item_ = std::move(held);
            process_ = Process::Waiting;
            return ok(Hint::Placed);
        }
        if (!item_) return reject(Hint::NoItem);
        if (process_ == Process::Chopped) return take(held);
        start(Process::Chopping, chopTime(item_->ingredient.type));
        return ok(Hint::Started);
    }

    void update(float dt) override {
        if (process_ == Process::Chopping && advance(dt)) {
            item_->ingredient.state = State::Chopped;
            item_->ingredient.wasChopped = true;
            process_ = Process::Chopped;
        }
    }
private:
    float chopTime(Ingredient ingredient) const {
        switch (ingredient) {
        case Ingredient::Tomato: return times_.tomatoChop;
        case Ingredient::Lettuce: return times_.lettuceChop;
        case Ingredient::Meat: return times_.meatChop;
        }
        return times_.tomatoChop;
    }
    ProcessingTimes times_;
};

class Blender final : public ProcessingStation {
public:
    Blender(const StationConfig& config, const ProcessingTimes& times)
        : ProcessingStation(config), blendTime_(times.tomatoBlend) {}

    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules&) override {
        if (process_ == Process::Blending) return reject(Hint::Busy);
        if (held) {
            if (item_) return reject(Hint::Occupied);
            if (held->kind != ItemKind::Ingredient || held->ingredient.type != Ingredient::Tomato)
                return reject(Hint::UnsupportedItem);
            if (held->ingredient.state == State::Raw) return reject(Hint::ChopTomatoFirst);
            if (held->ingredient.state != State::Chopped) return reject(Hint::UnsupportedItem);
            item_ = std::move(held);
            process_ = Process::Waiting;
            return ok(Hint::Placed);
        }
        if (!item_) return reject(Hint::NoItem);
        if (process_ == Process::Blended) return take(held);
        start(Process::Blending, blendTime_);
        return ok(Hint::Started);
    }

    void update(float dt) override {
        if (process_ == Process::Blending && advance(dt)) {
            item_->ingredient.state = State::Pureed;
            process_ = Process::Blended;
        }
    }
private:
    float blendTime_;
};

class Heat final : public ProcessingStation {
public:
    Heat(const StationConfig& config, const ProcessingTimes& times)
        : ProcessingStation(config), times_(times) {}

    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules&) override {
        if (process_ == Process::Heating) return reject(Hint::Busy);
        if (held) {
            if (item_) return reject(Hint::Occupied);
            const auto& ingredient = held->ingredient;
            if (held->kind != ItemKind::Ingredient || ingredient.type != Ingredient::Meat ||
                (ingredient.state != State::Raw && ingredient.state != State::Chopped))
                return reject(Hint::UnsupportedItem);
            item_ = std::move(held);
            start(Process::Heating, times_.meatHeat);
            return ok(Hint::Started);
        }
        if (!item_) return reject(Hint::NoItem);
        return take(held);
    }

    void update(float dt) override {
        if (process_ == Process::Heating && advance(dt)) {
            item_->ingredient.state = State::Cooked;
            start(Process::Cooked, times_.meatBurn);
        }
        if (process_ == Process::Cooked && advance(dt)) {
            item_->ingredient.state = State::Burnt;
            process_ = Process::Burnt;
        }
    }
private:
    ProcessingTimes times_;
};

class Plating final : public Station {
public:
    using Station::Station;
    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules& rules) override {
        if (!held && !item_) {
            item_.reset(new Item());
            return ok(Hint::PlateCreated);
        }
        if (!held) {
            held = std::move(item_);
            return ok(Hint::PickedUp);
        }
        if (held->kind == ItemKind::Plate) {
            if (item_) return reject(Hint::Occupied);
            item_ = std::move(held);
            return ok(Hint::Placed);
        }
        if (!item_) return reject(Hint::NeedsPlate);
        if (item_->plate.packed) return reject(Hint::NeedsUnpacking);
        if (item_->plate.ingredients.size() >= 2) return reject(Hint::FullPlate);
        if (!rules.canAppend) return reject(Hint::RulesUnavailable);
        if (held->ingredient.state == State::Burnt ||
            !rules.canAppend(item_->plate, held->ingredient))
            return reject(Hint::IngredientRejected);
        item_->plate.ingredients.push_back(held->ingredient);
        held.reset();
        return ok(Hint::Added);
    }
};

class Packing final : public Station {
public:
    using Station::Station;
    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules& rules) override {
        if (!held || held->kind != ItemKind::Plate) return reject(Hint::NeedsPlate);
        if (!rules.identify) return reject(Hint::RulesUnavailable);
        if (rules.identify(held->plate).empty()) return reject(Hint::IncompleteDish);
        held->plate.packed = !held->plate.packed;
        return ok(held->plate.packed ? Hint::Packed : Hint::Unpacked);
    }
};

class Serve final : public Station {
public:
    using Station::Station;
    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules& rules) override {
        if (!held || held->kind != ItemKind::Plate) return reject(Hint::NeedsPlate);
        if (!rules.submit) return reject(Hint::SubmissionUnavailable);
        const PlateData snapshot = held->plate;
        switch (rules.submit(snapshot)) {
        case SubmitResult::Success:
            held.reset();
            return ok(Hint::Submitted);
        case SubmitResult::NeedsPacking: return reject(Hint::NeedsPacking);
        case SubmitResult::NeedsUnpacking: return reject(Hint::NeedsUnpacking);
        case SubmitResult::InvalidDish: return reject(Hint::InvalidDish);
        case SubmitResult::NoMatchingOrder: return reject(Hint::NoMatchingOrder);
        case SubmitResult::NotRunning: return reject(Hint::NotRunning);
        case SubmitResult::NotPlate: return reject(Hint::NeedsPlate);
        case SubmitResult::Burnt: return reject(Hint::Burnt);
        case SubmitResult::IncompleteDish: return reject(Hint::IncompleteDish);
        }
        return reject(Hint::InvalidDish);
    }
};

class Trash final : public Station {
public:
    using Station::Station;
    InteractionResult interact(std::unique_ptr<Item>& held, const KitchenRules&) override {
        if (!held) return reject(Hint::NoItem);
        held.reset();
        return ok(Hint::Discarded);
    }
};

} // namespace

std::unique_ptr<Station> makeStation(const StationConfig& config, const ProcessingTimes& times) {
    switch (config.type) {
    case StationType::Supply: return std::unique_ptr<Station>(new Supply(config));
    case StationType::Counter: return std::unique_ptr<Station>(new Counter(config));
    case StationType::Chop: return std::unique_ptr<Station>(new Chop(config, times));
    case StationType::Blender: return std::unique_ptr<Station>(new Blender(config, times));
    case StationType::Heat: return std::unique_ptr<Station>(new Heat(config, times));
    case StationType::Plate: return std::unique_ptr<Station>(new Plating(config));
    case StationType::Packing: return std::unique_ptr<Station>(new Packing(config));
    case StationType::Serve: return std::unique_ptr<Station>(new Serve(config));
    case StationType::Trash: return std::unique_ptr<Station>(new Trash(config));
    }
    return nullptr;
}

} // namespace kitchen
