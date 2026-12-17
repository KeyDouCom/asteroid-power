#include <asteroidapp.h>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QObject>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QSettings>
#include <QProcess>
#include <QStandardPaths>
#include <QVariantList>
#include <QVariantMap>
#include <QHash>
#include <QtMath>
#include <algorithm>
#include <unistd.h>

struct BatterySample {
    qint64 ts = 0;
    int cap = 0;
    bool charging = false;
    int powerMw = 0;
    double tempC = 0.0;
    double designCapacityMah = 400.0;
};

static QString dataDirPath() {
    QString base = QDir::homePath() + "/.local/share/asteroid-power";
    QDir().mkpath(base);
    return base;
}

static QString historyFilePath() {
    return dataDirPath() + "/history.csv";
}

static QString configFilePath() {
    return dataDirPath() + "/config.ini";
}

struct LiveBattery {
    int capacity = 0;
    QString status = "Unknown";
    QString health = "Good";
    int currentMa = 0;
    double voltageV = 0.0;
    int powerMw = 0;
    double tempC = 0.0;
    double designCapacityMah = 400.0;
};

static LiveBattery readLiveBatterySysfs() {
    LiveBattery b;
    QFile f("/sys/class/power_supply/battery/uevent");
    if (!f.open(QIODevice::ReadOnly)) return b;
    const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
    for (const QString &line : lines) {
        int eq = line.indexOf('=');
        if (eq < 0) continue;
        QString k = line.left(eq);
        QString v = line.mid(eq + 1).trimmed();
        if (k == "POWER_SUPPLY_CAPACITY") b.capacity = v.toInt();
        else if (k == "POWER_SUPPLY_STATUS") b.status = v;
        else if (k == "POWER_SUPPLY_HEALTH") b.health = v;
        else if (k == "POWER_SUPPLY_VOLTAGE_NOW") b.voltageV = v.toDouble() / 1000000.0;
        else if (k == "POWER_SUPPLY_CURRENT_NOW") {
            int raw = v.toInt();
            b.currentMa = (qAbs(raw) > 5000) ? (raw / 1000) : raw;
        } else if (k == "POWER_SUPPLY_TEMP") b.tempC = v.toDouble() / 10.0;
        else if (k == "POWER_SUPPLY_CHARGE_FULL_DESIGN" || (k == "POWER_SUPPLY_CHARGE_FULL" && b.designCapacityMah == 400.0)) {
            double raw = v.toDouble();
            double mah = (raw > 10000.0) ? (raw / 1000.0) : raw;
            if (mah >= 150.0 && mah <= 2000.0) b.designCapacityMah = mah;
        }
    }
    int absMa = qAbs(b.currentMa);
    if (b.status == "Discharging") b.currentMa = -absMa;
    else if (b.status == "Charging") b.currentMa = absMa;
    b.powerMw = qRound(absMa * b.voltageV);
    return b;
}

static QList<BatterySample> loadHistory() {
    QList<BatterySample> out;
    QFile f(historyFilePath());
    if (!f.open(QIODevice::ReadOnly)) return out;
    const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
    for (const QString &line : lines) {
        if (line.trimmed().isEmpty()) continue;
        QStringList p = line.split(',');
        if (p.size() < 5) continue;
        BatterySample s;
        s.ts = p[0].toLongLong();
        s.cap = p[1].toInt();
        s.charging = (p[2].toInt() != 0);
        s.powerMw = p[3].toInt();
        s.tempC = p[4].toDouble();
        if (s.ts > 0) out.append(s);
    }
    return out;
}

static void saveHistory(const QList<BatterySample> &list) {
    QList<BatterySample> trimmed = list.size() > 500 ? list.mid(list.size() - 500) : list;
    QFile f(historyFilePath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;
    QByteArray buf;
    for (const auto &s : trimmed) {
        buf += QByteArray::number(s.ts) + ","
             + QByteArray::number(s.cap) + ","
             + (s.charging ? "1" : "0") + ","
             + QByteArray::number(s.powerMw) + ","
             + QByteArray::number(s.tempC, 'f', 1) + "\n";
    }
    f.write(buf);
}

static void fireWristNotification(const QString &summary, const QString &body) {
    QProcess::startDetached(
        "notificationtool",
        {"-o", "add",
         "-A", "Power Monitor",
         "-I", "ios-battery-charging",
         "-s", summary,
         "-b", body}
    );
}

static void recordSampleAndCheckAlerts(bool allowAlerts) {
    LiveBattery b = readLiveBatterySysfs();
    qint64 now = QDateTime::currentSecsSinceEpoch();
    bool isCharging = (b.status == "Charging" || b.status == "Full");

    QList<BatterySample> hist = loadHistory();
    BatterySample cur{now, b.capacity, isCharging, b.powerMw, b.tempC};
    hist.append(cur);
    saveHistory(hist);

    if (!allowAlerts) return;

    QSettings cfg(configFilePath(), QSettings::IniFormat);
    int lowThresh = cfg.value("lowBatteryThreshold", 20).toInt();
    bool highDrainOn = cfg.value("highDrainAlert", true).toBool();
    bool twoHourOn = cfg.value("twoHourAlert", true).toBool();

    if (isCharging) {
        // Reset one-shot alert flags when plugged in
        cfg.setValue("lowAlertFired", false);
        cfg.setValue("twoHourAlertFired", false);
        return;
    }

    // 1. Low Battery Threshold Alert
    if (lowThresh > 0 && b.capacity <= lowThresh && !cfg.value("lowAlertFired", false).toBool()) {
        fireWristNotification(
            QString("Battery at %1%").arg(b.capacity),
            QString("Below your %1% low battery alert.").arg(lowThresh)
        );
        cfg.setValue("lowAlertFired", true);
    }

    // 2. High Drain Spike & 2-Hour Remaining Alert
    if (hist.size() >= 2) {
        const BatterySample &prev = hist[hist.size() - 2];
        double dtHrs = (cur.ts - prev.ts) / 3600.0;
        int dCap = prev.cap - cur.cap;
        if (!prev.charging && dtHrs >= 0.2 && dtHrs <= 3.0 && dCap > 0) {
            double rate = dCap / dtHrs;
            qint64 lastSpikeAlert = cfg.value("lastSpikeAlertTs", 0).toLongLong();
            if (highDrainOn && rate >= 15.0 && (now - lastSpikeAlert) > 7200) {
                fireWristNotification(
                    QString("High Drain: %1%/hr").arg(rate, 0, 'f', 1),
                    "Unusually fast battery drain detected."
                );
                cfg.setValue("lastSpikeAlertTs", now);
            }
            if (twoHourOn && rate > 0.5 && (b.capacity / rate) <= 2.0 && !cfg.value("twoHourAlertFired", false).toBool()) {
                fireWristNotification(
                    "~2 Hours Battery Left",
                    QString("At %1%/hr (%2% left). Consider charging soon.").arg(rate, 0, 'f', 1).arg(b.capacity)
                );
                cfg.setValue("twoHourAlertFired", true);
            }
        }
    }
}

class PowerMonitor : public QObject
{
    Q_OBJECT
    // Live hardware properties
    Q_PROPERTY(int capacity READ capacity NOTIFY updated)
    Q_PROPERTY(QString status READ status NOTIFY updated)
    Q_PROPERTY(int currentMa READ currentMa NOTIFY updated)
    Q_PROPERTY(double voltageV READ voltageV NOTIFY updated)
    Q_PROPERTY(int powerMw READ powerMw NOTIFY updated)
    Q_PROPERTY(double tempC READ tempC NOTIFY updated)
    Q_PROPERTY(int cpuPercent READ cpuPercent NOTIFY updated)
    Q_PROPERTY(int ramUsedMb READ ramUsedMb NOTIFY updated)
    Q_PROPERTY(int ramTotalMb READ ramTotalMb NOTIFY updated)
    Q_PROPERTY(QVariantList topProcesses READ topProcesses NOTIFY updated)

    // Muninn forecast & history properties
    Q_PROPERTY(QString timeLeftText READ timeLeftText NOTIFY updated)
    Q_PROPERTY(QString drainRateText READ drainRateText NOTIFY updated)
    Q_PROPERTY(QString lastChargeText READ lastChargeText NOTIFY updated)
    Q_PROPERTY(QString nextChargeText READ nextChargeText NOTIFY updated)
    Q_PROPERTY(QString avgDrain7dText READ avgDrain7dText NOTIFY updated)
    Q_PROPERTY(QString estFullLifeText READ estFullLifeText NOTIFY updated)
    Q_PROPERTY(QString mtbcText READ mtbcText NOTIFY updated)
    Q_PROPERTY(QString drainedSinceChargeText READ drainedSinceChargeText NOTIFY updated)
    Q_PROPERTY(int sampleCount READ sampleCount NOTIFY updated)
    Q_PROPERTY(QVariantList historyPoints READ historyPoints NOTIFY updated)

    // Smart Alert settings
    Q_PROPERTY(int lowBatteryThreshold READ lowBatteryThreshold NOTIFY settingsChanged)
    Q_PROPERTY(bool highDrainAlert READ highDrainAlert NOTIFY settingsChanged)
    Q_PROPERTY(bool twoHourAlert READ twoHourAlert NOTIFY settingsChanged)

public:
    explicit PowerMonitor(QObject *parent = nullptr) : QObject(parent) {
        loadSettings();
        // Ensure we have at least one recent sample when opening the app
        auto hist = loadHistory();
        qint64 now = QDateTime::currentSecsSinceEpoch();
        if (hist.isEmpty() || (now - hist.last().ts) > 1200) {
            recordSampleAndCheckAlerts(false);
        }

        m_timer = new QTimer(this);
        m_timer->setInterval(2500);
        connect(m_timer, &QTimer::timeout, this, &PowerMonitor::refresh);
        refresh();
        m_timer->start();
    }

    int capacity() const { return m_live.capacity; }
    QString status() const { return m_live.status; }
    int currentMa() const { return m_live.currentMa; }
    double voltageV() const { return m_live.voltageV; }
    int powerMw() const { return m_live.powerMw; }
    double tempC() const { return m_live.tempC; }
    int cpuPercent() const { return m_cpuPercent; }
    int ramUsedMb() const { return m_ramUsedMb; }
    int ramTotalMb() const { return m_ramTotalMb; }
    QVariantList topProcesses() const { return m_topProcesses; }

    QString timeLeftText() const { return m_timeLeftText; }
    QString drainRateText() const { return m_drainRateText; }
    QString lastChargeText() const { return m_lastChargeText; }
    QString nextChargeText() const { return m_nextChargeText; }
    QString avgDrain7dText() const { return m_avgDrain7dText; }
    QString estFullLifeText() const { return m_estFullLifeText; }
    QString mtbcText() const { return m_mtbcText; }
    QString drainedSinceChargeText() const { return m_drainedSinceChargeText; }
    int sampleCount() const { return m_sampleCount; }
    QVariantList historyPoints() const { return m_historyPoints; }

    int lowBatteryThreshold() const { return m_lowBatteryThreshold; }
    bool highDrainAlert() const { return m_highDrainAlert; }
    bool twoHourAlert() const { return m_twoHourAlert; }

    Q_INVOKABLE void cycleLowBatteryThreshold() {
        if (m_lowBatteryThreshold == 20) m_lowBatteryThreshold = 10;
        else if (m_lowBatteryThreshold == 10) m_lowBatteryThreshold = 50;
        else if (m_lowBatteryThreshold == 50) m_lowBatteryThreshold = 0;
        else m_lowBatteryThreshold = 20;
        saveSettings();
    }

    Q_INVOKABLE void toggleHighDrainAlert() {
        m_highDrainAlert = !m_highDrainAlert;
        saveSettings();
    }

    Q_INVOKABLE void toggleTwoHourAlert() {
        m_twoHourAlert = !m_twoHourAlert;
        saveSettings();
    }

    Q_INVOKABLE void logSampleNow() {
        recordSampleAndCheckAlerts(false);
        computeMuninnStats();
        emit updated();
    }

    Q_INVOKABLE void refresh() {
        m_live = readLiveBatterySysfs();
        readMem();
        readCpuAndProcs();
        computeMuninnStats();
        emit updated();
    }

signals:
    void updated();
    void settingsChanged();

private:
    void loadSettings() {
        QSettings cfg(configFilePath(), QSettings::IniFormat);
        m_lowBatteryThreshold = cfg.value("lowBatteryThreshold", 20).toInt();
        m_highDrainAlert = cfg.value("highDrainAlert", true).toBool();
        m_twoHourAlert = cfg.value("twoHourAlert", true).toBool();
    }

    void saveSettings() {
        QSettings cfg(configFilePath(), QSettings::IniFormat);
        cfg.setValue("lowBatteryThreshold", m_lowBatteryThreshold);
        cfg.setValue("highDrainAlert", m_highDrainAlert);
        cfg.setValue("twoHourAlert", m_twoHourAlert);
        emit settingsChanged();
    }

    void computeMuninnStats() {
        QList<BatterySample> hist = loadHistory();
        m_sampleCount = hist.size();
        qint64 now = QDateTime::currentSecsSinceEpoch();

        // Compute historical discharge rate (last 24h and 7d) + charge events
        double drop24h = 0.0, hrs24h = 0.0;
        double drop7d = 0.0, hrs7d = 0.0;
        qint64 lastChargeTs = 0;
        int capAtLastCharge = m_live.capacity;
        QList<qint64> chargeStarts;

        for (int i = 1; i < hist.size(); ++i) {
            const auto &a = hist[i - 1];
            const auto &b = hist[i];
            double dtHrs = (b.ts - a.ts) / 3600.0;

            bool chargeEvent = b.charging || (b.cap - a.cap >= 3);
            if (chargeEvent) {
                lastChargeTs = b.ts;
                capAtLastCharge = qMax(capAtLastCharge, b.cap);
                if (!a.charging && (chargeStarts.isEmpty() || (b.ts - chargeStarts.last()) > 7200)) {
                    chargeStarts.append(b.ts);
                }
            }

            if (!a.charging && !b.charging && dtHrs >= 0.15 && dtHrs <= 6.0 && (a.cap - b.cap) >= 0) {
                double d = (a.cap - b.cap);
                if ((now - b.ts) <= 86400) {
                    drop24h += d;
                    hrs24h += dtHrs;
                }
                if ((now - b.ts) <= 7 * 86400) {
                    drop7d += d;
                    hrs7d += dtHrs;
                }
            }
        }

        // Fall back to live mA estimate if we don't have enough discharge history yet
        double capMah = (m_live.designCapacityMah >= 150.0) ? m_live.designCapacityMah : 400.0;
        double liveRatePerHr = (m_live.status == "Discharging" && qAbs(m_live.currentMa) > 5)
                                   ? (qAbs(m_live.currentMa) / capMah) * 100.0
                                   : 6.2;

        double rate24h = (hrs24h >= 0.4 && drop24h > 0.0) ? (drop24h / hrs24h) : liveRatePerHr;
        double rate7d  = (hrs7d  >= 0.4 && drop7d  > 0.0) ? (drop7d  / hrs7d)  : rate24h;
        rate24h = qBound(1.0, rate24h, 45.0);
        rate7d  = qBound(1.0, rate7d, 45.0);

        m_drainRateText = QString("%1%").arg(rate24h, 0, 'f', 1);
        m_avgDrain7dText = QString("%1% / hr").arg(rate7d, 0, 'f', 1);
        m_estFullLifeText = QString("%1 hrs").arg(100.0 / rate7d, 0, 'f', 1);

        if (m_live.status == "Full") {
            m_timeLeftText = "Full";
            m_nextChargeText = "--:--";
        } else if (m_live.status == "Charging") {
            double remMah = (100 - m_live.capacity) * 4.0;
            double ma = qMax(50, qAbs(m_live.currentMa));
            double mins = (remMah / ma) * 60.0;
            m_timeLeftText = mins < 60 ? QString("%1m").arg(qRound(mins)) : QString("%1h").arg(mins / 60.0, 0, 'f', 1);
            m_nextChargeText = "Charging";
        } else {
            double hrsLeft = m_live.capacity / rate24h;
            m_timeLeftText = QString("%1h").arg(hrsLeft, 0, 'f', 1);
            double hrsTo10 = qMax(0.0, (m_live.capacity - 10.0) / rate24h);
            QDateTime nextDt = QDateTime::currentDateTime().addSecs(qRound64(hrsTo10 * 3600.0));
            m_nextChargeText = nextDt.toString("HH:mm");
        }

        if (lastChargeTs > 0) {
            qint64 agoSec = qMax<qint64>(0, now - lastChargeTs);
            if (agoSec < 3600) m_lastChargeText = QString("%1m ago").arg(agoSec / 60);
            else m_lastChargeText = QString("%1h ago").arg(agoSec / 3600);
            int drained = qMax(0, capAtLastCharge - m_live.capacity);
            m_drainedSinceChargeText = QString("Drained %1% since charge").arg(drained);
        } else {
            m_lastChargeText = "Learning";
            m_drainedSinceChargeText = QString("%1 sample(s) logged").arg(m_sampleCount);
        }

        if (chargeStarts.size() >= 2) {
            double totalGap = (chargeStarts.last() - chargeStarts.first()) / 3600.0;
            double mtbc = totalGap / (chargeStarts.size() - 1);
            m_mtbcText = QString("%1 hrs").arg(mtbc, 0, 'f', 1);
        } else {
            m_mtbcText = "Learning";
        }

        // Build 24h graph points (up to 48 points)
        m_historyPoints.clear();
        qint64 cutoff = now - 86400;
        for (int i = 0; i < hist.size(); ++i) {
            const auto &s = hist[i];
            if (s.ts < cutoff && hist.size() > 12) continue;
            QVariantMap pt;
            pt["ts"] = s.ts;
            pt["cap"] = s.cap;
            pt["charging"] = s.charging;
            pt["time"] = QDateTime::fromSecsSinceEpoch(s.ts).toString("HH:mm");
            pt["mw"] = s.powerMw;
            m_historyPoints.append(pt);
        }
        // Always append live reading as rightmost point
        QVariantMap livePt;
        livePt["ts"] = now;
        livePt["cap"] = m_live.capacity;
        livePt["charging"] = (m_live.status == "Charging" || m_live.status == "Full");
        livePt["time"] = "Now";
        livePt["mw"] = m_live.powerMw;
        m_historyPoints.append(livePt);
    }

    void readMem() {
        QFile f("/proc/meminfo");
        if (!f.open(QIODevice::ReadOnly)) return;
        qint64 totalKb = 0, availKb = 0, freeKb = 0;
        const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
        for (const QString &line : lines) {
            if (line.startsWith("MemTotal:")) totalKb = line.split(' ', Qt::SkipEmptyParts).value(1).toLongLong();
            else if (line.startsWith("MemAvailable:")) availKb = line.split(' ', Qt::SkipEmptyParts).value(1).toLongLong();
            else if (line.startsWith("MemFree:")) freeKb = line.split(' ', Qt::SkipEmptyParts).value(1).toLongLong();
        }
        if (availKb == 0) availKb = freeKb;
        m_ramTotalMb = totalKb / 1024;
        m_ramUsedMb = (totalKb - availKb) / 1024;
    }

    void readCpuAndProcs() {
        qint64 totalNow = 0, idleNow = 0;
        {
            QFile f("/proc/stat");
            if (f.open(QIODevice::ReadOnly)) {
                QString first = QString::fromUtf8(f.readAll()).section('\n', 0, 0);
                QStringList parts = first.split(' ', Qt::SkipEmptyParts);
                if (parts.size() >= 5) {
                    for (int i = 1; i < parts.size(); ++i) totalNow += parts[i].toLongLong();
                    idleNow = parts[4].toLongLong() + (parts.size() > 5 ? parts[5].toLongLong() : 0);
                }
            }
        }
        qint64 dTotal = totalNow - m_prevTotalCpu;
        qint64 dIdle = idleNow - m_prevIdleCpu;
        if (m_prevTotalCpu > 0 && dTotal > 0) {
            m_cpuPercent = qBound(0, static_cast<int>(qRound((dTotal - dIdle) * 100.0 / dTotal)), 100);
        }
        m_prevTotalCpu = totalNow;
        m_prevIdleCpu = idleNow;

        struct ProcEntry { QString name; double cpuPct; int rssMb; };
        QList<ProcEntry> procs;
        QHash<int, qint64> nextProcTicks;
        const long pageKb = sysconf(_SC_PAGESIZE) / 1024;

        QDir procDir("/proc");
        const QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &entry : entries) {
            bool ok = false;
            int pid = entry.toInt(&ok);
            if (!ok) continue;
            QFile f("/proc/" + entry + "/stat");
            if (!f.open(QIODevice::ReadOnly)) continue;
            QString data = QString::fromUtf8(f.readAll());
            int lp = data.indexOf('(');
            int rp = data.lastIndexOf(')');
            if (lp < 0 || rp <= lp) continue;
            QString name = data.mid(lp + 1, rp - lp - 1);
            QStringList fields = data.mid(rp + 2).split(' ', Qt::SkipEmptyParts);
            if (fields.size() < 22) continue;

            qint64 ticks = fields[11].toLongLong() + fields[12].toLongLong();
            int rssMb = static_cast<int>((fields[21].toLongLong() * pageKb) / 1024);
            nextProcTicks.insert(pid, ticks);

            double pct = 0.0;
            if (dTotal > 0 && m_prevProcTicks.contains(pid)) {
                qint64 dt = ticks - m_prevProcTicks.value(pid);
                if (dt > 0) pct = (dt * 100.0) / dTotal;
            }
            if (rssMb >= 2 || pct >= 0.5) {
                procs.append({name, pct, rssMb});
            }
        }
        m_prevProcTicks = nextProcTicks;

        std::sort(procs.begin(), procs.end(), [](const ProcEntry &a, const ProcEntry &b) {
            if (qAbs(a.cpuPct - b.cpuPct) > 0.4) return a.cpuPct > b.cpuPct;
            return a.rssMb > b.rssMb;
        });

        m_topProcesses.clear();
        for (int i = 0; i < qMin(5, procs.size()); ++i) {
            QVariantMap m;
            m["name"] = procs[i].name;
            m["cpu"] = QString::number(procs[i].cpuPct, 'f', 1) + "%";
            m["mem"] = QString::number(procs[i].rssMb) + " MB";
            m_topProcesses.append(m);
        }
    }

    QTimer *m_timer = nullptr;
    LiveBattery m_live;
    int m_cpuPercent = 0;
    int m_ramUsedMb = 0;
    int m_ramTotalMb = 0;
    QVariantList m_topProcesses;

    QString m_timeLeftText = "--";
    QString m_drainRateText = "--";
    QString m_lastChargeText = "Learning";
    QString m_nextChargeText = "--:--";
    QString m_avgDrain7dText = "--";
    QString m_estFullLifeText = "--";
    QString m_mtbcText = "Learning";
    QString m_drainedSinceChargeText = "";
    int m_sampleCount = 0;
    QVariantList m_historyPoints;

    int m_lowBatteryThreshold = 20;
    bool m_highDrainAlert = true;
    bool m_twoHourAlert = true;

    qint64 m_prevTotalCpu = 0;
    qint64 m_prevIdleCpu = 0;
    QHash<int, qint64> m_prevProcTicks;
};

int main(int argc, char *argv[])
{
    // Headless 30-minute background sampler mode (zero GUI / Wayland overhead!)
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLatin1(argv[i]) == "--sample") {
            QCoreApplication app(argc, argv);
            recordSampleAndCheckAlerts(true);
            return 0;
        }
    }

    qmlRegisterType<PowerMonitor>("org.asteroid.power", 1, 0, "PowerMonitor");
    return AsteroidApp::main(argc, argv);
}

#include "main.moc"
