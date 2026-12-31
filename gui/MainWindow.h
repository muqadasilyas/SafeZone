#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QElapsedTimer>
#include <QMainWindow>
#include <QString>
#include <QVector>

class QLineEdit;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QProcess;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class QTimer;
class QVBoxLayout;
class ResourceChart;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QLineEdit *programPath = nullptr;
    QLabel *statusLabel = nullptr;
    QLabel *pageTitle = nullptr;
    QLabel *breadcrumb = nullptr;
    QLabel *engineState = nullptr;
    QLabel *monitorTag = nullptr;
    QLabel *cpuValue = nullptr;
    QLabel *memoryValue = nullptr;
    QLabel *processValue = nullptr;
    QPlainTextEdit *logs = nullptr;
    QPlainTextEdit *output = nullptr;
    QTableWidget *history = nullptr;
    QStackedWidget *pages = nullptr;

    QSpinBox *memorySpin = nullptr;
    QSpinBox *processSpin = nullptr;
    QSpinBox *timeoutSpin = nullptr;
    QSpinBox *cpuSpin = nullptr;
    QVector<QLabel *> memoryTexts;
    QVector<QLabel *> processTexts;
    QVector<QLabel *> timeoutTexts;
    QVector<QLabel *> cpuTexts;

    ResourceChart *cpuChart = nullptr;
    ResourceChart *memoryChart = nullptr;
    ResourceChart *processChart = nullptr;

    QProcess *sandboxProcess = nullptr;
    QPushButton *runButton = nullptr;
    QPushButton *stopButton = nullptr;
    QTimer *monitorTimer = nullptr;
    QElapsedTimer sampleClock;
    long lastCpuUsec = -1;

    int runMemoryMB = 256;
    int runProcesses = 10;
    int runCpu = 50;
    QString outputBuffer;
    QString verdict;
    QString exitText;
    bool stoppedByUser = false;

    QVBoxLayout *addPage();
    void buildOverview();
    void buildRunPage();
    void buildMonitoring();
    void buildLogsPage();
    void buildSettings();
    void showPage(int index);
    void startExecution();
    void finishExecution(int exitCode, bool crashed);
    void sampleUsage();
    void updateLimitTexts();
    void loadHistory();
    QString projectRoot() const;

    void addLog(const QString &message);
    void setActiveNavigation(QPushButton *activeButton);
    void readProcessOutput();
};

#endif