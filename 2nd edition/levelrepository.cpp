#include "levelrepository.h"

#include <QCoreApplication>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSaveFile>
#include <QtGlobal>

namespace {

QString nounKey(NounKind kind)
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

bool nounFromKey(const QString &key, NounKind *out)
{
    const QString value = key.toLower();
    if (value == QLatin1String("baba"))
        *out = NounKind::Baba;
    else if (value == QLatin1String("keke"))
        *out = NounKind::Keke;
    else if (value == QLatin1String("box"))
        *out = NounKind::Box;
    else if (value == QLatin1String("wall"))
        *out = NounKind::Wall;
    else if (value == QLatin1String("flag"))
        *out = NounKind::Flag;
    else
        return false;
    return true;
}

QString stateKey(StateKind kind)
{
    switch (kind) {
    case StateKind::You:
        return QStringLiteral("you");
    case StateKind::Move:
        return QStringLiteral("move");
    case StateKind::Push:
        return QStringLiteral("push");
    case StateKind::Win:
        return QStringLiteral("win");
    case StateKind::Defeat:
        return QStringLiteral("defeat");
    case StateKind::Stop:
        return QStringLiteral("stop");
    case StateKind::Weak:
        return QStringLiteral("weak");
    case StateKind::Sink:
        return QStringLiteral("sink");
    case StateKind::Open:
        return QStringLiteral("open");
    case StateKind::Shut:
        return QStringLiteral("shut");
    }
    return QString();
}

bool stateFromKey(const QString &key, StateKind *out)
{
    const QString value = key.toLower();
    if (value == QLatin1String("you"))
        *out = StateKind::You;
    else if (value == QLatin1String("move"))
        *out = StateKind::Move;
    else if (value == QLatin1String("push"))
        *out = StateKind::Push;
    else if (value == QLatin1String("win"))
        *out = StateKind::Win;
    else if (value == QLatin1String("defeat"))
        *out = StateKind::Defeat;
    else if (value == QLatin1String("stop"))
        *out = StateKind::Stop;
    else if (value == QLatin1String("weak"))
        *out = StateKind::Weak;
    else if (value == QLatin1String("sink"))
        *out = StateKind::Sink;
    else if (value == QLatin1String("open"))
        *out = StateKind::Open;
    else if (value == QLatin1String("shut"))
        *out = StateKind::Shut;
    else
        return false;
    return true;
}

} // namespace

LevelRepository::LevelRepository(const QString &directory)
    : m_directory(directory.isEmpty() ? defaultDirectory() : QDir(directory).absolutePath())
{
    QDir().mkpath(m_directory);
    ensureSeeded();
}

QString LevelRepository::defaultDirectory() const
{
    // 从可执行文件向上找 BabaDemo.pro / CMakeLists.txt，
    // 让 Qt Creator 的 build 目录和 qmake 的 build-qmake 都能落到工程根目录。
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 8; ++i) {
        if (QFileInfo::exists(dir.filePath(QStringLiteral("BabaDemo.pro")))
            || QFileInfo::exists(dir.filePath(QStringLiteral("CMakeLists.txt")))) {
            return dir.filePath(QStringLiteral("levels"));
        }
        if (!dir.cdUp())
            break;
    }

    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("levels"));
}

void LevelRepository::ensureSeeded()
{
    QDir dir(m_directory);
    if (QFileInfo::exists(dir.filePath(QStringLiteral(".seeded"))))
        return;

    bool ok = true;
    if (existingLevelNames().isEmpty()) {
        ok = writeJson(Level::demoPushBox(), dir.filePath(QStringLiteral("builtin-01-push-box.json")))
            && ok;
        ok = writeJson(Level::demoAssembleRule(),
                       dir.filePath(QStringLiteral("builtin-02-assemble-rule.json")))
            && ok;
        ok = writeJson(Level::demoMove(), dir.filePath(QStringLiteral("builtin-03-move.json"))) && ok;
    }

    if (!ok)
        return;

    QFile marker(dir.filePath(QStringLiteral(".seeded")));
    if (marker.open(QIODevice::WriteOnly))
        marker.write("1");
}

QString LevelRepository::orderFilePath() const
{
    return QDir(m_directory).filePath(QStringLiteral(".order.json"));
}

QStringList LevelRepository::readOrderNames() const
{
    QFile file(orderFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return {};

    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isArray())
        return {};

    QStringList names;
    for (const QJsonValue &value : document.array()) {
        if (!value.isString())
            continue;
        const QString name = value.toString();
        if (!name.isEmpty() && !names.contains(name))
            names << name;
    }
    return names;
}

QStringList LevelRepository::existingLevelNames() const
{
    QStringList names;
    const QDir dir(m_directory);
    const QFileInfoList files = dir.entryInfoList({QStringLiteral("*.json")},
                                                  QDir::Files,
                                                  QDir::Name);
    for (const QFileInfo &info : files) {
        if (info.fileName() == QLatin1String(".order.json"))
            continue;
        names << info.fileName();
    }
    return names;
}

QStringList LevelRepository::normalizedOrderNames(const QString &exclude) const
{
    const QStringList existing = existingLevelNames();
    QStringList result;

    for (const QString &name : readOrderNames()) {
        if (name != exclude && existing.contains(name) && !result.contains(name))
            result << name;
    }
    for (const QString &name : existing) {
        if (name != exclude && !result.contains(name))
            result << name;
    }
    return result;
}

bool LevelRepository::writeOrderNames(const QStringList &names)
{
    QDir().mkpath(m_directory);

    QJsonArray array;
    for (const QString &name : names)
        array.append(name);

    QSaveFile file(orderFilePath());
    if (!file.open(QIODevice::WriteOnly)) {
        m_error = QStringLiteral("无法写入关卡顺序文件");
        return false;
    }
    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        m_error = QStringLiteral("无法保存关卡顺序文件");
        return false;
    }
    return true;
}

QVector<LevelFile> LevelRepository::listLevels()
{
    QVector<LevelFile> result;

    const QStringList names = normalizedOrderNames();
    if (readOrderNames() != names)
        writeOrderNames(names);

    const QDir dir(m_directory);
    for (const QString &name : names) {
        const QString filePath = dir.filePath(name);
        Level level;
        if (!loadLevel(filePath, &level))
            continue;

        LevelFile entry;
        entry.filePath = filePath;
        entry.level = level;
        result.push_back(entry);
    }
    return result;
}

bool LevelRepository::loadLevel(const QString &filePath, Level *level)
{
    if (!level) {
        m_error = QStringLiteral("关卡指针为空");
        return false;
    }
    return readJson(filePath, level);
}

bool LevelRepository::saveLevel(const Level &level, const QString &filePath)
{
    if (filePath.isEmpty()) {
        m_error = QStringLiteral("关卡文件路径为空");
        return false;
    }

    const QString directory = QFileInfo(filePath).absolutePath();
    if (!QDir().mkpath(directory)) {
        m_error = QStringLiteral("无法创建目录：%1").arg(directory);
        return false;
    }
    return writeJson(level, filePath);
}

bool LevelRepository::saveNewLevel(const Level &level, QString *newPath)
{
    const QString path = newLevelPath(level.name);
    if (!writeJson(level, path))
        return false;

    // 新关卡固定追加到最后一关之后
    const QString name = QFileInfo(path).fileName();
    QStringList names = normalizedOrderNames(name);
    names << name;
    writeOrderNames(names);

    if (newPath)
        *newPath = path;
    return true;
}

bool LevelRepository::deleteLevel(const QString &filePath)
{
    if (!QFile::remove(filePath)) {
        m_error = QStringLiteral("无法删除关卡文件：%1").arg(filePath);
        return false;
    }

    writeOrderNames(normalizedOrderNames());
    return true;
}

bool LevelRepository::setLevelOrder(const QStringList &filePaths)
{
    const QStringList existing = existingLevelNames();
    QStringList names;

    for (const QString &path : filePaths) {
        const QString name = QFileInfo(path).fileName();
        if (name.isEmpty() || names.contains(name) || !existing.contains(name))
            continue;
        names << name;
    }
    for (const QString &name : existing) {
        if (!names.contains(name))
            names << name;
    }

    return writeOrderNames(names);
}

QString LevelRepository::newLevelPath(const QString &name) const
{
    QString base = name.trimmed();
    if (base.isEmpty())
        base = QStringLiteral("level");

    base.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|\\s]+")), QStringLiteral("-"));
    if (base.isEmpty())
        base = QStringLiteral("level");

    QDir dir(m_directory);
    QString path = dir.filePath(base + QStringLiteral(".json"));
    int suffix = 2;
    while (QFileInfo::exists(path)) {
        path = dir.filePath(base + QStringLiteral("-%1.json").arg(suffix));
        ++suffix;
    }
    return path;
}

QJsonObject LevelRepository::toJson(const Level &level)
{
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("name"), level.name);
    root.insert(QStringLiteral("width"), level.width);
    root.insert(QStringLiteral("height"), level.height);
    root.insert(QStringLiteral("background"), level.backgroundColor);

    QJsonArray entities;
    for (const EntitySpec &spec : level.entities) {
        QJsonObject object;
        switch (spec.kind) {
        case EntitySpec::Kind::Object:
            object.insert(QStringLiteral("type"), QStringLiteral("object"));
            object.insert(QStringLiteral("noun"), nounKey(spec.noun));
            break;
        case EntitySpec::Kind::NounText:
            object.insert(QStringLiteral("type"), QStringLiteral("noun"));
            object.insert(QStringLiteral("noun"), nounKey(spec.noun));
            break;
        case EntitySpec::Kind::StateText:
            object.insert(QStringLiteral("type"), QStringLiteral("state"));
            object.insert(QStringLiteral("state"), stateKey(spec.state));
            break;
        case EntitySpec::Kind::IsText:
            object.insert(QStringLiteral("type"), QStringLiteral("is"));
            break;
        case EntitySpec::Kind::NotText:
            object.insert(QStringLiteral("type"), QStringLiteral("not"));
            break;
        case EntitySpec::Kind::AndText:
            object.insert(QStringLiteral("type"), QStringLiteral("and"));
            break;
        }

        object.insert(QStringLiteral("x"), spec.x);
        object.insert(QStringLiteral("y"), spec.y);
        object.insert(QStringLiteral("direction"), spec.direction);
        entities.append(object);
    }
    root.insert(QStringLiteral("entities"), entities);
    return root;
}

bool LevelRepository::fromJson(const QJsonObject &object, Level *level, QString *error)
{
    if (!level) {
        if (error)
            *error = QStringLiteral("关卡指针为空");
        return false;
    }

    Level parsed;
    parsed.name = object.value(QStringLiteral("name")).toString().trimmed();
    if (parsed.name.isEmpty())
        parsed.name = QStringLiteral("未命名关卡");

    parsed.backgroundColor = object.value(QStringLiteral("background"))
                                 .toString(QStringLiteral("#242433"));
    if (!QColor(parsed.backgroundColor).isValid())
        parsed.backgroundColor = QStringLiteral("#242433");

    parsed.width = object.value(QStringLiteral("width")).toInt(0);
    parsed.height = object.value(QStringLiteral("height")).toInt(0);
    if (parsed.width < 1 || parsed.height < 1 || parsed.width > 100 || parsed.height > 100) {
        if (error)
            *error = QStringLiteral("关卡宽高无效");
        return false;
    }

    const QJsonArray entities = object.value(QStringLiteral("entities")).toArray();
    for (const QJsonValue &value : entities) {
        if (!value.isObject())
            continue;

        const QJsonObject entity = value.toObject();
        const int x = entity.value(QStringLiteral("x")).toInt(-1);
        const int y = entity.value(QStringLiteral("y")).toInt(-1);
        if (x < 0 || y < 0 || x >= parsed.width || y >= parsed.height)
            continue;

        const QString type = entity.value(QStringLiteral("type")).toString();
        EntitySpec spec;
        spec.x = x;
        spec.y = y;

        if (type == QLatin1String("object")) {
            NounKind noun;
            if (!nounFromKey(entity.value(QStringLiteral("noun")).toString(), &noun))
                continue;
            spec.kind = EntitySpec::Kind::Object;
            spec.noun = noun;
        } else if (type == QLatin1String("noun")) {
            NounKind noun;
            if (!nounFromKey(entity.value(QStringLiteral("noun")).toString(), &noun))
                continue;
            spec.kind = EntitySpec::Kind::NounText;
            spec.noun = noun;
        } else if (type == QLatin1String("state")) {
            StateKind state;
            if (!stateFromKey(entity.value(QStringLiteral("state")).toString(), &state))
                continue;
            spec.kind = EntitySpec::Kind::StateText;
            spec.state = state;
        } else if (type == QLatin1String("is")) {
            spec.kind = EntitySpec::Kind::IsText;
        } else if (type == QLatin1String("not")) {
            spec.kind = EntitySpec::Kind::NotText;
        } else if (type == QLatin1String("and")) {
            spec.kind = EntitySpec::Kind::AndText;
        } else {
            continue;
        }

        spec.direction = qBound(1, entity.value(QStringLiteral("direction")).toInt(1), 4);
        parsed.entities.push_back(spec);
    }

    *level = parsed;
    if (error)
        error->clear();
    return true;
}

bool LevelRepository::writeJson(const Level &level, const QString &filePath)
{
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        m_error = QStringLiteral("无法写入关卡文件：%1").arg(filePath);
        return false;
    }

    file.write(QJsonDocument(toJson(level)).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        m_error = QStringLiteral("保存关卡失败：%1").arg(filePath);
        return false;
    }
    return true;
}

bool LevelRepository::readJson(const QString &filePath, Level *level)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        m_error = QStringLiteral("无法读取关卡文件：%1").arg(filePath);
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        m_error = QStringLiteral("关卡 JSON 解析失败：%1").arg(parseError.errorString());
        return false;
    }

    QString error;
    if (!fromJson(document.object(), level, &error)) {
        m_error = error;
        return false;
    }
    return true;
}
