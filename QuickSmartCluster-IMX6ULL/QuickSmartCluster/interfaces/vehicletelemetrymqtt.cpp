#include "vehicletelemetrymqtt.h"

#include "amaplocationweatherclient.h"
#include "speedmanager.h"
#include "canbusmanager.h"
#include "canprotocol.h"

#if defined(QSC_WITH_QT_MQTT)
#include <QtMqtt/QMqttClient>
/*
 * @brief: publish() 的参数类型为 QMqttTopicName；此处显式包含头文件，便于用 QMqttTopicName(topic) 包装主题字符串。
 */
#include <QtMqtt/QMqttTopicName>
#endif
#include <QTimer>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonDocument>
#include <QtMath>
#include <QDebug>

#if defined(QSC_WITH_QT_MQTT)
namespace {

/*
 * @brief: 读环境变量；若未设置则退回 def。
 * @param: var — 环境变量名（ASCII）。
 * @param: def — 默认 QString。
 * @retval: 最终用于配置的有效字符串。
 */
QString envOrDefault(const char *var, const QString &def)
{
    const QByteArray v = qgetenv(var);
    if (v.isEmpty()) {
        return def;
    }
    return QString::fromUtf8(v);
}

} // namespace

/*
 * @brief: 把 QMqttClient::ClientState 转成可读英文字符串，只给 qDebug 用，新手看日志时能直接读懂「正在连 / 已连」。
 * @param: s — stateChanged 信号里带来的客户端状态枚举值。
 * @retval: 静态 C 字符串，勿 free；未知枚举时返回 "Unknown"。
 */
static const char *mqttClientStateName(QMqttClient::ClientState s)
{
    switch (s) {
    case QMqttClient::Disconnected:
        return "Disconnected";
    case QMqttClient::Connecting:
        return "Connecting";
    case QMqttClient::Connected:
        return "Connected";
    default:
        return "Unknown";
    }
}

#endif

VehicleTelemetryMqtt::VehicleTelemetryMqtt(QObject *parent,
                                           AmapLocationWeatherClient *amap,
                                           SpeedManager *speed,
                                           CanBusManager *canBus)
    : QObject(parent)
    , m_mqtt(nullptr)
    , m_amap(amap)
    , m_speed(speed)
    , m_canBus(canBus)
    , m_snapshotTimer(new QTimer(this))
    , m_watchdogTimer(new QTimer(this))
    , m_topicPrefix(QStringLiteral("vehicle/qsc"))
    , m_vehicleId(QStringLiteral("imx6ull"))
    , m_pedalTimeoutMs(400)
    , m_snapshotIntervalMs(5000)
    , m_lastPedalEpochMs(0)
    , m_prevAirbagCanOn(false)
    , m_airbagDeployedLatched(false)
    , m_staleCommEventNotified(false)
    , m_started(false)
{
#if defined(QSC_WITH_QT_MQTT)
    /*
     * @brief: 对象一创建就打印：表示**当前可执行文件在编译时是否链进了 Qt MQTT**（与后面是否连上 Broker 是两件事）。
     */
    qDebug() << "[VehicleTelemetryMQTT] *** compile: Qt MQTT module IS linked (QSC_WITH_QT_MQTT). ***";
#else
    qDebug() << "[VehicleTelemetryMQTT] *** compile: Qt MQTT module NOT linked (no QSC_WITH_QT_MQTT). ***";
#endif
}

VehicleTelemetryMqtt::~VehicleTelemetryMqtt() = default;

void VehicleTelemetryMqtt::startIfEnabled()
{
#if !defined(QSC_WITH_QT_MQTT)
    /*
     * @brief: 本机未链入 Qt MQTT 时整条遥测链路不可用；用 qDebug 便于在控制台一眼区分「未编译进」与「连不上 Broker」。
     */
    if (qEnvironmentVariableIntValue("QSC_ENABLE_MQTT") == 1) {
        qWarning() << "VehicleTelemetryMqtt: QSC_ENABLE_MQTT=1 but this build has no Qt MQTT module "
                      "(install libqt5mqtt5 / qt6mqtt or use an SDK that provides qt_lib_mqtt).";
        qDebug() << "[VehicleTelemetryMQTT] build without QSC_WITH_QT_MQTT — no send path; qmake qtHaveModule(mqtt) was false.";
    }
    return;
#else
    /*
     * @brief: 只有显式打开开关才启用外连 MQTT，避免开发机误连生产 Broker。
     */
    if (qEnvironmentVariableIntValue("QSC_ENABLE_MQTT") != 1) {
        qInfo() << "VehicleTelemetryMqtt: disabled (export QSC_ENABLE_MQTT=1 to publish).";
        qDebug() << "[VehicleTelemetryMQTT] runtime: QMqttClient not started "
                     "(set QSC_ENABLE_MQTT=1 to connect broker). MQTT binary support is OK.";
        return;
    }

    if (m_started) {
        return;
    }
    m_started = true;

    /*
     * @brief: 环境变量已打开遥测开关，下面会创建 QMqttClient 并异步连 Broker。
     */
    qDebug() << "[VehicleTelemetryMQTT] *** runtime: starting MQTT client (QSC_ENABLE_MQTT=1) ***";

    m_topicPrefix = envOrDefault("QSC_MQTT_TOPIC_PREFIX", QStringLiteral("vehicle/qsc"));
    m_vehicleId = envOrDefault("QSC_MQTT_VEHICLE_ID", QStringLiteral("imx6ull"));

    const int tMs = qEnvironmentVariableIntValue("QSC_STM32_CAN_TIMEOUT_MS");
    m_pedalTimeoutMs = (tMs > 0) ? tMs : 400;

    const int snapMs = qEnvironmentVariableIntValue("QSC_TELEMETRY_INTERVAL_MS");
    m_snapshotIntervalMs = (snapMs > 0) ? snapMs : 5000;

    m_mqtt = new QMqttClient(this);
    qDebug() << "[VehicleTelemetryMQTT] QMqttClient object allocated OK (this =" << reinterpret_cast<quintptr>(m_mqtt) << ").";

    /*
     * @brief: 未设置 QSC_MQTT_HOST 时默认连 **HiveMQ 公网测试 Broker**（免费、免账号，适合先验证上报）。
     * @note: 数据非私密，且与他人 Topic 可能冲突；联调后请改 QSC_MQTT_HOST 指向自建/内网 Broker，
     *        并务必把 QSC_MQTT_VEHICLE_ID 设为全局唯一（例如板子序列号或主机名）。
     */
    const QString host = envOrDefault("QSC_MQTT_HOST", QStringLiteral("broker.hivemq.com"));
    int port = qEnvironmentVariableIntValue("QSC_MQTT_PORT");
    if (port <= 0) {
        port = 1883;
    }

    m_mqtt->setHostname(host);
    m_mqtt->setPort(static_cast<quint16>(port));

    const QString user = QString::fromUtf8(qgetenv("QSC_MQTT_USER"));
    const QString pass = QString::fromUtf8(qgetenv("QSC_MQTT_PASSWORD"));
    if (!user.isEmpty()) {
        m_mqtt->setUsername(user);
        m_mqtt->setPassword(pass);
    }

    QObject::connect(m_mqtt, &QMqttClient::connected, this, &VehicleTelemetryMqtt::onMqttConnected);
    /*
     * @brief: 状态机变化时打 qDebug，便于区分「正在连 / 已连 / 断开」。旧版 QtMqtt 无 errorString()，只打 error 枚举值。
     */
    QObject::connect(m_mqtt, &QMqttClient::stateChanged, this, [this](QMqttClient::ClientState state) {
        qDebug() << "[VehicleTelemetryMQTT] stateChanged:" << mqttClientStateName(state)
                 << "enum=" << static_cast<int>(state)
                 << "clientErrorEnum=" << static_cast<int>(m_mqtt->error());
        if (state == QMqttClient::Connected) {
            qDebug() << "[VehicleTelemetryMQTT] *** MQTT transport: CONNECTED (handshake OK, ready to publish) ***";
        }
    });
    /*
     * @brief: 监听连接错误。注意：部分 Qt5 工具链里 `QMqttClient::error` 是 **getter**（`error() const`），
     *         若用 `&QMqttClient::error` 会误解析到该 getter 导致 connect 模板推断失败；应连接 **errorChanged** 信号。
     * @param: e — MQTT 客户端错误枚举，由 Qt MQTT 在故障或协议错误时发出。
     */
    QObject::connect(m_mqtt, &QMqttClient::errorChanged, this, [](QMqttClient::ClientError e) {
        qWarning() << "VehicleTelemetryMQTT: errorChanged enum =" << static_cast<int>(e);
        qDebug() << "[VehicleTelemetryMQTT] errorChanged enum =" << static_cast<int>(e);
    });
    QObject::connect(m_mqtt, &QMqttClient::disconnected, this, [this]() {
        qDebug() << "[VehicleTelemetryMQTT] disconnected, clientErrorEnum =" << static_cast<int>(m_mqtt->error());
    });

    QObject::connect(m_snapshotTimer, &QTimer::timeout, this, &VehicleTelemetryMqtt::publishPeriodicSnapshot);
    m_snapshotTimer->start(m_snapshotIntervalMs);

    QObject::connect(m_watchdogTimer, &QTimer::timeout, this, &VehicleTelemetryMqtt::evaluateStm32LinkWatchdog);
    m_watchdogTimer->start(100);

    qInfo() << "VehicleTelemetryMqtt: connecting MQTT to" << host << "port" << port
            << "topics" << (m_topicPrefix + QLatin1Char('/') + m_vehicleId);
    qDebug() << "[VehicleTelemetryMQTT] connectToHost()" << host << port << "vehicleId=" << m_vehicleId
             << "prefix=" << m_topicPrefix << "intervalMs=" << m_snapshotIntervalMs;
    /*
     * @brief: 发起异步连接；成功与否看随后 stateChanged 是否到 Connected。
     */
    m_mqtt->connectToHost();
    qDebug() << "[VehicleTelemetryMQTT] connectToHost() called; wait for stateChanged -> Connecting -> Connected.";
#endif
}

void VehicleTelemetryMqtt::ingestCanFrame(quint32 frameId, const QByteArray &payload)
{
    switch (frameId) {
    case QSC_CAN_ID_BRAKE:
    case QSC_CAN_ID_THROTTLE:
        /*
         * @brief: STM32 以 0x200/0x201 周期快照作为「还活着」的证据，刷新最后到达时刻。
         */
        m_lastPedalEpochMs = QDateTime::currentMSecsSinceEpoch();
        break;
    case QSC_CAN_ID_AIRBAG: {
        const bool on = QscCanProtocol::turnEventIsOn(payload);
        /*
         * @brief: 仅在 CAN 载荷从关→开边沿上报一次事件，对应台架「气囊弹开」瞬间。
         */
        if (on && !m_prevAirbagCanOn) {
            publishEventJson(QStringLiteral("airbag_deploy_sim"));
        }
        m_prevAirbagCanOn = on;
        if (on) {
            m_airbagDeployedLatched = true;
        }
        break;
    }
    default:
        break;
    }
}

void VehicleTelemetryMqtt::onCanSocketConnectionChanged()
{
    evaluateStm32LinkWatchdog();
}

void VehicleTelemetryMqtt::publishPeriodicSnapshot()
{
#if !defined(QSC_WITH_QT_MQTT)
    return;
#else
    if (!m_mqtt) {
        return;
    }
    if (m_mqtt->state() != QMqttClient::Connected) {
        /*
         * @brief: 未连上 Broker 时无法入队 PUBLISH；周期性打一行便于确认「定时器在跑但 MQTT 未就绪」。
         */
        qDebug() << "[VehicleTelemetryMQTT] snapshot skipped (not connected) state=" << static_cast<int>(m_mqtt->state())
                 << "clientErrorEnum=" << static_cast<int>(m_mqtt->error());
        return;
    }
    const QByteArray json = buildSnapshotJson();
    publishTo(QStringLiteral("telemetry/snapshot"), json, 0);
#endif
}

void VehicleTelemetryMqtt::evaluateStm32LinkWatchdog()
{
#if !defined(QSC_WITH_QT_MQTT)
    return;
#else
    if (!m_mqtt || m_mqtt->state() != QMqttClient::Connected) {
        return;
    }

    const bool linkOk = [&]() -> bool {
        if (!m_canBus || !m_canBus->isConnected()) {
            return false;
        }
        if (m_lastPedalEpochMs <= 0) {
            return false;
        }
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        return (now - m_lastPedalEpochMs) <= static_cast<qint64>(m_pedalTimeoutMs);
    }();

    if (!linkOk) {
        if (!m_staleCommEventNotified) {
            /*
             * @brief: 仅在第一次进入「超时/未连接」状态时推事件，恢复后允许再次告警。
             */
            publishEventJson(QStringLiteral("stm32_can_timeout"));
            m_staleCommEventNotified = true;
        }
    } else {
        m_staleCommEventNotified = false;
    }
#endif
}

void VehicleTelemetryMqtt::onMqttConnected()
{
#if defined(QSC_WITH_QT_MQTT)
    qInfo() << "VehicleTelemetryMqtt: MQTT connected.";
    qDebug() << "[VehicleTelemetryMQTT] signal connected(): broker session up; snapshots every"
             << m_snapshotIntervalMs << "ms on topic prefix"
             << (m_topicPrefix + QLatin1Char('/') + m_vehicleId);
#endif
}

QByteArray VehicleTelemetryMqtt::buildSnapshotJson() const
{
    QJsonObject o;
    o[QStringLiteral("ts_ms")] = QDateTime::currentMSecsSinceEpoch();
    o[QStringLiteral("latitude")] = m_amap->latitude();
    o[QStringLiteral("longitude")] = m_amap->longitude();
    o[QStringLiteral("gps_valid")] = !isDefaultDemoCoordinate();
    o[QStringLiteral("speed_kmh")] = m_speed->currentSpeed();
    o[QStringLiteral("airbag_deployed")] = m_airbagDeployedLatched;

    bool stm32Ok = false;
    if (m_canBus && m_canBus->isConnected() && m_lastPedalEpochMs > 0) {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        stm32Ok = (now - m_lastPedalEpochMs) <= static_cast<qint64>(m_pedalTimeoutMs);
    }

    o[QStringLiteral("stm32_can_ok")] = stm32Ok;
    o[QStringLiteral("can_socket_connected")] = m_canBus ? m_canBus->isConnected() : false;

    const QJsonDocument doc(o);
    return doc.toJson(QJsonDocument::Compact);
}

void VehicleTelemetryMqtt::publishEventJson(const QString &type)
{
#if !defined(QSC_WITH_QT_MQTT)
    Q_UNUSED(type);
    return;
#else
    if (!m_mqtt || m_mqtt->state() != QMqttClient::Connected) {
        qWarning() << "VehicleTelemetryMqtt: skip event (no MQTT):" << type;
        qDebug() << "[VehicleTelemetryMQTT] event skipped type=" << type
                 << "connected=" << (m_mqtt && m_mqtt->state() == QMqttClient::Connected)
                 << "state=" << (m_mqtt ? static_cast<int>(m_mqtt->state()) : -1);
        return;
    }
    QJsonObject o;
    o[QStringLiteral("type")] = type;
    o[QStringLiteral("ts_ms")] = QDateTime::currentMSecsSinceEpoch();
    const QJsonDocument doc(o);
    publishTo(QStringLiteral("events"), doc.toJson(QJsonDocument::Compact), 1);
#endif
}

void VehicleTelemetryMqtt::publishTo(const QString &subTopicSuffix, const QByteArray &json, quint8 qos)
{
#if !defined(QSC_WITH_QT_MQTT)
    Q_UNUSED(subTopicSuffix);
    Q_UNUSED(json);
    Q_UNUSED(qos);
    return;
#else
    if (!m_mqtt) {
        return;
    }
    const QString topic = m_topicPrefix + QLatin1Char('/') + m_vehicleId + QLatin1Char('/') + subTopicSuffix;
    /*
     * @brief: 根据 Qt MQTT 源码（QMqttConnection::sendControlPublish）：**失败时 publish 返回 -1**；
     *         QoS 大于 0 时成功返回非零内部报文 ID；**QoS=0 时 MQTT 报文本来就不带 Packet Identifier，
     *         Qt 内部 identifier 一直是 0，成功写入传输层后返回值也是 0**。
     *         若误把「返回 0」当成失败，会出现「已连接却句句 QUEUE FAILED」的假告警。
     * @param: topic — 已通过 prefix + vehicleId + subTopicSuffix 拼好的完整主题名。
     * @note: 是否真正到达 Broker 仍取决于网络；可调 Qt 的 QMqttClient::messageSent（QoS 1/2）等进一步核对。
     */
    const qint32 pubId = m_mqtt->publish(QMqttTopicName(topic), json, qos);
    if (pubId < 0) {
        qWarning() << "[VehicleTelemetryMQTT] publish FAILED (Qt returned -1) topic=" << topic << "bytes=" << json.size()
                   << "qos=" << qos << "clientErrorEnum=" << static_cast<int>(m_mqtt->error());
    } else {
        qDebug() << "[VehicleTelemetryMQTT] publish ok topic=" << topic << "bytes=" << json.size() << "qos=" << qos
                 << "qtReturnId=" << pubId << "(QoS0 时 qtReturnId=0 为正常现象)";
    }
#endif
}

bool VehicleTelemetryMqtt::isDefaultDemoCoordinate() const
{
    const double eps = 1e-4;
    /*
     * @brief: 与 amaplocationweatherclient.h 默认演示坐标一致时认为「尚未接入真实定位」。
     */
    return (qAbs(m_amap->latitude() - 39.9042) < eps) && (qAbs(m_amap->longitude() - 116.4074) < eps);
}
