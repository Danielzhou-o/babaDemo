#ifndef LEVELSELECTWIDGET_H
#define LEVELSELECTWIDGET_H

#include <QListWidget>
#include <QPoint>
#include <QTimer>
#include <QWidget>

class LevelRepository;
class QLabel;
class QMouseEvent;
class QDropEvent;

// 关卡列表：长按 500ms 后才能拖动排序
class LevelListWidget : public QListWidget
{
    Q_OBJECT

public:
    explicit LevelListWidget(QWidget *parent = nullptr);

signals:
    void orderChanged();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    QTimer m_longPressTimer;
    QPoint m_pressPos;
    QListWidgetItem *m_pressItem = nullptr;
    QListWidgetItem *m_dragItem = nullptr;
    bool m_leftPressed = false;
    bool m_longPressReady = false;
    bool m_dragging = false;
};

// 开始页：关卡列表、双击进入、右键菜单、末尾加号新建
class LevelSelectWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LevelSelectWidget(LevelRepository *repository, QWidget *parent = nullptr);

    void refresh();

signals:
    void levelChosen(const QString &filePath);
    void editRequested(const QString &filePath);
    void newLevelRequested();

private:
    void openItem(QListWidgetItem *item);
    void showContextMenu(const QPoint &pos);
    void addPlusItem();
    void renameLevel(const QString &filePath);
    void duplicateLevel(const QString &filePath);
    void deleteLevel(const QString &filePath);

    LevelRepository *m_repository = nullptr;
    LevelListWidget *m_list = nullptr;
    QLabel *m_emptyHint = nullptr;
    QLabel *m_pathLabel = nullptr;
};

#endif // LEVELSELECTWIDGET_H
