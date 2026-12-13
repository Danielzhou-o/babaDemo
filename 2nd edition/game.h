#ifndef GAME_H
#define GAME_H

#include <QString>
#include <QStringList>

#include <memory>
#include <stack>
#include <vector>

// ---------------------------------------------------------------- 基础类型

// 坐标
class coor
{
public:
    int x = 0;
    int y = 0;

    coor() = default;
    coor(int x0, int y0) : x(x0), y(y0) {}

    bool operator==(const coor &other) const { return x == other.x && y == other.y; }
    bool operator!=(const coor &other) const { return !(*this == other); }
    coor operator+(const coor &other) const { return coor(x + other.x, y + other.y); }
    coor operator-(const coor &other) const { return coor(x - other.x, y - other.y); }
};

// 名词（实体种类 / BABA、KEKE……文字）
enum class NounKind {
    Baba,
    Keke,
    Box,
    Wall,
    Flag
};

// 状态词（IS 后面的属性）
enum class StateKind {
    You,
    Move,
    Push,
    Win,
    Defeat,
    Stop,
    Weak,
    Sink,
    Open,
    Shut
};

// 文字类别
enum class WordKind {
    Noun,
    State,
    Is,
    Not,
    And
};

QString nounText(NounKind kind);
QString stateText(StateKind kind);

// ---------------------------------------------------------------- 实体

// 实体：物体与文字的共同基类
class substance
{
public:
    explicit substance(int x = 0, int y = 0) : pos(x, y) {}
    virtual ~substance() = default;

    // 撤销栈需要深拷贝
    virtual std::unique_ptr<substance> clone() const = 0;

    virtual bool isWordEntity() const { return false; }

    // 物体被“名词 IS 名词”改写后的种类
    virtual NounKind nounKind() const { return m_noun; }
    void setNounKind(NounKind kind) { m_noun = kind; }

    // 坐标
    coor pos;

    // 方向（1 右、2 下、3 左、4 上），供 MOVE 使用
    int direction = 1;

    // 进入当前坐标的回合序号（初始布局为 0），用于重叠时的绘制层级
    int arrivedTurn = 0;

    // 状态量：每一轮先全部清零，再由规则重新写入
    bool isYou = false;
    bool isMove = false;
    bool isPush = false;
    bool isWin = false;
    bool isDefeat = false;
    bool isStop = false;
    bool isWeak = false;
    bool isSink = false;
    bool isOpen = false;
    bool isShut = false;

    // 仅本回合内的消失标记，回合结束后从实体列表移除
    bool destroyed = false;

    // MOVE 规则可叠加：每多一条 IS MOVE，就多走一格
    int moveSteps = 0;

protected:
    NounKind m_noun = NounKind::Baba;
};

// 文字基类：所有文字都可以被推动
class word : public substance
{
public:
    word(const QString &text, int x, int y)
        : substance(x, y)
        , m_text(text)
    {
        isPush = true;
    }

    bool isWordEntity() const override { return true; }
    virtual WordKind wordKind() const = 0;

    QString text() const { return m_text; }

protected:
    QString m_text;
};

// IS 单词
class is : public word
{
public:
    is(int x, int y) : word(QStringLiteral("IS"), x, y) {}

    WordKind wordKind() const override { return WordKind::Is; }
    std::unique_ptr<substance> clone() const override { return std::make_unique<is>(*this); }
};

// NOT 单词：可叠加，偶数个 NOT 等于肯定
class notWord : public word
{
public:
    notWord(int x, int y) : word(QStringLiteral("NOT"), x, y) {}

    WordKind wordKind() const override { return WordKind::Not; }
    std::unique_ptr<substance> clone() const override { return std::make_unique<notWord>(*this); }
};

// AND 单词：连接同一主语后的多个目标
class andWord : public word
{
public:
    andWord(int x, int y) : word(QStringLiteral("AND"), x, y) {}

    WordKind wordKind() const override { return WordKind::And; }
    std::unique_ptr<substance> clone() const override { return std::make_unique<andWord>(*this); }
};

// 名词文字（BABA / KEKE / BOX / WALL / FLAG）
class noun : public word
{
public:
    noun(int x, int y, NounKind kind)
        : word(nounText(kind), x, y)
        , m_kind(kind)
    {
    }

    WordKind wordKind() const override { return WordKind::Noun; }
    NounKind kind() const { return m_kind; }
    std::unique_ptr<substance> clone() const override { return std::make_unique<noun>(*this); }

private:
    NounKind m_kind = NounKind::Baba;
};

// 状态词文字（YOU / MOVE / PUSH / WIN / DEFEAT / STOP）
class state : public word
{
public:
    state(int x, int y, StateKind kind)
        : word(stateText(kind), x, y)
        , m_kind(kind)
    {
    }

    WordKind wordKind() const override { return WordKind::State; }
    StateKind stateKind() const { return m_kind; }
    std::unique_ptr<substance> clone() const override { return std::make_unique<state>(*this); }

private:
    StateKind m_kind = StateKind::You;
};

// 物体
class Baba : public substance
{
public:
    Baba(int x, int y) : substance(x, y) { setNounKind(NounKind::Baba); }
    std::unique_ptr<substance> clone() const override { return std::make_unique<Baba>(*this); }
};

class Keke : public substance
{
public:
    Keke(int x, int y) : substance(x, y) { setNounKind(NounKind::Keke); }
    std::unique_ptr<substance> clone() const override { return std::make_unique<Keke>(*this); }
};

class Box : public substance
{
public:
    Box(int x, int y) : substance(x, y) { setNounKind(NounKind::Box); }
    std::unique_ptr<substance> clone() const override { return std::make_unique<Box>(*this); }
};

class Wall : public substance
{
public:
    Wall(int x, int y) : substance(x, y) { setNounKind(NounKind::Wall); }
    std::unique_ptr<substance> clone() const override { return std::make_unique<Wall>(*this); }
};

class Flag : public substance
{
public:
    Flag(int x, int y) : substance(x, y) { setNounKind(NounKind::Flag); }
    std::unique_ptr<substance> clone() const override { return std::make_unique<Flag>(*this); }
};

// ---------------------------------------------------------------- 撤销栈

// 每一步的完整实体坐标状态（深拷贝，支持 undo）
// 克隆会保存坐标、实体种类（KEKE/FLAG...）、朝向和状态位，
// 所以撤销“KEKE IS FLAG”后能还原成 KEKE，而不只是还原坐标。
class step
{
public:
    step() = default;
    step(const step &) = delete;
    step &operator=(const step &) = delete;
    step(step &&) noexcept = default;
    step &operator=(step &&) noexcept = default;

    std::vector<std::unique_ptr<substance>> items;
};

// ---------------------------------------------------------------- 关卡

// 关卡初始布局中的一条实体记录
struct EntitySpec
{
    enum class Kind {
        Object,
        NounText,
        StateText,
        IsText,
        NotText,
        AndText
    };

    Kind kind = Kind::Object;
    NounKind noun = NounKind::Baba;
    StateKind state = StateKind::You;
    int x = 0;
    int y = 0;
    // 朝向：1 右、2 下、3 左、4 上（MOVE 实体每回合朝这个方向走一格）
    int direction = 1;
};

// 保存关卡初始实体坐标，供加载 / 重开 / 以后的编辑器使用
class Level
{
public:
    QString name;
    int width = 13;
    int height = 9;
    QString backgroundColor = QStringLiteral("#242433");
    std::vector<EntitySpec> entities;

    void addObject(NounKind noun, int x, int y, int direction = 1);
    void addNoun(NounKind noun, int x, int y);
    void addState(StateKind state, int x, int y);
    void addIs(int x, int y);
    void addNot(int x, int y);
    void addAnd(int x, int y);
    void addBorder();

    static Level demoPushBox();
    static Level demoAssembleRule();
    static Level demoMove();
};

// ---------------------------------------------------------------- 规则与游戏

struct Rule
{
    NounKind subject = NounKind::Baba;
    bool isTransform = false; // true: X IS Y（名词）；false: X IS 状态
    NounKind targetNoun = NounKind::Baba;
    StateKind targetState = StateKind::You;

    // 组成这条规则的文字格（用于画失效 ×）
    std::vector<coor> tiles;
    // 仅目标词及其前面的 NOT（用于 and 规则中精确画冲突 ×）
    std::vector<coor> targetTiles;

    // NOT 叠加后的奇偶：true 表示这条规则是否定规则
    bool negated = false;

    // 被“名词1 IS 名词1”或被 NOT 冲突压制时为 false
    bool active = true;
};

class Game
{
public:
    enum class Status {
        Playing,
        Win,
        Defeat
    };

    Game() = default;

    void loadLevel(const Level &level);
    void restart();

    // 朝一个格子移动；返回本回合是否有实际变化
    bool move(int dx, int dy);

    // 空格：推进一回合，不执行 YOU 控制移动；MOVE 仍会执行
    bool passTurn();

    // 撤销上一步；返回是否成功
    bool undo();
    bool canUndo() const { return !m_history.empty(); }

    Status status() const { return m_status; }
    int moveCount() const { return m_moves; }
    int width() const { return m_level.width; }
    int height() const { return m_level.height; }
    const Level &level() const { return m_level; }
    const std::vector<std::unique_ptr<substance>> &entities() const { return m_items; }

    QStringList activeRules() const;
    bool hasYouRule() const { return m_hasYouRule; }
    bool hasYouEntity() const;

    // 被“名词1 IS 名词1”压制、需要画 × 的规则文字行
    const std::vector<std::vector<coor>> &suppressedRules() const { return m_suppressedRules; }

private:
    void buildEntities();

    // 只扫描文字、生成规则，不改写实体的状态位
    void parseRules();
    // 当前 step 开始：应用状态词并结算 DEFEAT / WIN
    bool beginStep();
    // 清空状态位 + 扫描 + 应用状态词
    void rebuildRules();
    void clearStates();
    void applyStateRules();
    bool applyTransforms();
    void checkWin();
    bool destroyDefeatedYou();

    bool runYouMoves(int dx, int dy);
    // 执行所有 MOVE 实体的自动移动（包括同时是 YOU 的实体）
    bool runMoveEntities();

    // 标记 / 移除本回合消失的实体
    bool destroyEntity(substance *entity);
    bool removeDestroyed();

    bool pushChain(substance *entity, int dx, int dy, int depth);
    bool inBounds(int x, int y) const;
    std::vector<substance *> entitiesAt(int x, int y, const substance *except = nullptr) const;
    word *wordAt(int x, int y) const;

    void pushHistory();

    Level m_level;
    std::vector<std::unique_ptr<substance>> m_items;
    std::stack<step> m_history;

    std::vector<Rule> m_rules;
    std::vector<std::vector<coor>> m_suppressedRules;
    bool m_hasYouRule = false;

    // Defeat 状态暂时保留；当前 DEFEAT 改为消灭实体，不再进入 GAME OVER
    Status m_status = Status::Playing;
    int m_moves = 0;

    // 本回合已经移动过的实体，避免同一回合重复移动 / 重复被推
    std::vector<const substance *> m_moved;

    // 每执行一次移动/空格推进就 +1；本回合移动的实体都记录这个序号
    int m_turnSerial = 0;

    // 本回合是否有实体因 WEAK/SINK/OPEN/SHUT 消失
    bool m_anyDestroyed = false;
};

#endif // GAME_H
