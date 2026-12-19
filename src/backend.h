#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged)
    Q_PROPERTY(double memoryUsedGb READ memoryUsedGb NOTIFY metricsChanged)
    Q_PROPERTY(double memoryLimitGb READ memoryLimitGb CONSTANT)
    Q_PROPERTY(double diskUsedGb READ diskUsedGb NOTIFY metricsChanged)
    Q_PROPERTY(double diskLimitGb READ diskLimitGb CONSTANT)
    Q_PROPERTY(bool diskAvailable READ diskAvailable NOTIFY metricsChanged)
    Q_PROPERTY(QString gpuName READ gpuName NOTIFY metricsChanged)
    Q_PROPERTY(int gpuUtilPercent READ gpuUtilPercent NOTIFY metricsChanged)
    Q_PROPERTY(int gpuVramUsedMb READ gpuVramUsedMb NOTIFY metricsChanged)
    Q_PROPERTY(int gpuVramTotalMb READ gpuVramTotalMb NOTIFY metricsChanged)
    Q_PROPERTY(bool gpuAvailable READ gpuAvailable NOTIFY metricsChanged)
    Q_PROPERTY(QString serverAddress READ serverAddress CONSTANT)
    Q_PROPERTY(QString consoleStatus READ consoleStatus NOTIFY consoleChanged)
    Q_PROPERTY(QString consoleLog READ consoleLog NOTIFY consoleChanged)
    Q_PROPERTY(bool consoleReady READ consoleReady NOTIFY consoleChanged)
    Q_PROPERTY(bool windowActive READ windowActive WRITE setWindowActive NOTIFY windowActiveChanged)

public:
    explicit Backend(bool autoRefresh = true, QObject *parent = nullptr);

    bool running() const { return m_running; }
    bool busy() const { return m_busy; }
    QString statusText() const { return m_statusText; }
    QString errorText() const { return m_errorText; }
    double memoryUsedGb() const { return m_memoryUsedGb; }
    double memoryLimitGb() const { return 12.0; }
    double diskUsedGb() const { return m_diskUsedGb; }
    double diskLimitGb() const { return 10.0; }
    bool diskAvailable() const { return m_diskAvailable; }
    QString gpuName() const { return m_gpuName; }
    int gpuUtilPercent() const { return m_gpuUtilPercent; }
    int gpuVramUsedMb() const { return m_gpuVramUsedMb; }
    int gpuVramTotalMb() const { return m_gpuVramTotalMb; }
    bool gpuAvailable() const { return m_gpuAvailable; }
    QString serverAddress() const { return QStringLiteral("192.168.1.33:19132"); }
    QString consoleStatus() const { return m_consoleStatus; }
    QString consoleLog() const { return m_consoleLog; }
    bool consoleReady() const { return m_consoleReady; }
    bool windowActive() const { return m_windowActive; }
    void setWindowActive(bool active);
    void setConsoleFifoPath(const QString &path);

    Q_INVOKABLE void toggleServer();
    Q_INVOKABLE void startServer();
    Q_INVOKABLE void stopServer();
    Q_INVOKABLE void restartServer();
    Q_INVOKABLE void applyMemoryLimit();
    Q_INVOKABLE void sendCommand(const QString &command);
    Q_INVOKABLE void refresh();

    // Parsing helpers exposed for unit testing.
    void applySystemctlShowOutput(const QString &output);
    void applyDuOutput(const QString &output);
    void applyGpuOutput(const QString &output);

signals:
    void stateChanged();
    void metricsChanged();
    void consoleChanged();
    void windowActiveChanged();

private:
    void runAction(const QStringList &args, const QString &busyLabel);
    void refreshService();
    void refreshDisk();
    void refreshGpu();
    void refreshConsoleLog();
    void setStatus(const QString &text, bool isBusy = false);
    void setError(const QString &text);

    bool m_running = false;
    bool m_busy = false;
    bool m_autoRefresh = true;
    bool m_windowActive = true;
    QString m_statusText = QStringLiteral("Unknown");
    QString m_errorText;
    double m_memoryUsedGb = 0.0;
    double m_diskUsedGb = 0.0;
    bool m_diskAvailable = false;
    QString m_gpuName;
    int m_gpuUtilPercent = 0;
    int m_gpuVramUsedMb = 0;
    int m_gpuVramTotalMb = 0;
    bool m_gpuAvailable = false;
    QString m_consoleFifoPath = QStringLiteral("/run/minecraft-bedrock.stdin");
    QString m_consoleStatus;
    QString m_consoleLog;
    bool m_consoleReady = false;
    int m_pollTick = 0;

    QTimer m_timer;
    QProcess *m_serviceProc = nullptr;
    QProcess *m_diskProc = nullptr;
    QProcess *m_gpuProc = nullptr;
    QProcess *m_logProc = nullptr;
    QProcess *m_actionProc = nullptr;
};
