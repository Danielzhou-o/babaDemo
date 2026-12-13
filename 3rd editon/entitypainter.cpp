#include "entitypainter.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>

namespace {

void drawBaba(QPainter &p, const QRectF &r)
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

void drawKeke(QPainter &p, const QRectF &r)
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

void drawBox(QPainter &p, const QRectF &r)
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

void drawWall(QPainter &p, const QRectF &r)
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

void drawFlag(QPainter &p, const QRectF &r)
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

QString spriteRoot()
{
    static QString root;
    if (!root.isEmpty())
        return root;

    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 8; ++i) {
        if (QFileInfo::exists(dir.filePath(QStringLiteral("BabaDemo.pro")))
            || QFileInfo::exists(dir.filePath(QStringLiteral("CMakeLists.txt")))) {
            root = dir.filePath(QStringLiteral("assets/sprites"));
            return root;
        }
        if (!dir.cdUp())
            break;
    }

    root = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("assets/sprites"));
    return root;
}

QString objectSpriteKey(NounKind kind)
{
    switch (kind) {
    case NounKind::Baba:
        return QStringLiteral("baba");
    case NounKind::Keke:
        return QStringLiteral("keke");
    case NounKind::Box:
        return QStringLiteral("box");
    case NounKind::Wall:
        return QStringLiteral("wall");
    case NounKind::Flag:
        return QStringLiteral("flag");
    }
    return QString();
}

QColor objectTint(NounKind kind)
{
    switch (kind) {
    case NounKind::Baba:
        return QColor("#ffffff");
    case NounKind::Keke:
        return QColor("#9a6cf0");
    case NounKind::Box:
        return QColor("#b9803e");
    case NounKind::Wall:
        return QColor("#8f8f9c");
    case NounKind::Flag:
        return QColor("#f3cf4a");
    }
    return QColor("#e9e9f2");
}

QString wordSpriteBase(WordKind kind, NounKind nounKind, StateKind stateKind)
{
    if (kind == WordKind::Is)
        return QStringLiteral("text_is");
    if (kind == WordKind::Not)
        return QStringLiteral("text_not");
    if (kind == WordKind::And)
        return QStringLiteral("text_and");

    if (kind == WordKind::Noun) {
        switch (nounKind) {
        case NounKind::Baba:
            return QStringLiteral("text_baba");
        case NounKind::Keke:
            return QStringLiteral("text_keke");
        case NounKind::Box:
            return QStringLiteral("text_box");
        case NounKind::Wall:
            return QStringLiteral("text_wall");
        case NounKind::Flag:
            return QStringLiteral("text_flag");
        }
    } else {
        switch (stateKind) {
        case StateKind::You:
            return QStringLiteral("text_you");
        case StateKind::Move:
            return QStringLiteral("text_move");
        case StateKind::Push:
            return QStringLiteral("text_push");
        case StateKind::Stop:
            return QStringLiteral("text_stop");
        case StateKind::Win:
            return QStringLiteral("text_win");
        case StateKind::Defeat:
            return QStringLiteral("text_defeat");
        case StateKind::Weak:
            return QStringLiteral("text_weak");
        case StateKind::Sink:
            return QStringLiteral("text_sink");
        case StateKind::Open:
            return QStringLiteral("text_open");
        case StateKind::Shut:
            return QStringLiteral("text_shut");
        }
    }
    return QString();
}

QColor wordTint(WordKind kind, NounKind nounKind, StateKind stateKind)
{
    if (kind == WordKind::Is)
        return QColor("#f2f2fa");
    if (kind == WordKind::Not)
        return QColor("#e8e8f2");
    if (kind == WordKind::And)
        return QColor("#c9c9d6");

    if (kind == WordKind::Noun) {
        switch (nounKind) {
        case NounKind::Baba:
            return QColor("#f2a23c");
        case NounKind::Keke:
            return QColor("#9a6cf0");
        case NounKind::Box:
            return QColor("#b9803e");
        case NounKind::Wall:
            return QColor("#8f8f9c");
        case NounKind::Flag:
            return QColor("#f3cf4a");
        }
    } else {
        switch (stateKind) {
        case StateKind::You:
            return QColor("#f0c75e");
        case StateKind::Move:
            return QColor("#5fc3e4");
        case StateKind::Push:
            return QColor("#f2a23c");
        case StateKind::Stop:
            return QColor("#ff7b72");
        case StateKind::Win:
            return QColor("#7ee787");
        case StateKind::Defeat:
            return QColor("#ff6b6b");
        case StateKind::Weak:
            return QColor("#ff7b72");
        case StateKind::Sink:
            return QColor("#5fc3e4");
        case StateKind::Open:
            return QColor("#7ee787");
        case StateKind::Shut:
            return QColor("#c792ea");
        }
    }
    return QColor("#f2f2fa");
}

QPixmap tintedSprite(const QString &path, const QColor &tint)
{
    static QHash<QString, QPixmap> cache;
    const QString key = path + QLatin1Char('|') + tint.name();
    const auto cached = cache.constFind(key);
    if (cached != cache.constEnd())
        return cached.value();

    QImage image(path);
    if (image.isNull()) {
        cache.insert(key, QPixmap());
        return QPixmap();
    }

    image = image.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = image.pixel(x, y);
            const int alpha = qAlpha(pixel);
            if (alpha == 0)
                continue;

            const int r = qRed(pixel);
            const int g = qGreen(pixel);
            const int b = qBlue(pixel);

            // 保留原图的深色眼睛/细节
            if (r < 32 && g < 32 && b < 32)
                continue;

            // 墙、箱子等贴图带白色/灰色两层明暗；
            // 用原始亮度作为阴影系数，避免统一染色后变成一块平色。
            const qreal shade = (r + g + b) / (3.0 * 255.0);
            image.setPixel(x, y,
                           qRgba(qRound(tint.red() * shade),
                                 qRound(tint.green() * shade),
                                 qRound(tint.blue() * shade),
                                 alpha));
        }
    }

    const QPixmap result = QPixmap::fromImage(image);
    cache.insert(key, result);
    return result;
}

} // namespace

void EntityPainter::drawObject(QPainter &painter,
                               const QRectF &rect,
                               NounKind kind,
                               int direction,
                               int animationTick,
                               bool moving,
                               int wallMask)
{    int variant = 0;
    if (kind == NounKind::Baba || kind == NounKind::Keke) {
        // 游戏资源方向基值：右=0、上=8、左=16、下=24；
        // 本工程的 direction 是 1右、2下、3左、4上，需要转换。
        int directionBase = 0;
        switch (qBound(1, direction, 4)) {
        case 1:
            directionBase = 0;
            break;
        case 2:
            directionBase = 24;
            break;
        case 3:
            directionBase = 16;
            break;
        case 4:
            directionBase = 8;
            break;
        }

        const int visualFrame = moving ? ((animationTick / 2) % 4) : 0;
        variant = directionBase + visualFrame;
    } else if (kind == NounKind::Wall) {
        variant = wallMask & 15;
    }

    const int spriteFrame = 1 + ((animationTick / 3) % 3);
    const QString base = objectSpriteKey(kind);
    if (!base.isEmpty()) {
        const QString path = QDir(spriteRoot())
                                 .filePath(QStringLiteral("%1_%2_%3.png")
                                               .arg(base)
                                               .arg(variant)
                                               .arg(spriteFrame));
        const QPixmap pixmap = tintedSprite(path, objectTint(kind));
        if (!pixmap.isNull()) {
            painter.save();
            painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
            painter.drawPixmap(rect, pixmap, QRectF(pixmap.rect()));
            painter.restore();
            return;
        }
    }

    // 没有贴图时回退到矢量占位图
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 55));
    painter.drawEllipse(QPointF(rect.center().x(), rect.bottom() - rect.width() * 0.02),
                        rect.width() * 0.31,
                        rect.width() * 0.07);

    switch (kind) {
    case NounKind::Baba:
        drawBaba(painter, rect);
        break;
    case NounKind::Keke:
        drawKeke(painter, rect);
        break;
    case NounKind::Box:
        drawBox(painter, rect);
        break;
    case NounKind::Wall:
        drawWall(painter, rect);
        break;
    case NounKind::Flag:
        drawFlag(painter, rect);
        break;
    }
}

QPixmap EntityPainter::loadSprite(const QString &fileName, const QColor &tint)
{
    return tintedSprite(QDir(spriteRoot()).filePath(fileName), tint);
}

bool EntityPainter::drawWordSprite(QPainter &painter,
                                   const QRectF &rect,
                                   WordKind kind,
                                   NounKind nounKind,
                                   StateKind stateKind,
                                   int animationTick)
{
    const QString base = wordSpriteBase(kind, nounKind, stateKind);
    if (base.isEmpty())
        return false;

    const int frame = 1 + ((animationTick / 3) % 3);
    const QString path = QDir(spriteRoot())
                             .filePath(QStringLiteral("%1_0_%2.png").arg(base).arg(frame));
    const QPixmap pixmap = tintedSprite(path, wordTint(kind, nounKind, stateKind));
    if (pixmap.isNull())
        return false;

    painter.save();
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    painter.drawPixmap(rect, pixmap, QRectF(pixmap.rect()));
    painter.restore();
    return true;
}

bool EntityPainter::drawWordSprite(QPainter &painter,
                                   const QRectF &rect,
                                   const word &wordEntity,
                                   int animationTick)
{
    switch (wordEntity.wordKind()) {
    case WordKind::Noun: {
        const auto &nounWord = static_cast<const noun &>(wordEntity);
        return drawWordSprite(painter,
                              rect,
                              WordKind::Noun,
                              nounWord.kind(),
                              StateKind::You,
                              animationTick);
    }
    case WordKind::State: {
        const auto &stateWord = static_cast<const state &>(wordEntity);
        return drawWordSprite(painter,
                              rect,
                              WordKind::State,
                              NounKind::Baba,
                              stateWord.stateKind(),
                              animationTick);
    }
    case WordKind::Is:
        return drawWordSprite(painter,
                              rect,
                              WordKind::Is,
                              NounKind::Baba,
                              StateKind::You,
                              animationTick);
    case WordKind::Not:
        return drawWordSprite(painter,
                              rect,
                              WordKind::Not,
                              NounKind::Baba,
                              StateKind::You,
                              animationTick);
    case WordKind::And:
        return drawWordSprite(painter,
                              rect,
                              WordKind::And,
                              NounKind::Baba,
                              StateKind::You,
                              animationTick);
    }
    return false;
}
