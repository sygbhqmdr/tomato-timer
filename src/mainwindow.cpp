#include "mainwindow.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDate>
#include <QDateTime>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

// ============ 配色常量 ============
static const QString COLOR_SIDEBAR = "#1e2a22";     // 深绿侧边栏
static const QString COLOR_BG = "#f4f3f0";          // 主背景
static const QString COLOR_ACCENT = "#e8553a";      // 番茄红
static const QString COLOR_CARD = "#ffffff";        // 卡片白
static const QString COLOR_TEXT = "#2b2b2b";        // 主文字
static const QString COLOR_MUTED = "#8a8a8a";       // 次要文字
static const QString COLOR_GREEN = "#3f7d5c";       // 绿色标签

// ============ TomatoDial 圆形计时器 ============
TomatoDial::TomatoDial(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(240, 240);
}

void TomatoDial::setPhaseText(const QString &text)
{
    m_phaseText = text;
    update();
}

void TomatoDial::setTimeText(const QString &text)
{
    m_timeText = text;
    update();
}

void TomatoDial::setProgress(int percent)
{
    m_progress = qBound(0, percent, 100);
    update();
}

void TomatoDial::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    int side = qMin(width(), height());
    int ringWidth = qMax(10, side / 26);
    QRectF rect((width() - side) / 2.0, (height() - side) / 2.0, side, side);
    rect.adjust(ringWidth / 2.0, ringWidth / 2.0, -ringWidth / 2.0, -ringWidth / 2.0);

    // 背景环
    QPen bgPen(QColor(0, 0, 0, 22), ringWidth, Qt::SolidLine, Qt::RoundCap);
    p.setPen(bgPen);
    p.drawArc(rect, 0, 360 * 16);

    // 进度环（番茄红）
    if (m_progress > 0) {
        QPen fgPen(QColor(COLOR_ACCENT), ringWidth, Qt::SolidLine, Qt::RoundCap);
        p.setPen(fgPen);
        // 从 12 点方向开始顺时针
        int span = -m_progress * 360 * 16 / 100;
        p.drawArc(rect, 90 * 16, span);
    }

    // 中心文字
    QRectF inner = rect.adjusted(ringWidth, ringWidth, -ringWidth, -ringWidth);
    p.setPen(QColor(COLOR_TEXT));

    // 阶段文字
    QFont phaseFont = font();
    phaseFont.setPointSize(13);
    phaseFont.setBold(true);
    p.setFont(phaseFont);
    p.setPen(QColor(COLOR_ACCENT));
    p.drawText(QRectF(inner.left(), inner.top() + inner.height() * 0.22,
                      inner.width(), inner.height() * 0.14),
               Qt::AlignCenter, m_phaseText);

    // 倒计时
    QFont timeFont = font();
    timeFont.setPointSize(qMax(30, side / 8));
    timeFont.setBold(true);
    timeFont.setWeight(QFont::Black);
    p.setFont(timeFont);
    p.setPen(QColor(COLOR_TEXT));
    p.drawText(QRectF(inner.left(), inner.top() + inner.height() * 0.34,
                      inner.width(), inner.height() * 0.40),
               Qt::AlignCenter, m_timeText);
}

// ============ MainWindow ============
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("番茄专注 Focus Tomato"));
    resize(1120, 720);

    buildUi();
    applyStylesheet();

    // 先加载数据和设置，再连接信号，避免恢复设置时误触发槽函数
    QJsonObject settings;
    m_storage.load(&m_taskModel, &m_statistics, &settings);
    applySettings(settings);

    // 计时器信号
    connect(&m_timer, &TomatoTimer::tick, this, &MainWindow::onTick);
    connect(&m_timer, &TomatoTimer::phaseChanged, this, &MainWindow::onPhaseChanged);
    connect(&m_timer, &TomatoTimer::phaseFinished, this, &MainWindow::onPhaseFinished);
    connect(&m_timer, &TomatoTimer::pomodoroCompleted, this, &MainWindow::onPomodoroCompleted);
    connect(&m_timer, &TomatoTimer::runningChanged, this, &MainWindow::updateButtons);

    connect(m_taskView->selectionModel(), &QItemSelectionModel::currentChanged,
            this, &MainWindow::onTaskSelected);

    connect(m_volumeSlider, &QSlider::valueChanged, this, &MainWindow::onVolumeChanged);

    connect(m_focusSpin, &QSpinBox::valueChanged, this, &MainWindow::onSettingsChanged);
    connect(m_shortBreakSpin, &QSpinBox::valueChanged, this, &MainWindow::onSettingsChanged);
    connect(m_longBreakSpin, &QSpinBox::valueChanged, this, &MainWindow::onSettingsChanged);
    connect(m_intervalSpin, &QSpinBox::valueChanged, this, &MainWindow::onSettingsChanged);
    connect(m_alwaysOnTop, &QCheckBox::toggled, this, &MainWindow::onAlwaysOnTopToggled);

    // 初始状态
    onPhaseChanged(TomatoTimer::Phase::Idle);
    updateTimerLabel();
    updateButtons();
    updateSidebarSummary();
    refreshStatistics();
}

MainWindow::~MainWindow() = default;

void MainWindow::closeEvent(QCloseEvent *event)
{
    persist();
    event->accept();
}

// ============ 样式表 ============
void MainWindow::applyStylesheet()
{
    QString qss = QStringLiteral(R"(
QMainWindow { background: %1; }
QWidget { font-family: "Microsoft YaHei", "PingFang SC", sans-serif; color: %2; }

/* 侧边栏 */
#sidebar { background: %3; border: none; }
#sidebar QPushButton {
    color: #c8d2cb; background: transparent; border: none;
    border-radius: 10px; padding: 12px 16px; text-align: left; font-size: 15px;
}
#sidebar QPushButton:hover { background: #2a3a30; }
#sidebar QPushButton[active="true"] { background: #35483b; color: #ffffff; font-weight: bold; }
#brandTitle { color: #ffffff; font-size: 18px; font-weight: bold; }
#brandSub { color: #7f9186; font-size: 11px; }

/* 头部 */
#headerTitle { font-size: 26px; font-weight: bold; color: %2; }
#headerLabel { color: %5; font-size: 12px; font-weight: bold; letter-spacing: 1px; }
#headerDate { color: %4; font-size: 13px; }

/* 卡片 */
QFrame#card {
    background: %6; border-radius: 16px; border: 1px solid #ecebe7;
}
QLabel#cardTitle { font-size: 15px; font-weight: bold; color: %2; }
QLabel#cardSub { color: %4; font-size: 12px; }
QLabel#statValue { font-size: 24px; font-weight: bold; color: %2; }
QLabel#statLabel { color: %4; font-size: 12px; }

/* 主按钮 */
QPushButton#primaryBtn {
    background: %2; color: #ffffff; border: none; border-radius: 24px;
    padding: 14px 34px; font-size: 16px; font-weight: bold;
}
QPushButton#primaryBtn:hover { background: #3a3a3a; }

/* 圆形图标按钮 */
QPushButton#circleBtn {
    background: #ffffff; border: 1px solid #e2e0db; border-radius: 24px;
    min-width: 44px; max-width: 44px; min-height: 44px; max-height: 44px;
    font-size: 16px; color: %2;
}
QPushButton#circleBtn:hover { background: #f5f4f1; }

/* 模式切换 tab */
QPushButton#modeBtn {
    background: #e9e7e2; color: %4; border: none; border-radius: 18px;
    padding: 8px 20px; font-size: 14px;
}
QPushButton#modeBtn[active="true"] { background: #ffffff; color: %2; font-weight: bold; }

/* 声景 chip */
QPushButton#chipBtn {
    background: #f2f1ee; color: %2; border: none; border-radius: 14px;
    padding: 8px 14px; font-size: 13px;
}
QPushButton#chipBtn[active="true"] { background: #e2efe7; color: %5; font-weight: bold; }

/* 通用按钮 */
QPushButton#ghostBtn {
    background: #f2f1ee; color: %2; border: none; border-radius: 10px;
    padding: 9px 16px; font-size: 13px;
}
QPushButton#ghostBtn:hover { background: #e7e5e0; }
QPushButton#dangerBtn {
    background: #fbece9; color: #d6452f; border: none; border-radius: 10px;
    padding: 9px 16px; font-size: 13px;
}
QPushButton#dangerBtn:hover { background: #f7ddd8; }

/* 输入控件 */
QLineEdit, QComboBox, QSpinBox {
    background: #ffffff; border: 1px solid #e2e0db; border-radius: 10px;
    padding: 8px 12px; font-size: 14px; color: %2;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border-color: %5; }

/* 列表 */
QListView {
    background: #ffffff; border: 1px solid #e2e0db; border-radius: 14px;
    padding: 6px; font-size: 14px;
}
QListView::item { padding: 10px; border-radius: 8px; }
QListView::item:selected { background: #fbece9; color: %2; }
QListView::item:hover { background: #f5f4f1; }

/* 滑块 */
QSlider::groove:horizontal { height: 6px; background: #e2e0db; border-radius: 3px; }
QSlider::sub-page:horizontal { background: %5; border-radius: 3px; }
QSlider::handle:horizontal {
    width: 16px; height: 16px; margin: -5px 0; background: #ffffff;
    border: 2px solid %5; border-radius: 8px;
}

/* 复选框 */
QCheckBox { font-size: 14px; color: %2; spacing: 8px; }
QCheckBox::indicator { width: 18px; height: 18px; border-radius: 5px; border: 1px solid #c9c7c1; background: #ffffff; }
QCheckBox::indicator:checked { background: %5; border-color: %5; }

/* Tab */
QTabWidget::pane { border: 1px solid #e2e0db; border-radius: 12px; }
QTabBar::tab { padding: 10px 18px; font-size: 14px; color: %4; }
QTabBar::tab:selected { color: %2; font-weight: bold; }

QScrollBar:vertical { background: transparent; width: 8px; }
QScrollBar::handle:vertical { background: #d5d3cd; border-radius: 4px; min-height: 30px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
)")
        .arg(COLOR_BG, COLOR_TEXT, COLOR_SIDEBAR, COLOR_MUTED, COLOR_GREEN, COLOR_CARD);

    setStyleSheet(qss);
}

// ============ UI 构建 ============
void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // 左侧边栏
    root->addWidget(buildSidebar());

    // 右侧内容区
    auto *content = new QWidget(central);
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(28, 24, 28, 20);
    contentLayout->setSpacing(18);

    m_stack = new QStackedWidget(content);
    m_stack->addWidget(buildTimerPage());
    m_stack->addWidget(buildTaskPage());
    m_stack->addWidget(buildStatsPage());
    m_stack->addWidget(buildSettingsPage());
    contentLayout->addWidget(m_stack, 1);

    root->addWidget(content, 1);
}

QWidget *MainWindow::buildSidebar()
{
    auto *sidebar = new QWidget(this);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);

    auto *layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(18, 24, 18, 20);
    layout->setSpacing(6);

    // 品牌
    auto *brandTitle = new QLabel(QStringLiteral("🍅 番茄专注"), sidebar);
    brandTitle->setObjectName("brandTitle");
    auto *brandSub = new QLabel(QStringLiteral("FOCUS STUDIO"), sidebar);
    brandSub->setObjectName("brandSub");
    layout->addWidget(brandTitle);
    layout->addWidget(brandSub);
    layout->addSpacing(24);

    // 导航
    QStringList navs = {QStringLiteral("专注计时"), QStringLiteral("任务清单"),
                        QStringLiteral("统计报告"), QStringLiteral("设置")};
    for (int i = 0; i < navs.size(); ++i) {
        auto *btn = new QPushButton(navs[i], sidebar);
        btn->setProperty("active", i == 0);
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, i]() { switchPage(i); });
        m_navButtons.append(btn);
        layout->addWidget(btn);
    }

    layout->addStretch();

    // 底部今日专注卡片
    auto *summaryCard = new QFrame(sidebar);
    summaryCard->setObjectName("card");
    summaryCard->setStyleSheet("#card { background: #2a3a30; border: none; border-radius: 14px; }");
    auto *sumLayout = new QVBoxLayout(summaryCard);
    sumLayout->setContentsMargins(14, 14, 14, 14);
    sumLayout->setSpacing(4);

    auto *sumTitle = new QLabel(QStringLiteral("今日专注"), summaryCard);
    sumTitle->setStyleSheet("color: #8aa596; font-size: 12px;");
    m_sidebarSummary = new QLabel(QStringLiteral("0 分钟"), summaryCard);
    m_sidebarSummary->setStyleSheet("color: #ffffff; font-size: 22px; font-weight: bold;");
    m_sidebarDetail = new QLabel(QStringLiteral("0 个番茄 · 0 次中断"), summaryCard);
    m_sidebarDetail->setStyleSheet("color: #8aa596; font-size: 12px;");

    sumLayout->addWidget(sumTitle);
    sumLayout->addWidget(m_sidebarSummary);
    sumLayout->addWidget(m_sidebarDetail);
    layout->addWidget(summaryCard);

    auto *version = new QLabel(QStringLiteral("FOCUS TOMATO v1.0"), sidebar);
    version->setObjectName("brandSub");
    version->setAlignment(Qt::AlignCenter);
    layout->addSpacing(10);
    layout->addWidget(version);

    return sidebar;
}

QWidget *MainWindow::buildTimerPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    // 头部
    auto *header = new QHBoxLayout();
    auto *headerLeft = new QVBoxLayout();
    headerLeft->setSpacing(2);
    auto *headerLabel = new QLabel(QStringLiteral("FOCUS SESSION"), page);
    headerLabel->setObjectName("headerLabel");
    auto *headerTitle = new QLabel(QStringLiteral("专注计时"), page);
    headerTitle->setObjectName("headerTitle");
    auto *headerDate = new QLabel(page);
    headerDate->setObjectName("headerDate");
    headerDate->setText(QDate::currentDate().toString(QStringLiteral("yyyy 年 M 月 d 日 dddd")));
    headerLeft->addWidget(headerLabel);
    headerLeft->addWidget(headerTitle);
    headerLeft->addWidget(headerDate);
    header->addLayout(headerLeft);
    header->addStretch();

    auto *focusModeBtn = new QPushButton(QStringLiteral("🛡 专注模式"), page);
    focusModeBtn->setObjectName("ghostBtn");
    focusModeBtn->setCursor(Qt::PointingHandCursor);
    connect(focusModeBtn, &QPushButton::clicked, this, [this]() {
        m_alwaysOnTop->setChecked(!m_alwaysOnTop->isChecked());
    });
    header->addWidget(focusModeBtn);
    layout->addLayout(header);

    // 主体：左计时 + 右卡片
    auto *body = new QHBoxLayout();
    body->setSpacing(22);

    // ---- 左侧计时区 ----
    auto *timerZone = new QWidget(page);
    auto *timerLayout = new QVBoxLayout(timerZone);
    timerLayout->setContentsMargins(0, 0, 0, 0);
    timerLayout->setSpacing(14);
    timerLayout->setAlignment(Qt::AlignCenter);

    m_dial = new TomatoDial(timerZone);
    m_dial->setMinimumSize(280, 280);
    timerLayout->addWidget(m_dial, 0, Qt::AlignCenter);

    // 模式切换 tab
    auto *modeRow = new QHBoxLayout();
    modeRow->setSpacing(8);
    modeRow->setAlignment(Qt::AlignCenter);
    m_modeGroup = new QButtonGroup(this);
    m_modeGroup->setExclusive(true);
    QStringList modes = {QStringLiteral("专注"), QStringLiteral("短休息"), QStringLiteral("长休息")};
    TomatoTimer::Phase phases[] = {TomatoTimer::Phase::Focus,
                                   TomatoTimer::Phase::ShortBreak,
                                   TomatoTimer::Phase::LongBreak};
    for (int i = 0; i < 3; ++i) {
        auto *btn = new QPushButton(modes[i], timerZone);
        btn->setObjectName("modeBtn");
        btn->setCheckable(true);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setProperty("active", false);
        m_modeGroup->addButton(btn, i);
        m_modeButtons.append(btn);
        connect(btn, &QPushButton::clicked, this, [this, phases, i]() {
            onSelectMode(phases[i]);
        });
        modeRow->addWidget(btn);
    }
    timerLayout->addLayout(modeRow);

    // 控制按钮
    auto *ctrlRow = new QHBoxLayout();
    ctrlRow->setSpacing(14);
    ctrlRow->setAlignment(Qt::AlignCenter);
    m_resetBtn = new QPushButton(QStringLiteral("↺"), timerZone);
    m_resetBtn->setObjectName("circleBtn");
    m_resetBtn->setToolTip(QStringLiteral("重置 (R)"));
    m_startPauseBtn = new QPushButton(QStringLiteral("▶ 开始专注"), timerZone);
    m_startPauseBtn->setObjectName("primaryBtn");
    m_skipBtn = new QPushButton(QStringLiteral("⏭"), timerZone);
    m_skipBtn->setObjectName("circleBtn");
    m_skipBtn->setToolTip(QStringLiteral("跳过"));

    ctrlRow->addWidget(m_resetBtn);
    ctrlRow->addWidget(m_startPauseBtn);
    ctrlRow->addWidget(m_skipBtn);
    timerLayout->addLayout(ctrlRow);

    // 周期提示
    m_cycleLabel = new QLabel(timerZone);
    m_cycleLabel->setObjectName("cardSub");
    m_cycleLabel->setAlignment(Qt::AlignCenter);
    timerLayout->addWidget(m_cycleLabel);

    // 当前任务
    m_currentTaskLabel = new QLabel(timerZone);
    m_currentTaskLabel->setObjectName("cardSub");
    m_currentTaskLabel->setAlignment(Qt::AlignCenter);
    m_currentTaskLabel->setWordWrap(true);
    timerLayout->addWidget(m_currentTaskLabel);

    connect(m_startPauseBtn, &QPushButton::clicked, this, &MainWindow::onStartPause);
    connect(m_resetBtn, &QPushButton::clicked, this, &MainWindow::onReset);
    connect(m_skipBtn, &QPushButton::clicked, this, &MainWindow::onSkip);

    body->addWidget(timerZone, 5);

    // ---- 右侧卡片区 ----
    auto *cardColumn = new QWidget(page);
    auto *cardLayout = new QVBoxLayout(cardColumn);
    cardLayout->setContentsMargins(0, 0, 0, 0);
    cardLayout->setSpacing(14);

    // 今日节奏卡片
    auto *rhythmCard = new QFrame(cardColumn);
    rhythmCard->setObjectName("card");
    auto *rhythmLayout = new QVBoxLayout(rhythmCard);
    rhythmLayout->setContentsMargins(18, 16, 18, 16);
    rhythmLayout->setSpacing(10);

    auto *rhythmHead = new QHBoxLayout();
    auto *rhythmTitle = new QLabel(QStringLiteral("今日节奏"), rhythmCard);
    rhythmTitle->setObjectName("cardTitle");
    auto *streak = new QLabel(QStringLiteral("🔥 连续 1 天"), rhythmCard);
    streak->setObjectName("cardSub");
    rhythmHead->addWidget(rhythmTitle);
    rhythmHead->addStretch();
    rhythmHead->addWidget(streak);
    rhythmLayout->addLayout(rhythmHead);

    auto *rhythmStats = new QHBoxLayout();
    rhythmStats->setSpacing(18);
    // 专注时长
    auto *minCol = new QVBoxLayout();
    minCol->setSpacing(2);
    auto *minDot = new QLabel(QStringLiteral("⏱ 专注"), rhythmCard);
    minDot->setObjectName("cardSub");
    m_todayRhythmMin = new QLabel(QStringLiteral("0 分钟"), rhythmCard);
    m_todayRhythmMin->setObjectName("statValue");
    minCol->addWidget(minDot);
    minCol->addWidget(m_todayRhythmMin);
    // 番茄数
    auto *pomoCol = new QVBoxLayout();
    pomoCol->setSpacing(2);
    auto *pomoDot = new QLabel(QStringLiteral("🍅 番茄"), rhythmCard);
    pomoDot->setObjectName("cardSub");
    m_todayRhythmPomo = new QLabel(QStringLiteral("0 个"), rhythmCard);
    m_todayRhythmPomo->setObjectName("statValue");
    pomoCol->addWidget(pomoDot);
    pomoCol->addWidget(m_todayRhythmPomo);
    // 打断
    auto *intCol = new QVBoxLayout();
    intCol->setSpacing(2);
    auto *intDot = new QLabel(QStringLiteral("⛔ 打断"), rhythmCard);
    intDot->setObjectName("cardSub");
    m_todayRhythmInt = new QLabel(QStringLiteral("0 次"), rhythmCard);
    m_todayRhythmInt->setObjectName("statValue");
    intCol->addWidget(intDot);
    intCol->addWidget(m_todayRhythmInt);

    rhythmStats->addLayout(minCol);
    rhythmStats->addLayout(pomoCol);
    rhythmStats->addLayout(intCol);
    rhythmStats->addStretch();
    rhythmLayout->addLayout(rhythmStats);

    cardLayout->addWidget(rhythmCard);

    // 专注声景卡片
    auto *soundCard = new QFrame(cardColumn);
    soundCard->setObjectName("card");
    auto *soundLayout = new QVBoxLayout(soundCard);
    soundLayout->setContentsMargins(18, 16, 18, 16);
    soundLayout->setSpacing(10);

    auto *soundHead = new QHBoxLayout();
    auto *soundTitle = new QLabel(QStringLiteral("专注声景"), soundCard);
    soundTitle->setObjectName("cardTitle");
    m_soundSceneLabel = new QLabel(QStringLiteral("安静"), soundCard);
    m_soundSceneLabel->setObjectName("cardSub");
    soundHead->addWidget(soundTitle);
    soundHead->addStretch();
    soundHead->addWidget(m_soundSceneLabel);
    soundLayout->addLayout(soundHead);

    // 声景 chips
    auto *chipRow = new QHBoxLayout();
    chipRow->setSpacing(8);
    QStringList chips = {QStringLiteral("🔕 安静"), QStringLiteral("🌧 雨声"),
                         QStringLiteral("☕ 咖啡馆"), QStringLiteral("🌊 白噪音")};
    for (int i = 0; i < chips.size(); ++i) {
        auto *chip = new QPushButton(chips[i], soundCard);
        chip->setObjectName("chipBtn");
        chip->setCheckable(true);
        chip->setChecked(i == 0);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setProperty("active", i == 0);
        connect(chip, &QPushButton::clicked, this, [this, i]() {
            setAmbientByIndex(i);
        });
        m_chipButtons.append(chip);
        chipRow->addWidget(chip);
    }
    chipRow->addStretch();
    soundLayout->addLayout(chipRow);

    // 音量
    auto *volRow = new QHBoxLayout();
    volRow->setSpacing(10);
    auto *volIcon = new QLabel(QStringLiteral("🔊"), soundCard);
    m_volumeSlider = new QSlider(Qt::Horizontal, soundCard);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(60);
    auto *volVal = new QLabel(QStringLiteral("60%"), soundCard);
    volVal->setObjectName("cardSub");
    connect(m_volumeSlider, &QSlider::valueChanged, this, [volVal](int v) {
        volVal->setText(QStringLiteral("%1%").arg(v));
    });
    volRow->addWidget(volIcon);
    volRow->addWidget(m_volumeSlider, 1);
    volRow->addWidget(volVal);
    soundLayout->addLayout(volRow);

    cardLayout->addWidget(soundCard);

    // 提示卡片
    auto *tipCard = new QFrame(cardColumn);
    tipCard->setObjectName("tipCard");
    tipCard->setStyleSheet("#tipCard { background: #e8f2ec; border-radius: 16px; border: none; }");
    auto *tipLayout = new QVBoxLayout(tipCard);
    tipLayout->setContentsMargins(18, 16, 18, 16);
    tipLayout->setSpacing(4);
    auto *tipTitle = new QLabel(QStringLiteral("💡 一次只做一件事"), tipCard);
    tipTitle->setStyleSheet("font-size: 15px; font-weight: bold; color: #3f7d5c;");
    auto *tipSub = new QLabel(QStringLiteral("把注意力留给眼前这一轮。"), tipCard);
    tipSub->setStyleSheet("color: #7a9b8a; font-size: 13px;");
    tipLayout->addWidget(tipTitle);
    tipLayout->addWidget(tipSub);
    cardLayout->addWidget(tipCard);

    cardLayout->addStretch();
    body->addWidget(cardColumn, 3);

    layout->addLayout(body, 1);

    // 底部快捷键提示
    auto *hotkey = new QLabel(QStringLiteral("空格键 开始/暂停 · R 重置 · F 专注模式"), page);
    hotkey->setObjectName("cardSub");
    hotkey->setAlignment(Qt::AlignCenter);
    layout->addWidget(hotkey);

    return page;
}

QWidget *MainWindow::buildTaskPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("任务清单"), page);
    title->setObjectName("headerTitle");
    layout->addWidget(title);

    // 添加任务行
    auto *addRow = new QHBoxLayout();
    m_taskTitleEdit = new QLineEdit(page);
    m_taskTitleEdit->setPlaceholderText(QStringLiteral("输入任务名称…"));
    m_tagCombo = new QComboBox(page);
    m_tagCombo->addItems({QStringLiteral("工作"), QStringLiteral("学习"),
                          QStringLiteral("阅读"), QStringLiteral("其他")});
    m_tagCombo->setEditable(true);
    m_estimateSpin = new QSpinBox(page);
    m_estimateSpin->setRange(1, 99);
    m_estimateSpin->setValue(1);
    m_estimateSpin->setPrefix(QStringLiteral("🍅 "));
    m_addTaskBtn = new QPushButton(QStringLiteral("添加任务"), page);
    m_addTaskBtn->setObjectName("ghostBtn");
    addRow->addWidget(m_taskTitleEdit, 3);
    addRow->addWidget(m_tagCombo, 2);
    addRow->addWidget(m_estimateSpin, 2);
    addRow->addWidget(m_addTaskBtn, 1);
    layout->addLayout(addRow);

    m_taskView = new QListView(page);
    m_taskView->setModel(&m_taskModel);
    m_taskView->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(m_taskView, 1);

    auto *opRow = new QHBoxLayout();
    m_toggleDoneBtn = new QPushButton(QStringLiteral("完成 / 取消完成"), page);
    m_toggleDoneBtn->setObjectName("ghostBtn");
    m_bindCurrentBtn = new QPushButton(QStringLiteral("绑定到当前番茄"), page);
    m_bindCurrentBtn->setObjectName("ghostBtn");
    m_removeTaskBtn = new QPushButton(QStringLiteral("删除"), page);
    m_removeTaskBtn->setObjectName("dangerBtn");
    opRow->addWidget(m_toggleDoneBtn);
    opRow->addWidget(m_bindCurrentBtn);
    opRow->addStretch();
    opRow->addWidget(m_removeTaskBtn);
    layout->addLayout(opRow);

    m_taskHintLabel = new QLabel(QStringLiteral("提示：选中任务后可绑定到当前专注，完成的番茄会自动累计。"), page);
    m_taskHintLabel->setObjectName("cardSub");
    m_taskHintLabel->setWordWrap(true);
    layout->addWidget(m_taskHintLabel);

    connect(m_addTaskBtn, &QPushButton::clicked, this, &MainWindow::onAddTask);
    connect(m_removeTaskBtn, &QPushButton::clicked, this, &MainWindow::onRemoveSelectedTask);
    connect(m_toggleDoneBtn, &QPushButton::clicked, this, &MainWindow::onToggleSelectedTask);
    connect(m_bindCurrentBtn, &QPushButton::clicked, this, [this]() {
        QModelIndex idx = m_taskView->currentIndex();
        if (!idx.isValid()) {
            QMessageBox::information(this, QStringLiteral("提示"),
                                     QStringLiteral("请先在列表中选中一个任务。"));
            return;
        }
        m_boundTaskId = m_taskModel.data(idx, TaskModel::IdRole).toInt();
        QString title = m_taskModel.data(idx, TaskModel::TitleRole).toString();
        m_currentTaskLabel->setText(QStringLiteral("当前任务：") + title);
    });

    return page;
}

QWidget *MainWindow::buildStatsPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);

    auto *title = new QLabel(QStringLiteral("统计报告"), page);
    title->setObjectName("headerTitle");
    layout->addWidget(title);

    m_statsTabs = new QTabWidget(page);
    m_todayText = new QTextBrowser(m_statsTabs);
    m_weekText = new QTextBrowser(m_statsTabs);
    m_monthText = new QTextBrowser(m_statsTabs);
    m_tagText = new QTextBrowser(m_statsTabs);

    m_statsTabs->addTab(m_todayText, QStringLiteral("今日"));
    m_statsTabs->addTab(m_weekText, QStringLiteral("本周"));
    m_statsTabs->addTab(m_monthText, QStringLiteral("本月"));
    m_statsTabs->addTab(m_tagText, QStringLiteral("按标签"));

    layout->addWidget(m_statsTabs, 1);
    return page;
}

QWidget *MainWindow::buildSettingsPage()
{
    auto *page = new QWidget(this);
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(12);

    auto *title = new QLabel(QStringLiteral("设置"), page);
    title->setObjectName("headerTitle");
    layout->addWidget(title);

    auto *card = new QFrame(page);
    card->setObjectName("card");
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(20, 18, 20, 18);
    cardLayout->setSpacing(10);

    auto *grid = new QGridLayout();
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(12);

    m_focusSpin = new QSpinBox(card);
    m_focusSpin->setRange(1, 120);
    m_focusSpin->setValue(25);
    m_focusSpin->setSuffix(QStringLiteral(" 分钟"));

    m_shortBreakSpin = new QSpinBox(card);
    m_shortBreakSpin->setRange(1, 60);
    m_shortBreakSpin->setValue(5);
    m_shortBreakSpin->setSuffix(QStringLiteral(" 分钟"));

    m_longBreakSpin = new QSpinBox(card);
    m_longBreakSpin->setRange(5, 60);
    m_longBreakSpin->setValue(15);
    m_longBreakSpin->setSuffix(QStringLiteral(" 分钟"));

    m_intervalSpin = new QSpinBox(card);
    m_intervalSpin->setRange(1, 12);
    m_intervalSpin->setValue(4);
    m_intervalSpin->setSuffix(QStringLiteral(" 个番茄"));

    grid->addWidget(new QLabel(QStringLiteral("专注时长"), card), 0, 0);
    grid->addWidget(m_focusSpin, 0, 1);
    grid->addWidget(new QLabel(QStringLiteral("短休息"), card), 1, 0);
    grid->addWidget(m_shortBreakSpin, 1, 1);
    grid->addWidget(new QLabel(QStringLiteral("长休息"), card), 2, 0);
    grid->addWidget(m_longBreakSpin, 2, 1);
    grid->addWidget(new QLabel(QStringLiteral("长休息间隔"), card), 3, 0);
    grid->addWidget(m_intervalSpin, 3, 1);
    cardLayout->addLayout(grid);

    auto *line = new QFrame(card);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("color: #ecebe7;");
    cardLayout->addWidget(line);

    m_autoStartBreak = new QCheckBox(QStringLiteral("专注结束后自动开始休息"), card);
    m_autoStartBreak->setChecked(true);
    m_autoStartFocus = new QCheckBox(QStringLiteral("休息结束后自动开始专注"), card);
    m_autoStartFocus->setChecked(false);
    m_soundOn = new QCheckBox(QStringLiteral("时间到播放提醒声音"), card);
    m_soundOn->setChecked(true);
    m_alwaysOnTop = new QCheckBox(QStringLiteral("专注模式（窗口置顶）"), card);
    m_alwaysOnTop->setChecked(false);

    cardLayout->addWidget(m_autoStartBreak);
    cardLayout->addWidget(m_autoStartFocus);
    cardLayout->addWidget(m_soundOn);
    cardLayout->addWidget(m_alwaysOnTop);

    layout->addWidget(card);
    layout->addStretch();
    return page;
}

// ============ 导航 ============
void MainWindow::switchPage(int index)
{
    m_stack->setCurrentIndex(index);
    for (int i = 0; i < m_navButtons.size(); ++i) {
        m_navButtons[i]->setProperty("active", i == index);
        m_navButtons[i]->style()->unpolish(m_navButtons[i]);
        m_navButtons[i]->style()->polish(m_navButtons[i]);
    }
}

// ============ 计时控制 ============
void MainWindow::onStartPause()
{
    m_timer.toggle();
}

void MainWindow::onReset()
{
    m_timer.reset();
}

void MainWindow::onSkip()
{
    // 跳过已经开始计时的专注：视为一次中断，记入统计
    if (m_timer.phase() == TomatoTimer::Phase::Focus
        && m_timer.remainingSeconds() < m_timer.totalSeconds()) {
        QString tag;
        if (m_boundTaskId > 0) {
            const TaskItem *t = m_taskModel.taskById(m_boundTaskId);
            if (t) {
                tag = t->tag;
            }
        }
        m_statistics.recordInterruption(tag, m_boundTaskId);
        refreshStatistics();
        updateSidebarSummary();
        persist();
    }
    m_timer.skip();
}

void MainWindow::onSelectMode(TomatoTimer::Phase phase)
{
    // 手动切换阶段：停止计时并重置到目标阶段
    m_timer.switchTo(phase);
}

void MainWindow::onTick(int remaining)
{
    Q_UNUSED(remaining);
    updateTimerLabel();
}

void MainWindow::onPhaseChanged(TomatoTimer::Phase phase)
{
    QString name;
    switch (phase) {
    case TomatoTimer::Phase::Focus:      name = QStringLiteral("专注"); break;
    case TomatoTimer::Phase::ShortBreak: name = QStringLiteral("短休息"); break;
    case TomatoTimer::Phase::LongBreak:  name = QStringLiteral("长休息"); break;
    case TomatoTimer::Phase::Idle:
    default:                             name = QStringLiteral("空闲"); break;
    }
    m_dial->setPhaseText(name);

    // 更新模式 tab 高亮
    int idx = -1;
    if (phase == TomatoTimer::Phase::Focus) idx = 0;
    else if (phase == TomatoTimer::Phase::ShortBreak) idx = 1;
    else if (phase == TomatoTimer::Phase::LongBreak) idx = 2;
    for (int i = 0; i < m_modeButtons.size(); ++i) {
        QSignalBlocker blocker(m_modeButtons[i]);
        m_modeButtons[i]->setChecked(i == idx);
        m_modeButtons[i]->setProperty("active", i == idx);
        m_modeButtons[i]->style()->unpolish(m_modeButtons[i]);
        m_modeButtons[i]->style()->polish(m_modeButtons[i]);
    }

    updateTimerLabel();
    updateButtons();
}

void MainWindow::onPhaseFinished(TomatoTimer::Phase phase)
{
    QString title;
    QString body;
    if (phase == TomatoTimer::Phase::Focus) {
        title = QStringLiteral("专注结束！");
        body = QStringLiteral("干得漂亮，休息一下吧～");
        int focusMin = m_timer.focusMinutes();
        QString tag;
        int taskId = m_boundTaskId;
        if (taskId > 0) {
            const TaskItem *t = m_taskModel.taskById(taskId);
            if (t) {
                tag = t->tag;
                m_taskModel.incrementActual(taskId);
            }
        }
        m_statistics.recordCompleted(focusMin, tag, taskId);
    } else if (phase == TomatoTimer::Phase::ShortBreak) {
        title = QStringLiteral("短休息结束");
        body = QStringLiteral("准备好开始下一个专注了吗？");
    } else {
        title = QStringLiteral("长休息结束");
        body = QStringLiteral("新的一轮开始了，加油！");
    }

    if (m_soundOn->isChecked()) {
        playAlarm();
    }
    showNotification(title, body);
    refreshStatistics();
    updateSidebarSummary();

    if (phase == TomatoTimer::Phase::Focus && m_autoStartBreak->isChecked()) {
        m_timer.start();
    } else if (phase != TomatoTimer::Phase::Focus && m_autoStartFocus->isChecked()) {
        m_timer.start();
    }

    persist();
}

void MainWindow::onPomodoroCompleted(int total)
{
    Q_UNUSED(total);
    refreshStatistics();
    updateSidebarSummary();
}

// ============ 任务 ============
void MainWindow::onAddTask()
{
    QString title = m_taskTitleEdit->text().trimmed();
    if (title.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("请输入任务名称。"));
        return;
    }
    QString tag = m_tagCombo->currentText().trimmed();
    int est = m_estimateSpin->value();
    m_taskModel.addTask(title, tag, est);
    m_taskTitleEdit->clear();
    persist();
}

void MainWindow::onRemoveSelectedTask()
{
    QModelIndex idx = m_taskView->currentIndex();
    if (!idx.isValid()) {
        return;
    }
    int id = m_taskModel.data(idx, TaskModel::IdRole).toInt();
    m_taskModel.removeTask(id);
    if (m_boundTaskId == id) {
        m_boundTaskId = -1;
        m_currentTaskLabel->setText(QStringLiteral("当前任务：未绑定"));
    }
    persist();
}

void MainWindow::onToggleSelectedTask()
{
    QModelIndex idx = m_taskView->currentIndex();
    if (!idx.isValid()) {
        return;
    }
    int id = m_taskModel.data(idx, TaskModel::IdRole).toInt();
    m_taskModel.toggleDone(id);
    persist();
}

void MainWindow::onTaskSelected(const QModelIndex &current)
{
    Q_UNUSED(current);
}

// ============ 统计 ============
void MainWindow::refreshStatistics()
{
    auto formatSummary = [](const Statistics::Summary &s) {
        QString text;
        text += QStringLiteral("完成番茄数：%1 个\n").arg(s.totalPomodoros);
        text += QStringLiteral("专注总时长：%1 分钟（约 %2 小时）\n")
                    .arg(s.totalFocusMinutes)
                    .arg(QString::number(s.totalFocusMinutes / 60.0, 'f', 1));
        text += QStringLiteral("中断次数：%1 次\n").arg(s.interruptions);
        return text;
    };

    m_todayText->setHtml(QStringLiteral("<h3>今日统计</h3><pre>") + formatSummary(m_statistics.today()) + QStringLiteral("</pre>"));
    m_weekText->setHtml(QStringLiteral("<h3>本周统计</h3><pre>") + formatSummary(m_statistics.thisWeek()) + QStringLiteral("</pre>"));
    m_monthText->setHtml(QStringLiteral("<h3>本月统计</h3><pre>") + formatSummary(m_statistics.thisMonth()) + QStringLiteral("</pre>"));

    QString tagText = QStringLiteral("<h3>本月按标签统计</h3>");
    QDate today = QDate::currentDate();
    QDate first(today.year(), today.month(), 1);
    QDate last(today.year(), today.month(), today.daysInMonth());
    auto byTag = m_statistics.summaryByTag(first, last);
    if (byTag.isEmpty()) {
        tagText += QStringLiteral("<p>暂无数据</p>");
    } else {
        tagText += QStringLiteral("<table border='1' cellspacing='0' cellpadding='6' style='border-collapse:collapse'>");
        tagText += QStringLiteral("<tr style='background:#f2f1ee'><th>标签</th><th>番茄数</th><th>专注时长(分)</th><th>中断</th></tr>");
        for (auto it = byTag.constBegin(); it != byTag.constEnd(); ++it) {
            tagText += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td></tr>")
                           .arg(it.key())
                           .arg(it.value().totalPomodoros)
                           .arg(it.value().totalFocusMinutes)
                           .arg(it.value().interruptions);
        }
        tagText += QStringLiteral("</table>");
    }
    m_tagText->setHtml(tagText);

    // 同步右侧"今日节奏"卡片
    auto todaySum = m_statistics.today();
    m_todayRhythmMin->setText(QStringLiteral("%1 分钟").arg(todaySum.totalFocusMinutes));
    m_todayRhythmPomo->setText(QStringLiteral("%1 个").arg(todaySum.totalPomodoros));
    m_todayRhythmInt->setText(QStringLiteral("%1 次").arg(todaySum.interruptions));
}

// ============ 白噪音 ============
void MainWindow::setAmbientByIndex(int index)
{
    static const QStringList names = {QStringLiteral("安静"), QStringLiteral("雨声"),
                                      QStringLiteral("咖啡馆"), QStringLiteral("白噪音")};
    QString name = names.value(index, QStringLiteral("安静"));

    if (name == QStringLiteral("安静")) {
        m_ambient.stop();
    } else {
        m_ambient.play(name);
        if (!m_ambient.isPlaying()) {
            QMessageBox::information(this, QStringLiteral("提示"),
                                     QStringLiteral("未找到对应音频文件。\n请在程序目录下的 sounds 文件夹放入同名 .mp3/.wav 文件（如 雨声.mp3）。"));
            name = QStringLiteral("安静");
            index = 0;
        }
    }

    // 同步 chip 选中与高亮状态
    for (int j = 0; j < m_chipButtons.size(); ++j) {
        QSignalBlocker blocker(m_chipButtons[j]);
        m_chipButtons[j]->setChecked(j == index);
        m_chipButtons[j]->setProperty("active", j == index);
        m_chipButtons[j]->style()->unpolish(m_chipButtons[j]);
        m_chipButtons[j]->style()->polish(m_chipButtons[j]);
    }

    m_ambientName = name;
    m_soundSceneLabel->setText(name);
}

void MainWindow::onVolumeChanged(int value)
{
    m_ambient.setVolume(value);
}

// ============ 设置 ============
void MainWindow::onSettingsChanged()
{
    m_timer.setFocusMinutes(m_focusSpin->value());
    m_timer.setShortBreakMinutes(m_shortBreakSpin->value());
    m_timer.setLongBreakMinutes(m_longBreakSpin->value());
    m_timer.setLongBreakInterval(m_intervalSpin->value());

    if (m_timer.phase() == TomatoTimer::Phase::Idle) {
        updateTimerLabel();
    }
    persist();
}

void MainWindow::onAlwaysOnTopToggled(bool checked)
{
    setWindowFlag(Qt::WindowStaysOnTopHint, checked);
    show(); // setWindowFlag 会隐藏窗口，需要重新显示
    persist();
}

// ============ 快捷键 ============
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Space) {
        onStartPause();
        event->accept();
        return;
    } else if (event->key() == Qt::Key_R) {
        onReset();
        event->accept();
        return;
    } else if (event->key() == Qt::Key_F) {
        m_alwaysOnTop->setChecked(!m_alwaysOnTop->isChecked());
        event->accept();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

// ============ 辅助 ============
void MainWindow::updateTimerLabel()
{
    int secs = m_timer.remainingSeconds();
    int mm = secs / 60;
    int ss = secs % 60;
    m_dial->setTimeText(QStringLiteral("%1:%2")
                            .arg(mm, 2, 10, QLatin1Char('0'))
                            .arg(ss, 2, 10, QLatin1Char('0')));

    int total = m_timer.totalSeconds();
    if (total > 0) {
        int pct = (total - secs) * 100 / total;
        m_dial->setProgress(qBound(0, pct, 100));
    } else {
        m_dial->setProgress(0);
    }

    int done = m_timer.completedInCycle();
    int interval = m_timer.longBreakInterval();
    m_cycleLabel->setText(QStringLiteral("本轮已完成 %1 / %2 个番茄 · 完成后长休息").arg(done).arg(interval));
}

void MainWindow::updateButtons()
{
    bool running = m_timer.isRunning();
    bool idle = (m_timer.phase() == TomatoTimer::Phase::Idle);

    if (running) {
        m_startPauseBtn->setText(QStringLiteral("⏸ 暂停"));
    } else if (idle) {
        m_startPauseBtn->setText(QStringLiteral("▶ 开始专注"));
    } else {
        m_startPauseBtn->setText(QStringLiteral("▶ 继续"));
    }
    m_resetBtn->setEnabled(!idle);
    m_skipBtn->setEnabled(!idle);
}

void MainWindow::updateSidebarSummary()
{
    auto todaySum = m_statistics.today();
    m_sidebarSummary->setText(QStringLiteral("%1 分钟").arg(todaySum.totalFocusMinutes));
    m_sidebarDetail->setText(QStringLiteral("%1 个番茄 · %2 次中断")
                                 .arg(todaySum.totalPomodoros)
                                 .arg(todaySum.interruptions));
}

void MainWindow::playAlarm()
{
    QApplication::beep();
}

void MainWindow::showNotification(const QString &title, const QString &body)
{
    // 非模态弹窗：不阻塞事件循环，避免卡住“自动开始下一阶段”
    auto *box = new QMessageBox(QMessageBox::Information, title, body, QMessageBox::Ok, this);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setModal(false);
    box->show();
}

void MainWindow::persist()
{
    m_storage.save(&m_taskModel, &m_statistics, collectSettings());
}

QJsonObject MainWindow::collectSettings() const
{
    QJsonObject s;
    s["focusMinutes"] = m_focusSpin->value();
    s["shortBreakMinutes"] = m_shortBreakSpin->value();
    s["longBreakMinutes"] = m_longBreakSpin->value();
    s["longBreakInterval"] = m_intervalSpin->value();
    s["autoStartBreak"] = m_autoStartBreak->isChecked();
    s["autoStartFocus"] = m_autoStartFocus->isChecked();
    s["soundOn"] = m_soundOn->isChecked();
    s["alwaysOnTop"] = m_alwaysOnTop->isChecked();
    s["volume"] = m_volumeSlider->value();
    return s;
}

void MainWindow::applySettings(const QJsonObject &s)
{
    if (!s.isEmpty()) {
        m_focusSpin->setValue(s["focusMinutes"].toInt(25));
        m_shortBreakSpin->setValue(s["shortBreakMinutes"].toInt(5));
        m_longBreakSpin->setValue(s["longBreakMinutes"].toInt(15));
        m_intervalSpin->setValue(s["longBreakInterval"].toInt(4));
        m_autoStartBreak->setChecked(s["autoStartBreak"].toBool(true));
        m_autoStartFocus->setChecked(s["autoStartFocus"].toBool(false));
        m_soundOn->setChecked(s["soundOn"].toBool(true));
        m_alwaysOnTop->setChecked(s["alwaysOnTop"].toBool(false));
        m_volumeSlider->setValue(s["volume"].toInt(60));
    }

    // 同步到计时器与播放器（此时信号尚未连接，不会触发槽函数）
    m_timer.setFocusMinutes(m_focusSpin->value());
    m_timer.setShortBreakMinutes(m_shortBreakSpin->value());
    m_timer.setLongBreakMinutes(m_longBreakSpin->value());
    m_timer.setLongBreakInterval(m_intervalSpin->value());
    m_ambient.setVolume(m_volumeSlider->value());
    if (m_alwaysOnTop->isChecked()) {
        setWindowFlag(Qt::WindowStaysOnTopHint, true);
    }
}
