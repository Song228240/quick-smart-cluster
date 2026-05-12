#ifndef VEHICLETELEMETRYMQTT_H
#define VEHICLETELEMETRYMQTT_H

#include <QObject>
#include <QByteArray>
#include <QString>

class QMqttClient;
class AmapLocationWeatherClient;
class SpeedManager;
class CanBusManager;
class QTimer;

/*
 * @brief: 将车身相关状态经 MQTT 发往 Broker；**未设置 QSC_MQTT_HOST 时默认连公网 HiveMQ 测试机**（仅联调，见 startIfEnabled）。
 * @note: 仅在环境变量 QSC_ENABLE_MQTT=1 时连接；见 docs/IMX_MQTT_Telemetry_Integration.md。
 */
class VehicleTelemetryMqtt : public QObject
{
    Q_OBJECT

public:
    /*
     * @brief: 构造并挂到 QObject 树；不立即连网，需调用 startIfEnabled()。
     * @param: parent — Qt 父对象，一般为 QGuiApplication，用于随进程退出而析构。
     * @param: amap — 高德/坐标客户端指针，来源 main.cpp 中栈上对象，生命周期须覆盖本类。
     * @param: speed — 车速管理器，同上。
     * @param: canBus — CAN 管理器，用于判断是否 SocketCAN 已连接；同上。
     */
    explicit VehicleTelemetryMqtt(QObject *parent,
                                  AmapLocationWeatherClient *amap,
                                  SpeedManager *speed,
                                  CanBusManager *canBus);

    ~VehicleTelemetryMqtt() override;

    /*
     * @brief: 读取 QSC_ENABLE_MQTT 等环境变量；为 1 时创建 QMqttClient、启动定时器并 connectToHost。
     * @retval: 无；失败时 qWarning 打印原因。
     */
    void startIfEnabled();

    /*
     * @brief: 解析 CAN 一帧，更新踏板心跳时间戳、气囊状态；由 main.cpp 中 frameReceived 统一调用。
     * @param: frameId — 11bit 标准 ID，与 canbusmanager.h 中 QSC_CAN_ID_* 一致。
     * @param: payload — 数据帧载荷 0～8 字节。
     * @retval: 无。
     */
    Q_INVOKABLE void ingestCanFrame(quint32 frameId, const QByteArray &payload);

public slots:
    /*
     * @brief: 当 SocketCAN 连接/断开时由外部调用，用于瞬时刷新快照语义（可选，周期任务亦会读 connected）。
     * @retval: 无。
     */
    void onCanSocketConnectionChanged();

private slots:
    /*
     * @brief: 周期（默认 5 s）发布 telemetry JSON；含车速、坐标、气囊锁存、链路状态。
     * @retval: 无。
     */
    void publishPeriodicSnapshot();

    /*
     * @brief: 约 100 ms 检查一次「踏板心跳是否超时」，必要时向 events 发 stm32_can_timeout。
     * @retval: 无。
     */
    void evaluateStm32LinkWatchdog();

    /*
     * @brief: MQTT 连通后打一行日志，便于联调。
     * @retval: 无。
     */
    void onMqttConnected();

private:
    /*
     * @brief: 构造当前周期快照 JSON 字节；ts、gsp_valid 等与文档一致。
     * @retval: UTF-8 JSON，可直接作为 MQTT payload。
     */
    QByteArray buildSnapshotJson() const;

    /*
     * @brief: 向 {prefix}/{vehicle}/events 发布一条 JSON 事件，QoS 1。
     * @param: type — 事件类型字符串，例如 airbag_deploy_sim、stm32_can_timeout。
     * @retval: 无。
     */
    void publishEventJson(const QString &type);

    /*
     * @brief: 向相对路径子 topic 发布 payload；内部拼上 prefix 与 vehicle id。
     * @param: subTopicSuffix — 例如 telemetry/snapshot 或 events。
     * @param: json — 载荷字节。
     * @param: qos — MQTT QoS 0/1。
     * @retval: 无。
     */
    void publishTo(const QString &subTopicSuffix, const QByteArray &json, quint8 qos);

    /*
     * @brief: 判断当前坐标是否仍为天安门演示默认点（用于 gps_valid 启发式）。
     * @retval: true 表示与默认演示坐标重合，gps_valid 应标 false。
     */
    bool isDefaultDemoCoordinate() const;

    QMqttClient *m_mqtt;

    AmapLocationWeatherClient *m_amap;
    SpeedManager *m_speed;
    CanBusManager *m_canBus;

    QTimer *m_snapshotTimer;
    QTimer *m_watchdogTimer;

    QString m_topicPrefix;
    QString m_vehicleId;
    int m_pedalTimeoutMs;
    int m_snapshotIntervalMs;

    qint64 m_lastPedalEpochMs;

    bool m_prevAirbagCanOn;
    bool m_airbagDeployedLatched;

    bool m_staleCommEventNotified;

    bool m_started;
};

#endif // VEHICLETELEMETRYMQTT_H
