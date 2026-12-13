#include "editorcanvas.h"

#include "entitypainter.h"

#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QRadialGradient>
#include <QShowEvent>
#include <QtMath>

#include <algorithm>

EditorCanvas::EditorCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(560, 420);
    setCursor(Qt::ArrowCursor);

    m_animationTimer.setInterval(100);
    connect(&m_animationTimer, &QTimer::timeout, this, [this]() {
        ++m_animationTick;
        if (m_animationTick > 100000)
            m_animationTick = 0;
        update();
    });
    m_animationTimer.start();
}

void EditorCanvas::setLevel(Level *level)
{
    m_level = level;
    m_hasHover = false;
    m_hasLastPaintCell = false;
    m_painting = false;
    m_panning = false;
    m_framing = false;
    m_hasFrameSelection = false;
    m_needFit = true;

    if (isVisible())
        fitLevel();
    else
        update();
}

void EditorCanvas::setTool(const Tool &tool)
{
    m_tool = tool;
    update();
}

void EditorCanvas::setFrameMode(bool enabled)
{
    m_frameMode = enabled;
    m_framing = false;
    m_hasFrameSelection = false;
    setCursor(enabled ? Qt::CrossCursor : Qt::ArrowCursor);
    update();
}

void EditorCanvas::fitLevel()
{
    if (!m_level || m_level->width <= 0 || m_level->height <= 0)
        return;

    const int margin = 42;
    int tile = qMin((qMax(1, width()) - margin * 2) / m_level->width,
                    (qMax(1, height()) - margin * 2) / m_level->height);
    m_tile = qBound(6, tile, 84);

    m_offsetX = (width() - m_tile * m_level->width) / 2.0;
    m_offsetY = (height() - m_tile * m_level->height) / 2.0;
    m_needFit = false;
    update();
}

QSize EditorCanvas::minimumSizeHint() const
{
    return QSize(640, 480);
}

QPoint EditorCanvas::cellAt(const QPoint &pos) const
{
    if (m_tile <= 0)
        return QPoint(0, 0);

    const int x = qFloor((pos.x() - m_offsetX) / m_tile);
    const int y = qFloor((pos.y() - m_offsetY) / m_tile);
    return QPoint(x, y);
}

QRectF EditorCanvas::cellRect(const QPoint &cell) const
{
    return QRectF(m_offsetX + cell.x() * m_tile,
                  m_offsetY + cell.y() * m_tile,
                  m_tile,
                  m_tile);
}

bool EditorCanvas::hasEntityAt(const QPoint &cell) const
{
    if (!m_level)
        return false;

    for (const EntitySpec &spec : m_level->entities) {
        if (spec.x == cell.x() && spec.y == cell.y())
            return true;
    }
    return false;
}

int EditorCanvas::wallMaskAt(int x, int y) const
{
    if (!m_level)
        return 0;

    auto hasWall = [this](int px, int py) {
        for (const EntitySpec &spec : m_level->entities) {
            if (spec.kind == EntitySpec::Kind::Object && spec.noun == NounKind::Wall
                && spec.x == px && spec.y == py) {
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

void EditorCanvas::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    QRadialGradient background(rect().center(), qMax(width(), height()) * 0.75);
    background.setColorAt(0.0, QColor("#1b1b2a"));
    background.setColorAt(1.0, QColor("#0f0f17"));
    painter.fillRect(rect(), background);

    if (!m_level) {
        painter.setPen(QColor("#9d9db4"));
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("没有关卡"));
        return;
    }

    if (m_tile <= 0)
        return;

    const int firstX = qFloor((0.0 - m_offsetX) / m_tile) - 1;
    const int lastX = qCeil((width() - m_offsetX) / m_tile) + 1;
    const int firstY = qFloor((0.0 - m_offsetY) / m_tile) - 1;
    const int lastY = qCeil((height() - m_offsetY) / m_tile) + 1;

    // 无限网格：普通线 + 每 5 格的主线 + 原点轴
    for (int x = firstX; x <= lastX; ++x) {
        const qreal px = m_offsetX + x * m_tile;
        if (x == 0)
            painter.setPen(QPen(QColor(120, 170, 255, 70), 1.2));
        else if (x % 5 == 0)
            painter.setPen(QPen(QColor(255, 255, 255, 26), 1));
        else
            painter.setPen(QPen(QColor(255, 255, 255, 11), 1));
        painter.drawLine(QPointF(px, 0), QPointF(px, height()));
    }
    for (int y = firstY; y <= lastY; ++y) {
        const qreal py = m_offsetY + y * m_tile;
        if (y == 0)
            painter.setPen(QPen(QColor(120, 170, 255, 70), 1.2));
        else if (y % 5 == 0)
            painter.setPen(QPen(QColor(255, 255, 255, 26), 1));
        else
            painter.setPen(QPen(QColor(255, 255, 255, 11), 1));
        painter.drawLine(QPointF(0, py), QPointF(width(), py));
    }

    // 当前关卡范围：纯背景色，不再显示网格
    const QRectF levelBounds(cellRect(QPoint(0, 0)).topLeft(),
                             cellRect(QPoint(m_level->width - 1, m_level->height - 1)).bottomRight());
    const QColor levelColor = QColor(m_level->backgroundColor).isValid()
        ? QColor(m_level->backgroundColor)
        : QColor("#242433");
    painter.fillRect(levelBounds, levelColor);
    painter.setPen(QPen(QColor("#5b7fb5"), 2.0, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(levelBounds);

    if (levelBounds.intersects(QRectF(rect()))) {
        painter.setPen(QColor("#8fb4e6"));
        QFont labelFont = painter.font();
        labelFont.setPixelSize(11);
        painter.setFont(labelFont);
        painter.drawText(levelBounds.topLeft() + QPointF(6, -7),
                         QStringLiteral("关卡范围 %1 × %2")
                             .arg(m_level->width)
                             .arg(m_level->height));
    }

    // 实体
    for (const EntitySpec &spec : m_level->entities) {
        const QRectF cell = cellRect(QPoint(spec.x, spec.y));
        if (!cell.intersects(QRectF(rect())))
            continue;
        drawSpec(painter, spec, cell, false);
    }

    // 框选范围
    if (m_framing && m_hasFrameSelection) {
        const int left = qMin(m_frameStart.x(), m_frameEnd.x());
        const int right = qMax(m_frameStart.x(), m_frameEnd.x());
        const int top = qMin(m_frameStart.y(), m_frameEnd.y());
        const int bottom = qMax(m_frameStart.y(), m_frameEnd.y());
        const QRectF selection(cellRect(QPoint(left, top)).topLeft(),
                               cellRect(QPoint(right, bottom)).bottomRight());

        painter.fillRect(selection, QColor(255, 190, 80, 28));
        painter.setPen(QPen(QColor("#ffbe50"), 2.0, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(selection);
    }

    // 悬停格 + 预览
    if (m_hasHover) {
        const QRectF cell = cellRect(m_hoverCell);
        const bool erasing = (m_frameMode || m_tool.kind == Tool::Kind::Eraser);

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(erasing ? QColor("#ff7b72") : QColor(255, 255, 255, 180),
                            erasing ? 2.5 : 2.0));
        painter.drawRoundedRect(cell.adjusted(1, 1, -1, -1), m_tile * 0.12, m_tile * 0.12);

        if (!erasing) {
            EntitySpec preview;
            preview.kind = EntitySpec::Kind::Object;
            preview.x = m_hoverCell.x();
            preview.y = m_hoverCell.y();
            preview.direction = 1;

            switch (m_tool.kind) {
            case Tool::Kind::Object:
                preview.kind = EntitySpec::Kind::Object;
                preview.noun = m_tool.noun;
                break;
            case Tool::Kind::NounText:
                preview.kind = EntitySpec::Kind::NounText;
                preview.noun = m_tool.noun;
                break;
            case Tool::Kind::StateText:
                preview.kind = EntitySpec::Kind::StateText;
                preview.state = m_tool.state;
                break;
            case Tool::Kind::IsText:
                preview.kind = EntitySpec::Kind::IsText;
                break;
            case Tool::Kind::NotText:
                preview.kind = EntitySpec::Kind::NotText;
                break;
            case Tool::Kind::AndText:
                preview.kind = EntitySpec::Kind::AndText;
                break;
            case Tool::Kind::Eraser:
                break;
            }

            drawSpec(painter, preview, cell, true);
        }
    }
}

void EditorCanvas::drawSpec(QPainter &painter,
                            const EntitySpec &spec,
                            const QRectF &cell,
                            bool preview) const
{
    const qreal tile = cell.width();

    if (spec.kind == EntitySpec::Kind::Object) {
        painter.save();
        if (preview)
            painter.setOpacity(0.55);

        const QRectF rect = (spec.kind == EntitySpec::Kind::Object
                             && spec.noun == NounKind::Wall)
            ? cell
            : cell.adjusted(tile * 0.01, tile * 0.01, -tile * 0.01, -tile * 0.01);
        EntityPainter::drawObject(painter,
                                  rect,
                                  spec.noun,
                                  spec.direction,
                                  m_animationTick,
                                  false,
                                  wallMaskAt(spec.x, spec.y));
        painter.restore();

        if (spec.noun != NounKind::Wall)
            drawDirectionBadge(painter, cell, spec.direction);
        return;
    }

    WordKind wordKind = WordKind::Is;
    switch (spec.kind) {
    case EntitySpec::Kind::NounText:
        wordKind = WordKind::Noun;
        break;
    case EntitySpec::Kind::StateText:
        wordKind = WordKind::State;
        break;
    case EntitySpec::Kind::IsText:
        wordKind = WordKind::Is;
        break;
    case EntitySpec::Kind::NotText:
        wordKind = WordKind::Not;
        break;
    case EntitySpec::Kind::AndText:
        wordKind = WordKind::And;
        break;
    case EntitySpec::Kind::Object:
        return;
    }

    painter.save();
    if (preview)
        painter.setOpacity(0.55);
    const bool spriteDrawn = EntityPainter::drawWordSprite(
        painter,
        cell.adjusted(tile * 0.01, tile * 0.01, -tile * 0.01, -tile * 0.01),
        wordKind,
        spec.noun,
        spec.state,
        m_animationTick);
    painter.restore();

    if (spriteDrawn) {
        if (spec.direction != 1)
            drawDirectionBadge(painter, cell, spec.direction);
        return;
    }

    QColor fill;
    QColor border;
    QColor textColor;
    QString label;

    switch (spec.kind) {
    case EntitySpec::Kind::NounText:
        fill = QColor("#4a3a14");
        border = QColor("#f0c75e");
        textColor = QColor("#ffedb0");
        label = nounText(spec.noun);
        break;
    case EntitySpec::Kind::StateText:
        fill = QColor("#153c4d");
        border = QColor("#5fc3e4");
        textColor = QColor("#cdf6ff");
        label = stateText(spec.state);
        break;
    case EntitySpec::Kind::IsText:
        fill = QColor("#ececf4");
        border = QColor("#ffffff");
        textColor = QColor("#22222e");
        label = QStringLiteral("IS");
        break;
    case EntitySpec::Kind::NotText:
        fill = QColor("#3a3a4a");
        border = QColor("#e8e8f2");
        textColor = QColor("#f2f2fa");
        label = QStringLiteral("NOT");
        break;
    case EntitySpec::Kind::AndText:
        fill = QColor("#2d2d3a");
        border = QColor("#c9c9d6");
        textColor = QColor("#e8e8f2");
        label = QStringLiteral("AND");
        break;
    case EntitySpec::Kind::Object:
        return;
    }

    const QRectF rect = cell.adjusted(tile * 0.10, tile * 0.10, -tile * 0.10, -tile * 0.10);

    painter.save();
    if (preview)
        painter.setOpacity(0.55);

    painter.setPen(QPen(border, qMax(1.2, tile * 0.045)));
    painter.setBrush(fill);
    painter.drawRoundedRect(rect, tile * 0.16, tile * 0.16);

    QFont font = painter.font();
    int pixelSize = qMax(7, int(rect.height() * 0.30));
    font.setPixelSize(pixelSize);
    font.setBold(true);

    QFontMetricsF metrics(font);
    const qreal maxWidth = rect.width() * 0.84;
    const qreal needed = metrics.horizontalAdvance(label);
    if (needed > maxWidth && needed > 0.0) {
        pixelSize = qMax(6, int(pixelSize * maxWidth / needed));
        font.setPixelSize(pixelSize);
    }

    painter.setFont(font);
    painter.setPen(textColor);
    painter.drawText(rect, Qt::AlignCenter, label);
    painter.restore();

    // 文字实体也允许预留朝向；非默认朝向才画箭头，避免规则文字过于杂乱
    if (spec.direction != 1)
        drawDirectionBadge(painter, cell, spec.direction);
}

void EditorCanvas::drawDirectionBadge(QPainter &painter,
                                      const QRectF &cell,
                                      int direction) const
{
    const qreal s = cell.width();
    const QPointF center = cell.center();
    const qreal inset = s * 0.04;
    const qreal length = s * 0.30;
    const qreal half = s * 0.14;

    QPointF tip;
    QPointF base1;
    QPointF base2;
    QRectF edge;

    switch (direction) {
    case 1: // 右
        tip = QPointF(cell.right() - inset, center.y());
        base1 = QPointF(tip.x() - length, tip.y() - half);
        base2 = QPointF(tip.x() - length, tip.y() + half);
        edge = QRectF(cell.right() - s * 0.06, cell.top() + s * 0.2, s * 0.035, s * 0.6);
        break;
    case 2: // 下
        tip = QPointF(center.x(), cell.bottom() - inset);
        base1 = QPointF(tip.x() - half, tip.y() - length);
        base2 = QPointF(tip.x() + half, tip.y() - length);
        edge = QRectF(cell.left() + s * 0.2, cell.bottom() - s * 0.06, s * 0.6, s * 0.035);
        break;
    case 3: // 左
        tip = QPointF(cell.left() + inset, center.y());
        base1 = QPointF(tip.x() + length, tip.y() - half);
        base2 = QPointF(tip.x() + length, tip.y() + half);
        edge = QRectF(cell.left() + s * 0.025, cell.top() + s * 0.2, s * 0.035, s * 0.6);
        break;
    case 4: // 上
        tip = QPointF(center.x(), cell.top() + inset);
        base1 = QPointF(tip.x() - half, tip.y() + length);
        base2 = QPointF(tip.x() + half, tip.y() + length);
        edge = QRectF(cell.left() + s * 0.2, cell.top() + s * 0.025, s * 0.6, s * 0.035);
        break;
    default:
        return;
    }

    // 方向边条
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(110, 231, 255, 90));
    painter.drawRoundedRect(edge, s * 0.02, s * 0.02);

    // 大箭头，确保朝向一眼可见
    QPolygonF arrow;
    arrow << tip << base1 << base2;
    painter.setPen(QPen(QColor(20, 25, 40, 220), qMax(1.2, s * 0.025)));
    painter.setBrush(QColor("#6ee7ff"));
    painter.drawPolygon(arrow);
}

void EditorCanvas::applyAt(const QPoint &cell, bool erase)
{
    if (!m_level)
        return;

    auto &entities = m_level->entities;
    const auto before = entities.size();
    entities.erase(std::remove_if(entities.begin(),
                                  entities.end(),
                                  [&cell](const EntitySpec &spec) {
                                      return spec.x == cell.x() && spec.y == cell.y();
                                  }),
                   entities.end());
    bool modified = (entities.size() != before);

    if (!erase && m_tool.kind != Tool::Kind::Eraser) {
        EntitySpec spec;
        spec.x = cell.x();
        spec.y = cell.y();
        spec.direction = 1; // 物体默认朝右

        switch (m_tool.kind) {
        case Tool::Kind::Object:
            spec.kind = EntitySpec::Kind::Object;
            spec.noun = m_tool.noun;
            break;
        case Tool::Kind::NounText:
            spec.kind = EntitySpec::Kind::NounText;
            spec.noun = m_tool.noun;
            break;
        case Tool::Kind::StateText:
            spec.kind = EntitySpec::Kind::StateText;
            spec.state = m_tool.state;
            break;
        case Tool::Kind::IsText:
            spec.kind = EntitySpec::Kind::IsText;
            break;
        case Tool::Kind::NotText:
            spec.kind = EntitySpec::Kind::NotText;
            break;
        case Tool::Kind::AndText:
            spec.kind = EntitySpec::Kind::AndText;
            break;
        case Tool::Kind::Eraser:
            break;
        }

        if (m_tool.kind != Tool::Kind::Eraser) {
            entities.push_back(spec);
            modified = true;
        }
    }

    if (modified) {
        update();
        emit changed();
    }
}

void EditorCanvas::beginPan(const QPoint &pos)
{
    m_panning = true;
    m_panStart = pos;
    m_panOffsetX = m_offsetX;
    m_panOffsetY = m_offsetY;
    setCursor(Qt::ClosedHandCursor);
}

void EditorCanvas::mousePressEvent(QMouseEvent *event)
{
    if (!m_level) {
        QWidget::mousePressEvent(event);
        return;
    }

    setFocus(Qt::MouseFocusReason);

    if (event->button() == Qt::MiddleButton) {
        beginPan(event->pos());
        event->accept();
        return;
    }

    const QPoint cell = cellAt(event->pos());

    if (event->button() == Qt::RightButton) {
        if (hasEntityAt(cell)) {
            emit entityEditRequested(cell);
            event->accept();
            return;
        }
        beginPan(event->pos());
        event->accept();
        return;
    }

    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    if (m_frameMode) {
        m_framing = true;
        m_hasFrameSelection = true;
        m_frameStart = cell;
        m_frameEnd = cell;
        update();
        event->accept();
        return;
    }

    m_painting = true;
    m_erase = false;
    m_lastPaintCell = cell;
    m_hasLastPaintCell = true;
    applyAt(cell, false);
    event->accept();
}

void EditorCanvas::mouseMoveEvent(QMouseEvent *event)
{
    if (m_panning) {
        m_offsetX = m_panOffsetX + (event->pos().x() - m_panStart.x());
        m_offsetY = m_panOffsetY + (event->pos().y() - m_panStart.y());
        update();
        return;
    }

    const QPoint cell = cellAt(event->pos());
    const bool hoverChanged = !m_hasHover || cell != m_hoverCell;
    m_hoverCell = cell;
    m_hasHover = true;

    if (m_framing) {
        m_frameEnd = cell;
        update();
        return;
    }

    if (m_painting && (!m_hasLastPaintCell || cell != m_lastPaintCell)) {
        m_lastPaintCell = cell;
        m_hasLastPaintCell = true;
        applyAt(cell, m_erase);
    }

    if (hoverChanged)
        update();

    QWidget::mouseMoveEvent(event);
}

void EditorCanvas::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_panning) {
        m_panning = false;
        setCursor(m_frameMode ? Qt::CrossCursor : Qt::ArrowCursor);
        return;
    }

    if (m_framing) {
        m_framing = false;
        if (m_hasFrameSelection) {
            const int left = qMin(m_frameStart.x(), m_frameEnd.x());
            const int right = qMax(m_frameStart.x(), m_frameEnd.x());
            const int top = qMin(m_frameStart.y(), m_frameEnd.y());
            const int bottom = qMax(m_frameStart.y(), m_frameEnd.y());
            emit frameSelected(QRect(QPoint(left, top), QPoint(right, bottom)));
        }
        m_hasFrameSelection = false;
        update();
        return;
    }

    m_painting = false;
    m_hasLastPaintCell = false;
    QWidget::mouseReleaseEvent(event);
}

void EditorCanvas::leaveEvent(QEvent *event)
{
    m_hasHover = false;
    update();
    QWidget::leaveEvent(event);
}

void EditorCanvas::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_needFit)
        fitLevel();
}
