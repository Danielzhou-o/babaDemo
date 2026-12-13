#include "boardwidget.h"

#include "entitypainter.h"

#include <QFocusEvent>
#include <QFontMetricsF>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QRandomGenerator>
#include <QShowEvent>

#include <algorithm>

namespace {
// 长按方向键时两次移动的间隔：15 帧/格（60 FPS 下约 250ms）
constexpr int kMoveRepeatMs = 250;
} // namespace

BoardWidget::BoardWidget(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(560, 420);

    // 长按 R 1 秒重开
    m_restartTimer.setSingleShot(true);
    m_restartTimer.setInterval(1000);
    connect(&m_restartTimer, &QTimer::timeout, this, &BoardWidget::restart);

    // 贴图空闲动画：每 100ms 推进一次帧
    m_animationTimer.setInterval(100);
    connect(&m_animationTimer, &QTimer::timeout, this, [this]() {
        ++m_animationTick;
        if (m_animationTick > 100000)
            m_animationTick = 0;
        update();
    });
    m_animationTimer.start();

    // 实体移动后在短时间内切换成行走动画
    m_moveStateTimer.setSingleShot(true);
    m_moveStateTimer.setInterval(260);
    connect(&m_moveStateTimer, &QTimer::timeout, this, [this]() {
        m_movingEntities.clear();
        update();
    });

    // 粒子效果：移动烟尘 / 消失气泡
    m_particleTimer.setInterval(33);
    connect(&m_particleTimer, &QTimer::timeout, this, &BoardWidget::updateParticles);
}

void BoardWidget::setGame(Game *game)
{
    m_restartTimer.stop();
    clearMotion();
    m_game = game;
    m_lastStatus = m_game ? m_game->status() : Game::Status::Playing;
    update();
}

void BoardWidget::levelReloaded()
{
    m_restartTimer.stop();
    clearMotion();
    m_lastStatus = m_game ? m_game->status() : Game::Status::Playing;
    update();
}

QSize BoardWidget::minimumSizeHint() const
{
    return QSize(620, 460);
}

int BoardWidget::wallMaskAt(int x, int y) const
{
    if (!m_game)
        return 0;

    auto hasWall = [this](int px, int py) {
        for (const auto &item : m_game->entities()) {
            if (!item->isWordEntity() && item->nounKind() == NounKind::Wall
                && item->pos.x == px && item->pos.y == py) {
                return true;
            }
        }
        return false;
    };

    int mask = 0;
    if (hasWall(x + 1, y))
        mask |= 1; // 右
    if (hasWall(x, y - 1))
        mask |= 2; // 上
    if (hasWall(x - 1, y))
        mask |= 4; // 左
    if (hasWall(x, y + 1))
        mask |= 8; // 下
    return mask;
}

void BoardWidget::snapshotPositions()
{
    m_turnPositions.clear();
    m_turnKinds.clear();
    if (!m_game)
        return;

    for (const auto &item : m_game->entities()) {
        m_turnPositions.insert(item.get(), item->pos);
        m_turnKinds.insert(item.get(), item->nounKind());
    }
}

void BoardWidget::collectMovedEntities()
{
    m_movingEntities.clear();
    if (m_game) {
        QSet<const substance *> current;
        for (const auto &item : m_game->entities())
            current.insert(item.get());

        for (const auto &item : m_game->entities()) {
            if (item->isWordEntity())
                continue;

            const auto posIt = m_turnPositions.constFind(item.get());
            if (posIt != m_turnPositions.constEnd() && posIt.value() != item->pos) {
                m_movingEntities.insert(item.get());
                spawnMoveDust(posIt.value());
            }

            const auto kindIt = m_turnKinds.constFind(item.get());
            if (kindIt != m_turnKinds.constEnd() && kindIt.value() != item->nounKind())
                spawnPoof(item->pos);
        }

        for (auto it = m_turnPositions.constBegin(); it != m_turnPositions.constEnd(); ++it) {
            if (!current.contains(it.key()))
                spawnPoof(it.value());
        }
    }
    m_turnPositions.clear();
    m_turnKinds.clear();

    if (!m_movingEntities.isEmpty())
        m_moveStateTimer.start();
    else
        m_moveStateTimer.stop();
    update();
}

void BoardWidget::clearMotion()
{
    m_moveStateTimer.stop();
    m_particleTimer.stop();
    m_movingEntities.clear();
    m_turnPositions.clear();
    m_turnKinds.clear();
    m_particles.clear();
    update();
}

void BoardWidget::spawnMoveDust(const coor &cell)
{
    auto random = []() { return QRandomGenerator::global()->generateDouble(); };
    const int count = 2;

    for (int i = 0; i < count; ++i) {
        Particle particle;
        particle.x = cell.x + 0.5 + (random() - 0.5) * 0.35;
        particle.y = cell.y + 0.5 + (random() - 0.5) * 0.25;
        particle.vx = (random() - 0.5) * 0.5;
        particle.vy = 0.04 + random() * 0.24;
        particle.life = 0.20 + random() * 0.10;
        particle.size = 0.12 + random() * 0.06;
        particle.prefix = QStringLiteral("dust_0");
        particle.color = QColor("#d0d0e0");
        m_particles.push_back(particle);
    }

    if (!m_particleTimer.isActive())
        m_particleTimer.start();
}

void BoardWidget::spawnPoof(const coor &cell)
{
    auto random = []() { return QRandomGenerator::global()->generateDouble(); };
    const int count = 5;

    for (int i = 0; i < count; ++i) {
        Particle particle;
        particle.x = cell.x + 0.5 + (random() - 0.5) * 0.34;
        particle.y = cell.y + 0.5 + (random() - 0.5) * 0.24;
        particle.vx = (random() - 0.5) * 1.3;
        particle.vy = 0.16 + random() * 0.48;
        particle.life = 0.44 + random() * 0.20;
        particle.size = 0.16 + random() * 0.08;
        particle.prefix = QStringLiteral("dust_0");
        particle.color = QColor("#e4e4f0");
        m_particles.push_back(particle);
    }

    if (!m_particleTimer.isActive())
        m_particleTimer.start();
}

void BoardWidget::updateParticles()
{
    const qreal dt = 0.033;
    for (Particle &particle : m_particles) {
        particle.age += dt;
        particle.vy += 1.1 * dt; // 向下飘落
        particle.x += particle.vx * dt;
        particle.y += particle.vy * dt;
    }

    m_particles.erase(std::remove_if(m_particles.begin(),
                                     m_particles.end(),
                                     [](const Particle &particle) {
                                         return particle.age >= particle.life;
                                     }),
                      m_particles.end());

    if (m_particles.isEmpty())
        m_particleTimer.stop();
    update();
}

void BoardWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    const QColor levelColor = m_game ? QColor(m_game->level().backgroundColor)
                                     : QColor("#242433");
    const QColor backgroundColor = levelColor.isValid() ? levelColor
                                                        : QColor("#242433");
    p.fillRect(rect(), backgroundColor);

    if (!m_game)
        return;

    const int cols = m_game->width();
    const int rows = m_game->height();
    if (cols <= 0 || rows <= 0)
        return;

    const int margin = 22;
    int tile = qMin((width() - margin * 2) / cols, (height() - margin * 2) / rows);
    tile = qBound(16, tile, 96);

    const int boardWidth = tile * cols;
    const int boardHeight = tile * rows;
    const int ox = (width() - boardWidth) / 2;
    const int oy = (height() - boardHeight) / 2;

    const QRectF board(ox, oy, boardWidth, boardHeight);
    const qreal radius = qMin<qreal>(18.0, tile * 0.35);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 90));
    p.drawRoundedRect(board.translated(0, 6), radius, radius);

    QPainterPath boardPath;
    boardPath.addRoundedRect(board, radius, radius);

    p.setBrush(backgroundColor);
    p.setPen(Qt::NoPen);
    p.drawPath(boardPath);

    p.save();
    p.setClipPath(boardPath);

    // 物体按重叠层级从下到上排序：
    // 1. 后进入当前格子的在上；
    // 2. 同一回合进入时，isYou 的在上；
    // 3. 仍相同则 Baba > Keke > Flag > Box > Wall。
    std::vector<const substance *> objects;
    std::vector<const word *> words;
    for (const auto &item : m_game->entities()) {
        if (item->isWordEntity())
            words.push_back(static_cast<const word *>(item.get()));
        else
            objects.push_back(item.get());
    }

    auto nounLayer = [](NounKind kind) {
        switch (kind) {
        case NounKind::Baba:
            return 4;
        case NounKind::Keke:
            return 3;
        case NounKind::Flag:
            return 2;
        case NounKind::Box:
            return 1;
        case NounKind::Wall:
            return 0;
        }
        return 0;
    };

    std::stable_sort(objects.begin(), objects.end(),
                     [nounLayer](const substance *a, const substance *b) {
                         if (a->arrivedTurn != b->arrivedTurn)
                             return a->arrivedTurn < b->arrivedTurn;
                         if (a->isYou != b->isYou)
                             return !a->isYou;
                         return nounLayer(a->nounKind()) < nounLayer(b->nounKind());
                     });

    for (const substance *item : objects) {
        const QRectF cell(ox + item->pos.x * tile, oy + item->pos.y * tile, tile, tile);
        const int wallMask = (item->nounKind() == NounKind::Wall)
            ? wallMaskAt(item->pos.x, item->pos.y)
            : 0;
        const QRectF objectRect = (item->nounKind() == NounKind::Wall)
            ? cell
            : cell.adjusted(tile * 0.01, tile * 0.01, -tile * 0.01, -tile * 0.01);
        EntityPainter::drawObject(p,
                                  objectRect,
                                  item->nounKind(),
                                  item->direction,
                                  m_animationTick,
                                  m_movingEntities.contains(item),
                                  wallMask);
    }

    // 文字永远压在物体之上
    for (const word *wordItem : words) {
        const QRectF cell(ox + wordItem->pos.x * tile, oy + wordItem->pos.y * tile, tile, tile);
        const QRectF r = cell.adjusted(tile * 0.10, tile * 0.10, -tile * 0.10, -tile * 0.10);
        if (!EntityPainter::drawWordSprite(
                p,
                cell.adjusted(tile * 0.01, tile * 0.01, -tile * 0.01, -tile * 0.01),
                *wordItem,
                m_animationTick)) {
            drawWord(p, r, *wordItem);
        }
    }

    // 被「名词1 IS 名词1」压制的规则：在文字行上画临时红 ×
    for (const auto &group : m_game->suppressedRules()) {
        if (group.empty())
            continue;

        QRectF bounds;
        for (const coor &cellPos : group) {
            const QRectF cell(ox + cellPos.x * tile, oy + cellPos.y * tile, tile, tile);
            bounds = bounds.isNull() ? cell : bounds.united(cell);
        }
        bounds = bounds.adjusted(tile * 0.03, tile * 0.03, -tile * 0.03, -tile * 0.03);

        p.setPen(QPen(QColor(255, 74, 74, 220),
                      qMax(3.0, tile * 0.085),
                      Qt::SolidLine,
                      Qt::RoundCap));
        p.drawLine(bounds.topLeft(), bounds.bottomRight());
        p.drawLine(bounds.bottomLeft(), bounds.topRight());
    }

    // 移动烟尘 / 消失气泡
    for (const Particle &particle : m_particles) {
        const qreal ratio = qBound(0.0, particle.age / particle.life, 1.0);
        const qreal alpha = 1.0 - ratio;
        if (alpha <= 0.01)
            continue;

        const int frame = 1 + qBound(0, int(ratio * 3.0), 2);
        const QPixmap pixmap = EntityPainter::loadSprite(
            QStringLiteral("%1_%2.png").arg(particle.prefix).arg(frame),
            particle.color);
        if (pixmap.isNull())
            continue;

        const qreal size = particle.size * tile;
        const QRectF target(ox + particle.x * tile - size / 2.0,
                            oy + particle.y * tile - size / 2.0,
                            size,
                            size);

        p.save();
        p.setOpacity(alpha);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.drawPixmap(target, pixmap, QRectF(pixmap.rect()));
        p.restore();
    }

    p.restore();

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#3c3c58"), 2));
    p.drawRoundedRect(board.adjusted(-1, -1, 1, 1), radius, radius);

    if (m_game->status() != Game::Status::Playing) {
        const bool win = (m_game->status() == Game::Status::Win);

        p.fillRect(rect(), QColor(10, 10, 18, 185));

        QFont titleFont = font();
        titleFont.setPixelSize(qMax(30, height() / 11));
        titleFont.setBold(true);
        p.setFont(titleFont);
        p.setPen(win ? QColor("#7ee787") : QColor("#ff7b72"));

        QRectF textRect(0, -height() * 0.06, width(), height());
        p.drawText(textRect, Qt::AlignCenter, win ? QStringLiteral("YOU WIN") : QStringLiteral("GAME OVER"));

        QFont subFont = font();
        subFont.setPixelSize(qMax(13, height() / 38));
        p.setFont(subFont);
        p.setPen(QColor("#dcdcea"));
        QRectF subRect(0, height() * 0.08, width(), height());
        p.drawText(subRect, Qt::AlignCenter, QStringLiteral("按 R 重开 · Z 撤销上一步"));
    }
}

void BoardWidget::drawWord(QPainter &p, const QRectF &r, const word &w) const
{
    QColor fill;
    QColor border;
    QColor textColor;

    switch (w.wordKind()) {
    case WordKind::Noun:
        fill = QColor("#4a3a14");
        border = QColor("#f0c75e");
        textColor = QColor("#ffedb0");
        break;
    case WordKind::State:
        fill = QColor("#153c4d");
        border = QColor("#5fc3e4");
        textColor = QColor("#cdf6ff");
        break;
    case WordKind::Is:
        fill = QColor("#ececf4");
        border = QColor("#ffffff");
        textColor = QColor("#22222e");
        break;
    case WordKind::Not:
        fill = QColor("#3a3a4a");
        border = QColor("#e8e8f2");
        textColor = QColor("#f2f2fa");
        break;
    case WordKind::And:
        fill = QColor("#2d2d3a");
        border = QColor("#c9c9d6");
        textColor = QColor("#e8e8f2");
        break;
    }

    p.setPen(QPen(border, qMax(1.5, r.width() * 0.05)));
    p.setBrush(fill);
    p.drawRoundedRect(r, r.width() * 0.18, r.width() * 0.18);

    QFont f = font();
    int px = qMax(8, int(r.height() * 0.32));
    f.setPixelSize(px);
    f.setBold(true);

    const QString label = w.text();
    QFontMetricsF metrics(f);
    const qreal maxWidth = r.width() * 0.86;
    const qreal widthNeeded = metrics.horizontalAdvance(label);
    if (widthNeeded > maxWidth && widthNeeded > 0.0) {
        px = qMax(7, int(px * maxWidth / widthNeeded));
        f.setPixelSize(px);
    }

    p.setFont(f);
    p.setPen(textColor);
    p.drawText(r, Qt::AlignCenter, label);
}

void BoardWidget::drawBaba(QPainter &p, const QRectF &r) const
{
    const qreal s = r.width();
    const qreal x = r.left();
    const qreal y = r.top();

    p.setPen(QPen(QColor("#a85f14"), qMax(1.0, s * 0.035)));
    p.setBrush(QColor("#f2a23c"));
    p.drawRoundedRect(r.adjusted(s * 0.04, s * 0.10, -s * 0.04, -s * 0.02), s * 0.22, s * 0.22);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#e08a2a"));
    p.drawEllipse(QPointF(x + s * 0.22, y + s * 0.17), s * 0.07, s * 0.07);
    p.drawEllipse(QPointF(x + s * 0.78, y + s * 0.17), s * 0.07, s * 0.07);

    p.setBrush(Qt::white);
    p.drawEllipse(QPointF(x + s * 0.36, y + s * 0.45), s * 0.09, s * 0.11);
    p.drawEllipse(QPointF(x + s * 0.64, y + s * 0.45), s * 0.09, s * 0.11);

    p.setBrush(QColor("#34210d"));
    p.drawEllipse(QPointF(x + s * 0.38, y + s * 0.47), s * 0.045, s * 0.055);
    p.drawEllipse(QPointF(x + s * 0.66, y + s * 0.47), s * 0.045, s * 0.055);

    QPainterPath smile;
    smile.moveTo(x + s * 0.38, y + s * 0.62);
    smile.quadTo(x + s * 0.50, y + s * 0.74, x + s * 0.62, y + s * 0.62);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#7a4312"), qMax(1.2, s * 0.03), Qt::SolidLine, Qt::RoundCap));
    p.drawPath(smile);
}

void BoardWidget::drawKeke(QPainter &p, const QRectF &r) const
{
    const qreal s = r.width();
    const qreal x = r.left();
    const qreal y = r.top();

    QPolygonF leftEar;
    leftEar << QPointF(x + s * 0.18, y + s * 0.26)
            << QPointF(x + s * 0.28, y + s * 0.04)
            << QPointF(x + s * 0.44, y + s * 0.20);

    QPolygonF rightEar;
    rightEar << QPointF(x + s * 0.82, y + s * 0.26)
             << QPointF(x + s * 0.72, y + s * 0.04)
             << QPointF(x + s * 0.56, y + s * 0.20);

    p.setPen(QPen(QColor("#5b3aa8"), qMax(1.0, s * 0.03)));
    p.setBrush(QColor("#8b5cf6"));
    p.drawPolygon(leftEar);
    p.drawPolygon(rightEar);

    p.setBrush(QColor("#9a6cf0"));
    p.drawRoundedRect(r.adjusted(s * 0.08, s * 0.14, -s * 0.08, -s * 0.04), s * 0.2, s * 0.2);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#f7f2ff"));
    p.drawEllipse(QPointF(x + s * 0.38, y + s * 0.50), s * 0.075, s * 0.09);
    p.drawEllipse(QPointF(x + s * 0.62, y + s * 0.50), s * 0.075, s * 0.09);

    p.setBrush(QColor("#2d1b52"));
    p.drawEllipse(QPointF(x + s * 0.39, y + s * 0.52), s * 0.035, s * 0.05);
    p.drawEllipse(QPointF(x + s * 0.63, y + s * 0.52), s * 0.035, s * 0.05);
}

void BoardWidget::drawBox(QPainter &p, const QRectF &r) const
{
    const qreal s = r.width();

    p.setPen(QPen(QColor("#6b4420"), qMax(1.5, s * 0.045)));
    p.setBrush(QColor("#b9803e"));
    p.drawRoundedRect(r, s * 0.10, s * 0.10);

    const QRectF inner = r.adjusted(s * 0.11, s * 0.11, -s * 0.11, -s * 0.11);
    p.setPen(QPen(QColor("#8a5b2a"), qMax(1.0, s * 0.035)));
    p.drawLine(inner.topLeft(), inner.bottomRight());
    p.drawLine(inner.topRight(), inner.bottomLeft());
    p.drawRoundedRect(inner, s * 0.04, s * 0.04);
}

void BoardWidget::drawWall(QPainter &p, const QRectF &r) const
{
    const qreal s = r.width();

    p.setPen(QPen(QColor("#383846"), qMax(1.0, s * 0.04)));
    p.setBrush(QColor("#5f5f70"));
    p.drawRoundedRect(r, s * 0.08, s * 0.08);

    const QRectF inner = r.adjusted(s * 0.03, s * 0.03, -s * 0.03, -s * 0.03);
    const qreal midY1 = inner.top() + inner.height() * 0.36;
    const qreal midY2 = inner.top() + inner.height() * 0.70;

    p.setPen(QPen(QColor("#49495a"), qMax(1.0, s * 0.025)));
    p.drawLine(QPointF(inner.left(), midY1), QPointF(inner.right(), midY1));
    p.drawLine(QPointF(inner.left(), midY2), QPointF(inner.right(), midY2));

    p.drawLine(QPointF(inner.center().x(), inner.top()), QPointF(inner.center().x(), midY1));
    p.drawLine(QPointF(inner.left() + inner.width() * 0.28, midY1),
               QPointF(inner.left() + inner.width() * 0.28, midY2));
    p.drawLine(QPointF(inner.left() + inner.width() * 0.72, midY1),
               QPointF(inner.left() + inner.width() * 0.72, midY2));
    p.drawLine(QPointF(inner.center().x(), midY2), QPointF(inner.center().x(), inner.bottom()));
}

void BoardWidget::drawFlag(QPainter &p, const QRectF &r) const
{
    const qreal s = r.width();
    const qreal x = r.left();
    const qreal y = r.top();

    p.setPen(QPen(QColor("#c9c9d6"), qMax(1.5, s * 0.05), Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(x + s * 0.32, y + s * 0.10), QPointF(x + s * 0.32, y + s * 0.86));

    QPolygonF banner;
    banner << QPointF(x + s * 0.34, y + s * 0.12)
           << QPointF(x + s * 0.82, y + s * 0.26)
           << QPointF(x + s * 0.34, y + s * 0.42);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#f3cf4a"));
    p.drawPolygon(banner);

    p.setBrush(QColor("#8d8d9e"));
    p.drawEllipse(QPointF(x + s * 0.32, y + s * 0.87), s * 0.15, s * 0.05);
}

void BoardWidget::keyPressEvent(QKeyEvent *event)
{
    if (!m_game) {
        QWidget::keyPressEvent(event);
        return;
    }

    int dx = 0;
    int dy = 0;

    switch (event->key()) {
    case Qt::Key_Up:
    case Qt::Key_W:
        dy = -1;
        break;
    case Qt::Key_Down:
    case Qt::Key_S:
        dy = 1;
        break;
    case Qt::Key_Left:
    case Qt::Key_A:
        dx = -1;
        break;
    case Qt::Key_Right:
    case Qt::Key_D:
        dx = 1;
        break;
    case Qt::Key_Space:
        // 空格推进一回合；YOU 控制步不执行，但 MOVE 仍会执行
        if (event->isAutoRepeat())
            return;
        snapshotPositions();
        if (m_game->passTurn()) {
            collectMovedEntities();
            update();
            emit stateChanged();
            checkFinished();
        } else {
            clearMotion();
        }
        return;
    case Qt::Key_Z:
    case Qt::Key_Backspace:
        undo();
        return;
    case Qt::Key_R:
        // 长按 1 秒才重开，避免误触
        if (!event->isAutoRepeat())
            m_restartTimer.start();
        return;
    default:
        QWidget::keyPressEvent(event);
        return;
    }

    if (m_game->status() != Game::Status::Playing)
        return;

    // 长按方向键时，系统会自动重复发送 keyPress；这里限制为约 250ms 一格
    if (event->isAutoRepeat() && m_moveClock.isValid()
        && m_moveClock.elapsed() < kMoveRepeatMs) {
        return;
    }
    m_moveClock.restart();

    snapshotPositions();
    const bool moved = m_game->move(dx, dy);
    collectMovedEntities();
    update();
    if (moved)
        emit stateChanged();
    checkFinished();
}

void BoardWidget::undo()
{
    if (!m_game)
        return;
    if (!m_game->undo())
        return;

    m_lastStatus = m_game->status();
    clearMotion();
    update();
    emit stateChanged();
}

void BoardWidget::restart()
{
    if (!m_game)
        return;

    m_restartTimer.stop();
    m_game->restart();
    m_lastStatus = m_game->status();
    clearMotion();
    update();
    emit stateChanged();
}

void BoardWidget::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_R && !event->isAutoRepeat())
        m_restartTimer.stop();
    QWidget::keyReleaseEvent(event);
}

void BoardWidget::focusOutEvent(QFocusEvent *event)
{
    m_restartTimer.stop();
    QWidget::focusOutEvent(event);
}

void BoardWidget::mousePressEvent(QMouseEvent *event)
{
    setFocus(Qt::MouseFocusReason);
    QWidget::mousePressEvent(event);
}

void BoardWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    setFocus(Qt::ActiveWindowFocusReason);
}

void BoardWidget::checkFinished()
{
    if (!m_game)
        return;

    const Game::Status status = m_game->status();
    if (status == m_lastStatus)
        return;

    m_lastStatus = status;
    if (status != Game::Status::Playing)
        emit gameFinished(status == Game::Status::Win);
}
