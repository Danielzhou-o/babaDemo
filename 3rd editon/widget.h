#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>

#include <memory>

#include "game.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class Widget;
}
QT_END_NAMESPACE

class BoardWidget;
class LevelEditorWidget;
class LevelRepository;
class LevelSelectWidget;
class QLabel;
class QPushButton;
class QStackedWidget;

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

private slots:
    void refreshHud();
    void onGameFinished(bool win);

    void showLevelList();
    void openLevel(const QString &filePath);
    void openEditor(const QString &filePath);
    void createNewLevel();
    void onEditorSaved(const QString &filePath);
    void onEditorClosed();

private:
    void buildGamePage();

    Ui::Widget *ui;

    std::unique_ptr<LevelRepository> m_repository;
    QStackedWidget *m_stack = nullptr;
    LevelSelectWidget *m_levelSelect = nullptr;
    LevelEditorWidget *m_editor = nullptr;
    QWidget *m_gamePage = nullptr;

    Game m_game;
    BoardWidget *m_board = nullptr;
    QPushButton *m_backButton = nullptr;
    QPushButton *m_undoButton = nullptr;
    QPushButton *m_restartButton = nullptr;
    QLabel *m_stateLabel = nullptr;
    QLabel *m_ruleLabel = nullptr;
};

#endif // WIDGET_H
