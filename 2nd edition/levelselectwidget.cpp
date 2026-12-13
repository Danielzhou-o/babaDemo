#include "levelselectwidget.h"

#include "levelrepository.h"

#include <QAction>
#include <QApplication>
#include <QDropEvent>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

LevelListWidget::LevelListWidget(QWidget *parent)
    : QListWidget(parent)
{
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(true);
    setDragDropMode(QAbstractItemView::InternalMove);
    setDefaultDropAction(Qt::MoveAction);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setSpacing(4);
    setUniformItemSizes(false);

    m_longPressTimer.setSingleShot(true);
    m_longPressTimer.setInterval(500);
    connect(&m_longPressTimer, &QTimer::timeout, this, [this]() {
        if (!m_pressItem || !m_leftPressed)
            return;
        m_longPressReady = true;
        viewport()->setCursor(Qt::ClosedHandCursor);
    });
}

void LevelListWidget::mousePressEvent(QMouseEvent *event)
{
    QListWidget::mousePressEvent(event);

    m_longPressTimer.stop();
    m_longPressReady = false;
    m_dragging = false;
    m_leftPressed = false;
    m_pressItem = nullptr;
    m_dragItem = nullptr;

    if (event->button() == Qt::LeftButton) {
        m_leftPressed = true;
        m_pressPos = event->position().toPoint();
        m_pressItem = itemAt(m_pressPos);
        if (m_pressItem && !m_pressItem->data(Qt::UserRole).toString().isEmpty())
            m_longPressTimer.start();
    }
}

void LevelListWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_pressItem && (event->buttons() & Qt::LeftButton) && !m_dragging) {
        if (!m_longPressReady)
            return;

        const int distance = (event->position().toPoint() - m_pressPos).manhattanLength();
        if (distance < QApplication::startDragDistance())
            return;

        m_dragging = true;
        m_longPressTimer.stop();
        m_leftPressed = false;
        viewport()->unsetCursor();
        m_dragItem = m_pressItem;
        setCurrentItem(m_dragItem);
        startDrag(Qt::MoveAction);
        m_dragging = false;
        m_longPressReady = false;
        m_pressItem = nullptr;
        m_dragItem = nullptr;
        return;
    }

    QListWidget::mouseMoveEvent(event);
}

void LevelListWidget::mouseReleaseEvent(QMouseEvent *event)
{
    m_longPressTimer.stop();
    m_longPressReady = false;
    m_dragging = false;
    m_leftPressed = false;
    viewport()->unsetCursor();
    m_pressItem = nullptr;
    m_dragItem = nullptr;
    QListWidget::mouseReleaseEvent(event);
}

void LevelListWidget::dropEvent(QDropEvent *event)
{
    if (!m_dragItem) {
        QListWidget::dropEvent(event);
        return;
    }

    const int sourceRow = row(m_dragItem);
    const QPoint pos = event->position().toPoint();
    QListWidgetItem *targetItem = itemAt(pos);
    int targetRow = targetItem ? row(targetItem) : count();
    if (targetItem) {
        const QRect rect = visualItemRect(targetItem);
        if (pos.y() > rect.center().y())
            ++targetRow;
    }
    targetRow = qBound(0, targetRow, count());

    if (sourceRow >= 0) {
        QListWidgetItem *item = takeItem(sourceRow);
        if (sourceRow < targetRow)
            --targetRow;
        targetRow = qBound(0, targetRow, count());
        insertItem(targetRow, item);
        setCurrentItem(item);
    }

    m_dragItem = nullptr;
    event->acceptProposedAction();
    emit orderChanged();
}

LevelSelectWidget::LevelSelectWidget(LevelRepository *repository, QWidget *parent)
    : QWidget(parent)
    , m_repository(repository)
{
    setObjectName(QStringLiteral("levelSelectPage"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(56, 40, 56, 20);
    layout->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("BABA IS YOU"), this);
    title->setObjectName(QStringLiteral("startTitle"));

    auto *subtitle = new QLabel(QStringLiteral("选择一个关卡开始，或新建你自己的关卡；长按关卡可拖动排序"), this);
    subtitle->setObjectName(QStringLiteral("startSubtitle"));

    m_emptyHint = new QLabel(QStringLiteral("还没有关卡，点击列表末尾的＋新建一个"), this);
    m_emptyHint->setObjectName(QStringLiteral("emptyHint"));
    m_emptyHint->setVisible(false);

    m_list = new LevelListWidget(this);
    m_list->setObjectName(QStringLiteral("levelList"));
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    m_list->setToolTip(QStringLiteral("长按关卡约 0.5 秒后拖动可调整顺序"));

    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item) {
        openItem(item);
    });
    connect(m_list, &QListWidget::customContextMenuRequested, this,
            &LevelSelectWidget::showContextMenu);
    connect(m_list, &LevelListWidget::orderChanged, this, [this]() {
        QStringList paths;
        for (int row = 0; row < m_list->count(); ++row) {
            const QString path = m_list->item(row)->data(Qt::UserRole).toString();
            if (!path.isEmpty())
                paths << path;
        }

        if (!m_repository->setLevelOrder(paths)) {
            QMessageBox::warning(this,
                                 QStringLiteral("保存顺序失败"),
                                 m_repository->errorString());
        }
        QTimer::singleShot(0, this, &LevelSelectWidget::refresh);
    });

    m_pathLabel = new QLabel(this);
    m_pathLabel->setObjectName(QStringLiteral("levelsPath"));
    m_pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addWidget(m_emptyHint);
    layout->addWidget(m_list, 1);
    layout->addWidget(m_pathLabel);

    refresh();
}

void LevelSelectWidget::refresh()
{
    QString selectedPath;
    if (QListWidgetItem *current = m_list->currentItem())
        selectedPath = current->data(Qt::UserRole).toString();

    m_list->clear();

    const QVector<LevelFile> levels = m_repository->listLevels();
    for (const LevelFile &entry : levels) {
        auto *item = new QListWidgetItem(m_list);
        item->setText(QStringLiteral("%1\n%2 × %3 · %4 个实体")
                          .arg(entry.level.name)
                          .arg(entry.level.width)
                          .arg(entry.level.height)
                          .arg(entry.level.entities.size()));
        item->setData(Qt::UserRole, entry.filePath);
        item->setToolTip(entry.filePath);
        item->setSizeHint(QSize(0, 72));
    }

    m_emptyHint->setVisible(levels.isEmpty());
    addPlusItem();

    if (!selectedPath.isEmpty()) {
        for (int row = 0; row < m_list->count(); ++row) {
            if (m_list->item(row)->data(Qt::UserRole).toString() == selectedPath) {
                m_list->setCurrentRow(row);
                break;
            }
        }
    } else if (!levels.isEmpty()) {
        m_list->setCurrentRow(0);
    }

    m_pathLabel->setText(QStringLiteral("关卡目录：%1").arg(m_repository->directory()));
    m_pathLabel->setToolTip(m_repository->directory());
}

void LevelSelectWidget::openItem(QListWidgetItem *item)
{
    if (!item)
        return;

    const QString path = item->data(Qt::UserRole).toString();
    if (!path.isEmpty())
        emit levelChosen(path);
}

void LevelSelectWidget::addPlusItem()
{
    auto *item = new QListWidgetItem(m_list);
    item->setFlags(Qt::ItemIsEnabled);
    item->setSizeHint(QSize(0, 68));

    auto *button = new QPushButton(QStringLiteral("＋ 新建关卡"), m_list);
    button->setObjectName(QStringLiteral("newLevelButton"));
    button->setCursor(Qt::PointingHandCursor);
    m_list->setItemWidget(item, button);

    connect(button, &QPushButton::clicked, this, &LevelSelectWidget::newLevelRequested);
}

void LevelSelectWidget::showContextMenu(const QPoint &pos)
{
    QListWidgetItem *item = m_list->itemAt(pos);
    if (!item)
        return;

    const QString path = item->data(Qt::UserRole).toString();
    if (path.isEmpty())
        return;

    QMenu menu(this);
    QAction *enterAction = menu.addAction(QStringLiteral("进入关卡"));
    QAction *editAction = menu.addAction(QStringLiteral("编辑关卡"));
    menu.addSeparator();
    QAction *renameAction = menu.addAction(QStringLiteral("重命名"));
    QAction *duplicateAction = menu.addAction(QStringLiteral("创建副本"));
    menu.addSeparator();
    QAction *deleteAction = menu.addAction(QStringLiteral("删除"));

    QAction *chosen = menu.exec(m_list->viewport()->mapToGlobal(pos));
    if (chosen == enterAction)
        emit levelChosen(path);
    else if (chosen == editAction)
        emit editRequested(path);
    else if (chosen == renameAction)
        renameLevel(path);
    else if (chosen == duplicateAction)
        duplicateLevel(path);
    else if (chosen == deleteAction)
        deleteLevel(path);
}

void LevelSelectWidget::renameLevel(const QString &filePath)
{
    Level level;
    if (!m_repository->loadLevel(filePath, &level)) {
        QMessageBox::warning(this, QStringLiteral("读取失败"), m_repository->errorString());
        return;
    }

    bool ok = false;
    const QString name = QInputDialog::getText(this,
                                               QStringLiteral("重命名关卡"),
                                               QStringLiteral("新名称："),
                                               QLineEdit::Normal,
                                               level.name,
                                               &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    level.name = name.trimmed();
    if (!m_repository->saveLevel(level, filePath)) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), m_repository->errorString());
        return;
    }
    refresh();
}

void LevelSelectWidget::duplicateLevel(const QString &filePath)
{
    Level level;
    if (!m_repository->loadLevel(filePath, &level)) {
        QMessageBox::warning(this, QStringLiteral("读取失败"), m_repository->errorString());
        return;
    }

    level.name += QStringLiteral(" 副本");
    if (!m_repository->saveNewLevel(level)) {
        QMessageBox::warning(this, QStringLiteral("复制失败"), m_repository->errorString());
        return;
    }
    refresh();
}

void LevelSelectWidget::deleteLevel(const QString &filePath)
{
    Level level;
    if (!m_repository->loadLevel(filePath, &level)) {
        QMessageBox::warning(this, QStringLiteral("读取失败"), m_repository->errorString());
        return;
    }

    const QMessageBox::StandardButton answer = QMessageBox::question(
        this,
        QStringLiteral("删除关卡"),
        QStringLiteral("确定删除「%1」吗？此操作不可撤销。").arg(level.name),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    if (!m_repository->deleteLevel(filePath)) {
        QMessageBox::warning(this, QStringLiteral("删除失败"), m_repository->errorString());
        return;
    }
    refresh();
}
