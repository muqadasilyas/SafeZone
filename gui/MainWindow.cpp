#include "MainWindow.h"

#include <QStyle>
#include <QVector>
#include <QColor>
#include <QPaintEvent>
#include <QStringList>
#include <QWidget>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QFileDialog>
#include <QMessageBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QPainter>
#include <QPainterPath>
#include <QDateTime>
#include <QSizePolicy>
#include <QScrollArea>
#include <QFont>
#include <QScrollBar>
#include <QProcess>
#include <QFileInfo>
#include <QDir>
#include <QCoreApplication>
#include <QByteArray>
#include <QPen>
#include <QPointF>
#include <QList>
#include <QCloseEvent>
#include <QFile>
#include <QHeaderView>
#include <QSettings>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTextStream>
#include <QTimer>

#include "CgroupManager.h"

// Draws the real samples (0.0 - 1.0 of the limit), one per second
class ResourceChart : public QWidget
{
public:
    explicit ResourceChart(const QColor &chartColor, QWidget *parent = nullptr)
        : QWidget(parent), m_color(chartColor)
    {
        setMinimumHeight(145);
        setMaximumHeight(145);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void addSample(qreal value)
    {
        m_values.append(qBound(0.0, value, 1.0));
        if (m_values.size() > 61)
            m_values.removeFirst();
        update();
    }

    void clear()
    {
        m_values.clear();
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const int left = 8;
        const int right = qMax(left + 1, width() - 8);
        const int top = 12;
        const int bottom = height() - 22;

        p.setPen(QPen(QColor("#26372E"), 1, Qt::DashLine));
        for (int i = 0; i < 4; ++i) {
            int y = top + (bottom - top) * i / 3;
            p.drawLine(left, y, right, y);
        }

        p.setFont(QFont("Segoe UI", 8));
        p.setPen(QColor("#748B7D"));
        p.drawText(left, height() - 3, "60s ago");
        p.drawText(width() / 2 - 20, height() - 3, "30s");
        p.drawText(right - 28, height() - 3, "Now");

        if (m_values.isEmpty()) {
            p.drawText(rect(), Qt::AlignCenter, "No data - run a program");
            return;
        }

        const qreal step = (right - left) / 60.0;
        const int count = m_values.size();
        QPainterPath line;
        QPointF first, last;

        for (int i = 0; i < count; ++i) {
            QPointF point(right - step * (count - 1 - i),
                          bottom - m_values[i] * (bottom - top));
            if (i == 0) {
                line.moveTo(point);
                first = point;
            } else {
                line.lineTo(point);
            }
            last = point;
        }

        QPainterPath area = line;
        area.lineTo(last.x(), bottom);
        area.lineTo(first.x(), bottom);
        area.closeSubpath();

        QColor fill = m_color;
        fill.setAlpha(32);
        p.fillPath(area, fill);

        p.setPen(QPen(m_color, 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(line);

        p.setBrush(m_color);
        p.setPen(QPen(QColor("#14221A"), 3));
        p.drawEllipse(last, 4, 4);
    }

private:
    QColor m_color;
    QVector<qreal> m_values;
};

static QLabel *makeLabel(
    const QString &text,
    const QString &objectName
)
{
    QLabel *label = new QLabel(text);
    label->setObjectName(objectName);
    return label;
}

static QFrame *makeMetricCard(
    const QString &title,
    const QString &value,
    const QString &description,
    const QString &accent,
    const QString &symbol,
    QLabel **valueOut = nullptr
)
{
    QFrame *card = new QFrame;
    card->setObjectName("metricCard");
    card->setMinimumHeight(132);
    card->setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Fixed
    );

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(19, 16, 19, 16);
    layout->setSpacing(7);

    QHBoxLayout *top = new QHBoxLayout;

    QLabel *heading = makeLabel(title, "metricTitle");
    QLabel *icon = makeLabel(symbol, "metricIcon");
    icon->setStyleSheet("color: " + accent + ";");

    top->addWidget(heading);
    top->addStretch();
    top->addWidget(icon);

    QLabel *number = makeLabel(value, "metricValue");
    QLabel *detail = makeLabel(description, "metricDetail");

    layout->addLayout(top);
    layout->addWidget(number);
    layout->addWidget(detail);

    if (valueOut)
        *valueOut = number;

    return card;
}

static QFrame *makePanel(const QString &title, QVBoxLayout **layoutOut)
{
    QFrame *panel = new QFrame;
    panel->setObjectName("panel");

    QVBoxLayout *layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18, 17, 18, 17);
    layout->setSpacing(12);
    layout->addWidget(makeLabel(title, "sectionTitle"));

    *layoutOut = layout;
    return panel;
}

static QLabel *addRow(QVBoxLayout *layout, const QString &name, const QString &value)
{
    QHBoxLayout *row = new QHBoxLayout;
    QLabel *valueLabel = makeLabel(value, "limitValue");
    row->addWidget(makeLabel(name, "limitName"));
    row->addStretch();
    row->addWidget(valueLabel);
    layout->addLayout(row);
    return valueLabel;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("SafeZone Sentinel");
    resize(1440, 900);
    setMinimumSize(1000, 650);

    QWidget *central = new QWidget;
    central->setObjectName("central");
    setCentralWidget(central);

    QHBoxLayout *root = new QHBoxLayout(central);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ======================================
    // SIDEBAR
    // ======================================

    QFrame *sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(235);

    QVBoxLayout *side = new QVBoxLayout(sidebar);
    side->setContentsMargins(18, 25, 18, 20);
    side->setSpacing(8);

    QHBoxLayout *brandLayout = new QHBoxLayout;

    QLabel *brandMark = makeLabel("S", "brandMark");
    brandMark->setFixedSize(39, 39);
    brandMark->setAlignment(Qt::AlignCenter);

    QVBoxLayout *brandText = new QVBoxLayout;
    brandText->setSpacing(1);
    brandText->addWidget(makeLabel("SAFEZONE", "brandName"));
    brandText->addWidget(makeLabel("SECURITY PLATFORM", "brandSub"));

    brandLayout->addWidget(brandMark);
    brandLayout->addSpacing(8);
    brandLayout->addLayout(brandText);
    brandLayout->addStretch();

    side->addLayout(brandLayout);
    side->addSpacing(34);
    side->addWidget(makeLabel("WORKSPACE", "navHeading"));
    side->addSpacing(7);

    const QStringList navNames = {
        "◈   Overview",
        "⌘   Run Program",
        "▥   Monitoring",
        "▤   Execution Logs",
        "⚙   Settings"
    };

    for (int i = 0; i < navNames.size(); ++i) {
        if (i == 4) {
            side->addSpacing(25);
            side->addWidget(makeLabel("PREFERENCES", "navHeading"));
        }

        QPushButton *button = new QPushButton(navNames[i]);
        button->setObjectName("navButton");
        button->setCursor(Qt::PointingHandCursor);
        button->setCheckable(true);
        button->setProperty("page", i);
        side->addWidget(button);

        connect(button, &QPushButton::clicked, this, [this, i]() {
            showPage(i);
        });
    }

    side->addStretch();

    QFrame *engineCard = new QFrame;
    engineCard->setObjectName("engineCard");

    QVBoxLayout *engineLayout = new QVBoxLayout(engineCard);
    engineLayout->setContentsMargins(13, 13, 13, 13);
    engineLayout->setSpacing(7);
    engineLayout->addWidget(makeLabel("SANDBOX ENGINE", "engineTitle"));
    engineState = makeLabel("● Engine ready", "engineState");
    engineLayout->addWidget(engineState);
    engineLayout->addWidget(makeLabel("Linux isolation environment", "engineInfo"));

    side->addWidget(engineCard);
    side->addWidget(makeLabel("SENTINEL  ·  VERSION 1.0", "versionLabel"));

    // ======================================
    // TOP BAR + PAGES
    // ======================================

    QWidget *content = new QWidget;
    content->setObjectName("content");

    QVBoxLayout *main = new QVBoxLayout(content);
    main->setContentsMargins(0, 0, 0, 0);
    main->setSpacing(0);

    QHBoxLayout *topBar = new QHBoxLayout;
    topBar->setContentsMargins(30, 25, 30, 8);

    QVBoxLayout *titleGroup = new QVBoxLayout;
    titleGroup->setSpacing(4);
    pageTitle = makeLabel("Overview", "pageTitle");
    breadcrumb = makeLabel("", "breadcrumb");
    titleGroup->addWidget(pageTitle);
    titleGroup->addWidget(breadcrumb);

    QLabel *profile = makeLabel("RA", "profileAvatar");
    profile->setFixedSize(38, 38);
    profile->setAlignment(Qt::AlignCenter);

    topBar->addLayout(titleGroup);
    topBar->addStretch();
    topBar->addWidget(makeLabel("●  SYSTEM ONLINE", "onlineBadge"));
    topBar->addSpacing(14);
    topBar->addWidget(profile);

    pages = new QStackedWidget;
    main->addLayout(topBar);
    main->addWidget(pages, 1);

    root->addWidget(sidebar);
    root->addWidget(content, 1);

    // Same order as the sidebar buttons
    buildOverview();
    buildRunPage();
    buildMonitoring();
    buildLogsPage();
    buildSettings();

    // ======================================
    // PROCESS SETUP
    // ======================================

    sandboxProcess = new QProcess(this);
    sandboxProcess->setProcessChannelMode(QProcess::MergedChannels);

    monitorTimer = new QTimer(this);
    monitorTimer->setInterval(1000);
    connect(monitorTimer, &QTimer::timeout, this, [this]() { sampleUsage(); });

    connect(sandboxProcess, &QProcess::readyReadStandardOutput,
            this, &MainWindow::readProcessOutput);

    connect(sandboxProcess, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
                finishExecution(exitCode, exitStatus != QProcess::NormalExit);
            });

    connect(sandboxProcess, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                monitorTimer->stop();
                runButton->setEnabled(true);
                runButton->setText("▶   Run in SafeZone");
                stopButton->setEnabled(false);
                monitorTag->setText("● IDLE");
                statusLabel->setText("Could not start systemd-run. Check WSL systemd.");
                engineState->setText("● Engine unavailable");
                addLog("Failed to start SafeZone launcher: "
                       + sandboxProcess->errorString());
            });

    updateLimitTexts();
    loadHistory();
    showPage(0);
    addLog("Sentinel desktop interface initialized.");
}

// A page with its own scroll area, so every page opens at the top
QVBoxLayout *MainWindow::addPage()
{
    QScrollArea *scroll = new QScrollArea;
    scroll->setObjectName("dashboardScrollArea");
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    QWidget *page = new QWidget;
    page->setObjectName("content");

    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(30, 12, 30, 24);
    layout->setSpacing(17);

    scroll->setWidget(page);
    pages->addWidget(scroll);
    return layout;
}

void MainWindow::buildOverview()
{
    QVBoxLayout *page = addPage();

    QFrame *hero = new QFrame;
    hero->setObjectName("hero");

    QHBoxLayout *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(25, 22, 25, 22);

    QVBoxLayout *heroText = new QVBoxLayout;
    heroText->setSpacing(7);
    heroText->addWidget(makeLabel("SECURE EXECUTION ENVIRONMENT", "heroEyebrow"));
    heroText->addWidget(makeLabel("Control. Isolate. Protect.", "heroTitle"));
    heroText->addWidget(makeLabel(
        "Manage isolated workloads with configurable resource limits.",
        "heroDescription"));

    QPushButton *quickRun = new QPushButton("+  New execution");
    quickRun->setObjectName("heroButton");
    quickRun->setCursor(Qt::PointingHandCursor);
    connect(quickRun, &QPushButton::clicked, this, [this]() {
        showPage(1);
        programPath->setFocus();
    });

    heroLayout->addLayout(heroText, 1);
    heroLayout->addWidget(quickRun);
    page->addWidget(hero);

    QGridLayout *cards = new QGridLayout;
    cards->setHorizontalSpacing(13);

    QLabel *memoryCard = nullptr, *processCard = nullptr, *timeoutCard = nullptr;
    QLabel *cpuCard = nullptr;
    cards->addWidget(makeMetricCard("CPU ALLOCATION", "", "Share of one core",
                                    "#00FF9D", "◉", &cpuCard), 0, 0);
    cpuTexts.append(cpuCard);
    cards->addWidget(makeMetricCard("MEMORY LIMIT", "", "Maximum allocation",
                                    "#65B8E8", "▤", &memoryCard), 0, 1);
    cards->addWidget(makeMetricCard("PROCESS LIMIT", "", "Maximum processes",
                                    "#B49AFF", "⌘", &processCard), 0, 2);
    cards->addWidget(makeMetricCard("TIMEOUT", "", "Execution limit",
                                    "#E5B86A", "◷", &timeoutCard), 0, 3);
    for (int column = 0; column < 4; ++column)
        cards->setColumnStretch(column, 1);
    memoryTexts.append(memoryCard);
    processTexts.append(processCard);
    timeoutTexts.append(timeoutCard);
    page->addLayout(cards);

    QVBoxLayout *activity = nullptr;
    QFrame *activityPanel = makePanel("System activity", &activity);
    logs = new QPlainTextEdit;
    logs->setObjectName("logs");
    logs->setReadOnly(true);
    logs->setMinimumHeight(180);
    activity->addWidget(logs);
    page->addWidget(activityPanel, 1);
}

void MainWindow::buildRunPage()
{
    QVBoxLayout *page = addPage();

    QVBoxLayout *form = nullptr;
    QFrame *executionPanel = makePanel("Sandbox execution", &form);

    form->addWidget(makeLabel(
        "Run a program inside the isolated SafeZone environment.", "mutedText"));
    form->addWidget(makeLabel("PROGRAM / EXECUTABLE", "fieldLabel"));

    QHBoxLayout *fileRow = new QHBoxLayout;
    fileRow->setSpacing(6);
    programPath = new QLineEdit;
    programPath->setPlaceholderText("/path/to/program");
    QPushButton *browse = new QPushButton("...");
    browse->setObjectName("browseButton");
    browse->setFixedWidth(43);
    fileRow->addWidget(programPath, 1);
    fileRow->addWidget(browse);
    form->addLayout(fileRow);

    QFrame *limitBox = new QFrame;
    limitBox->setObjectName("limitBox");
    QVBoxLayout *limits = new QVBoxLayout(limitBox);
    limits->setContentsMargins(12, 11, 12, 11);
    limits->addWidget(makeLabel("ACTIVE LIMITS", "fieldLabel"));
        cpuTexts.append(addRow(limits, "CPU quota", ""));
    memoryTexts.append(addRow(limits, "Memory", ""));
    processTexts.append(addRow(limits, "Processes", ""));
    timeoutTexts.append(addRow(limits, "Timeout", ""));
    form->addWidget(limitBox);

    runButton = new QPushButton("▶   Run in SafeZone");
    runButton->setObjectName("runButton");
    runButton->setCursor(Qt::PointingHandCursor);
    stopButton = new QPushButton("■   Stop");
    stopButton->setObjectName("stopButton");
    stopButton->setEnabled(false);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(runButton, 1);
    buttons->addWidget(stopButton);
    form->addLayout(buttons);

    statusLabel = makeLabel("Ready to launch selected program.", "executionStatus");
    statusLabel->setWordWrap(true);
    form->addWidget(statusLabel);
    page->addWidget(executionPanel);

    QVBoxLayout *outputLayout = nullptr;
    QFrame *outputPanel = makePanel("Program output", &outputLayout);
    output = new QPlainTextEdit;
    output->setObjectName("logs");
    output->setReadOnly(true);
    output->setMaximumBlockCount(5000);
    output->setMinimumHeight(220);
    outputLayout->addWidget(output);
    page->addWidget(outputPanel, 1);

    connect(browse, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(
            this, "Select Linux executable", projectRoot() + "/build");
        if (!path.isEmpty()) {
            programPath->setText(path);
            addLog("Program selected: " + path);
        }
    });
    connect(runButton, &QPushButton::clicked, this, [this]() { startExecution(); });
    connect(stopButton, &QPushButton::clicked, this, [this]() {
        if (CgroupManager::killAll()) {
            stoppedByUser = true;
            addLog("Stop requested by user.");
        } else {
            addLog("Could not stop yet. Please try again.");
        }
    });
}

void MainWindow::buildMonitoring()
{
    QVBoxLayout *page = addPage();

    monitorTag = makeLabel("● IDLE", "previewTag");
    page->addWidget(monitorTag, 0, Qt::AlignLeft);

    auto addChart = [this, page](const QString &title, const QString &color,
                                 QLabel **value) {
        QVBoxLayout *layout = nullptr;
        QFrame *panel = makePanel(title, &layout);
        *value = makeLabel("-", "chartValue");
        layout->addWidget(*value);
        ResourceChart *chart = new ResourceChart(QColor(color));
        layout->addWidget(chart);
        page->addWidget(panel);
        return chart;
    };

    cpuChart = addChart("CPU usage (relative to quota)", "#43D9A0", &cpuValue);
    memoryChart = addChart("Memory usage", "#65B8E8", &memoryValue);
    processChart = addChart("Processes (includes 1 sandbox helper)", "#B49AFF",
                            &processValue);
    page->addStretch();
}

void MainWindow::buildLogsPage()
{
    QVBoxLayout *page = addPage();

    QVBoxLayout *layout = nullptr;
    QFrame *panel = makePanel("Execution history", &layout);

    history = new QTableWidget(0, 5);
    history->setHorizontalHeaderLabels(
        {"Time", "Program", "Verdict", "Exit code", "Peak memory"});
    history->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    history->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    history->verticalHeader()->setVisible(false);
    history->setEditTriggers(QAbstractItemView::NoEditTriggers);
    history->setSelectionBehavior(QAbstractItemView::SelectRows);
    history->setMinimumHeight(420);
    layout->addWidget(history);
    page->addWidget(panel, 1);
}

void MainWindow::buildSettings()
{
    QVBoxLayout *page = addPage();

    QVBoxLayout *layout = nullptr;
    QFrame *panel = makePanel("Resource limits", &layout);
    layout->addWidget(makeLabel("Changes apply to the next execution.", "mutedText"));

    QSettings stored;
    auto addSpin = [this, layout, &stored](const QString &name, const QString &key,
                                           int min, int max, int fallback,
                                           const QString &suffix) {
        QSpinBox *spin = new QSpinBox;
        spin->setRange(min, max);
        spin->setSuffix(suffix);
        spin->setValue(stored.value(key, fallback).toInt());

        QHBoxLayout *row = new QHBoxLayout;
        row->addWidget(makeLabel(name, "limitName"));
        row->addStretch();
        row->addWidget(spin);
        layout->addLayout(row);

        connect(spin, &QSpinBox::valueChanged, this, [this, key](int value) {
            QSettings().setValue(key, value);
            updateLimitTexts();
        });
        return spin;
    };

    memorySpin = addSpin("Memory limit", "memoryMB", 16, 8192, 256, " MB");
    processSpin = addSpin("Process limit", "processes", 2, 1000, 10, "");
    timeoutSpin = addSpin("Timeout", "timeout", 1, 3600, 25, " s");
    cpuSpin = addSpin("CPU quota", "cpu", 5, 100, 50, " %");
    page->addWidget(panel);
    page->addStretch();
}

void MainWindow::showPage(int index)
{
    static const char *titles[] = {
        "Overview", "Run Program", "Monitoring", "Execution Logs", "Settings"};

    pages->setCurrentIndex(index);
    pageTitle->setText(titles[index]);
    breadcrumb->setText(QString("Workspace  /  ") + titles[index]);

    for (QPushButton *button : findChildren<QPushButton *>("navButton")) {
        if (button->property("page").toInt() == index)
            setActiveNavigation(button);
    }

    if (index == 3)
        loadHistory();
}

void MainWindow::updateLimitTexts()
{
    for (QLabel *label : memoryTexts)
        label->setText(QString::number(memorySpin->value()) + " MB");
    for (QLabel *label : processTexts)
        label->setText(QString::number(processSpin->value()));
    for (QLabel *label : cpuTexts)
    label->setText(QString::number(cpuSpin->value()) + "%");
    for (QLabel *label : timeoutTexts)
        label->setText(QString::number(timeoutSpin->value()) + " SEC");
}

// The GUI and engine are in build/, one level below the project
QString MainWindow::projectRoot() const
{
    QDir directory(QCoreApplication::applicationDirPath());
    directory.cdUp();
    return directory.absolutePath();
}

void MainWindow::startExecution()
{
    if (sandboxProcess->state() != QProcess::NotRunning)
        return;

    const QFileInfo program(programPath->text().trimmed());

    if (programPath->text().trimmed().isEmpty() || !program.isFile()
        || !program.isExecutable()) {
        QMessageBox::warning(this, "Invalid executable",
                             "Please select an executable file.");
        return;
    }

    const QString path = program.canonicalFilePath();

    if (path.startsWith("/tmp/")) {
        QMessageBox::warning(this, "Program not visible to sandbox",
                             "The sandbox has its own empty /tmp. "
                             "Move the program to another folder.");
        return;
    }

    const QString engine =
        QDir(QCoreApplication::applicationDirPath()).filePath("safezone");

    if (!QFileInfo(engine).isExecutable()) {
        QMessageBox::critical(this, "Engine not found",
                              "Expected location:\n" + engine);
        return;
    }

    runMemoryMB = memorySpin->value();
    runProcesses = processSpin->value();
    runCpu = cpuSpin->value();

    // --pipe is omitted: systemd-run does not support it with --scope
    const QStringList arguments = {
        "--user", "--scope", "--quiet",
        "--working-directory", projectRoot(),
        engine, path,
        QString::number(runMemoryMB),
        QString::number(runProcesses),
        QString::number(timeoutSpin->value()), QString::number(runCpu)};

    runButton->setEnabled(false);
    runButton->setText("●  Running...");
    stopButton->setEnabled(true);
    statusLabel->setText("Running in SafeZone...");
    engineState->setText("● Sandbox running");
    monitorTag->setText("● LIVE");

    output->clear();
    outputBuffer.clear();
    verdict.clear();
    exitText.clear();
    stoppedByUser = false;
    cpuChart->clear();
    memoryChart->clear();
    processChart->clear();
    lastCpuUsec = -1;

    addLog("Starting SafeZone execution: " + path);
    sandboxProcess->start("systemd-run", arguments);
    monitorTimer->start();
}

// Real readings from the sandbox cgroup
void MainWindow::sampleUsage()
{
    const long cpu = CgroupManager::readValue("cpu.stat", "usage_usec");
    const long memory = CgroupManager::readValue("memory.current");
    const long count = CgroupManager::readValue("pids.current");

    if (cpu < 0 || memory < 0 || count < 0)
        return;

    // CPU % needs the difference between two readings
    if (lastCpuUsec >= 0 && cpu >= lastCpuUsec) {
        const qint64 ms = qMax<qint64>(1, sampleClock.elapsed());
        const double percent = (cpu - lastCpuUsec) / (ms * 1000.0) * 100.0;
        cpuValue->setText(QString::number(percent, 'f', 1) + "%");
        cpuChart->addSample(percent / runCpu);
    }
    lastCpuUsec = cpu;
    sampleClock.restart();

    const double megabytes = memory / (1024.0 * 1024.0);
    memoryValue->setText(QString::number(megabytes, 'f', 1) + " / "
                         + QString::number(runMemoryMB) + " MB");
    memoryChart->addSample(megabytes / runMemoryMB);

    processValue->setText(QString::number(count) + " / "
                          + QString::number(runProcesses));
    processChart->addSample(double(count) / runProcesses);
}

void MainWindow::readProcessOutput()
{
    outputBuffer += QString::fromLocal8Bit(sandboxProcess->readAllStandardOutput());

    // Handle complete lines only; keep the remainder for the next read
    int end;
    while ((end = outputBuffer.indexOf('\n')) >= 0) {
        const QString line = outputBuffer.left(end);
        outputBuffer.remove(0, end + 1);
        output->appendPlainText(line);

        if (line.startsWith("Verdict: "))
            verdict = line.mid(9).trimmed();
        else if (line.startsWith("Child exited normally with code: "))
            exitText = "exit code " + line.section(": ", 1).trimmed();
        else if (line.startsWith("Child terminated by signal: "))
            exitText = "signal " + line.section(": ", 1).trimmed();
    }
}

void MainWindow::finishExecution(int exitCode, bool crashed)
{
    readProcessOutput();
    if (!outputBuffer.isEmpty()) {
        output->appendPlainText(outputBuffer);
        outputBuffer.clear();
    }

    monitorTimer->stop();
    runButton->setEnabled(true);
    runButton->setText("▶   Run in SafeZone");
    stopButton->setEnabled(false);
    monitorTag->setText("● IDLE  (last run)");

    // The engine returns 0 even for blocked programs, so use its verdict
    QString result = verdict;
    if (crashed || exitCode != 0 || result.isEmpty())
        result = "SafeZone could not run the program. See Program output.";
    if (stoppedByUser)
        result = "Stopped by user";
    if (!exitText.isEmpty())
        result += " (" + exitText + ")";

    statusLabel->setText(result);
    engineState->setText("● Engine ready");
    addLog(result);
    loadHistory();
}

// Rows are: time,"program","verdict",peakMB[,exitCode]
void MainWindow::loadHistory()
{
    if (!history)
        return;

    history->setRowCount(0);
    QFile file(projectRoot() + "/safezone_history.csv");
    if (!file.open(QFile::ReadOnly | QFile::Text))
        return;

    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine();
        QStringList fields;
        QString field;
        bool quoted = false;

        for (int i = 0; i < line.size(); ++i) {
            if (line[i] == '"') {
                if (quoted && i + 1 < line.size() && line[i + 1] == '"')
                    field += line[++i];
                else
                    quoted = !quoted;
            } else if (line[i] == ',' && !quoted) {
                fields << field;
                field.clear();
            } else {
                field += line[i];
            }
        }
        fields << field;

        if (fields.size() < 4)
            continue;

        const QStringList cells = {
            QDateTime::fromSecsSinceEpoch(fields[0].toLongLong())
                .toString("dd MMM  HH:mm:ss"),
            fields[1],
            fields[2],
            fields.size() > 4 ? fields[4] : "-",
            fields[3] == "-1" ? "-" : fields[3] + " MB"};

        history->insertRow(0);  // newest first
        for (int column = 0; column < cells.size(); ++column)
            history->setItem(0, column, new QTableWidgetItem(cells[column]));
    }
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Do not leave sandboxed processes running without their timeout
    if (sandboxProcess->state() != QProcess::NotRunning) {
        CgroupManager::killAll();
        sandboxProcess->waitForFinished(3000);
    }
    event->accept();
}

void MainWindow::addLog(const QString &message)
{
    if (!logs)
        return;

    QString timestamp = QDateTime::currentDateTime()
                            .toString("HH:mm:ss");

    logs->appendPlainText(
        "[" + timestamp + "]  " + message
    );
}

void MainWindow::setActiveNavigation(QPushButton *activeButton)
{
    if (!activeButton)
        return;

    QWidget *sidebar = activeButton->parentWidget();

    if (!sidebar)
        return;

    const auto buttons = sidebar->findChildren<QPushButton *>(
        "navButton"
    );

    for (QPushButton *button : buttons) {
        button->setChecked(button == activeButton);
        button->setProperty("active", button == activeButton);

        button->style()->unpolish(button);
        button->style()->polish(button);
        button->update();
    }
}