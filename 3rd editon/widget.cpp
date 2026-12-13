#include "widget.h"

#include "boardwidget.h"
#include "leveleditorwidget.h"
#include "levelrepository.h"
#include "levelselectwidget.h"
#include "ui_widget.h"

#include <QFont>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QVBoxLayout>

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);

    setWindowTitle(QStringLiteral("Baba Is You · Qt6 复刻"));
    resize(1200, 860);
    setMinimumSize(980, 700);

    QFont appFont(QStringLiteral("Microsoft YaHei UI"));
    appFont.setPointSize(10);
    setFont(appFont);

    setStyleSheet(QString::fromLatin1(R"(
        QWidget { background-color: #141420; color: #e9e9f2; }
        QWidget#bottomBar { background-color: #1b1b29; border-top: 1px solid #2e2e42; }
        QLabel#stateLabel { font-size: 11pt; font-weight: 600; color: #f2f2fa; }
        QLabel#ruleLabel { color: #9d9db4; }

        QPushButton {
            background-color: #2a2a3e;
            border: 1px solid #3e3e58;
            border-radius: 8px;
            padding: 8px 16px;
            min-width: 72px;
        }
        QPushButton:hover { background-color: #343450; }
        QPushButton:pressed { background-color: #242438; }
        QPushButton:disabled { color: #6a6a7c; background-color: #20202e; }
        QPushButton:checked { background-color: #3d5a80; border-color: #5b7fb5; }

        QComboBox {
            background-color: #202030;
            border: 1px solid #3e3e58;
            border-radius: 7px;
            padding: 6px 10px;
            color: #f2f2fa;
        }
        QComboBox::drop-down { border: none; width: 20px; }
        QComboBox QAbstractItemView {
            background-color: #242433;
            color: #e9e9f2;
            selection-background-color: #3d5a80;
            outline: none;
        }
        QDialog { background-color: #141420; }

        QWidget#levelSelectPage { background-color: #141420; }
        QLabel#startTitle { font-size: 34pt; font-weight: 800; color: #f5d67b; }
        QLabel#startSubtitle { color: #9d9db4; font-size: 12pt; }
        QLabel#emptyHint { color: #9d9db4; }
        QLabel#levelsPath { color: #6f6f86; font-size: 9pt; }

        QListWidget#levelList {
            background: transparent;
            border: none;
            padding: 2px;
        }
        QListWidget#levelList::item {
            background-color: #202030;
            border: 1px solid #33334a;
            border-radius: 10px;
            padding: 10px 16px;
            margin: 4px 2px;
            color: #e9e9f2;
        }
        QListWidget#levelList::item:hover { background-color: #26263a; }
        QListWidget#levelList::item:selected {
            background-color: #2d3a52;
            border-color: #5b7fb5;
        }
        QPushButton#newLevelButton {
            background-color: #21332a;
            border: 1px dashed #4e9e6a;
            border-radius: 10px;
            color: #b8f0c8;
            font-size: 12pt;
            padding: 12px;
        }
        QPushButton#newLevelButton:hover { background-color: #2a4434; }

        QLineEdit#levelNameEdit {
            background-color: #202030;
            border: 1px solid #3e3e58;
            border-radius: 8px;
            padding: 7px 10px;
            color: #f2f2fa;
        }
        QWidget#editorTopBar { background-color: #1b1b29; border-bottom: 1px solid #2e2e42; }
        QWidget#editorFooter { background-color: #1b1b29; border-top: 1px solid #2e2e42; }
        QWidget#editorPalette { background-color: #171724; }
        QScrollArea#editorPaletteScroll { border: none; background: transparent; }
        QLabel#paletteTitle { font-size: 14pt; font-weight: 700; color: #f5d67b; }
        QLabel#paletteSection { color: #f0c75e; font-weight: 700; margin-top: 8px; }
        QLabel#paletteHint { color: #6f6f86; }
        QLabel#editorTool { color: #f2f2fa; font-weight: 600; }
        QLabel#editorHint, QLabel#editorStatus { color: #9d9db4; }
        QLabel#editorSize { color: #9d9db4; }
        QPushButton#saveButton { background-color: #2f5d3a; border-color: #4e9e6a; }
        QPushButton#saveButton:hover { background-color: #386f45; }

        QMenu {
            background-color: #242433;
            color: #e9e9f2;
            border: 1px solid #3e3e58;
            padding: 4px;
        }
        QMenu::item { padding: 7px 24px 7px 16px; border-radius: 5px; }
        QMenu::item:selected { background-color: #3d5a80; }
        QMenu::separator { height: 1px; background: #3e3e58; margin: 4px 8px; }

        QScrollBar:vertical {
            background: #171724;
            width: 10px;
            margin: 0;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background: #3e3e58;
            min-height: 30px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover { background: #4c4c6c; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
    )"));

    m_repository = std::make_unique<LevelRepository>();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_stack = new QStackedWidget(this);
    root->addWidget(m_stack);

    m_levelSelect = new LevelSelectWidget(m_repository.get(), m_stack);
    m_stack->addWidget(m_levelSelect);

    buildGamePage();

    m_editor = new LevelEditorWidget(m_repository.get(), m_stack);
    m_editor->setObjectName(QStringLiteral("editorPage"));
    m_stack->addWidget(m_editor);

    connect(m_levelSelect, &LevelSelectWidget::levelChosen, this, &Widget::openLevel);
    connect(m_levelSelect, &LevelSelectWidget::editRequested, this, &Widget::openEditor);
    connect(m_levelSelect, &LevelSelectWidget::newLevelRequested, this, &Widget::createNewLevel);
    connect(m_editor, &LevelEditorWidget::saved, this, &Widget::onEditorSaved);
    connect(m_editor, &LevelEditorWidget::closed, this, &Widget::onEditorClosed);

    // ESC 逐级返回：编辑器 -> 列表，游戏 -> 列表，列表 -> 退出
    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escapeShortcut, &QShortcut::activated, this, [this]() {
        if (m_stack->currentWidget() == m_editor)
            m_editor->requestClose();
        else if (m_stack->currentWidget() == m_gamePage)
            showLevelList();
        else
            close();
    });

    showLevelList();
}

Widget::~Widget()
{
    delete ui;
}

void Widget::buildGamePage()
{
    m_gamePage = new QWidget(m_stack);
    m_gamePage->setObjectName(QStringLiteral("gamePage"));

    auto *layout = new QVBoxLayout(m_gamePage);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_board = new BoardWidget(m_gamePage);
    m_board->setGame(&m_game);
    m_board->setToolTip(
        QStringLiteral("方向键 / WASD 移动 · 空格推进回合 · Z 撤销 · 长按 R 重开 · ESC 返回列表"));
    layout->addWidget(m_board, 1);

    auto *bottomBar = new QWidget(m_gamePage);
    bottomBar->setObjectName(QStringLiteral("bottomBar"));
    bottomBar->setFixedHeight(86);

    auto *barLayout = new QHBoxLayout(bottomBar);
    barLayout->setContentsMargins(18, 10, 18, 10);
    barLayout->setSpacing(10);

    m_backButton = new QPushButton(QStringLiteral("← 关卡列表"), bottomBar);
    m_backButton->setFocusPolicy(Qt::NoFocus);
    m_backButton->setToolTip(QStringLiteral("返回关卡列表"));

    m_undoButton = new QPushButton(QStringLiteral("撤销 (Z)"), bottomBar);
    m_undoButton->setFocusPolicy(Qt::NoFocus);

    m_restartButton = new QPushButton(QStringLiteral("重开"), bottomBar);
    m_restartButton->setFocusPolicy(Qt::NoFocus);
    m_restartButton->setToolTip(QStringLiteral("立即重开当前关（键盘：长按 R）"));

    m_stateLabel = new QLabel(bottomBar);
    m_stateLabel->setObjectName(QStringLiteral("stateLabel"));

    m_ruleLabel = new QLabel(bottomBar);
    m_ruleLabel->setObjectName(QStringLiteral("ruleLabel"));
    m_ruleLabel->setWordWrap(true);
    m_ruleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    auto *textBox = new QWidget(bottomBar);
    auto *textLayout = new QVBoxLayout(textBox);
    textLayout->setContentsMargins(0, 0, 0, 0);
    textLayout->setSpacing(2);
    textLayout->addWidget(m_stateLabel);
    textLayout->addWidget(m_ruleLabel);

    barLayout->addWidget(m_backButton);
    barLayout->addWidget(m_undoButton);
    barLayout->addWidget(m_restartButton);
    barLayout->addSpacing(14);
    barLayout->addWidget(textBox, 1);

    layout->addWidget(bottomBar);

    connect(m_backButton, &QPushButton::clicked, this, &Widget::showLevelList);
    connect(m_undoButton, &QPushButton::clicked, this, [this]() {
        m_board->undo();
        m_board->setFocus();
    });
    connect(m_restartButton, &QPushButton::clicked, this, [this]() {
        m_board->restart();
        m_board->setFocus();
    });
    connect(m_board, &BoardWidget::stateChanged, this, &Widget::refreshHud);
    connect(m_board, &BoardWidget::gameFinished, this, &Widget::onGameFinished);

    m_stack->addWidget(m_gamePage);
}

void Widget::showLevelList()
{
    m_levelSelect->refresh();
    m_stack->setCurrentWidget(m_levelSelect);
}

void Widget::openLevel(const QString &filePath)
{
    Level level;
    if (!m_repository->loadLevel(filePath, &level)) {
        QMessageBox::warning(this, QStringLiteral("打开关卡失败"), m_repository->errorString());
        return;
    }

    m_game.loadLevel(level);
    m_board->levelReloaded();
    refreshHud();
    m_stack->setCurrentWidget(m_gamePage);
    m_board->setFocus();
}

void Widget::openEditor(const QString &filePath)
{
    Level level;
    if (!m_repository->loadLevel(filePath, &level)) {
        QMessageBox::warning(this, QStringLiteral("打开关卡失败"), m_repository->errorString());
        return;
    }

    m_editor->editLevel(level, filePath);
    m_stack->setCurrentWidget(m_editor);
}

void Widget::createNewLevel()
{
    m_editor->newLevel();
    m_stack->setCurrentWidget(m_editor);
}

void Widget::onEditorSaved(const QString &filePath)
{
    Q_UNUSED(filePath)
    showLevelList();
}

void Widget::onEditorClosed()
{
    showLevelList();
}

void Widget::refreshHud()
{
    const Game *game = m_board->game();
    if (!game)
        return;

    switch (game->status()) {
    case Game::Status::Playing:
        if (game->hasYouRule() && !game->hasYouEntity()) {
            m_stateLabel->setText(QStringLiteral("没有可控制的对象 · Z 撤销 / 长按 R 重开"));
        } else {
            m_stateLabel->setText(QStringLiteral("关卡：%1").arg(game->level().name));
        }
        break;
    case Game::Status::Win:
        m_stateLabel->setText(QStringLiteral("过关！长按 R 重开，或 Z 撤销"));
        break;
    case Game::Status::Defeat:
        m_stateLabel->setText(QStringLiteral("失败…长按 R 重开，或 Z 撤销"));
        break;
    }

    const QStringList rules = game->activeRules();
    if (rules.isEmpty()) {
        m_ruleLabel->setText(QStringLiteral("当前没有生效规则 —— 把「名词 IS 状态」推成一条直线"));
    } else {
        m_ruleLabel->setText(QStringLiteral("规则：") + rules.join(QStringLiteral("   ·   ")));
    }

    m_undoButton->setEnabled(game->canUndo());
}

void Widget::onGameFinished(bool win)
{
    Q_UNUSED(win)
    refreshHud();
    m_board->setFocus();
}
