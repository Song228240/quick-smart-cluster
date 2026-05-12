#include "canbusmanager.h"

#include <QCanBus>
#include <QCanBusDevice>
#include <QCanBusFrame>
#include <QDebug>
#include <QElapsedTimer>
#include <QString>
#include <QThread>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QCanBusFrameId>
#endif

CanBusManager::CanBusManager(QObject *parent)
    : QObject(parent)
    , m_device(nullptr)
    , m_connected(false)
{
}

CanBusManager::~CanBusManager()
{
    stop();
}

bool CanBusManager::isConnected() const
{
    return m_connected;
}

void CanBusManager::attachDeviceSignals()
{
    if (!m_device) {
        return;
    }
    /*
     * @brief: 帧到达时由 Qt SerialBus 发出；此处统一在槽里读空队列，避免丢帧
     * @param: 无
     * @retval: 无
     */
    connect(m_device, &QCanBusDevice::framesReceived, this, &CanBusManager::onFramesReceived);
    connect(m_device, &QCanBusDevice::errorOccurred, this, [this](QCanBusDevice::CanBusError error) {
        qWarning() << "CAN error:" << error << m_device->errorString();
    });
}

bool CanBusManager::start(const QString &pluginName, const QString &interfaceName)
{
    stop();

    QString errorString;
    m_device = QCanBus::instance()->createDevice(pluginName, interfaceName, &errorString);
    if (!m_device) {
        qWarning() << "CAN createDevice failed:" << errorString << "plugin" << pluginName << "iface" << interfaceName;
        return false;
    }

    /*
     * @brief: SocketCAN 的波特率需在系统层通过 ip link set 命令配置
     *         Qt API 的 BitRateKey 在某些版本/插件中不被支持，此处注释掉以避免警告
     *         系统层配置示例: ip link set can0 type can bitrate 125000
     */
    // m_device->setConfigurationParameter(QCanBusDevice::BitRateKey, 125000);

#if QT_VERSION >= QT_VERSION_CHECK(5, 9, 0)
    /*
     * @brief: 关闭灵活数据速率（经典 CAN）；i.MX6ULL + 多数车载 MCU 场景为标准 CAN
     * @note: 若 Qt 版本较旧无此键，则依赖驱动默认
     */
    m_device->setConfigurationParameter(QCanBusDevice::CanFdKey, false);
#endif

    attachDeviceSignals();

    if (!m_device->connectDevice()) {
        qWarning() << "CAN connectDevice failed:" << m_device->errorString();
        delete m_device;
        m_device = nullptr;
        return false;
    }

    m_connected = true;
    emit connectionChanged();
    qInfo() << "CAN started:" << pluginName << interfaceName << "125000 bps";
    return true;
}

void CanBusManager::stop()
{
    if (m_device) {
        if (m_device->state() == QCanBusDevice::ConnectedState) {
            m_device->disconnectDevice();
        }
        delete m_device;
        m_device = nullptr;
    }
    if (m_connected) {
        m_connected = false;
        emit connectionChanged();
    }
}

bool CanBusManager::sendStandardFrame(quint32 id, const QByteArray &payload)
{
    if (!m_device || m_device->state() != QCanBusDevice::ConnectedState) {
        return false;
    }

    const quint32 stdId = id & 0x7FF;
    QByteArray data = payload.left(8);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QCanBusFrame frame(QCanBusFrameId(stdId), data);
#else
    QCanBusFrame frame(QCanBusFrame::DataFrame);
    frame.setFrameId(stdId);
    frame.setPayload(data);
#endif

    if (!frame.isValid()) {
        qWarning() << "CAN sendStandardFrame: invalid frame id" << stdId;
        return false;
    }

    const bool ok = m_device->writeFrame(frame);
    if (!ok) {
        qWarning() << "CAN writeFrame failed:" << m_device->errorString();
    }
    return ok;
}

void CanBusManager::onFramesReceived()
{
    if (!m_device) {
        return;
    }

    while (m_device->framesAvailable()) {
        const QCanBusFrame frame = m_device->readFrame();
        if (!frame.isValid()) {
            continue;
        }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        if (frame.frameType() != QCanBusFrame::DataFrame) {
            continue;
        }
        const quint32 fid = frame.frameId().toInteger();
#else
        if (frame.frameType() != QCanBusFrame::DataFrame) {
            continue;
        }
        const quint32 fid = frame.frameId() & 0x7FF;
#endif
        emit frameReceived(fid, frame.payload());
    }
}

bool CanBusManager::runStandaloneLoopbackSelfTest(const QString &interfaceName)
{
    QString errorString;
    QCanBusDevice *dev = QCanBus::instance()->createDevice(QStringLiteral("socketcan"), interfaceName, &errorString);
    if (!dev) {
        qWarning() << "CAN self-test: createDevice failed:" << errorString;
        return false;
    }

    dev->setConfigurationParameter(QCanBusDevice::BitRateKey, 125000);
#if QT_VERSION >= QT_VERSION_CHECK(5, 8, 0)
    dev->setConfigurationParameter(QCanBusDevice::LoopbackKey, true);
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 9, 0)
    dev->setConfigurationParameter(QCanBusDevice::CanFdKey, false);
#endif

    if (!dev->connectDevice()) {
        qWarning() << "CAN self-test: connectDevice failed:" << dev->errorString();
        delete dev;
        return false;
    }

    const QByteArray txPayload = QByteArrayLiteral("\x11\x22\x33\x44\x55\x66\x77\x88");
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QCanBusFrame tx(QCanBusFrameId(0x7FF), txPayload);
#else
    QCanBusFrame tx(QCanBusFrame::DataFrame);
    tx.setFrameId(0x7FF);
    tx.setPayload(txPayload);
#endif

    if (!dev->writeFrame(tx)) {
        qWarning() << "CAN self-test: writeFrame failed:" << dev->errorString();
        dev->disconnectDevice();
        delete dev;
        return false;
    }

    QElapsedTimer timer;
    timer.start();
    bool ok = false;
    while (timer.elapsed() < 2000) {
        while (dev->framesAvailable()) {
            const QCanBusFrame rx = dev->readFrame();
            if (!rx.isValid() || rx.frameType() != QCanBusFrame::DataFrame) {
                continue;
            }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            const quint32 rid = rx.frameId().toInteger();
#else
            const quint32 rid = rx.frameId() & 0x7FF;
#endif
            if (rid == 0x7FF && rx.payload() == txPayload) {
                ok = true;
                break;
            }
        }
        if (ok) {
            break;
        }
        QThread::msleep(1);
    }

    dev->disconnectDevice();
    delete dev;

    if (!ok) {
        qWarning() << "CAN self-test: timeout or payload mismatch on" << interfaceName
                   << "(enable kernel loopback: ip link set <iface> type can bitrate 125000 loopback on)";
    }
    return ok;
}
