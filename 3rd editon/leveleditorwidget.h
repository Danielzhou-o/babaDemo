#ifndef LEVELEDITORWIDGET_H
#define LEVELEDITORWIDGET_H

#include <QHash>
#include <QPoint>
#include <QRect>
#include <QWidget>

#include "editorcanvas.h"
#include "game.h"

class LevelRepository;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QToolButton;

// 关卡编辑器页面：调色板 + 画布 + 保存 JSON。
// 只操作 Level，不调用 Game。
class LevelEditorWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LevelEditorWidget(LevelRepository *repository, QWidget *parent = nullptr);

    void editLevel(const Level &level, const QString &filePath);
    void newLevel();

public slots:
    void requestClose();

signals:
    void saved(const QString &filePath);
    void closed();

private:
    void markDirty();
    void saveLevel();
    void updateToolLabel();
    void updateInfo();
    void chooseBackgroundColor();
    void updateBackgroundButton();
    void editEntityAt(const QPoint &cell);
    void applyFrame(const QRect &cells);
    void setFrameMode(bool enabled);

    LevelRepository *m_repository = nullptr;
    Level m_level;
    QString m_filePath;
    bool m_dirty = false;

    EditorCanvas *m_canvas = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLabel *m_sizeLabel = nullptr;
    QLabel *m_toolLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_frameButton = nullptr;
    QPushButton *m_fitButton = nullptr;
    QPushButton *m_backgroundButton = nullptr;
    QButtonGroup *m_toolGroup = nullptr;
    QHash<int, EditorCanvas::Tool> m_tools;
};

#endif // LEVELEDITORWIDGET_H
