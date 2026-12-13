#ifndef ENTITYPAINTER_H
#define ENTITYPAINTER_H

#include <QColor>
#include <QPixmap>
#include <QRectF>

#include "game.h"

class QPainter;

// 物体贴图化绘制（当前为 QPainter 矢量占位图，后续可替换为 png 贴图）。
namespace EntityPainter {

void drawObject(QPainter &painter,
                const QRectF &rect,
                NounKind kind,
                int direction = 1,
                int animationTick = 0,
                bool moving = false,
                int wallMask = 0);

// 供粒子系统加载 assets/sprites 下的贴图
QPixmap loadSprite(const QString &fileName, const QColor &tint);

// 文字块贴图：text_<word>_0_<frame>.png
bool drawWordSprite(QPainter &painter,
                    const QRectF &rect,
                    WordKind kind,
                    NounKind noun,
                    StateKind state,
                    int animationTick);
bool drawWordSprite(QPainter &painter,
                    const QRectF &rect,
                    const word &wordEntity,
                    int animationTick);

} // namespace EntityPainter

#endif // ENTITYPAINTER_H
