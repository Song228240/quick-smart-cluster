#include "runtimememorylogger.h"

/*
 * 每行 JSON 结构说明：
 *   sample — index, elapsed_ms, epoch_ms, utc_iso
 *   process — pid
 *   metrics — cpu_percent, mem_percent（来自 top 进程行；解析失败为 null）、res_raw/virt_raw/shr_raw、
 *             res_kib_approx/virt_kib_approx（由 RES/VIRT 字符串换算的近似 KiB，失败为 null）
 *   parse — top_row_ok, note
 *   top — program, arguments, exit_code, stdout, stderr
 */

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QProcess>
#include <QRegularExpression>
#include <QtConcurrent/QtConcurrent>
#include <QtGlobal>

namespace {

/*
 * @brief: 在 top -b 输出中查找首列 PID 等于 expectedPid 的表行，按常见列序解析（PID USER PR NI VIRT RES SHR S %CPU %MEM TIME+ COMMAND…）。
 * @param: stdoutText — top 标准输出。
 * @param: expectedPid — 必须与行首 PID 完全一致。
 * @param: outCpuPercent — 表头 %CPU；失败为 NaN。
 * @param: outMemPercent — 表头 %MEM；失败为 NaN。
 * @param: outResRaw — RES 列原文。
 * @param: outVirtRaw — VIRT 列原文。
 * @param: outShrRaw — SHR 列原文。
 * @param: outNote — 失败原因说明。
 * @retval: true 表示解析成功。
 */
bool parseTopProcessLine(const QString &stdoutText,
                         qint64 expectedPid,
                         double *outCpuPercent,
                         double *outMemPercent,
                         QString *outResRaw,
                         QString *outVirtRaw,
                         QString *outShrRaw,
                         QString *outNote)
{
    *outCpuPercent = qQNaN();
    *outMemPercent = qQNaN();
    outResRaw->clear();
    outVirtRaw->clear();
    outShrRaw->clear();
    outNote->clear();

    const QString expect = QString::number(expectedPid);
    const QStringList lines = stdoutText.split(QLatin1Char('\n'));

    for (const QString &lineRaw : lines) {
        const QString line = lineRaw.trimmed();
        if (line.isEmpty())
            continue;

        const QStringList parts = line.split(QRegularExpression(QStringLiteral("\\s+")),
                                             QString::SkipEmptyParts);
        if (parts.isEmpty() || parts[0] != expect)
            continue;

        if (parts.size() < 12) {
            *outNote = QStringLiteral("too_few_fields:%1").arg(parts.size());
            return false;
        }

        *outVirtRaw = parts[4];
        *outResRaw = parts[5];
        *outShrRaw = parts[6];

        QString cpuTok = parts[8];
        QString memTok = parts[9];
        cpuTok.replace(QLatin1Char(','), QLatin1Char('.'));
        memTok.replace(QLatin1Char(','), QLatin1Char('.'));

        bool cok = false;
        bool mok = false;
        *outCpuPercent = cpuTok.toDouble(&cok);
        *outMemPercent = memTok.toDouble(&mok);
        if (!cok)
            *outCpuPercent = qQNaN();
        if (!mok)
            *outMemPercent = qQNaN();
        return true;
    }

    *outNote = QStringLiteral("no_matching_process_line");
    return false;
}

/*
 * @brief: 将 top 中 RES/VIRT 单元格（纯数字 KiB 或带 m/g 后缀）换算为近似 KiB。
 * @param: cell — 单元格字符串。
 * @param: ok — 是否换算成功。
 * @retval: 近似 KiB。
 */
qint64 topMemoryCellToApproxKib(const QString &cell, bool *ok)
{
    *ok = false;
    QString s = cell.trimmed().toLower();
    if (s.isEmpty())
        return 0;

    double mult = 1.0;
    if (s.endsWith(QLatin1String("gib"))) {
        s.chop(3);
        mult = 1024.0 * 1024.0;
    } else if (s.endsWith(QLatin1String("mib"))) {
        s.chop(3);
        mult = 1024.0;
    } else if (s.endsWith(QLatin1String("kib"))) {
        s.chop(3);
        mult = 1.0;
    } else if (s.endsWith(QLatin1Char('g'))) {
        s.chop(1);
        mult = 1024.0 * 1024.0;
    } else if (s.endsWith(QLatin1Char('m'))) {
        s.chop(1);
        mult = 1024.0;
    } else if (s.endsWith(QLatin1Char('k'))) {
        s.chop(1);
        mult = 1.0;
    }

    bool dok = false;
    const double v = s.toDouble(&dok);
    if (!dok)
        return 0;
    *ok = true;
    return static_cast<qint64>(v * mult + 0.5);
}

} // namespace

/*
 * @brief: 见头文件。
 * @param: parent — Qt 父对象。
 * @retval: （无）
 */
RuntimeMemoryLogger::RuntimeMemoryLogger(QObject *parent)
    : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &RuntimeMemoryLogger::onSample);
    /*
     * @brief: top 在后台线程跑完后，用队列连接回到 GUI 线程写文件，避免 waitForFinished 卡住界面。
     */
    connect(this, &RuntimeMemoryLogger::topFinished, this, &RuntimeMemoryLogger::onTopFinished, Qt::QueuedConnection);
}

/*
 * @brief: 重置采样计数；purgeOldGeneratedJsonLogs(2)；打开新 jsonl；启动定时器。
 * @param: intervalSeconds — 间隔秒数，小于 1 当 1。
 * @retval: （无）
 */
void RuntimeMemoryLogger::start(int intervalSeconds)
{
    m_logBaseDir = QDir::cleanPath(QDir::currentPath());

    m_epochStartMs = QDateTime::currentMSecsSinceEpoch();
    m_sampleIndex = 0;

    purgeOldGeneratedJsonLogs(2);

    if (!openLogFile()) {
        qWarning() << "RuntimeMemoryLogger: 无法创建或打开 jsonl，已禁用定时采样。检查目录是否可写:"
                   << (m_logBaseDir + QLatin1String("/generated"));
        return;
    }

    qInfo() << "RuntimeMemoryLogger: 已启动，日志文件:" << m_file.fileName()
            << "间隔" << (intervalSeconds < 1 ? 1 : intervalSeconds) << "秒";

    const int sec = intervalSeconds < 1 ? 1 : intervalSeconds;
    m_timer.start(sec * 1000);
}

/*
 * @brief: 按 mtime 删除 generated/ 下过期的 *.jsonl、*.json。
 * @param: retainHours — 保留最近多少小时内的文件。
 * @retval: （无）
 */
void RuntimeMemoryLogger::purgeOldGeneratedJsonLogs(int retainHours)
{
    if (retainHours < 1)
        return;

    QDir dir(m_logBaseDir + QLatin1String("/generated"));
    if (!dir.exists())
        return;

    const QDateTime cutoff = QDateTime::currentDateTime().addSecs(-retainHours * 3600);
    const QStringList patterns = {QStringLiteral("*.jsonl"), QStringLiteral("*.json")};
    for (const QString &pattern : patterns) {
        const QStringList names = dir.entryList(QStringList(pattern),
                                                QDir::Files | QDir::NoDotAndDotDot);
        for (const QString &name : names) {
            const QString path = dir.filePath(name);
            const QFileInfo fi(path);
            if (!fi.isFile())
                continue;
            if (fi.lastModified() < cutoff)
                QFile::remove(path);
        }
    }
}

/*
 * @brief: 创建并打开 generated/yyyyMMdd_HHmmss.jsonl。
 * @param: （无）
 * @retval: true 表示 m_file 已可写。
 */
bool RuntimeMemoryLogger::openLogFile()
{
    if (m_file.isOpen())
        return true;

    QDir root(m_logBaseDir);
    const QString gen = QStringLiteral("generated");
    if (!root.mkpath(gen)) {
        qWarning() << "RuntimeMemoryLogger: mkpath 失败:" << root.filePath(gen);
        return false;
    }

    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString path = root.filePath(gen + QLatin1Char('/') + stamp + QStringLiteral(".jsonl"));
    m_file.setFileName(path);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "RuntimeMemoryLogger: 打开文件失败:" << path << m_file.errorString();
        return false;
    }

    m_file.flush();
    return true;
}

/*
 * @brief: 运行 top -b -n 1 -p pid，最多等待 8 秒。
 * @param: pid — 目标进程。
 * @param: outStdout — 标准输出。
 * @param: outStderr — 标准错误。
 * @retval: 退出码或 -1。
 */
int RuntimeMemoryLogger::runTopBatch(qint64 pid, QString *outStdout, QString *outStderr)
{
    QProcess proc;
    proc.setProgram(QStringLiteral("top"));
    proc.setArguments(QStringList()
                      << QStringLiteral("-b")
                      << QStringLiteral("-n") << QStringLiteral("1")
                      << QStringLiteral("-p") << QString::number(pid));

    proc.start();
    if (!proc.waitForFinished(8000)) {
        proc.kill();
        *outStdout = QString();
        *outStderr = QStringLiteral("waitForFinished timeout (8s)");
        return -1;
    }
    *outStdout = QString::fromLocal8Bit(proc.readAllStandardOutput());
    *outStderr = QString::fromLocal8Bit(proc.readAllStandardError());
    return proc.exitCode();
}

/*
 * @brief: 仅投递 QtConcurrent 任务；不在 GUI 线程同步执行 top（否则会周期性卡界面）。
 */
void RuntimeMemoryLogger::onSample()
{
    if (!m_file.isOpen() && !openLogFile())
        return;

    QCoreApplication *core = QCoreApplication::instance();
    if (!core)
        return;

    ++m_sampleIndex;
    const qint64 pid = static_cast<qint64>(core->applicationPid());
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const int idx = m_sampleIndex;

    QtConcurrent::run([this, pid, idx, nowMs]() {
        QString out, err;
        const int code = runTopBatch(pid, &out, &err);
        emit topFinished(out, err, code, idx, nowMs, pid);
    });
}

/*
 * @brief: runTopBatch → parseTopProcessLine，仅用 top 结果填 metrics，再写入一行 JSON（须在 GUI 线程执行）。
 */
void RuntimeMemoryLogger::onTopFinished(QString out, QString err, int code, int sampleIndex, qint64 nowMs, qint64 pid)
{
    const qint64 elapsed = nowMs - m_epochStartMs;
    const QString utc = QDateTime::fromMSecsSinceEpoch(nowMs).toString(Qt::ISODateWithMs);

    double cpuPct = qQNaN();
    double memPct = qQNaN();
    QString resRaw;
    QString virtRaw;
    QString shrRaw;
    QString parseNote;
    const bool parsed = parseTopProcessLine(out, pid, &cpuPct, &memPct, &resRaw, &virtRaw, &shrRaw, &parseNote);

    bool resKibOk = false;
    const qint64 resKib = topMemoryCellToApproxKib(resRaw, &resKibOk);
    bool virtKibOk = false;
    const qint64 virtKib = topMemoryCellToApproxKib(virtRaw, &virtKibOk);

    QJsonObject metrics;
    if (parsed && !qIsNaN(cpuPct))
        metrics.insert(QStringLiteral("cpu_percent"), cpuPct);
    else
        metrics.insert(QStringLiteral("cpu_percent"), QJsonValue(QJsonValue::Null));

    if (parsed && !qIsNaN(memPct))
        metrics.insert(QStringLiteral("mem_percent"), memPct);
    else
        metrics.insert(QStringLiteral("mem_percent"), QJsonValue(QJsonValue::Null));

    metrics.insert(QStringLiteral("res_raw"), resRaw);
    metrics.insert(QStringLiteral("virt_raw"), virtRaw);
    metrics.insert(QStringLiteral("shr_raw"), shrRaw);

    if (resKibOk)
        metrics.insert(QStringLiteral("res_kib_approx"), resKib);
    else
        metrics.insert(QStringLiteral("res_kib_approx"), QJsonValue(QJsonValue::Null));

    if (virtKibOk)
        metrics.insert(QStringLiteral("virt_kib_approx"), virtKib);
    else
        metrics.insert(QStringLiteral("virt_kib_approx"), QJsonValue(QJsonValue::Null));

    QJsonObject sample;
    sample.insert(QStringLiteral("index"), sampleIndex);
    sample.insert(QStringLiteral("elapsed_ms"), elapsed);
    sample.insert(QStringLiteral("epoch_ms"), nowMs);
    sample.insert(QStringLiteral("utc_iso"), utc);

    QJsonObject process;
    process.insert(QStringLiteral("pid"), pid);

    QJsonObject parse;
    parse.insert(QStringLiteral("top_row_ok"), parsed);
    parse.insert(QStringLiteral("note"), parseNote);

    QJsonObject top;
    top.insert(QStringLiteral("program"), QStringLiteral("top"));
    top.insert(QStringLiteral("arguments"), QStringLiteral("-b -n 1 -p %1").arg(pid));
    top.insert(QStringLiteral("exit_code"), code);
    top.insert(QStringLiteral("stdout"), out);
    top.insert(QStringLiteral("stderr"), err);

    QJsonObject row;
    row.insert(QStringLiteral("sample"), sample);
    row.insert(QStringLiteral("process"), process);
    row.insert(QStringLiteral("metrics"), metrics);
    row.insert(QStringLiteral("parse"), parse);
    row.insert(QStringLiteral("top"), top);

    const QJsonDocument doc(row);
    m_file.write(doc.toJson(QJsonDocument::Compact));
    m_file.write(QByteArrayLiteral("\n"));
    m_file.flush();
}
