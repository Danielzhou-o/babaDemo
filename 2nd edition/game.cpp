#include "game.h"

#include <QSet>

#include <algorithm>

// ---------------------------------------------------------------- 名称

QString nounText(NounKind kind)
{
    switch (kind) {
    case NounKind::Baba:
        return QStringLiteral("BABA");
    case NounKind::Keke:
        return QStringLiteral("KEKE");
    case NounKind::Box:
        return QStringLiteral("BOX");
    case NounKind::Wall:
        return QStringLiteral("WALL");
    case NounKind::Flag:
        return QStringLiteral("FLAG");
    }
    return QString();
}

QString stateText(StateKind kind)
{
    switch (kind) {
    case StateKind::You:
        return QStringLiteral("YOU");
    case StateKind::Move:
        return QStringLiteral("MOVE");
    case StateKind::Push:
        return QStringLiteral("PUSH");
    case StateKind::Win:
        return QStringLiteral("WIN");
    case StateKind::Defeat:
        return QStringLiteral("DEFEAT");
    case StateKind::Stop:
        return QStringLiteral("STOP");
    case StateKind::Weak:
        return QStringLiteral("WEAK");
    case StateKind::Sink:
        return QStringLiteral("SINK");
    case StateKind::Open:
        return QStringLiteral("OPEN");
    case StateKind::Shut:
        return QStringLiteral("SHUT");
    }
    return QString();
}

namespace {

std::unique_ptr<substance> createObject(NounKind kind, int x, int y)
{
    switch (kind) {
    case NounKind::Baba:
        return std::make_unique<Baba>(x, y);
    case NounKind::Keke:
        return std::make_unique<Keke>(x, y);
    case NounKind::Box:
        return std::make_unique<Box>(x, y);
    case NounKind::Wall:
        return std::make_unique<Wall>(x, y);
    case NounKind::Flag:
        return std::make_unique<Flag>(x, y);
    }
    return nullptr;
}

void setStateFlag(substance *s, StateKind kind, bool on)
{
    switch (kind) {
    case StateKind::You:
        s->isYou = on;
        break;
    case StateKind::Move:
        s->isMove = on;
        break;
    case StateKind::Push:
        s->isPush = on;
        break;
    case StateKind::Win:
        s->isWin = on;
        break;
    case StateKind::Defeat:
        s->isDefeat = on;
        break;
    case StateKind::Stop:
        s->isStop = on;
        break;
    case StateKind::Weak:
        s->isWeak = on;
        break;
    case StateKind::Sink:
        s->isSink = on;
        break;
    case StateKind::Open:
        s->isOpen = on;
        break;
    case StateKind::Shut:
        s->isShut = on;
        break;
    }
}

int directionFrom(int dx, int dy)
{
    if (dx > 0)
        return 1; // 右
    if (dy > 0)
        return 2; // 下
    if (dx < 0)
        return 3; // 左
    return 4;     // 上
}

int dirDx(int direction)
{
    if (direction == 1)
        return 1;
    if (direction == 3)
        return -1;
    return 0;
}

int dirDy(int direction)
{
    if (direction == 2)
        return 1;
    if (direction == 4)
        return -1;
    return 0;
}

int oppositeDirection(int direction)
{
    switch (direction) {
    case 1:
        return 3;
    case 2:
        return 4;
    case 3:
        return 1;
    case 4:
        return 2;
    default:
        return 1;
    }
}

} // namespace

// ---------------------------------------------------------------- Level

void Level::addObject(NounKind nounKind, int x, int y, int direction)
{
    EntitySpec spec;
    spec.kind = EntitySpec::Kind::Object;
    spec.noun = nounKind;
    spec.x = x;
    spec.y = y;
    spec.direction = direction;
    entities.push_back(spec);
}

void Level::addNoun(NounKind nounKind, int x, int y)
{
    EntitySpec spec;
    spec.kind = EntitySpec::Kind::NounText;
    spec.noun = nounKind;
    spec.x = x;
    spec.y = y;
    entities.push_back(spec);
}

void Level::addState(StateKind stateKind, int x, int y)
{
    EntitySpec spec;
    spec.kind = EntitySpec::Kind::StateText;
    spec.state = stateKind;
    spec.x = x;
    spec.y = y;
    entities.push_back(spec);
}

void Level::addIs(int x, int y)
{
    EntitySpec spec;
    spec.kind = EntitySpec::Kind::IsText;
    spec.x = x;
    spec.y = y;
    entities.push_back(spec);
}

void Level::addNot(int x, int y)
{
    EntitySpec spec;
    spec.kind = EntitySpec::Kind::NotText;
    spec.x = x;
    spec.y = y;
    entities.push_back(spec);
}

void Level::addAnd(int x, int y)
{
    EntitySpec spec;
    spec.kind = EntitySpec::Kind::AndText;
    spec.x = x;
    spec.y = y;
    entities.push_back(spec);
}

void Level::addBorder()
{
    for (int x = 0; x < width; ++x) {
        addObject(NounKind::Wall, x, 0);
        addObject(NounKind::Wall, x, height - 1);
    }
    for (int y = 1; y < height - 1; ++y) {
        addObject(NounKind::Wall, 0, y);
        addObject(NounKind::Wall, width - 1, y);
    }
}

Level Level::demoPushBox()
{
    Level level;
    level.name = QStringLiteral("推开箱子");
    level.width = 13;
    level.height = 9;
    level.addBorder();

    // BABA IS YOU
    level.addNoun(NounKind::Baba, 1, 1);
    level.addIs(2, 1);
    level.addState(StateKind::You, 3, 1);

    // BOX IS PUSH
    level.addNoun(NounKind::Box, 1, 3);
    level.addIs(2, 3);
    level.addState(StateKind::Push, 3, 3);

    // WALL IS STOP
    level.addNoun(NounKind::Wall, 1, 4);
    level.addIs(2, 4);
    level.addState(StateKind::Stop, 3, 4);

    // FLAG IS WIN
    level.addNoun(NounKind::Flag, 9, 1);
    level.addIs(10, 1);
    level.addState(StateKind::Win, 11, 1);

    // 中间一列墙，唯一缺口被箱子堵住
    for (int y = 2; y <= 6; ++y)
        level.addObject(NounKind::Wall, 6, y);

    level.addObject(NounKind::Baba, 2, 7);
    level.addObject(NounKind::Box, 6, 7);
    level.addObject(NounKind::Flag, 10, 7);
    return level;
}

Level Level::demoAssembleRule()
{
    Level level;
    level.name = QStringLiteral("拼出规则");
    level.width = 13;
    level.height = 9;
    level.addBorder();

    // BABA IS YOU
    level.addNoun(NounKind::Baba, 1, 1);
    level.addIs(2, 1);
    level.addState(StateKind::You, 3, 1);

    // 已经摆好 FLAG 和 WIN，只差中间的 IS
    level.addNoun(NounKind::Flag, 9, 3);
    level.addState(StateKind::Win, 11, 3);
    level.addIs(10, 5);

    level.addObject(NounKind::Baba, 10, 7);
    level.addObject(NounKind::Flag, 11, 7);
    return level;
}

Level Level::demoMove()
{
    Level level;
    level.name = QStringLiteral("MOVE 演示");
    level.width = 15;
    level.height = 11;
    level.addBorder();

    // BABA IS YOU：文字块四周都留了空格，可以推动
    level.addNoun(NounKind::Baba, 3, 2);
    level.addIs(4, 2);
    level.addState(StateKind::You, 5, 2);

    // KEKE IS MOVE
    level.addNoun(NounKind::Keke, 10, 2);
    level.addIs(11, 2);
    level.addState(StateKind::Move, 12, 2);

    // KEKE IS DEFEAT
    level.addNoun(NounKind::Keke, 10, 4);
    level.addIs(11, 4);
    level.addState(StateKind::Defeat, 12, 4);

    // WALL IS STOP
    level.addNoun(NounKind::Wall, 2, 8);
    level.addIs(3, 8);
    level.addState(StateKind::Stop, 4, 8);

    // FLAG IS WIN
    level.addNoun(NounKind::Flag, 10, 8);
    level.addIs(11, 8);
    level.addState(StateKind::Win, 12, 8);

    // 每回合向下走一格的 KEKE，会横穿 BABA 的路线
    level.addObject(NounKind::Keke, 7, 4, 2);

    level.addObject(NounKind::Baba, 7, 7);
    level.addObject(NounKind::Flag, 12, 7);
    return level;
}

// ---------------------------------------------------------------- Game

void Game::loadLevel(const Level &level)
{
    m_level = level;
    buildEntities();
}

void Game::restart()
{
    // m_level 始终保存着关卡初始布局
    buildEntities();
}

void Game::buildEntities()
{
    m_items.clear();
    while (!m_history.empty())
        m_history.pop();
    m_moved.clear();
    m_turnSerial = 0;
    m_anyDestroyed = false;
    m_rules.clear();
    m_status = Status::Playing;
    m_moves = 0;

    for (const EntitySpec &spec : m_level.entities) {
        switch (spec.kind) {
        case EntitySpec::Kind::Object: {
            std::unique_ptr<substance> object = createObject(spec.noun, spec.x, spec.y);
            if (object) {
                object->direction = spec.direction;
                m_items.push_back(std::move(object));
            }
            break;
        }
        case EntitySpec::Kind::NounText:
            m_items.push_back(std::make_unique<noun>(spec.x, spec.y, spec.noun));
            break;
        case EntitySpec::Kind::StateText:
            m_items.push_back(std::make_unique<state>(spec.x, spec.y, spec.state));
            break;
        case EntitySpec::Kind::IsText:
            m_items.push_back(std::make_unique<is>(spec.x, spec.y));
            break;
        case EntitySpec::Kind::NotText:
            m_items.push_back(std::make_unique<notWord>(spec.x, spec.y));
            break;
        case EntitySpec::Kind::AndText:
            m_items.push_back(std::make_unique<andWord>(spec.x, spec.y));
            break;
        }
    }

    rebuildRules();
    if (applyTransforms())
        rebuildRules();
    destroyDefeatedYou();
    checkWin();
}

void Game::pushHistory()
{
    step snapshot;
    snapshot.items.reserve(m_items.size());
    for (const auto &item : m_items)
        snapshot.items.push_back(item->clone());
    m_history.push(std::move(snapshot));
}

bool Game::undo()
{
    if (m_history.empty())
        return false;

    step snapshot = std::move(m_history.top());
    m_history.pop();

    m_items = std::move(snapshot.items);
    m_status = Status::Playing;
    if (m_moves > 0)
        --m_moves;
    m_moved.clear();

    // 只恢复/重算规则，不重新应用状态词：
    // step 里已经保存了当时的实体种类和状态位，撤销应当原样还原。
    parseRules();
    return true;
}

void Game::clearStates()
{
    for (auto &item : m_items) {
        item->isYou = false;
        item->isMove = false;
        item->isPush = item->isWordEntity(); // 文字天然可推
        item->isWin = false;
        item->isDefeat = false;
        item->isStop = false;
        item->isWeak = false;
        item->isSink = false;
        item->isOpen = false;
        item->isShut = false;
        item->moveSteps = 0;
    }
}

void Game::applyStateRules()
{
    for (const Rule &rule : m_rules) {
        if (!rule.active || rule.negated || rule.isTransform)
            continue;
        for (auto &item : m_items) {
            if (item->isWordEntity() || item->destroyed)
                continue;
            if (item->nounKind() != rule.subject)
                continue;

            if (rule.targetState == StateKind::Move) {
                // MOVE 可叠加：每多一条规则，多走一格
                ++item->moveSteps;
                item->isMove = true;
            } else {
                setStateFlag(item.get(), rule.targetState, true);
            }
        }
    }
}

void Game::parseRules()
{
    m_rules.clear();
    m_suppressedRules.clear();
    m_hasYouRule = false;

    // 以名词文字为句首，只向右/向下读取：
    // 名词 IS [NOT...] 目标 [AND [NOT...] 目标]...
    const coor dirs[2] = {coor(1, 0), coor(0, 1)};

    for (const auto &item : m_items) {
        if (!item->isWordEntity() || item->destroyed)
            continue;

        noun *subject = dynamic_cast<noun *>(item.get());
        if (!subject)
            continue;

        for (const coor &dir : dirs) {
            const coor subjectPos = subject->pos;
            word *isWord = wordAt(subjectPos.x + dir.x, subjectPos.y + dir.y);
            if (!isWord || isWord->wordKind() != WordKind::Is)
                continue;

            const coor isPos = isWord->pos;
            std::vector<coor> prefix{subjectPos, isPos};
            coor cursor(isPos.x + dir.x, isPos.y + dir.y);
            bool firstTarget = true;

            while (true) {
                if (!firstTarget) {
                    word *connector = wordAt(cursor.x, cursor.y);
                    if (!connector || connector->wordKind() != WordKind::And)
                        break;
                    prefix.push_back(cursor);
                    cursor = cursor + dir;
                }

                int notCount = 0;
                std::vector<coor> notTiles;
                while (word *notWordAtCursor = wordAt(cursor.x, cursor.y)) {
                    if (notWordAtCursor->wordKind() != WordKind::Not)
                        break;
                    ++notCount;
                    notTiles.push_back(cursor);
                    prefix.push_back(cursor);
                    cursor = cursor + dir;
                }

                word *targetWord = wordAt(cursor.x, cursor.y);
                if (!targetWord)
                    break;

                const bool negated = (notCount % 2) == 1;
                Rule rule;
                rule.subject = subject->kind();
                rule.negated = negated;
                rule.targetTiles = notTiles;
                rule.targetTiles.push_back(cursor);
                rule.tiles = prefix;
                rule.tiles.push_back(cursor);

                if (noun *target = dynamic_cast<noun *>(targetWord)) {
                    rule.isTransform = true;
                    rule.targetNoun = target->kind();
                } else if (state *target = dynamic_cast<state *>(targetWord)) {
                    rule.isTransform = false;
                    rule.targetState = target->stateKind();
                } else {
                    break;
                }

                m_rules.push_back(rule);

                const coor next = cursor + dir;
                word *nextWord = wordAt(next.x, next.y);
                if (!nextWord || nextWord->wordKind() != WordKind::And)
                    break;
                cursor = next;
                firstTarget = false;
            }
        }
    }

    // 名词1 IS 名词1：压制该名词的其他变换规则
    std::vector<NounKind> selfSubjects;
    for (const Rule &rule : m_rules) {
        if (rule.isTransform && !rule.negated && rule.subject == rule.targetNoun)
            selfSubjects.push_back(rule.subject);
    }
    for (Rule &rule : m_rules) {
        if (!rule.isTransform || rule.negated || rule.subject == rule.targetNoun)
            continue;
        const bool suppressed = std::find(selfSubjects.begin(),
                                          selfSubjects.end(),
                                          rule.subject)
            != selfSubjects.end();
        if (suppressed) {
            rule.active = false;
            m_suppressedRules.push_back(rule.targetTiles.empty() ? rule.tiles
                                                                 : rule.targetTiles);
        }
    }

    // NOT 冲突：否定规则强制压制同目标的肯定规则
    for (Rule &positive : m_rules) {
        if (!positive.active || positive.negated)
            continue;

        for (const Rule &negative : m_rules) {
            if (!negative.negated)
                continue;
            if (negative.subject != positive.subject)
                continue;
            if (negative.isTransform != positive.isTransform)
                continue;
            if (negative.isTransform) {
                if (negative.targetNoun != positive.targetNoun)
                    continue;
            } else {
                if (negative.targetState != positive.targetState)
                    continue;
            }

            positive.active = false;
            m_suppressedRules.push_back(positive.targetTiles.empty() ? positive.tiles
                                                                     : positive.targetTiles);
            break;
        }
    }

    for (const Rule &rule : m_rules) {
        if (rule.active && !rule.negated && !rule.isTransform
            && rule.targetState == StateKind::You) {
            m_hasYouRule = true;
        }
    }
}

void Game::rebuildRules()
{
    clearStates();
    parseRules();
    applyStateRules();
}

// 只改写“名词1”的实例；“名词2”的已有实例从头到尾不参与这条规则。
bool Game::applyTransforms()
{
    bool changed = false;
    for (auto &item : m_items) {
        if (item->isWordEntity() || item->destroyed)
            continue;
        for (const Rule &rule : m_rules) {
            if (!rule.isTransform || !rule.active || rule.negated
                || rule.subject != item->nounKind()) {
                continue;
            }
            if (item->nounKind() != rule.targetNoun) {
                item->setNounKind(rule.targetNoun);
                changed = true;
            }
            break;
        }
    }
    return changed;
}

bool Game::inBounds(int x, int y) const
{
    return x >= 0 && y >= 0 && x < m_level.width && y < m_level.height;
}

std::vector<substance *> Game::entitiesAt(int x, int y, const substance *except) const
{
    std::vector<substance *> result;
    for (const auto &item : m_items) {
        if (item.get() == except || item->destroyed)
            continue;
        if (item->pos.x == x && item->pos.y == y)
            result.push_back(item.get());
    }
    return result;
}

word *Game::wordAt(int x, int y) const
{
    for (const auto &item : m_items) {
        if (!item->isWordEntity() || item->destroyed)
            continue;
        if (item->pos.x == x && item->pos.y == y)
            return static_cast<word *>(item.get());
    }
    return nullptr;
}

bool Game::destroyEntity(substance *entity)
{
    if (!entity || entity->destroyed)
        return false;

    entity->destroyed = true;
    m_anyDestroyed = true;
    m_moved.erase(std::remove(m_moved.begin(), m_moved.end(), entity), m_moved.end());
    return true;
}

bool Game::removeDestroyed()
{
    const bool hadDestroyed = m_anyDestroyed;
    m_anyDestroyed = false;
    if (!hadDestroyed)
        return false;

    m_items.erase(std::remove_if(m_items.begin(),
                                 m_items.end(),
                                 [](const std::unique_ptr<substance> &item) {
                                     return item->destroyed;
                                 }),
                  m_items.end());
    m_moved.clear();
    return true;
}

// 把 entity 朝 (dx,dy) 推进一步：
// WEAK/SINK/OPEN/SHUT 的连锁消失优先于 STOP；PUSH 优先于 STOP。
bool Game::pushChain(substance *entity, int dx, int dy, int depth)
{
    if (!entity || entity->destroyed || depth > 64)
        return false;
    if (std::find(m_moved.begin(), m_moved.end(), entity) != m_moved.end())
        return false;

    const int nx = entity->pos.x + dx;
    const int ny = entity->pos.y + dy;

    // 边界：只有 WEAK 会因撞边界消失
    if (!inBounds(nx, ny)) {
        if (entity->isWeak) {
            destroyEntity(entity);
            return depth > 0; // 作为被推实体消失后，原格可以被推动者占用
        }
        return false;
    }

    std::vector<substance *> blockers = entitiesAt(nx, ny, entity);

    // 先尝试把所有 PUSH 阻挡者推开。
    // 如果推动成功，目标格变空，就不存在“坐标重合趋势”，
    // SINK / OPEN / SHUT / WEAK 不应把移动者或目标一起消掉。
    for (substance *blocker : blockers) {
        if (!blocker->isPush || blocker->destroyed)
            continue;
        if (std::find(m_moved.begin(), m_moved.end(), blocker) != m_moved.end())
            continue;
        pushChain(blocker, dx, dy, depth + 1);
        // 推不动时保留该实体，交给下面的状态碰撞/STOP 判定。
    }

    blockers = entitiesAt(nx, ny, entity);

    if (!blockers.empty()) {
        bool anySink = false;
        bool openShutCollision = false;
        for (substance *blocker : blockers) {
            if (blocker->isSink)
                anySink = true;
            if ((entity->isOpen && blocker->isShut)
                || (entity->isShut && blocker->isOpen)) {
                openShutCollision = true;
            }
        }

        // SINK：双方一起消失（即使对方带 STOP）
        if (entity->isSink || anySink) {
            destroyEntity(entity);
            for (substance *blocker : blockers)
                destroyEntity(blocker);
            return depth > 0;
        }

        // OPEN + SHUT：双方一起消失
        if (openShutCollision) {
            destroyEntity(entity);
            for (substance *blocker : blockers) {
                if ((entity->isOpen && blocker->isShut)
                    || (entity->isShut && blocker->isOpen)) {
                    destroyEntity(blocker);
                }
            }
            return depth > 0;
        }

        // WEAK 移动者：自身消失；如果对方也 WEAK，对方一起消失
        if (entity->isWeak) {
            destroyEntity(entity);
            for (substance *blocker : blockers) {
                if (blocker->isWeak)
                    destroyEntity(blocker);
            }
            return depth > 0;
        }

        // 移动者不 WEAK：WEAK 阻挡者先消失，移动者继续
        bool removedWeak = false;
        for (substance *blocker : blockers) {
            if (blocker->isWeak) {
                destroyEntity(blocker);
                removedWeak = true;
            }
        }
        if (removedWeak)
            blockers = entitiesAt(nx, ny, entity);
    }

    // 仅带 STOP 的实体仍然阻挡；PUSH 优先于 STOP
    for (substance *blocker : blockers) {
        if (blocker->isStop && !blocker->isPush)
            return false;
    }

    // 还有推不动的 PUSH 实体，说明这一格进不去
    for (substance *blocker : blockers) {
        if (blocker->isPush)
            return false;
    }

    entity->pos = coor(nx, ny);
    entity->direction = directionFrom(dx, dy); // 被推/自行移动时同步朝向
    entity->arrivedTurn = m_turnSerial;
    m_moved.push_back(entity);
    return true;
}

bool Game::runYouMoves(int dx, int dy)
{
    bool changed = false;
    const int facing = directionFrom(dx, dy);

    // YOU 实体移动。沿移动方向靠前的先走，避免自己人堵自己
    std::vector<substance *> yous;
    for (auto &item : m_items) {
        if (!item->isWordEntity() && !item->destroyed && item->isYou)
            yous.push_back(item.get());
    }
    std::sort(yous.begin(), yous.end(), [dx, dy](const substance *a, const substance *b) {
        return dx * a->pos.x + dy * a->pos.y > dx * b->pos.x + dy * b->pos.y;
    });

    for (substance *you : yous) {
        if (you->destroyed)
            continue;
        you->direction = facing;
        if (std::find(m_moved.begin(), m_moved.end(), you) != m_moved.end())
            continue;
        if (pushChain(you, dx, dy, 0))
            changed = true;
    }
    return changed;
}

// MOVE 阶段：每个实体按 moveSteps 连续走；任何方向受阻都掉头。
// 阻挡包括：棋盘边界、STOP、无法继续推动的 PUSH 实体/文字。
bool Game::runMoveEntities()
{
    bool changed = false;

    for (auto &item : m_items) {
        if (item->isWordEntity() || item->destroyed || item->moveSteps <= 0)
            continue;

        // 允许这个实体在本阶段连续移动
        m_moved.erase(std::remove(m_moved.begin(), m_moved.end(), item.get()), m_moved.end());

        bool movedAny = false;
        const int steps = std::min(item->moveSteps, 64);
        for (int step = 0; step < steps; ++step) {
            int dx = dirDx(item->direction);
            int dy = dirDy(item->direction);

            if (pushChain(item.get(), dx, dy, 0)) {
                movedAny = true;
                changed = true;

                // 允许同一条 MOVE 规则继续叠加下一格
                m_moved.erase(std::remove(m_moved.begin(), m_moved.end(), item.get()),
                              m_moved.end());
                continue;
            }

            if (item->destroyed)
                break;

            // 边界、STOP、推不动的 PUSH 实体或文字：一律掉头
            item->direction = oppositeDirection(item->direction);
            changed = true;

            dx = dirDx(item->direction);
            dy = dirDy(item->direction);
            if (!pushChain(item.get(), dx, dy, 0))
                break;

            movedAny = true;
            m_moved.erase(std::remove(m_moved.begin(), m_moved.end(), item.get()), m_moved.end());
        }

        if (movedAny && !item->destroyed)
            m_moved.push_back(item.get());
    }
    return changed;
}

// DEFEAT 优先：YOU 实体自身是 DEFEAT，或与 DEFEAT 实体重叠，就被消灭。
// 这里不再进入 GAME OVER，剩余 YOU 可以继续；没有 YOU 时由界面提示撤销/重开。
bool Game::destroyDefeatedYou()
{
    std::vector<substance *> doomed;
    for (auto &item : m_items) {
        if (item->isWordEntity() || item->destroyed || !item->isYou)
            continue;

        bool hit = item->isDefeat;
        if (!hit) {
            for (const auto &other : m_items) {
                if (other.get() == item.get() || other->destroyed)
                    continue;
                if (other->pos == item->pos && other->isDefeat) {
                    hit = true;
                    break;
                }
            }
        }
        if (hit)
            doomed.push_back(item.get());
    }

    if (doomed.empty())
        return false;

    m_items.erase(std::remove_if(m_items.begin(), m_items.end(),
                                 [&doomed](const std::unique_ptr<substance> &item) {
                                     return std::find(doomed.begin(), doomed.end(), item.get())
                                         != doomed.end();
                                 }),
                  m_items.end());
    m_moved.clear();
    return true;
}

void Game::checkWin()
{
    for (const auto &item : m_items) {
        if (item->isWordEntity() || item->destroyed || !item->isYou)
            continue;

        if (item->isWin) {
            m_status = Status::Win;
            return;
        }

        for (const auto &other : m_items) {
            if (other.get() == item.get() || other->destroyed)
                continue;
            if (other->pos == item->pos && other->isWin) {
                m_status = Status::Win;
                return;
            }
        }
    }
}

bool Game::hasYouEntity() const
{
    for (const auto &item : m_items) {
        if (!item->isWordEntity() && !item->destroyed && item->isYou)
            return true;
    }
    return false;
}

bool Game::beginStep()
{
    // 状态词延迟一 step：这里才把上一步结束时记录的规则应用到实体
    rebuildRules();
    bool changed = destroyDefeatedYou();
    checkWin();
    return changed || m_status == Status::Win;
}

bool Game::move(int dx, int dy)
{
    if (m_status != Status::Playing)
        return false;
    if ((dx == 0) == (dy == 0))
        return false;

    ++m_turnSerial;
    m_anyDestroyed = false;
    pushHistory();

    // 状态词按“上一步记录、本步生效”的时序结算
    bool changed = beginStep();
    if (m_status == Status::Win) {
        ++m_moves;
        return true;
    }

    m_moved.clear();
    if (runYouMoves(dx, dy))
        changed = true;
    if (removeDestroyed())
        changed = true;

    // 玩家可能推动了文字：只重算规则，不立刻改写状态位
    parseRules();

    // 当前 step 使用的仍是 beginStep() 写入的状态
    if (destroyDefeatedYou())
        changed = true;
    checkWin();

    // 还有可控制的 YOU 才执行 MOVE；玩家刚被消灭时本回合直接结束
    if (m_status == Status::Playing && hasYouEntity()) {
        m_moved.clear();
        if (runMoveEntities())
            changed = true;
        if (removeDestroyed())
            changed = true;

        // 自动移动可能改写文字 / 触发名词转化；状态词仍然留到下一 step
        parseRules();
        if (applyTransforms()) {
            changed = true;
            parseRules();
        }
        if (destroyDefeatedYou())
            changed = true;
        checkWin();
    }

    if (!changed) {
        // 什么都没动，不留下无效的撤销点
        if (!m_history.empty())
            m_history.pop();
        return false;
    }

    ++m_moves;
    return true;
}

bool Game::passTurn()
{
    if (m_status != Status::Playing)
        return false;

    ++m_turnSerial;
    m_anyDestroyed = false;
    pushHistory();

    // 空格也是新的一步：先让上一步记录的状态词生效
    beginStep();

    if (m_status == Status::Playing) {
        // 空格不执行 YOU 控制移动；但 MOVE 仍会执行，包括 YOU+MOVE 实体
        m_moved.clear();
        runMoveEntities();
        removeDestroyed();

        parseRules();
        if (applyTransforms())
            parseRules();
        destroyDefeatedYou();
        checkWin();
    }

    ++m_moves;
    return true;
}

QStringList Game::activeRules() const
{
    QStringList result;
    QSet<QString> seen;

    for (const Rule &rule : m_rules) {
        QString text = nounText(rule.subject)
            + (rule.negated ? QStringLiteral(" IS NOT ") : QStringLiteral(" IS "))
            + (rule.isTransform ? nounText(rule.targetNoun) : stateText(rule.targetState));
        if (!rule.active)
            text += QStringLiteral("（失效）");
        if (!seen.contains(text)) {
            seen.insert(text);
            result.append(text);
        }
    }
    return result;
}
