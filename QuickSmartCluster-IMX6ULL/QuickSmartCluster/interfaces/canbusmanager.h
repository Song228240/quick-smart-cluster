#ifndef CANBUSMANAGER_H
#define CANBUSMANAGER_H

#include <QObject>
#include <QByteArray>

class QCanBusDevice;

/*
 * 与 firmware/stm32f103/CAN.h、docs/CAN_Protocol.md 中定义保持一致：标准帧 ID，载荷 layout 见 canprotocol.h / 文档第 3 节。
 */
#define QSC_CAN_ID_LEFT_TURN    0x100  /* 左转向灯 */
#define QSC_CAN_ID_RIGHT_TURN   0x101  /* 右转向灯 */
#define QSC_CAN_ID_HAZARD       0x102  /* 双闪灯（危险报警灯） */
#define QSC_CAN_ID_AIRBAG       0x103  /* 气囊模拟事件（STM32 台架按键，载荷同转向灯 §3） */
#define QSC_CAN_ID_BRAKE        0x200  /* 刹车 */
#define QSC_CAN_ID_THROTTLE     0x201  /* 油门 */

/*
 * @brief: i.MX6ULL 等 Linux 板端 CAN 管理类，基于 Qt SerialBus 的 socketcan 插件对接内核 CAN 设备（如 can0）。
 *         硬件层行为见 NXP i.MX6ULL 参考手册 FlexCAN 章节；用户空间通过 SocketCAN 与驱动交互。
 * @note: 波特率固定与 STM32 侧一致 125 kbps，联调时需保证两端位时序一致且共地、终端电阻正确。
 */
class CanBusManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)

public:
    explicit CanBusManager(QObject *parent = nullptr);
    ~CanBusManager() override;

    /*
     * @brief: 当前是否已成功 connectDevice（SocketCAN 链路 up 且插件打开设备）
     * @retval: true 已连接；false 未连接
     */
    bool isConnected() const;

    /*
     * @brief: 使用 socketcan 插件连接指定接口（如 can0、vcan0），位速率 125000
     * @param: pluginName — 通常为 "socketcan"，来自 QCanBus 可用插件列表
     * @param: interfaceName — 内核接口名，如 can0；可通过环境变量 QSC_CAN_DEVICE 在 main 中传入
     * @retval: true 连接成功；false 失败（无插件、无权限、接口未配置等）
     */
    Q_INVOKABLE bool start(const QString &pluginName = QStringLiteral("socketcan"),
                           const QString &interfaceName = QStringLiteral("can0"));

    /*
     * @brief: 断开 CAN 设备并释放 QCanBusDevice
     * @retval: 无
     */
    Q_INVOKABLE void stop();

    /*
     * @brief: 发送一帧标准 ID 数据帧（11bit），载荷最多 8 字节，与 STM32 CAN_TransmitData 语义一致
     * @param: id — 标准帧 ID，0..0x7FF
     * @param: payload — 原始字节；长度超过 8 时截断为 8
     * @retval: true 已写入发送队列；false 未连接或写入失败
     */
    Q_INVOKABLE bool sendStandardFrame(quint32 id, const QByteArray &payload);

    /*
     * @brief: 不依赖应用内单例、独立创建 socketcan 设备并开启内核/驱动层回环，发送 0x7FF 测试帧并等待自收
     * @param: interfaceName — 如 can0；需接口已存在（ip link add / 板载驱动已加载）
     * @retval: true 自测通过；false 失败（无硬件、未开 loopback、权限不足等）
     * @note: 用于开发机 vcan 或板子上 `ip link set can0 type can bitrate 125000 loopback on` 后验证栈是否正常
     */
    static bool runStandaloneLoopbackSelfTest(const QString &interfaceName);

signals:
    void connectionChanged();
    /*
     * @brief: 收到一帧合法数据帧时发出（过滤掉错误帧等无效帧）
     * @param: frameId — 11bit 标准 ID
     * @param: payload — QCanBusFrame::payload() 原始字节（0～8）；踏板帧建议 QscCanProtocol::unpackPedalSnapshotLe。
     */
    void frameReceived(quint32 frameId, const QByteArray &payload);

private slots:
    /*
     * @brief: QCanBusDevice::framesReceived 的槽： drain readFrame 直到队列空
     * @retval: 无
     */
    void onFramesReceived();

private:
    /*
     * @brief: 连接 device 的信号、配置比特率 125k 与常用参数
     * @param: 无（使用成员 m_device）
     * @retval: 无
     */
    void attachDeviceSignals();

    QCanBusDevice *m_device;
    bool m_connected;
};

#endif // CANBUSMANAGER_H
