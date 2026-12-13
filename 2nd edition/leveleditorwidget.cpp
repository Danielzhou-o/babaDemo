#include "leveleditorwidget.h"

#include "levelrepository.h"

#include <QAbstractButton>
#include <QAction>
#include <QButtonGroup>
#include <QColorDialog>
#include <QComboBox>
#include <QCursor>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

EditorCanvas::Tool objectTool(NounKind noun)
{
    EditorCanvas::Tool tool;
    tool.kind = EditorCanvas::Tool::Kind::Object;
    tool.noun = noun;
    return tool;
}

EditorCanvas::Tool nounTool(NounKind noun)
{
    EditorCanvas::Tool tool;
    tool.kind = EditorCanvas::Tool::Kind::NounText;
    tool.noun = noun;
    return tool;
}

EditorCanvas::Tool stateTool(StateKind state)
{
    EditorCanvas::Tool tool;
    tool.kind = EditorCanvas::Tool::Kind::StateText;
    tool.state = state;
    return tool;
}

EditorCanvas::Tool isTool()
{
    EditorCanvas::Tool tool;
    tool.kind = EditorCanvas::Tool::Kind::IsText;
    return tool;
}

EditorCanvas::Tool notTool()
{
    EditorCanvas::Tool tool;
    tool.kind = EditorCanvas::Tool::Kind::NotText;
    return tool;
}

EditorCanvas::Tool andTool()
{
    EditorCanvas::Tool tool;
    tool.kind = EditorCanvas::Tool::Kind::AndText;
    return tool;
}

EditorCanvas::Tool eraserTool()
{
    EditorCanvas::Tool tool;
    tool.kind = EditorCanvas::Tool::Kind::Eraser;
    return tool;
}

QString accentForNoun(NounKind noun)
{
    switch (noun) {
    case NounKind::Baba:
        return QStringLiteral("#f2a23c");
    case NounKind::Keke:
        return QStringLiteral("#9a6cf0");
    case NounKind::Box:
        return QStringLiteral("#b9803e");
    case NounKind::Wall:
        return QStringLiteral("#8f8fa8");
    case NounKind::Flag:
        return QStringLiteral("#f3cf4a");
    }
    return QStringLiteral("#e9e9f2");
}

QString directionText(int direction)
{
    switch (direction) {
    case 1:
        return QStringLiteral("右");
    case 2:
        return QStringLiteral("下");
    case 3:
        return QStringLiteral("左");
    case 4:
        return QStringLiteral("上");
    }
    return QStringLiteral("右");
}

// 右键实体属性编辑：类型、名词/状态、物体朝向、删除
class EntityEditDialog : public QDialog
{
public:
    explicit EntityEditDialog(const EntitySpec &spec, QWidget *parent = nullptr)
        : QDialog(parent)
        , m_spec(spec)
    {
        setWindowTitle(QStringLiteral("编辑实体"));
        setMinimumWidth(340);

        auto *layout = new QVBoxLayout(this);
        auto *form = new QFormLayout();

        m_type = new QComboBox(this);
        m_type->addItem(QStringLiteral("物体"));
        m_type->addItem(QStringLiteral("名词文字"));
        m_type->addItem(QStringLiteral("状态词"));
        m_type->addItem(QStringLiteral("IS"));
        m_type->addItem(QStringLiteral("NOT"));
        m_type->addItem(QStringLiteral("AND"));

        m_noun = new QComboBox(this);
        m_noun->addItem(nounText(NounKind::Baba), int(NounKind::Baba));
        m_noun->addItem(nounText(NounKind::Keke), int(NounKind::Keke));
        m_noun->addItem(nounText(NounKind::Box), int(NounKind::Box));
        m_noun->addItem(nounText(NounKind::Wall), int(NounKind::Wall));
        m_noun->addItem(nounText(NounKind::Flag), int(NounKind::Flag));

        m_state = new QComboBox(this);
        m_state->addItem(stateText(StateKind::You), int(StateKind::You));
        m_state->addItem(stateText(StateKind::Move), int(StateKind::Move));
        m_state->addItem(stateText(StateKind::Push), int(StateKind::Push));
        m_state->addItem(stateText(StateKind::Win), int(StateKind::Win));
        m_state->addItem(stateText(StateKind::Defeat), int(StateKind::Defeat));
        m_state->addItem(stateText(StateKind::Stop), int(StateKind::Stop));
        m_state->addItem(stateText(StateKind::Weak), int(StateKind::Weak));
        m_state->addItem(stateText(StateKind::Sink), int(StateKind::Sink));
        m_state->addItem(stateText(StateKind::Open), int(StateKind::Open));
        m_state->addItem(stateText(StateKind::Shut), int(StateKind::Shut));

        m_direction = new QComboBox(this);
        m_direction->addItem(QStringLiteral("右"), 1);
        m_direction->addItem(QStringLiteral("下"), 2);
        m_direction->addItem(QStringLiteral("左"), 3);
        m_direction->addItem(QStringLiteral("上"), 4);

        form->addRow(QStringLiteral("类型："), m_type);
        form->addRow(QStringLiteral("名词："), m_noun);
        form->addRow(QStringLiteral("状态："), m_state);
        form->addRow(QStringLiteral("朝向："), m_direction);
        layout->addLayout(form);

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
        auto *deleteButton = buttons->addButton(QStringLiteral("删除"),
                                                QDialogButtonBox::DestructiveRole);
        layout->addWidget(buttons);

        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(deleteButton, &QPushButton::clicked, this, [this]() {
            m_deleted = true;
            accept();
        });
        connect(m_type, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) {
            updateEnabled();
        });

        m_type->setCurrentIndex(int(spec.kind));
        m_noun->setCurrentIndex(qMax(0, m_noun->findData(int(spec.noun))));
        m_state->setCurrentIndex(qMax(0, m_state->findData(int(spec.state))));
        m_direction->setCurrentIndex(qMax(0, m_direction->findData(spec.direction)));

        updateEnabled();
    }

    bool isDeleted() const { return m_deleted; }

    EntitySpec resultSpec() const
    {
        EntitySpec result = m_spec;
        result.kind = static_cast<EntitySpec::Kind>(m_type->currentIndex());
        result.direction = m_direction->currentData().toInt();

        switch (result.kind) {
        case EntitySpec::Kind::Object:
        case EntitySpec::Kind::NounText:
            result.noun = static_cast<NounKind>(m_noun->currentData().toInt());
            break;
        case EntitySpec::Kind::StateText:
            result.state = static_cast<StateKind>(m_state->currentData().toInt());
            break;
        case EntitySpec::Kind::IsText:
        case EntitySpec::Kind::NotText:
        case EntitySpec::Kind::AndText:
            break;
        }
        return result;
    }

private:
    void updateEnabled()
    {
        const EntitySpec::Kind kind = static_cast<EntitySpec::Kind>(m_type->currentIndex());
        m_noun->setEnabled(kind == EntitySpec::Kind::Object || kind == EntitySpec::Kind::NounText);
        m_state->setEnabled(kind == EntitySpec::Kind::StateText);
        // 朝向保留给文字实体，便于后续开发；当前游戏逻辑只使用物体朝向
        m_direction->setEnabled(true);
    }

    EntitySpec m_spec;
    bool m_deleted = false;
    QComboBox *m_type = nullptr;
    QComboBox *m_noun = nullptr;
    QComboBox *m_state = nullptr;
    QComboBox *m_direction = nullptr;
};

} // namespace

LevelEditorWidget::LevelEditorWidget(LevelRepository *repository, QWidget *parent)
    : QWidget(parent)
    , m_repository(repository)
{
    setObjectName(QStringLiteral("editorPage"));

    m_toolGroup = new QButtonGroup(this);
    m_toolGroup->setExclusive(true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 顶部工具栏
    auto *topBar = new QWidget(this);
    topBar->setObjectName(QStringLiteral("editorTopBar"));
    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(14, 10, 14, 10);
    topLayout->setSpacing(10);

    auto *backButton = new QPushButton(QStringLiteral("← 关卡列表"), topBar);
    backButton->setObjectName(QStringLiteral("backButton"));
    backButton->setFocusPolicy(Qt::NoFocus);
    connect(backButton, &QPushButton::clicked, this, &LevelEditorWidget::requestClose);

    m_nameEdit = new QLineEdit(topBar);
    m_nameEdit->setObjectName(QStringLiteral("levelNameEdit"));
    m_nameEdit->setPlaceholderText(QStringLiteral("关卡名称"));
    m_nameEdit->setClearButtonEnabled(true);
    connect(m_nameEdit, &QLineEdit::textEdited, this, &LevelEditorWidget::markDirty);

    m_sizeLabel = new QLabel(topBar);
    m_sizeLabel->setObjectName(QStringLiteral("editorSize"));

    m_backgroundButton = new QPushButton(QStringLiteral("背景颜色"), topBar);
    m_backgroundButton->setObjectName(QStringLiteral("backgroundButton"));
    m_backgroundButton->setFocusPolicy(Qt::NoFocus);
    m_backgroundButton->setToolTip(QStringLiteral("修改关卡背景颜色"));
    connect(m_backgroundButton, &QPushButton::clicked,
            this, &LevelEditorWidget::chooseBackgroundColor);

    m_frameButton = new QPushButton(QStringLiteral("框选范围"), topBar);
    m_frameButton->setObjectName(QStringLiteral("frameButton"));
    m_frameButton->setCheckable(true);
    m_frameButton->setFocusPolicy(Qt::NoFocus);
    connect(m_frameButton, &QPushButton::toggled, this, &LevelEditorWidget::setFrameMode);

    m_fitButton = new QPushButton(QStringLiteral("适应画面"), topBar);
    m_fitButton->setObjectName(QStringLiteral("fitButton"));
    m_fitButton->setFocusPolicy(Qt::NoFocus);

    auto *saveButton = new QPushButton(QStringLiteral("保存 JSON"), topBar);
    saveButton->setObjectName(QStringLiteral("saveButton"));
    saveButton->setFocusPolicy(Qt::NoFocus);
    connect(saveButton, &QPushButton::clicked, this, &LevelEditorWidget::saveLevel);

    topLayout->addWidget(backButton);
    topLayout->addWidget(m_nameEdit, 1);
    topLayout->addWidget(m_sizeLabel);
    topLayout->addWidget(m_backgroundButton);
    topLayout->addWidget(m_frameButton);
    topLayout->addWidget(m_fitButton);
    topLayout->addWidget(saveButton);
    root->addWidget(topBar);

    // 画布先创建，调色板点击时使用
    m_canvas = new EditorCanvas(this);
    connect(m_canvas, &EditorCanvas::changed, this, &LevelEditorWidget::markDirty);
    connect(m_canvas, &EditorCanvas::entityEditRequested, this, &LevelEditorWidget::editEntityAt);
    connect(m_canvas, &EditorCanvas::frameSelected, this, &LevelEditorWidget::applyFrame);
    connect(m_fitButton, &QPushButton::clicked, this, [this]() {
        m_canvas->fitLevel();
    });

    // 左侧调色板
    auto *paletteScroll = new QScrollArea(this);
    paletteScroll->setObjectName(QStringLiteral("editorPaletteScroll"));
    paletteScroll->setWidgetResizable(true);
    paletteScroll->setFrameShape(QFrame::NoFrame);
    paletteScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    paletteScroll->setFixedWidth(250);

    auto *palette = new QWidget(paletteScroll);
    palette->setObjectName(QStringLiteral("editorPalette"));
    auto *paletteLayout = new QVBoxLayout(palette);
    paletteLayout->setContentsMargins(12, 12, 12, 12);
    paletteLayout->setSpacing(8);

    auto *paletteTitle = new QLabel(QStringLiteral("调色板"), palette);
    paletteTitle->setObjectName(QStringLiteral("paletteTitle"));
    paletteLayout->addWidget(paletteTitle);

    auto addSection = [&](const QString &title) {
        auto *label = new QLabel(title, palette);
        label->setObjectName(QStringLiteral("paletteSection"));
        paletteLayout->addWidget(label);
    };

    auto addGridButton = [&](QGridLayout *grid,
                             int row,
                             int column,
                             const QString &text,
                             const EditorCanvas::Tool &tool,
                             const QString &accent) {
        auto *button = new QToolButton(palette);
        button->setText(text);
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setMinimumHeight(34);
        QString buttonStyle = QStringLiteral(
            "QToolButton {"
            "  background: #202030;"
            "  border: 1px solid %1;"
            "  border-radius: 7px;"
            "  padding: 6px;"
            "  color: #f2f2fa;"
            "  font-weight: 600;"
            "}"
            "QToolButton:hover { background: #2a2a3e; }"
            "QToolButton:checked { border: 2px solid %1; background: #2f2f48; }");
        buttonStyle.replace(QStringLiteral("%1"), accent);
        button->setStyleSheet(buttonStyle);
        grid->addWidget(button, row, column);

        const int id = m_tools.size();
        m_toolGroup->addButton(button, id);
        m_tools.insert(id, tool);
    };

    addSection(QStringLiteral("物体"));
    auto *objectGrid = new QGridLayout();
    objectGrid->setSpacing(6);
    addGridButton(objectGrid, 0, 0, QStringLiteral("BABA"), objectTool(NounKind::Baba), accentForNoun(NounKind::Baba));
    addGridButton(objectGrid, 0, 1, QStringLiteral("KEKE"), objectTool(NounKind::Keke), accentForNoun(NounKind::Keke));
    addGridButton(objectGrid, 1, 0, QStringLiteral("BOX"), objectTool(NounKind::Box), accentForNoun(NounKind::Box));
    addGridButton(objectGrid, 1, 1, QStringLiteral("WALL"), objectTool(NounKind::Wall), accentForNoun(NounKind::Wall));
    addGridButton(objectGrid, 2, 0, QStringLiteral("FLAG"), objectTool(NounKind::Flag), accentForNoun(NounKind::Flag));
    paletteLayout->addLayout(objectGrid);

    addSection(QStringLiteral("名词文字"));
    auto *nounGrid = new QGridLayout();
    nounGrid->setSpacing(6);
    addGridButton(nounGrid, 0, 0, QStringLiteral("BABA"), nounTool(NounKind::Baba), QStringLiteral("#f0c75e"));
    addGridButton(nounGrid, 0, 1, QStringLiteral("KEKE"), nounTool(NounKind::Keke), QStringLiteral("#f0c75e"));
    addGridButton(nounGrid, 1, 0, QStringLiteral("BOX"), nounTool(NounKind::Box), QStringLiteral("#f0c75e"));
    addGridButton(nounGrid, 1, 1, QStringLiteral("WALL"), nounTool(NounKind::Wall), QStringLiteral("#f0c75e"));
    addGridButton(nounGrid, 2, 0, QStringLiteral("FLAG"), nounTool(NounKind::Flag), QStringLiteral("#f0c75e"));
    paletteLayout->addLayout(nounGrid);

    addSection(QStringLiteral("状态词"));
    auto *stateGrid = new QGridLayout();
    stateGrid->setSpacing(6);
    addGridButton(stateGrid, 0, 0, QStringLiteral("YOU"), stateTool(StateKind::You), QStringLiteral("#5fc3e4"));
    addGridButton(stateGrid, 0, 1, QStringLiteral("MOVE"), stateTool(StateKind::Move), QStringLiteral("#5fc3e4"));
    addGridButton(stateGrid, 1, 0, QStringLiteral("PUSH"), stateTool(StateKind::Push), QStringLiteral("#5fc3e4"));
    addGridButton(stateGrid, 1, 1, QStringLiteral("WIN"), stateTool(StateKind::Win), QStringLiteral("#5fc3e4"));
    addGridButton(stateGrid, 2, 0, QStringLiteral("DEFEAT"), stateTool(StateKind::Defeat), QStringLiteral("#5fc3e4"));
    addGridButton(stateGrid, 2, 1, QStringLiteral("STOP"), stateTool(StateKind::Stop), QStringLiteral("#5fc3e4"));
    addGridButton(stateGrid, 3, 0, QStringLiteral("WEAK"), stateTool(StateKind::Weak), QStringLiteral("#ff7b72"));
    addGridButton(stateGrid, 3, 1, QStringLiteral("SINK"), stateTool(StateKind::Sink), QStringLiteral("#5fc3e4"));
    addGridButton(stateGrid, 4, 0, QStringLiteral("OPEN"), stateTool(StateKind::Open), QStringLiteral("#7ee787"));
    addGridButton(stateGrid, 4, 1, QStringLiteral("SHUT"), stateTool(StateKind::Shut), QStringLiteral("#c792ea"));
    paletteLayout->addLayout(stateGrid);

    addSection(QStringLiteral("其他"));
    auto *otherGrid = new QGridLayout();
    otherGrid->setSpacing(6);
    addGridButton(otherGrid, 0, 0, QStringLiteral("IS"), isTool(), QStringLiteral("#ececf4"));
    addGridButton(otherGrid, 0, 1, QStringLiteral("NOT"), notTool(), QStringLiteral("#e8e8f2"));
    addGridButton(otherGrid, 1, 0, QStringLiteral("AND"), andTool(), QStringLiteral("#c9c9d6"));
    addGridButton(otherGrid, 1, 1, QStringLiteral("橡皮擦"), eraserTool(), QStringLiteral("#ff7b72"));
    paletteLayout->addLayout(otherGrid);

    paletteLayout->addStretch();
    auto *paletteHint = new QLabel(
        QStringLiteral("左键放置\n右键编辑实体\n中键拖动画布\n右键空白拖动"), palette);
    paletteHint->setObjectName(QStringLiteral("paletteHint"));
    paletteLayout->addWidget(paletteHint);

    paletteScroll->setWidget(palette);

    auto *body = new QWidget(this);
    auto *bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);
    bodyLayout->addWidget(paletteScroll);
    bodyLayout->addWidget(m_canvas, 1);
    root->addWidget(body, 1);

    // 底部状态
    auto *footer = new QWidget(this);
    footer->setObjectName(QStringLiteral("editorFooter"));
    auto *footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(14, 8, 14, 8);
    footerLayout->setSpacing(16);

    m_toolLabel = new QLabel(footer);
    m_toolLabel->setObjectName(QStringLiteral("editorTool"));
    auto *hint = new QLabel(
        QStringLiteral("左键放置 · 右键编辑实体 · 中键/右键空白拖动画布 · 「框选范围」定义关卡边界"),
        footer);
    hint->setObjectName(QStringLiteral("editorHint"));
    m_statusLabel = new QLabel(footer);
    m_statusLabel->setObjectName(QStringLiteral("editorStatus"));

    footerLayout->addWidget(m_toolLabel);
    footerLayout->addWidget(hint);
    footerLayout->addStretch();
    footerLayout->addWidget(m_statusLabel);
    root->addWidget(footer);

    connect(m_toolGroup, &QButtonGroup::idClicked, this, [this](int id) {
        if (!m_tools.contains(id))
            return;
        if (m_frameButton->isChecked())
            setFrameMode(false);
        m_canvas->setTool(m_tools.value(id));
        updateToolLabel();
    });

    if (QAbstractButton *first = m_toolGroup->button(0))
        first->setChecked(true);
    m_canvas->setTool(m_tools.value(0));
    updateToolLabel();

    newLevel();
}

void LevelEditorWidget::editLevel(const Level &level, const QString &filePath)
{
    m_level = level;
    m_filePath = filePath;
    m_dirty = false;

    setFrameMode(false);
    m_nameEdit->setText(level.name);
    m_nameEdit->setCursorPosition(0);
    m_canvas->setLevel(&m_level);
    m_canvas->update();
    updateBackgroundButton();
    updateInfo();
}

void LevelEditorWidget::newLevel()
{
    Level level;
    level.name = QStringLiteral("新关卡");
    level.width = 15;
    level.height = 11;
    editLevel(level, QString());
    m_dirty = false;
    updateInfo();
}

void LevelEditorWidget::markDirty()
{
    if (!m_dirty) {
        m_dirty = true;
        updateInfo();
    }
}

void LevelEditorWidget::chooseBackgroundColor()
{
    QColor current(m_level.backgroundColor);
    if (!current.isValid())
        current = QColor("#242433");

    const QColor color = QColorDialog::getColor(current,
                                                this,
                                                QStringLiteral("选择关卡背景颜色"));
    if (!color.isValid())
        return;

    const QString hex = color.name();
    if (hex.compare(m_level.backgroundColor, Qt::CaseInsensitive) == 0)
        return;

    m_level.backgroundColor = hex;
    updateBackgroundButton();
    m_canvas->update();
    markDirty();
    m_statusLabel->setText(QStringLiteral("已修改背景颜色 %1 · 未保存").arg(hex));
}

void LevelEditorWidget::updateBackgroundButton()
{
    if (!m_backgroundButton)
        return;

    QColor color(m_level.backgroundColor);
    if (!color.isValid())
        color = QColor("#242433");

    QPixmap swatch(16, 16);
    swatch.fill(color);
    m_backgroundButton->setIcon(QIcon(swatch));
    m_backgroundButton->setIconSize(QSize(14, 14));
    m_backgroundButton->setToolTip(QStringLiteral("背景颜色：%1").arg(color.name()));
}

void LevelEditorWidget::saveLevel()
{
    int outside = 0;
    for (const EntitySpec &spec : m_level.entities) {
        if (spec.x < 0 || spec.y < 0 || spec.x >= m_level.width || spec.y >= m_level.height)
            ++outside;
    }
    if (outside > 0) {
        QMessageBox::warning(
            this,
            QStringLiteral("实体超出范围"),
            QStringLiteral("有 %1 个实体在当前关卡范围外。\n"
                           "请先用「框选范围」定义关卡边界，范围外的实体将被删除。")
                .arg(outside));
        return;
    }

    QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        bool ok = false;
        name = QInputDialog::getText(this,
                                     QStringLiteral("保存关卡"),
                                     QStringLiteral("关卡名称："),
                                     QLineEdit::Normal,
                                     QStringLiteral("新关卡"),
                                     &ok)
                   .trimmed();
        if (!ok || name.isEmpty())
            return;
        m_nameEdit->setText(name);
    }

    m_level.name = name;

    QString path = m_filePath;
    const bool ok = path.isEmpty() ? m_repository->saveNewLevel(m_level, &path)
                                   : m_repository->saveLevel(m_level, path);
    if (!ok) {
        QMessageBox::warning(this, QStringLiteral("保存失败"), m_repository->errorString());
        return;
    }

    m_filePath = path;
    m_dirty = false;
    updateInfo();
    emit saved(m_filePath);
}

void LevelEditorWidget::setFrameMode(bool enabled)
{
    if (m_frameButton->isChecked() != enabled) {
        QSignalBlocker blocker(m_frameButton);
        m_frameButton->setChecked(enabled);
    }
    m_frameButton->setText(enabled ? QStringLiteral("框选中…") : QStringLiteral("框选范围"));
    m_canvas->setFrameMode(enabled);

    if (enabled)
        m_statusLabel->setText(QStringLiteral("拖动框选关卡范围"));
    else
        updateInfo();
}

void LevelEditorWidget::applyFrame(const QRect &cells)
{
    if (cells.width() <= 0 || cells.height() <= 0) {
        setFrameMode(false);
        return;
    }

    int outside = 0;
    for (const EntitySpec &spec : m_level.entities) {
        if (!cells.contains(QPoint(spec.x, spec.y)))
            ++outside;
    }

    if (outside > 0) {
        const QMessageBox::StandardButton answer = QMessageBox::question(
            this,
            QStringLiteral("框选范围"),
            QStringLiteral("框选范围外有 %1 个实体，继续会删除它们。确定吗？").arg(outside),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            setFrameMode(false);
            return;
        }
    }

    std::vector<EntitySpec> kept;
    kept.reserve(m_level.entities.size());
    for (EntitySpec spec : m_level.entities) {
        if (!cells.contains(QPoint(spec.x, spec.y)))
            continue;
        spec.x -= cells.left();
        spec.y -= cells.top();
        kept.push_back(spec);
    }

    m_level.entities = kept;
    m_level.width = cells.width();
    m_level.height = cells.height();

    setFrameMode(false);
    m_canvas->fitLevel();
    markDirty();
    updateInfo();
    m_statusLabel->setText(QStringLiteral("已框选 %1 × %2 · 未保存")
                               .arg(m_level.width)
                               .arg(m_level.height));
}

void LevelEditorWidget::editEntityAt(const QPoint &cell)
{
    int index = -1;
    for (int i = 0; i < int(m_level.entities.size()); ++i) {
        if (m_level.entities[i].x == cell.x() && m_level.entities[i].y == cell.y()) {
            index = i;
            break;
        }
    }
    if (index < 0)
        return;

    const EntitySpec spec = m_level.entities[index];

    QMenu menu(this);
    QAction *propertiesAction = menu.addAction(QStringLiteral("编辑属性…"));
    QMenu *directionMenu = menu.addMenu(QStringLiteral("朝向"));
    QAction *rightAction = directionMenu->addAction(QStringLiteral("右"));
    QAction *downAction = directionMenu->addAction(QStringLiteral("下"));
    QAction *leftAction = directionMenu->addAction(QStringLiteral("左"));
    QAction *upAction = directionMenu->addAction(QStringLiteral("上"));

    const QList<QAction *> directionActions = {rightAction, downAction, leftAction, upAction};
    for (int i = 0; i < directionActions.size(); ++i) {
        directionActions[i]->setCheckable(true);
        directionActions[i]->setChecked(spec.direction == i + 1);
    }

    menu.addSeparator();
    QAction *deleteAction = menu.addAction(QStringLiteral("删除实体"));

    QAction *chosen = menu.exec(QCursor::pos());
    if (!chosen)
        return;

    if (chosen == deleteAction) {
        const QMessageBox::StandardButton answer = QMessageBox::question(
            this,
            QStringLiteral("删除实体"),
            QStringLiteral("确定删除这个实体吗？"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;

        m_level.entities.erase(m_level.entities.begin() + index);
        markDirty();
        m_canvas->update();
        updateInfo();
        m_statusLabel->setText(QStringLiteral("已删除实体 · 未保存"));
        return;
    }

    if (chosen == propertiesAction) {
        EntityEditDialog dialog(spec, this);
        if (dialog.exec() != QDialog::Accepted)
            return;

        const bool deleted = dialog.isDeleted();
        const EntitySpec result = dialog.resultSpec();

        if (deleted) {
            m_level.entities.erase(m_level.entities.begin() + index);
        } else {
            m_level.entities[index] = result;
        }

        markDirty();
        m_canvas->update();
        updateInfo();

        if (deleted) {
            m_statusLabel->setText(QStringLiteral("已删除实体 · 未保存"));
        } else if (result.kind == EntitySpec::Kind::Object || result.direction != 1) {
            m_statusLabel->setText(QStringLiteral("已修改实体 · 朝向：%1 · 未保存")
                                       .arg(directionText(result.direction)));
        } else {
            m_statusLabel->setText(QStringLiteral("已修改实体 · 未保存"));
        }
        return;
    }

    int newDirection = 0;
    if (chosen == rightAction)
        newDirection = 1;
    else if (chosen == downAction)
        newDirection = 2;
    else if (chosen == leftAction)
        newDirection = 3;
    else if (chosen == upAction)
        newDirection = 4;

    if (newDirection == 0)
        return;

    m_level.entities[index].direction = newDirection;
    markDirty();
    m_canvas->update();
    updateInfo();
    m_statusLabel->setText(QStringLiteral("已修改朝向：%1 · 未保存")
                               .arg(directionText(newDirection)));
}

void LevelEditorWidget::requestClose()
{
    if (m_dirty) {
        const QMessageBox::StandardButton answer = QMessageBox::question(
            this,
            QStringLiteral("未保存的修改"),
            QStringLiteral("当前关卡有未保存的修改，返回关卡列表会丢失。继续吗？"),
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No);
        if (answer != QMessageBox::Yes)
            return;
    }
    emit closed();
}

void LevelEditorWidget::updateToolLabel()
{
    const EditorCanvas::Tool tool = m_canvas->tool();
    QString text;
    switch (tool.kind) {
    case EditorCanvas::Tool::Kind::Object:
        text = nounText(tool.noun) + QStringLiteral(" 物体");
        break;
    case EditorCanvas::Tool::Kind::NounText:
        text = nounText(tool.noun) + QStringLiteral(" 名词文字");
        break;
    case EditorCanvas::Tool::Kind::StateText:
        text = stateText(tool.state);
        break;
    case EditorCanvas::Tool::Kind::IsText:
        text = QStringLiteral("IS");
        break;
    case EditorCanvas::Tool::Kind::NotText:
        text = QStringLiteral("NOT");
        break;
    case EditorCanvas::Tool::Kind::AndText:
        text = QStringLiteral("AND");
        break;
    case EditorCanvas::Tool::Kind::Eraser:
        text = QStringLiteral("橡皮擦");
        break;
    }
    m_toolLabel->setText(QStringLiteral("当前工具：") + text);
}

void LevelEditorWidget::updateInfo()
{
    m_sizeLabel->setText(QStringLiteral("%1 × %2").arg(m_level.width).arg(m_level.height));

    if (m_filePath.isEmpty()) {
        m_statusLabel->setText(m_dirty ? QStringLiteral("新关卡 · 未保存")
                                       : QStringLiteral("新关卡"));
    } else {
        const QString fileName = QFileInfo(m_filePath).fileName();
        m_statusLabel->setText(m_dirty ? QStringLiteral("%1 · 未保存").arg(fileName) : fileName);
    }
}
