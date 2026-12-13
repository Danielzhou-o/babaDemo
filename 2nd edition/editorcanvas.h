#ifndef EDITORCANVAS_H
#define EDITORCANVAS_H

#include <QPoint>
#include <QRect>
#include <QRectF>
#include <QTimer>
#include <QWidget>

#include "game.h"

class QMouseEvent;
class QPainter;
class QShowEvent;

// 无限画布编辑器：相机平移、网格无限延伸、框选关卡范围。
// 只操作 Level / EntitySpec，不依赖 Game。
class EditorCanvas : public QWidget
{
    Q_OBJECT

public:
    struct Tool
    {
        enum class Kind {
            Object,
            NounText,
            StateText,
            IsText,
            NotText,
            AndText,
            Eraser
        };

        Kind kind = Kind::Object;
        NounKind noun = NounKind::Baba;
        StateKind state = StateKind::You;
    };

    explicit EditorCanvas(QWidget *parent = nullptr);

    void setLevel(Level *level);
    Level *level() const { return m_level; }

    void setTool(const Tool &tool);
    Tool tool() const { return m_tool; }

    void setFrameMode(bool enabled);
    bool frameMode() const { return m_frameMode; }

    // 让当前关卡范围自适应画布
    void fitLevel();

    QSize minimumSizeHint() const override;

signals:
    void changed();
    void entityEditRequested(const QPoint &cell);
    void frameSelected(const QRect &cells);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    QPoint cellAt(const QPoint &pos) const;
    QRectF cellRect(const QPoint &cell) const;
    bool hasEntityAt(const QPoint &cell) const;
    int wallMaskAt(int x, int y) const;
    void applyAt(const QPoint &cell, bool erase);
    void beginPan(const QPoint &pos);

    void drawSpec(QPainter &painter, const EntitySpec &spec, const QRectF &cell, bool preview) const;
    void drawDirectionBadge(QPainter &painter, const QRectF &cell, int direction) const;

    Level *m_level = nullptr;
    Tool m_tool;

    qreal m_offsetX = 0.0;
    qreal m_offsetY = 0.0;
    int m_tile = 48;

    QPoint m_hoverCell;
    bool m_hasHover = false;

    QPoint m_lastPaintCell;
    bool m_hasLastPaintCell = false;
    bool m_painting = false;
    bool m_erase = false;

    bool m_panning = false;
    QPoint m_panStart;
    qreal m_panOffsetX = 0.0;
    qreal m_panOffsetY = 0.0;

    bool m_frameMode = false;
    bool m_framing = false;
    bool m_hasFrameSelection = false;
    QPoint m_frameStart;
    QPoint m_frameEnd;

    bool m_needFit = true;

    QTimer m_animationTimer;
    int m_animationTick = 0;
};

#endif // EDITORCANVAS_H
