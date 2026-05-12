#ifndef QSC_DEBUG_NDJSON_H
#define QSC_DEBUG_NDJSON_H

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QString>

/*
 * @brief: Debug 会话 NDJSON 日志路径解析（嵌入式 IMX 上无宿主机 /home/.../.cursor，不可写固定路径）。
 * @retval: 绝对或相对路径字符串。
 * @note:
 *   - 优先环境变量 QSC_DEBUG_LOG_PATH（完整文件路径，例如 /run/user/0/qsc.ndjson 或 U 盘挂载路径）。
 *   - 否则用 QStandardPaths::TempLocation（常见为 /tmp）下文件名 qsc-debug-4cb5fb.ndjson。
 *   - 若 Temp 不可用则用 applicationDirPath()，再否则当前目录相对名。
 */
inline QString qscDebugNdjsonLogFilePath()
{
    const QByteArray env = qgetenv("QSC_DEBUG_LOG_PATH");
    if (!env.isEmpty())
        return QString::fromLocal8Bit(env);

    const QString tmp = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    if (!tmp.isEmpty())
        return tmp + QStringLiteral("/qsc-debug-4cb5fb.ndjson");

    if (QCoreApplication::instance() != nullptr) {
        return QCoreApplication::applicationDirPath()
            + QStringLiteral("/qsc-debug-4cb5fb.ndjson");
    }

    return QStringLiteral("qsc-debug-4cb5fb.ndjson");
}

/*
 * @brief: 追加一行 NDJSON（内部创建上级目录）；打开失败时仅首次 qWarning，便于串口/console 排查权限问题。
 * @param: root — 已组装好的单行 JSON 对象。
 * @retval: （无）
 */
inline void qscDebugNdjsonAppend(const QJsonObject &root)
{
    const QString path = qscDebugNdjsonLogFilePath();
    const QFileInfo fi(path);
    if (!QDir().mkpath(fi.absolutePath())) {
        static bool s_mkpathWarned = false;
        if (!s_mkpathWarned) {
            s_mkpathWarned = true;
            qWarning() << "[QSC debug log] mkpath failed:" << fi.absolutePath();
        }
        return;
    }

    QFile f(path);
    if (!f.open(QIODevice::Append | QIODevice::Text)) {
        static bool s_openWarned = false;
        if (!s_openWarned) {
            s_openWarned = true;
            qWarning() << "[QSC debug log] open failed:" << path << f.errorString()
                       << "; set QSC_DEBUG_LOG_PATH to a writable file.";
        }
        return;
    }

    f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    f.write("\n", 1);
}

/*
 * @brief: 写入一条 agent 调试记录（会话 ID 固定 4cb5fb，与 Cursor debug 会话对齐）。
 * @param: hypothesisId — 假设编号字符串，来源调试计划。
 * @param: location — 代码位置简述。
 * @param: message — 简短说明。
 * @param: data — 结构化字段。
 * @retval: （无）
 */
inline void qscAgentLogNdjson(const char *hypothesisId, const char *location, const QString &message,
                              const QJsonObject &data)
{
    QJsonObject root;
    root.insert(QStringLiteral("sessionId"), QStringLiteral("4cb5fb"));
    root.insert(QStringLiteral("hypothesisId"), QString::fromUtf8(hypothesisId));
    root.insert(QStringLiteral("location"), QString::fromUtf8(location));
    root.insert(QStringLiteral("message"), message);
    root.insert(QStringLiteral("data"), data);
    root.insert(QStringLiteral("timestamp"),
                static_cast<double>(QDateTime::currentMSecsSinceEpoch()));
    qscDebugNdjsonAppend(root);
}

#endif // QSC_DEBUG_NDJSON_H
