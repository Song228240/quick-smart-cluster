#ifndef RUNTIMEMEMORYLOGGER_H
#define RUNTIMEMEMORYLOGGER_H

#include <QObject>
#include <QFile>
#include <QString>
#include <QTimer>

/*
 * @brief: 仅用系统命令 top 监控本进程：周期性执行 top -b -n 1 -p <pid>，解析进程行的 %CPU、%MEM、RES/VIRT/SHR 等写入 jsonl。
 *         适用于常见 Linux 桌面与 i.MX 等嵌入式根文件系统（需 PATH 中能找到 top，且支持批处理与 -p）。
 * @param: （类级别说明见各成员函数）
 * @retval: （类无返回值）
 */
class RuntimeMemoryLogger : public QObject
{
    Q_OBJECT
public:
    /*
     * @brief: 构造监控器，连接定时器到 onSample。
     * @param: parent — 建议传 QGuiApplication*，随应用退出自动析构。
     * @retval: （无）
     */
    explicit RuntimeMemoryLogger(QObject *parent = nullptr);

    /*
     * @brief: 清理 generated/ 下过旧日志，打开新的时间戳 .jsonl，按 intervalSeconds 定时采样。
     * @param: intervalSeconds — 采样间隔秒数；小于 1 则按 1 秒。
     * @retval: （无）
     */
    void start(int intervalSeconds = 2);

signals:
    /*
     * @brief: 后台线程跑完 top 后发出；由槽在 GUI 线程写文件，避免阻塞界面。
     */
    void topFinished(QString out, QString err, int code, int sampleIndex, qint64 nowMs, qint64 pid);

private slots:
    /*
     * @brief: 定时触发；仅投递后台任务，不在此处同步执行 top。
     */
    void onSample();

    /*
     * @brief: 在 GUI 线程接收 top 结果并写入 jsonl（与原先 onSample 后半段逻辑一致）。
     */
    void onTopFinished(QString out, QString err, int code, int sampleIndex, qint64 nowMs, qint64 pid);

private:
    /*
     * @brief: 在 generated/ 下创建 yyyyMMdd_HHmmss.jsonl 并打开写入。
     * @param: （无）
     * @retval: true 表示已打开可写。
     */
    bool openLogFile();

    /*
     * @brief: 同步运行 top -b -n 1 -p <pid>，读取 stdout/stderr。
     * @param: pid — 本进程号。
     * @param: outStdout — 输出，top 标准输出全文。
     * @param: outStderr — 输出，top 标准错误。
     * @retval: top 退出码；失败或超时为 -1。
     */
    int runTopBatch(qint64 pid, QString *outStdout, QString *outStderr);

    /*
     * @brief: 删除 generated/ 中早于「现在 − retainHours 小时」的 *.jsonl、*.json（按 mtime）。
     * @param: retainHours — 保留最近多少小时内的文件；小于 1 则不删。
     * @retval: （无）
     */
    void purgeOldGeneratedJsonLogs(int retainHours);

    /* start() 设为 QDir::currentPath()：在启动时工作目录下创建 generated/ */
    QString m_logBaseDir;
    QTimer m_timer;
    QFile m_file;
    qint64 m_epochStartMs = 0;
    int m_sampleIndex = 0;
};

#endif // RUNTIMEMEMORYLOGGER_H
