#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <QColor>
#include <QElapsedTimer>
#include <QHash>
#include <QRectF>
#include <QSet>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include "game.h"

class QPainter;
class QKeyEvent;
class QMouseEvent;
class QFocusEvent;

// 棋盘：负责绘制关卡与处理键盘输入
class BoardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BoardWidget(QWidget *parent = nullptr);

    void setGame(Game *game);
    Game *game() const { return m_game; }

    // 切换 / 重开 / 撤销关卡后由窗口通知，重置“已结束”状态
    void levelReloaded();

    QSize minimumSizeHint() const override;

public slots:
    void undo();
    void restart();

signals:
    void stateChanged();
    void gameFinished(bool win);

protected:
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    struct Particle
    {
        qreal x = 0.0;
        qreal y = 0.0;
        qreal vx = 0.0;
        qreal vy = 0.0;
        qreal age = 0.0;
        qreal life = 0.4;
        qreal size = 0.3;
        QString prefix;
        QColor color;
    };

    void checkFinished();
    int wallMaskAt(int x, int y) const;
    void snapshotPositions();
    void collectMovedEntities();
    void clearMotion();
    void spawnMoveDust(const coor &cell);
    void spawnPoof(const coor &cell);
    void updateParticles();

    void drawWord(QPainter &p, const QRectF &r, const word &w) const;
    void drawBaba(QPainter &p, const QRectF &r) const;
    void drawKeke(QPainter &p, const QRectF &r) const;
    void drawBox(QPainter &p, const QRectF &r) const;
    void drawWall(QPainter &p, const QRectF &r) const;
    void drawFlag(QPainter &p, const QRectF &r) const;

    Game *m_game = nullptr;
    Game::Status m_lastStatus = Game::Status::Playing;

    // 长按方向键时的节流：15 帧/格
    QElapsedTimer m_moveClock;

    // 长按 R 重开
    QTimer m_restartTimer;

    // 贴图动画
    QTimer m_animationTimer;
    QTimer m_moveStateTimer;
    QTimer m_particleTimer;
    int m_animationTick = 0;
    QHash<const substance *, coor> m_turnPositions;
    QHash<const substance *, NounKind> m_turnKinds;
    QSet<const substance *> m_movingEntities;
    QVector<Particle> m_particles;
};

#endif // BOARDWIDGET_H
