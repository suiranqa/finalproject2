#include "KitchenDemo.h"
#include "OrderSystem.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <queue>
#include <stdexcept>

using namespace kitchen;

namespace {

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool same(GridPoint a, GridPoint b) { return a.x == b.x && a.y == b.y; }
GridPoint cell(Position p) { return {static_cast<int>(p.x) / CellSize, static_cast<int>(p.y) / CellSize}; }
const GridPoint directions[] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};

bool open(const KitchenWorld& world, GridPoint pos) {
    if (world.isWall(pos)) return false;
    for (const auto& station : world.stations()) {
        if (same(station->config().cell, pos)) return false;
    }
    return true;
}

void move(KitchenWorld& world, int x, int y, float dt) {
    world.setMovement(x, y);
    world.update(dt);
    world.setMovement(0, 0);
}

void walkTo(KitchenWorld& world, GridPoint destination) {
    const auto start = cell(world.player().position());
    const int columns = world.config().columns;
    const auto index = [=](GridPoint p) { return p.y * columns + p.x; };
    std::vector<GridPoint> parent(columns * world.config().rows, {-1, -1});
    std::queue<GridPoint> queue;
    parent[index(start)] = start;
    queue.push(start);
    while (!queue.empty() && parent[index(destination)].x < 0) {
        const auto current = queue.front();
        queue.pop();
        for (const auto dir : directions) {
            const GridPoint next{current.x + dir.x, current.y + dir.y};
            if (!open(world, next) || parent[index(next)].x >= 0) continue;
            parent[index(next)] = current;
            queue.push(next);
        }
    }
    check(parent[index(destination)].x >= 0, "walkable destination");
    std::vector<GridPoint> path;
    for (auto p = destination; !same(p, start); p = parent[index(p)]) path.push_back(p);
    path.push_back(start);
    for (auto it = path.rbegin(); it != path.rend(); ++it) {
        auto p = world.player().position();
        const float dx = (it->x + 0.5f) * CellSize - p.x;
        const float dy = (it->y + 0.5f) * CellSize - p.y;
        if (std::abs(dx) > 0.001f) move(world, dx > 0 ? 1 : -1, 0, std::abs(dx) / MoveSpeed);
        if (std::abs(dy) > 0.001f) move(world, 0, dy > 0 ? 1 : -1, std::abs(dy) / MoveSpeed);
        check(same(cell(world.player().position()), *it), "actual navigation along open tiles");
    }
}

const Station& station(const KitchenWorld& world, int id) {
    for (const auto& s : world.stations()) {
        if (s->config().id == id) return *s;
    }
    throw std::runtime_error("missing station " + std::to_string(id));
}

void approach(KitchenWorld& world, int id) {
    const auto destination = station(world, id).config().cell;
    for (const auto dir : directions) {
        const GridPoint adjacent{destination.x - dir.x, destination.y - dir.y};
        if (!open(world, adjacent)) continue;
        walkTo(world, adjacent);
        move(world, dir.x, dir.y, 0.02f);
        if (world.target() == &station(world, id)) return;
    }
    throw std::runtime_error("cannot face station " + std::to_string(id));
}

void act(KitchenWorld& world, int id, Hint expected) {
    approach(world, id);
    const Hint actual = world.handleInteract().hint;
    if (actual != expected) {
        throw std::runtime_error("station " + std::to_string(id) + " expected hint " +
                                 std::to_string(static_cast<int>(expected)) + " but got " +
                                 std::to_string(static_cast<int>(actual)));
    }
}

KitchenWorld kitchen(bool island, KitchenRules rules = demoRules()) {
    KitchenWorld world;
    world.bindRules(std::move(rules));
    std::string error;
    const bool loaded = world.load(demoKitchen(island), error);
    check(loaded, error.c_str());
    return world;
}

void mapsAndMovement() {
    auto world = kitchen(false);
    const auto start = world.player().position();
    move(world, 1, 0, 0.1f);
    const auto flat = world.player().position();
    check(std::abs(flat.x - start.x - 18.0f) < 0.01f, "cardinal speed");
    world.reset();
    move(world, 1, 1, 0.1f);
    const auto diagonal = world.player().position();
    check(std::abs(std::hypot(diagonal.x - start.x, diagonal.y - start.y) - 18) < 0.01f,
          "diagonal speed is normalized");
    world.reset();
    move(world, 0, 1, 10);
    check(cell(world.player().position()).y == 3, "large update cannot cross the counter");
    move(world, 1, 1, 0.6f);
    check(world.player().position().y > 4 * CellSize, "can slide around a counter corner");
    move(world, 0, 1, 10);
    check(world.player().position().y <= 8 * CellSize - PlayerRadius, "cannot penetrate top wall");
    move(world, -1, 0, 10);
    check(world.player().position().x >= CellSize + PlayerRadius, "cannot penetrate left wall");

    for (const bool island : {false, true}) {
        auto layout = kitchen(island);
        for (int id = 1; id <= 10; ++id) approach(layout, id);
    }

    auto config = demoKitchen(false);
    std::string error;
    config.columns = 17;
    check(!world.load(config, error) && !error.empty(), "invalid dims");
    config = demoKitchen(false);
    config.spawn = config.stations[0].cell;
    check(!world.load(config, error), "blocked spawn");
    config = demoKitchen(false);
    config.stations[1].cell = config.stations[0].cell;
    check(!world.load(config, error), "overlap detection");
    config.stations[1].cell = {-1, 5};
    check(!world.load(config, error), "out-of-bounds station");
    config = demoKitchen(false);
    config.stations.pop_back();
    config.stations.pop_back();
    check(!world.load(config, error), "missing counter");
    config = demoKitchen(false);
    config.times.meatHeat = std::numeric_limits<float>::quiet_NaN();
    check(!world.load(config, error), "invalid processing time");

    config = demoKitchen(false);
    config.walls = {{7, 3}};
    check(world.load(config, error), "wall sight-line fixture");
    move(world, 0, 1, 16.0f / MoveSpeed);
    check(!world.target(), "target cannot be selected through a wall");
    config = demoKitchen(false);
    std::swap(config.stations[8], config.stations[9]);
    config.stations[8].cell = {6, 3};
    config.stations[9].cell = {8, 3};
    check(world.load(config, error) && world.target()->config().id == 9, "equal range uses station ID");
}

void transferAndProcessing() {
    auto world = kitchen(false);
    act(world, 1, Hint::PickedUp);
    const auto* tomato = world.player().held();
    act(world, 1, Hint::HandsFull);
    check(world.player().held() == tomato, "supply does not replace held item");
    act(world, 9, Hint::Placed);
    check(station(world, 9).item() == tomato && !world.player().held(), "counter owns the transferred item");
    act(world, 2, Hint::PickedUp);
    const auto* lettuce = world.player().held();
    act(world, 9, Hint::Occupied);
    check(world.player().held() == lettuce && station(world, 9).item() == tomato, "full counter is atomic");
    act(world, 5, Hint::UnsupportedItem);
    act(world, 4, Hint::Placed);
    world.update(4);
    check(station(world, 4).process() == Process::Waiting, "chopping requires a separate start");
    act(world, 4, Hint::Started);
    world.update(1.0f);
    check(world.handleInteract().hint == Hint::Busy && station(world, 4).progress() == 0.5f,
          "interacting does not restart the cut");
    world.update(0.99f);
    check(station(world, 4).process() == Process::Chopping, "cut does not finish early");
    world.update(0.02f);
    check(world.handleInteract().hint == Hint::PickedUp && world.player().held()->ingredient.wasChopped,
          "cut completes and preserves history");
    act(world, 4, Hint::UnsupportedItem);
    act(world, 8, Hint::Discarded);
    act(world, 9, Hint::PickedUp);
    act(world, 8, Hint::Discarded);

    act(world, 3, Hint::PickedUp);
    act(world, 5, Hint::Started);
    world.update(4);
    check(world.handleInteract().hint == Hint::Busy, "cannot remove meat early");
    world.update(1);
    check(station(world, 5).process() == Process::Cooked && station(world, 5).progress() == 0.0f,
          "cooked starts the burn timer");
    world.update(3);
    check(station(world, 5).process() == Process::Cooked, "meat remains cooked for four seconds");
    world.update(1);
    check(station(world, 5).process() == Process::Burnt, "meat burns");
    check(world.handleInteract().hint == Hint::PickedUp && station(world, 5).progress() == 0.0f,
          "removal clears heat state");
    act(world, 8, Hint::Discarded);
    act(world, 3, Hint::PickedUp);
    act(world, 5, Hint::Started);
    world.update(9);
    check(station(world, 5).process() == Process::Burnt, "large dt crosses both heating boundaries");
}

void chop(KitchenWorld& world, int supply, float seconds) {
    act(world, supply, Hint::PickedUp);
    act(world, 4, Hint::Placed);
    act(world, 4, Hint::Started);
    world.update(seconds);
    check(world.handleInteract().hint == Hint::PickedUp, "take chopped ingredient");
}

void blenderFlow() {
    auto home = makeDefaultLevels().front();
    OrderSession session;
    std::string error;
    home.kitchen.times.tomatoBlend = 0.0f;
    check(!session.start(home, error), "reject zero blend duration");
    home.kitchen.times.tomatoBlend = 2.5f;
    check(session.start(home, error), "start home kitchen with blender");
    auto& world = session.world();
    const int blender = 11;
    const auto& mixer = station(world, blender);
    for (const auto& entry : world.stations()) approach(world, entry->config().id);
    act(world, blender, Hint::NoItem);
    act(world, 1, Hint::PickedUp);
    const auto* tomato = world.player().held();
    act(world, blender, Hint::ChopTomatoFirst);
    check(world.player().held() == tomato && !mixer.item(), "raw tomato stays in hand");
    act(world, 8, Hint::Discarded);
    chop(world, 2, home.kitchen.times.lettuceChop);
    act(world, blender, Hint::UnsupportedItem);
    act(world, 8, Hint::Discarded);

    act(world, 6, Hint::PlateCreated);
    chop(world, 1, home.kitchen.times.tomatoChop);
    act(world, blender, Hint::Placed);
    session.update(4.0f);
    check(mixer.process() == Process::Waiting && mixer.progress() == 0.0f,
          "placing a tomato waits for a separate start");
    act(world, 1, Hint::PickedUp);
    act(world, blender, Hint::Occupied);
    act(world, 8, Hint::Discarded);
    act(world, blender, Hint::Started);
    session.update(1.25f);
    check(world.handleInteract().hint == Hint::Busy && !world.player().held(),
          "cannot remove a tomato while blending");
    session.pause();
    session.update(5.0f);
    check(mixer.process() == Process::Blending && mixer.progress() == 0.5f,
          "pause freezes blender progress");
    session.resume();
    session.update(1.25f);
    check(mixer.process() == Process::Blended && mixer.progress() == 1.0f,
          "blend finishes at configured duration");
    session.update(6.0f);
    act(world, blender, Hint::PickedUp);
    check(!mixer.item() && mixer.process() == Process::Idle && mixer.progress() == 0.0f,
          "pickup clears the blender");
    act(world, blender, Hint::UnsupportedItem);
    act(world, 6, Hint::Added);
    act(world, 6, Hint::PickedUp);
    const auto& contents = world.player().held()->plate.ingredients;
    check(contents.size() == 1 && contents.front().type == Ingredient::Tomato &&
          contents.front().state == State::Pureed && contents.front().wasChopped,
          "plating preserves puree and its preparation history");
    check(!session.recipes().canAppend(world.player().held()->plate,
          {Ingredient::Lettuce, State::Chopped, true}), "puree cannot substitute for salad tomato");
    act(world, 8, Hint::Discarded);

    chop(world, 1, home.kitchen.times.tomatoChop);
    act(world, blender, Hint::Placed);
    act(world, blender, Hint::Started);
    session.update(1.0f);
    check(session.start(home, error), "restart during blending");
    const auto& fresh = station(world, blender);
    check(!fresh.item() && fresh.process() == Process::Idle && fresh.progress() == 0.0f,
          "restart clears blender contents and timer");
}

void serveDemoRecipes() {
    for (bool island : {false, true}) {
        auto world = kitchen(island);
        act(world, 6, Hint::PlateCreated);
        const int first = island ? 2 : 1;
        const int second = island ? 1 : 2;
        chop(world, first, 2);
        act(world, 6, Hint::Added);
        chop(world, first, 2);
        const auto* duplicate = world.player().held();
        act(world, 6, Hint::IngredientRejected);
        check(world.player().held() == duplicate && station(world, 6).item()->plate.ingredients.size() == 1,
              "rejected ingredient does not move");
        act(world, 8, Hint::Discarded);
        chop(world, second, 2);
        act(world, 6, Hint::Added);
        act(world, 6, Hint::PickedUp);
        check(world.dishName(world.player().held()->plate) == "Salad", "both salad orders identify");
        act(world, 6, Hint::Placed);
        act(world, 6, Hint::PickedUp);
        act(world, 7, Hint::Submitted);
        check(!world.player().held(), "successful service consumes the plate");
    }

    auto world = kitchen(false);
    act(world, 6, Hint::PlateCreated);
    act(world, 3, Hint::PickedUp);
    act(world, 5, Hint::Started);
    world.update(5);
    check(world.handleInteract().hint == Hint::PickedUp, "take cooked steak");
    act(world, 6, Hint::Added);
    act(world, 6, Hint::PickedUp);
    check(world.dishName(world.player().held()->plate) == "Steak", "direct-cooked meat gives steak");
    act(world, 7, Hint::Submitted);

    act(world, 6, Hint::PlateCreated);
    chop(world, 3, 3);
    act(world, 5, Hint::Started);
    world.update(5);
    check(world.handleInteract().hint == Hint::PickedUp && world.player().held()->ingredient.wasChopped,
          "cooking preserves chopped meat history");
    act(world, 6, Hint::Added);
    chop(world, 1, 2);
    act(world, 6, Hint::Added);
    act(world, 6, Hint::PickedUp);
    check(world.dishName(world.player().held()->plate) == "Tomato & meat", "combined recipe");
    act(world, 7, Hint::Submitted);
}

void lifecycleChecks() {
    KitchenWorld world;
    std::string error;
    InteractionResult result;
    int calls = 0;
    for (int i = 0; i < 10; ++i) {
        auto config = demoKitchen(i % 2 != 0);
        config.times.meatHeat = 30;
        check(world.load(config, error), "switch layout");
        check(!world.player().held() && !world.takeInteraction(result) &&
              same(cell(world.player().position()), config.spawn), "fresh layout");
        auto rules = demoRules();
        rules.submit = [&](const PlateData&) { ++calls; return SubmitResult::Success; };
        world.bindRules(std::move(rules));
        act(world, 3, Hint::PickedUp);
        act(world, 5, Hint::Started);
        act(world, 1, Hint::PickedUp);
        act(world, 4, Hint::Placed);
        act(world, 4, Hint::Started);
        world.update(0.5f);
        const auto heat = station(world, 5).progress();
        const auto cut = station(world, 4).progress();
        const auto pos = world.player().position();
        check(heat > 0 && heat < 1 && cut > 0 && cut < 1, "both stations active");
        world.setMovement(1, 0);
        world.setInteractPressed(true);
        world.setPaused(true);
        world.setPaused(true);
        world.setMovement(0, -1);
        world.setInteractPressed(true);
        world.update(10);
        check(world.handleInteract().hint == Hint::NotRunning &&
              station(world, 4).progress() == cut && station(world, 5).progress() == heat,
              "pause freezes both processes and blocks direct interaction");
        world.setPaused(false);
        world.update(0.1f);
        check(!world.takeInteraction(result) && world.player().position().x == pos.x &&
              world.player().position().y == pos.y && station(world, 4).progress() > cut &&
              station(world, 5).progress() > heat, "resume with no stale input");
        world.reset();
        check(!station(world, 4).item() && !station(world, 5).item(), "restart clears both stations");
        act(world, 6, Hint::PlateCreated);
        act(world, 6, Hint::PickedUp);
        approach(world, 7);
        world.setInteractPressed(true);
        world.clearInput();
        world.update(0.1f);
        check(calls == i, "focus loss cancels pending service");
        world.setInteractPressed(true);
        world.finish(0.05f);
        world.setPaused(false);
        world.update(10);
        check(world.player().held() && calls == i && !world.takeInteraction(result) &&
              world.handleInteract().hint == Hint::NotRunning, "no service on last frame or after");
        world.reset();
        act(world, 6, Hint::PlateCreated);
        act(world, 6, Hint::PickedUp);
        act(world, 7, Hint::Submitted);
        check(calls == i + 1, "one service after restart");
        world.stop();
        world.stop();
        world.reset();
        act(world, 6, Hint::PlateCreated);
        act(world, 6, Hint::PickedUp);
        act(world, 7, Hint::SubmissionUnavailable);
        check(calls == i + 1, "exit disconnects old session");
    }
    auto hot = kitchen(false);
    act(hot, 3, Hint::PickedUp);
    act(hot, 5, Hint::Started);
    hot.update(8.75f);
    hot.setPaused(true);
    hot.update(10);
    check(station(hot, 5).process() == Process::Cooked, "burn timer frozen");
    hot.setPaused(false);
    hot.finish(0.125f);
    const auto finalProgress = station(hot, 5).progress();
    hot.finish(1);
    hot.update(1);
    check(std::abs(finalProgress - 3.875f / 4) < 0.0001f &&
          station(hot, 5).progress() == finalProgress, "last partial frame advances only once");
}

void callbacksAndInput() {
    int requests = 0;
    bool accept = false;
    auto world = kitchen(false);
    auto rules = demoRules();
    rules.submit = [&](const PlateData& snapshot) {
        ++requests;
        check(snapshot.ingredients.empty(), "serve passes an immutable value snapshot");
        check(world.handleInteract().hint == Hint::Busy, "serve is guarded against reentry");
        return accept ? SubmitResult::Success : SubmitResult::NoMatchingOrder;
    };
    world.bindRules(std::move(rules));
    act(world, 6, Hint::PlateCreated);
    act(world, 6, Hint::PickedUp);
    approach(world, 7);
    world.setInteractPressed(true);
    world.clearInput();
    world.update(0.1f);
    check(requests == 0, "clearing input cancels queued interactions");
    auto held = world.player().held();
    world.setInteractPressed(true);
    world.update(0.1f);
    InteractionResult result;
    check(world.takeInteraction(result) && result.hint == Hint::NoMatchingOrder &&
          !result.success && world.player().held() == held, "failed service preserves the plate");
    world.setInteractPressed(true);
    world.update(0.1f);
    check(!world.takeInteraction(result) && requests == 1, "held key cannot resubmit");
    accept = true;
    world.setInteractPressed(false);
    world.setInteractPressed(true);
    world.update(0.1f);
    check(requests == 2 && !world.player().held(), "next press serves exactly once");
    act(world, 3, Hint::PickedUp);
    act(world, 5, Hint::Started);
    world.update(1);
    world.clearInput();
    const auto progress = station(world, 5).progress();
    world.update(0);
    check(station(world, 5).progress() == progress, "without running dt, station time stays frozen");
    world.reset();
    check(!station(world, 5).item() && !world.player().held() &&
          same(cell(world.player().position()), world.config().spawn), "reset clears kitchen state");

    GameSession starter;
    PlateData salad;
    salad.ingredients = {{Ingredient::Lettuce, State::Chopped, true}, {Ingredient::Tomato, State::Raw, false}};
    check(starter.submitPlate(salad) == SubmitResult::InvalidDish && starter.score() == 0, "starter rejects raw salad");
    salad.ingredients[1] = {Ingredient::Tomato, State::Chopped, true};
    check(starter.submitPlate(salad) == SubmitResult::Success && starter.score() == 60, "starter accepts salad");
    check(starter.submitPlate(salad) == SubmitResult::NoMatchingOrder && starter.score() == 60,
          "starter fixture still prevents double-counting");
}

void orderSessionFlow() {
    auto levels = makeDefaultLevels();
    LevelConfig level = levels.front();
    level.durationSeconds = 20.0f;
    level.targetScore = 60;
    OrderSession session;
    std::string error;
    check(session.start(level, error), error.c_str());

    KitchenWorld& world = session.world();
    act(world, 6, Hint::PlateCreated);
    chop(world, 1, 2.0f);
    act(world, 6, Hint::Added);
    chop(world, 2, 2.0f);
    act(world, 6, Hint::Added);
    act(world, 6, Hint::PickedUp);
    act(world, 7, Hint::Submitted);
    check(session.score() == 60 && session.successfulOrderCount() == 1 && session.reachedTarget(),
          "order session scores and counts one fulfilled order");
    check(session.state() == SessionState::Running, "reaching target does not end the shift");

    session.update(1.0f);
    const float beforePause = session.remainingSeconds();
    session.pause();
    session.update(5.0f);
    check(session.state() == SessionState::Paused && session.remainingSeconds() == beforePause,
          "paused order session freezes level time");
    session.resume();
    session.update(session.remainingSeconds());
    check(session.state() == SessionState::Finished && session.reachedTarget(),
          "order session finishes only when its timer expires");

    check(session.start(level, error), error.c_str());
    check(session.score() == 0 && session.successfulOrderCount() == 0 &&
          session.remainingSeconds() == level.durationSeconds &&
          session.state() == SessionState::Running && session.activeOrders().size() == level.initialOrders.size(),
          "starting the level again resets order, score, and time");
    session.stop();
}

void prepareSalad(OrderSession& session) {
    KitchenWorld& world = session.world();
    act(world, 6, Hint::PlateCreated);
    chop(world, 1, session.level().kitchen.times.tomatoChop);
    act(world, 6, Hint::Added);
    chop(world, 2, session.level().kitchen.times.lettuceChop);
    act(world, 6, Hint::Added);
    act(world, 6, Hint::PickedUp);
}

void serveSalad(OrderSession& session) {
    prepareSalad(session);
    KitchenWorld& world = session.world();
    act(world, 7, Hint::Submitted);
}

LevelConfig comboTestLevel() {
    LevelConfig level = makeDefaultLevels().front();
    level.durationSeconds = 600.0f;
    level.initialOrders = {"salad"};
    level.repeatingOrderSequence = {"salad"};
    level.orderSpawnInterval = 0.1f;
    level.maxActiveOrders = 3;
    return level;
}

void pureeRecipeFlow() {
    RecipeBook recipes;
    const Recipe* pureeRecipe = recipes.find("tomato_puree_soup");
    check(pureeRecipe && pureeRecipe->score == 70 && pureeRecipe->orderDuration == 60.0f,
          "tomato puree recipe uses the agreed values");
    PlateData pureePlate{{{Ingredient::Tomato, State::Pureed, true}}};
    PlateData choppedPlate{{{Ingredient::Tomato, State::Chopped, true}}};
    PlateData rawPlate{{{Ingredient::Tomato, State::Raw, false}}};
    check(recipes.identify(pureePlate) == pureeRecipe, "pureed tomato identifies the new recipe");
    check(!recipes.identify(choppedPlate), "chopped tomato cannot substitute for puree");
    check(!recipes.identify(rawPlate) &&
          !recipes.canAppend(PlateData{}, rawPlate.ingredients.front()),
          "raw tomato cannot identify or be plated as puree soup");

    LevelConfig home = makeDefaultLevels().front();
    const LevelConfig island = makeDefaultLevels()[1];
    check(std::find(island.initialOrders.begin(), island.initialOrders.end(), "tomato_puree_soup") == island.initialOrders.end() &&
          std::find(island.repeatingOrderSequence.begin(), island.repeatingOrderSequence.end(),
                    "tomato_puree_soup") == island.repeatingOrderSequence.end(),
          "map without a blender cannot generate puree orders");
    OrderSession session;
    std::string error;
    check(session.start(home, error), error.c_str());
    KitchenWorld& world = session.world();
    check(session.activeOrders().size() == 3 &&
          session.activeOrders()[2].recipeId == "tomato_puree_soup",
          "home kitchen starts with the puree order");
    act(world, 6, Hint::PlateCreated);
    chop(world, 1, home.kitchen.times.tomatoChop);
    act(world, 6, Hint::Added);
    act(world, 6, Hint::PickedUp);
    const Item* choppedDish = world.player().held();
    act(world, 7, Hint::IncompleteDish);
    check(world.player().held() == choppedDish && session.score() == 0 &&
          session.activeOrders().size() == 3,
          "chopped tomato does not fulfill puree order or consume the plate");
    act(world, 8, Hint::Discarded);

    act(world, 6, Hint::PlateCreated);
    chop(world, 1, home.kitchen.times.tomatoChop);
    act(world, 11, Hint::Placed);
    act(world, 11, Hint::Started);
    session.update(home.kitchen.times.tomatoBlend);
    check(station(world, 11).process() == Process::Blended, "session advances blender to puree");
    act(world, 11, Hint::PickedUp);
    act(world, 6, Hint::Added);
    act(world, 6, Hint::PickedUp);
    const int before = session.score();
    act(world, 7, Hint::Submitted);
    check(session.score() == before + 70 && session.successfulOrderCount() == 1,
          "puree order is submitted and scored once");
    check(session.activeOrders().size() == 2, "puree submission removes only its matching order");
}

void orderManagerBoundaries() {
    RecipeBook recipes;
    OrderManager orders;
    std::string error;
    check(orders.reset({}, {"salad"}, 10.0f, 3, recipes, error), error.c_str());
    orders.update(9.99f, recipes);
    check(orders.activeOrders().empty(), "no repeating order appears before its interval");
    orders.update(0.01f, recipes, true);
    check(orders.activeOrders().empty(), "no order spawns at the level end timestamp");

    check(orders.reset({}, {"salad"}, 10.0f, 3, recipes, error), error.c_str());
    orders.update(10.0f, recipes);
    check(orders.activeOrders().size() == 1, "order appears at an ordinary spawn boundary");

    check(orders.reset({"salad"}, {"salad"}, 60.0f, 1, recipes, error), error.c_str());
    orders.update(60.0f, recipes);
    check(orders.expiredCount() == 1 && orders.activeOrders().size() == 1 &&
          orders.activeOrders().front().id == 2,
          "expiration at a spawn boundary removes the old order before spawning the next");
}

void takeawayFlow() {
    OrderSession session;
    auto level = makeDefaultLevels().back();
    std::string error;
    check(session.start(level, error), "load island with packing");
    auto& world = session.world();
    for (const auto& s : world.stations()) approach(world, s->config().id);
    act(world, 12, Hint::NeedsPlate);
    act(world, 6, Hint::PlateCreated);
    act(world, 6, Hint::PickedUp);
    act(world, 12, Hint::IncompleteDish);
    act(world, 8, Hint::Discarded);
    prepareSalad(session);
    act(world, 7, Hint::NeedsPacking);
    check(!session.score() && session.activeOrders().size() == 2, "unpacked salad rejected");
    act(world, 12, Hint::Packed);
    session.pause();
    session.update(61);
    check(world.player().held()->plate.packed && session.activeOrders()[1].remaining == 60,
          "pause preserves packaging and timer");
    session.resume();
    act(world, 7, Hint::Submitted);
    check(session.score() == 60 && session.activeOrders().size() == 1 &&
          !world.player().held(), "one takeaway delivered");
    level.initialOrders = {"salad", "to-go/salad", "to-go/salad"};
    level.repeatingOrderSequence.clear();
    check(session.start(level, error), "mixed orders");
    prepareSalad(session);
    act(world, 12, Hint::Packed);
    act(world, 7, Hint::Submitted);
    check(session.activeOrders()[0].id == 1 && session.activeOrders()[1].id == 3,
          "oldest matching packaging wins");
    prepareSalad(session);
    act(world, 12, Hint::Packed);
    act(world, 7, Hint::Submitted);
    prepareSalad(session);
    act(world, 12, Hint::Packed);
    act(world, 7, Hint::NeedsUnpacking);
    check(session.comboStreak() == 0 && session.score() == 120, "wrong packaging breaks combo");
    act(world, 12, Hint::Unpacked);
    act(world, 7, Hint::Submitted);
    check(session.score() == 180 && session.activeOrders().empty(), "unpack and retry");
    level.initialOrders.clear();
    level.repeatingOrderSequence = {"to-go/salad"};
    level.orderSpawnInterval = 65;
    check(session.start(level, error), "repeating takeaway");
    session.update(65);
    prepareSalad(session);
    act(world, 12, Hint::Packed);
    session.update(60);
    act(world, 7, Hint::NoMatchingOrder);
    check(!session.score() && world.player().held()->plate.packed, "expired order retains box");
    level.kitchen.stations.pop_back();
    check(!session.start(level, error), "reject missing packer");
    level.repeatingOrderSequence = {"salad"};
    level.orderSpawnInterval = 1e-8f;
    check(!session.start(level, error), "reject non-progressing spawn interval");
}

void comboFlow() {
    const LevelConfig level = comboTestLevel();
    OrderSession session;
    std::string error;
    check(session.start(level, error), error.c_str());
    for (int i = 0; i < 2; ++i) {
        serveSalad(session);
        session.update(0.1f);
        check(session.takeComboReward() == 0, "first two deliveries have no combo reward");
    }
    serveSalad(session);
    check(session.comboStreak() == 3 && session.score() == 200 &&
          session.comboBonusScore() == 20 && session.takeComboReward() == 20,
          "third correct delivery earns one 20 point bonus");
    check(session.takeComboReward() == 0 && session.score() == 200,
          "one combo milestone cannot be displayed or scored twice");

    for (int i = 3; i < 6; ++i) {
        session.update(0.1f);
        serveSalad(session);
        if (i < 5) check(session.takeComboReward() == 0, "fourth and fifth deliveries do not reward");
    }
    check(session.comboStreak() == 6 && session.score() == 400 &&
          session.comboBonusScore() == 40 && session.takeComboReward() == 20,
          "six consecutive deliveries accumulate 40 bonus points");

    for (int i = 6; i < 9; ++i) {
        session.update(0.1f);
        serveSalad(session);
        if (i < 8) check(session.takeComboReward() == 0, "seventh and eighth deliveries do not reward");
    }
    check(session.comboStreak() == 9 && session.score() == 600 &&
          session.comboBonusScore() == 60 && session.takeComboReward() == 20,
          "ninth delivery accumulates 60 bonus points");

    session.pause();
    session.resume();
    check(session.comboStreak() == 9 && session.comboBonusScore() == 60,
          "pause and resume preserve the combo");
    check(session.start(level, error) && session.comboStreak() == 0 &&
          session.comboBonusScore() == 0 && session.score() == 0,
          "restart clears combo and total score");
    check(session.start(makeDefaultLevels()[1], error) && session.comboStreak() == 0 &&
          session.comboBonusScore() == 0, "switching level clears the combo");

    check(session.start(level, error), error.c_str());
    serveSalad(session);
    session.update(0.1f);
    serveSalad(session);
    check(session.comboStreak() == 2, "two correct orders establish a streak");
    act(session.world(), 6, Hint::PlateCreated);
    chop(session.world(), 1, level.kitchen.times.tomatoChop);
    act(session.world(), 6, Hint::Added);
    act(session.world(), 6, Hint::PickedUp);
    act(session.world(), 7, Hint::IncompleteDish);
    check(session.comboStreak() == 0 && session.score() == 120,
          "an incorrect delivery resets combo without awarding points");
    act(session.world(), 8, Hint::Discarded);
    session.update(0.1f);
    serveSalad(session);
    check(session.comboStreak() == 1 && session.score() == 180,
          "correct delivery after an error starts from one");

    check(session.start(level, error), error.c_str());
    serveSalad(session);
    session.update(0.1f);
    serveSalad(session);
    check(session.comboStreak() == 2, "timeout scenario establishes a streak");
    session.update(60.1f);
    check(session.comboStreak() == 0, "any expired order resets combo");
    serveSalad(session);
    check(session.comboStreak() == 1, "correct delivery after timeout starts from one");
}

void comboTimeoutDeliveryRace() {
    LevelConfig level = makeDefaultLevels().front();
    level.initialOrders = {"salad", "salad", "salad"};
    level.repeatingOrderSequence.clear();
    level.maxActiveOrders = 3;
    OrderSession session;
    std::string error;
    check(session.start(level, error), error.c_str());
    serveSalad(session);
    serveSalad(session);
    check(session.comboStreak() == 2 && session.score() == 120,
          "race scenario starts at two correct deliveries");

    session.update(59.95f);
    prepareSalad(session);
    approach(session.world(), 7);
    session.world().setInteractPressed(true);
    session.update(0.1f);
    InteractionResult result;
    check(session.world().takeInteraction(result), "same-frame delivery produces an interaction result");
    if (result.hint != Hint::NoMatchingOrder) {
        throw std::runtime_error("same-frame delivery expected no matching order but got hint " +
                                 std::to_string(static_cast<int>(result.hint)));
    }
    if (session.expiredOrderCount() != 1 || session.comboStreak() != 0 ||
        session.score() != 120 || session.comboBonusScore() != 0 ||
        session.takeComboReward() != 0) {
        throw std::runtime_error("same-frame timeout state: expired=" +
            std::to_string(session.expiredOrderCount()) + " streak=" +
            std::to_string(session.comboStreak()) + " score=" +
            std::to_string(session.score()) + " bonus=" +
            std::to_string(session.comboBonusScore()));
    }
}

} // namespace

int main() {
    try {
        mapsAndMovement();
        transferAndProcessing();
        blenderFlow();
        serveDemoRecipes();
        callbacksAndInput();
        lifecycleChecks();
        orderSessionFlow();
        pureeRecipeFlow();
        orderManagerBoundaries();
        takeawayFlow();
        comboFlow();
        comboTimeoutDeliveryRace();
        std::cout << "All kitchen acceptance scenarios passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
