#include "backend.h"

#include <QEventLoopLocker>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

namespace {
constexpr const char *kServiceName = "minecraft-bedrock.service";
constexpr const char *kServerDir = "/srv/minecraft";
constexpr double kBytesPerGiB = 1024.0 * 1024.0 * 1024.0;
} // namespace

Backend::Backend(bool autoRefresh, QObject *parent)
    : QObject(parent), m_autoRefresh(autoRefresh) {
    m_timer.setInterval(3000);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (!m_windowActive || m_busy)
            return;
        refreshService();
        refreshGpu();
        refreshConsoleLog();
        if ((++m_pollTick % 5) == 0)
            refreshDisk();
    });

    if (m_autoRefresh) {
        refresh();
        m_timer.start();
    }
}

void Backend::setWindowActive(bool active) {
    if (m_windowActive == active)
        return;
    m_windowActive = active;
    emit windowActiveChanged();
    if (m_autoRefresh) {
        if (active) {
            refresh();
            m_timer.start();
        } else {
            m_timer.stop();
        }
    }
}

void Backend::toggleServer() {
    if (m_busy)
        return;
    if (m_running)
        stopServer();
    else
        startServer();
}

void Backend::startServer() {
    runAction({QStringLiteral("systemctl"), QStringLiteral("start"), QString::fromLatin1(kServiceName)},
              QStringLiteral("Starting…"));
}

void Backend::stopServer() {
    runAction({QStringLiteral("systemctl"), QStringLiteral("stop"), QString::fromLatin1(kServiceName)},
              QStringLiteral("Stopping…"));
}

void Backend::restartServer() {
    runAction({QStringLiteral("systemctl"), QStringLiteral("restart"), QString::fromLatin1(kServiceName)},
              QStringLiteral("Restarting…"));
}

void Backend::applyMemoryLimit() {
    runAction({QStringLiteral("systemctl"), QStringLiteral("set-property"),
               QString::fromLatin1(kServiceName),
               QStringLiteral("MemoryHigh=10G"),
               QStringLiteral("MemoryMax=12G")},
              QStringLiteral("Applying limits…"));
}

void Backend::refresh() {
    refreshService();
    refreshDisk();
    refreshGpu();
    refreshConsoleLog();
}

void Backend::setConsoleFifoPath(const QString &path) {
    m_consoleFifoPath = path;
    m_consoleReady = QFileInfo::exists(m_consoleFifoPath);
    emit consoleChanged();
}

void Backend::sendCommand(const QString &command) {
    QString cmd = command.trimmed();
    if (cmd.startsWith('/'))
        cmd.remove(0, 1);
    if (cmd.isEmpty())
        return;

    QFile fifo(m_consoleFifoPath);
    if (!fifo.exists()) {
        m_consoleReady = false;
        m_consoleStatus = tr("Console not enabled yet — run enable-console.sh once");
        emit consoleChanged();
        return;
    }
    if (!fifo.open(QIODevice::WriteOnly | QIODevice::Unbuffered)) {
        m_consoleStatus = tr("Could not write to server console");
        emit consoleChanged();
        return;
    }
    const QByteArray payload = cmd.toUtf8() + '\n';
    if (fifo.write(payload) != payload.size()) {
        m_consoleStatus = tr("Failed to send command");
    } else {
        m_consoleReady = true;
        m_consoleStatus = tr("Sent: %1").arg(cmd);
    }
    fifo.close();
    emit consoleChanged();
    if (m_autoRefresh) {
        QTimer::singleShot(400, this, &Backend::refreshConsoleLog);
    }
}

void Backend::refreshConsoleLog() {
    const bool ready = QFileInfo::exists(m_consoleFifoPath);
    if (ready != m_consoleReady) {
        m_consoleReady = ready;
        emit consoleChanged();
    }
    if (m_logProc)
        return;
    auto *proc = new QProcess(this);
    m_logProc = proc;
    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, proc](int code, QProcess::ExitStatus status) {
                if (status == QProcess::NormalExit && code == 0) {
                    const QString raw = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
                    if (raw != m_consoleLog) {
                        m_consoleLog = raw;
                        emit consoleChanged();
                    }
                }
                m_logProc = nullptr;
                proc->deleteLater();
            });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        m_logProc = nullptr;
        proc->deleteLater();
    });
    proc->start(QStringLiteral("journalctl"),
                {QStringLiteral("-u"), QString::fromLatin1(kServiceName),
                 QStringLiteral("-n"), QStringLiteral("4"),
                 QStringLiteral("--no-pager"),
                 QStringLiteral("-o"), QStringLiteral("cat")});
}

void Backend::runAction(const QStringList &args, const QString &busyLabel) {
    if (m_busy)
        return;
    setError(QString());
    setStatus(busyLabel, true);

    auto *proc = new QProcess(this);
    m_actionProc = proc;
    // Keep the event loop alive while a privileged systemd action finishes.
    auto *locker = new QEventLoopLocker();

    connect(proc, &QProcess::errorOccurred, this, [this, proc, locker](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            setError(tr("Failed to start pkexec"));
            m_busy = false;
            m_actionProc = nullptr;
            emit stateChanged();
            delete locker;
            proc->deleteLater();
        }
    });

    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, proc, locker](int code, QProcess::ExitStatus status) {
                const QString stderrText = QString::fromUtf8(proc->readAllStandardError()).trimmed();
                m_busy = false;
                m_actionProc = nullptr;
                if (status != QProcess::NormalExit || code != 0) {
                    setError(stderrText.isEmpty() ? tr("Action cancelled or failed") : stderrText);
                }
                emit stateChanged();
                refreshService();
                delete locker;
                proc->deleteLater();
            });

    proc->start(QStringLiteral("pkexec"), args);
}

void Backend::refreshService() {
    if (m_serviceProc)
        return;
    auto *proc = new QProcess(this);
    m_serviceProc = proc;
    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, proc](int code, QProcess::ExitStatus status) {
                if (status == QProcess::NormalExit && code == 0) {
                    applySystemctlShowOutput(QString::fromUtf8(proc->readAllStandardOutput()));
                }
                m_serviceProc = nullptr;
                proc->deleteLater();
            });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        m_serviceProc = nullptr;
        proc->deleteLater();
    });
    proc->start(QStringLiteral("systemctl"),
                {QStringLiteral("show"), QString::fromLatin1(kServiceName),
                 QStringLiteral("-p"), QStringLiteral("ActiveState,MemoryCurrent")});
}

void Backend::refreshDisk() {
    if (m_diskProc)
        return;
    auto *proc = new QProcess(this);
    m_diskProc = proc;
    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, proc](int code, QProcess::ExitStatus status) {
                if (status == QProcess::NormalExit && code == 0) {
                    applyDuOutput(QString::fromUtf8(proc->readAllStandardOutput()));
                } else {
                    m_diskAvailable = false;
                    emit metricsChanged();
                }
                m_diskProc = nullptr;
                proc->deleteLater();
            });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        m_diskAvailable = false;
        m_diskProc = nullptr;
        emit metricsChanged();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("du"), {QStringLiteral("-sb"), QString::fromLatin1(kServerDir)});
}

void Backend::refreshGpu() {
    if (m_gpuProc)
        return;
    auto *proc = new QProcess(this);
    m_gpuProc = proc;
    connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this, [this, proc](int code, QProcess::ExitStatus status) {
                if (status == QProcess::NormalExit && code == 0) {
                    applyGpuOutput(QString::fromUtf8(proc->readAllStandardOutput()));
                } else {
                    m_gpuAvailable = false;
                    emit metricsChanged();
                }
                m_gpuProc = nullptr;
                proc->deleteLater();
            });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        m_gpuAvailable = false;
        m_gpuProc = nullptr;
        emit metricsChanged();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("nvidia-smi"),
                {QStringLiteral("--query-gpu=name,utilization.gpu,memory.used,memory.total"),
                 QStringLiteral("--format=csv,noheader,nounits")});
}

void Backend::applySystemctlShowOutput(const QString &output) {
    bool isRunning = false;
    QString state = QStringLiteral("unknown");
    double memGb = 0.0;

    for (const QString &line : output.split('\n', Qt::SkipEmptyParts)) {
        const int eq = line.indexOf('=');
        if (eq <= 0)
            continue;
        const QString key = line.left(eq).trimmed();
        const QString val = line.mid(eq + 1).trimmed();
        if (key == QLatin1String("ActiveState")) {
            state = val;
            isRunning = (val == QLatin1String("active"));
        } else if (key == QLatin1String("MemoryCurrent")) {
            bool ok = false;
            const qulonglong bytes = val.toULongLong(&ok);
            if (ok && val != QLatin1String("[not set]") && bytes < (1ULL << 60)) {
                memGb = static_cast<double>(bytes) / kBytesPerGiB;
            }
        }
    }

    m_running = isRunning;
    m_memoryUsedGb = memGb;
    if (!m_busy) {
        if (isRunning)
            m_statusText = QStringLiteral("Running");
        else if (state == QLatin1String("activating"))
            m_statusText = QStringLiteral("Starting…");
        else if (state == QLatin1String("deactivating"))
            m_statusText = QStringLiteral("Stopping…");
        else if (state == QLatin1String("failed"))
            m_statusText = QStringLiteral("Failed");
        else
            m_statusText = QStringLiteral("Stopped");
    }
    emit stateChanged();
    emit metricsChanged();
}

void Backend::applyDuOutput(const QString &output) {
    const QString firstToken = output.trimmed().section('\t', 0, 0).section(' ', 0, 0);
    bool ok = false;
    const qulonglong bytes = firstToken.toULongLong(&ok);
    if (!ok) {
        m_diskAvailable = false;
    } else {
        m_diskUsedGb = static_cast<double>(bytes) / kBytesPerGiB;
        m_diskAvailable = true;
    }
    emit metricsChanged();
}

void Backend::applyGpuOutput(const QString &output) {
    const QString firstLine = output.trimmed().section('\n', 0, 0);
    const QStringList parts = firstLine.split(',');
    if (parts.size() < 4) {
        m_gpuAvailable = false;
        emit metricsChanged();
        return;
    }
    m_gpuName = parts[0].trimmed();
    m_gpuUtilPercent = parts[1].trimmed().toInt();
    m_gpuVramUsedMb = parts[2].trimmed().toInt();
    m_gpuVramTotalMb = parts[3].trimmed().toInt();
    m_gpuAvailable = !m_gpuName.isEmpty();
    emit metricsChanged();
}

void Backend::setStatus(const QString &text, bool isBusy) {
    m_statusText = text;
    m_busy = isBusy;
    emit stateChanged();
}

void Backend::setError(const QString &text) {
    if (m_errorText == text)
        return;
    m_errorText = text;
    emit stateChanged();
}
