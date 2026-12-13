#ifndef LEVELREPOSITORY_H
#define LEVELREPOSITORY_H

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include "game.h"

// 一个关卡文件：路径 + 解析后的 Level
struct LevelFile
{
    QString filePath;
    Level level;
};

// 关卡 JSON 仓库。只依赖 Level 数据和 QtCore，不依赖 Game / 任何 QWidget。
class LevelRepository
{
public:
    explicit LevelRepository(const QString &directory = QString());

    QString directory() const { return m_directory; }
    QString errorString() const { return m_error; }

    QVector<LevelFile> listLevels();
    bool loadLevel(const QString &filePath, Level *level);
    bool saveLevel(const Level &level, const QString &filePath);
    bool saveNewLevel(const Level &level, QString *newPath = nullptr);
    bool deleteLevel(const QString &filePath);
    QString newLevelPath(const QString &name) const;

    // 按给定文件路径（绝对/相对均可）保存关卡顺序；未列出的现有文件会追加到末尾。
    bool setLevelOrder(const QStringList &filePaths);

    static QJsonObject toJson(const Level &level);
    static bool fromJson(const QJsonObject &object, Level *level, QString *error = nullptr);

private:
    void ensureSeeded();
    QStringList readOrderNames() const;
    QStringList existingLevelNames() const;
    QStringList normalizedOrderNames(const QString &exclude = QString()) const;
    bool writeOrderNames(const QStringList &names);
    QString orderFilePath() const;

    bool writeJson(const Level &level, const QString &filePath);
    bool readJson(const QString &filePath, Level *level);
    QString defaultDirectory() const;

    QString m_directory;
    QString m_error;
};

#endif // LEVELREPOSITORY_H
