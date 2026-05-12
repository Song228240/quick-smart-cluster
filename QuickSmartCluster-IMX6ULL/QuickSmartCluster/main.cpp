#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QQmlContext>
#include <QSGRendererInterface>
#include <QProcess>
#include <QFile>
#include <QDebug>
#include <QVariant>
#include <QString>
#include <QByteArray>
#include <QCoreApplication>

#include "interfaces/apputils.h"
#include "interfaces/runtimememorylogger.h"
#include "interfaces/serialmanager.h"
#include "interfaces/canbusmanager.h"
#include "interfaces/canprotocol.h"
#include "interfaces/turnsignalmanager.h"
#include "interfaces/speedmanager.h"
#include "interfaces/powerconsumptionmanager.h"
#include "interfaces/amaplocationweatherclient.h"
#include "interfaces/vehicletelemetrymqtt.h"

#if defined(__arm__) || defined(__aarch64__)
#define QUICKSMART_CROSS_TARGET 1
#endif

#ifdef QUICKSMART_PROJECT_ROOT
static void maybeRunCrossBuildScript()
{
#if defined(QUICKSMART_CROSS_TARGET)
    // 板子上的可执行文件不触发宿主机交叉编译
    return;
#else
    // 桌面运行默认先执行交叉编译脚本；仅调界面时可设环境变量 QSC_SKIP_CROSS_BUILD=1
    if (qEnvironmentVariableIntValue("QSC_SKIP_CROSS_BUILD") == 1)
        return;

    const QString root = QStringLiteral(QUICKSMART_PROJECT_ROOT);
    const QString script = root + QLatin1String("/scripts/cross_build_imx6ull.py");
    if (!QFile::exists(script)) {
        qWarning() << "cross_build_imx6ull.py not found:" << script;
        return;
    }

    QProcess proc;
    proc.setProgram(QStringLiteral("python3"));
    proc.setArguments({script});
    proc.setWorkingDirectory(root);
    qInfo() << "Running cross_build_imx6ull.py before startup …";
    proc.start();
    if (!proc.waitForFinished(-1)) {
        qWarning() << "cross_build_imx6ull.py: wait failed or timeout";
        return;
    }
    if (proc.exitCode() != 0) {
        qWarning() << "cross_build_imx6ull.py failed, exit" << proc.exitCode()
                   << proc.readAllStandardError();
    }
#endif
}
#else
static void maybeRunCrossBuildScript() {}
#endif

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    /*
     * @brief: 可选启用 Qt Quick 的软件 OpenGL 光栅后端（须在构造 QGuiApplication 之前设置）。
     * @note: 嵌入式 EGL/GPU 与部分 Quick 场景图组合曾出现卡顿或异常；诊断时可设 QSC_USE_SOFTWARE_OPENGL=1 对比。
     */
    if (qEnvironmentVariableIntValue("QSC_USE_SOFTWARE_OPENGL") == 1)
        QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);

    maybeRunCrossBuildScript();

    QGuiApplication app(argc, argv);

#ifdef QUICKSMART_PROJECT_ROOT
    /*
     * @brief: 创建 RuntimeMemoryLogger：定时用 top -b -n 1 -p 监控本进程，将 sample/process/metrics/parse/top 写成一行 JSON（写入 generated 目录下的 jsonl 日志）。
     *         调界面时若仍觉顿，可设环境变量 QSC_DISABLE_MEMORY_LOG=1 完全关闭采样。
     * @param: &app — 父对象为应用程序，退出时自动销毁监控器。日志目录为启动时工作目录下的 generated/。
     * @retval: （无）
     */
    RuntimeMemoryLogger memoryLogger(&app);
    /*
     * @brief: 启动采样：清理过旧日志后，每隔 intervalSeconds 秒执行一次 top 并写入 jsonl（top 已在后台线程跑，不再阻塞 GUI）。
     * @param: 2 — 间隔秒数；原先在 GUI 线程同步 wait top，会约每 2s 卡一帧，易被误认为「每秒卡一下」。
     * @retval: （无）
     */
    if (qEnvironmentVariableIntValue("QSC_DISABLE_MEMORY_LOG") != 1)
        memoryLogger.start(2);
#endif

    QQmlApplicationEngine engine;
    const QUrl url(QStringLiteral("qrc:/main.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    BlurImageProvider* blur = new BlurImageProvider();

    engine.addImageProvider("blur", blur);

    engine.rootContext()->setContextProperty("BlurProvider", blur);

    /*
     * @brief: 仍向 QML 暴露 SerialMgr（车身灯光可见性与 OUT_ON 等信号绑定），但默认不在此处打开串口。
     * @note: 避免本进程占用 /dev/ttymxc2，便于你在其它程序或调试终端独占使用该串口。
     *        若仪表仍需串口协议控制灯光，可在 QML/C++ 中稍后手动调用 SerialMgr.start(port, baud)，或设环境变量等方式再接通。
     */
    SerialManager& serialMgr = SerialManager::getInstance();
    engine.rootContext()->setContextProperty("SerialMgr", &serialMgr);

    /*
     * @brief: 创建转向灯管理器，处理左转、右转、双闪灯的逻辑（互斥控制和闪烁效果）
     * @param: &app — 父对象为应用程序，退出时自动销毁
     * @note: 必须在 engine.load 之前创建并注册到 QML 上下文，否则 QML 中引用会报 null 错误
     */
    TurnSignalManager turnSignalMgr(&app);
    engine.rootContext()->setContextProperty(QStringLiteral("TurnSignalMgr"), &turnSignalMgr);

    /*
     * @brief: 创建车速管理器，处理油门/刹车报文，控制车速增减和惯性衰减
     * @param: &app — 父对象为应用程序，退出时自动销毁
     * @note: 提供 currentSpeed 和 speedProgress 属性供 QML 绑定
     */
    SpeedManager speedMgr(&app);
    engine.rootContext()->setContextProperty(QStringLiteral("SpeedMgr"), &speedMgr);

    /*
     * @brief: 瞬时功率（踏板仿真）；油门/刹车 CAN 驱动 EMA 后 kW，供右侧 AvgConsumptionCluster 曲线与大字绑定。
     */
    PowerConsumptionManager powerMgr(&app);
    engine.rootContext()->setContextProperty(QStringLiteral("PowerMgr"), &powerMgr);
    powerMgr.setVehicleSpeedKmh(speedMgr.currentSpeed());
    QObject::connect(&speedMgr, &SpeedManager::currentSpeedChanged, &powerMgr, [&speedMgr, &powerMgr]() {
        powerMgr.setVehicleSpeedKmh(speedMgr.currentSpeed());
    });

    /*
     * @brief: CAN 总线（SocketCAN）；与 firmware/stm32f103 侧 125 kbps、标准帧 ID 定义一致，供仪表盘接收 MCU 上报。
     * @param: 环境变量 QSC_ENABLE_CAN=1 时连接；QSC_CAN_PLUGIN 默认 socketcan；QSC_CAN_DEVICE 默认 can0。
     * @param: QSC_CAN_SELFTEST=1 时在本进程内做一次 socketcan 回环自测（需接口已存在且多数情况下需内核 loopback 或 vcan）。
     * @retval: （无）
     */
    CanBusManager canBus;
    engine.rootContext()->setContextProperty(QStringLiteral("CanBusMgr"), &canBus);
    if (qEnvironmentVariableIntValue("QSC_CAN_SELFTEST") == 1) {
        const QByteArray devEnv = qgetenv("QSC_CAN_DEVICE");
        const QString ifName = devEnv.isEmpty() ? QStringLiteral("can0") : QString::fromLocal8Bit(devEnv);
        if (CanBusManager::runStandaloneLoopbackSelfTest(ifName)) {
            qInfo() << "CAN loopback self-test: PASS on" << ifName;
        } else {
            qWarning() << "CAN loopback self-test: FAIL on" << ifName;
        }
    }
    if (qEnvironmentVariableIntValue("QSC_ENABLE_CAN") == 1) {
        const QByteArray plugEnv = qgetenv("QSC_CAN_PLUGIN");
        const QByteArray devEnv = qgetenv("QSC_CAN_DEVICE");
        const QString plugin = plugEnv.isEmpty() ? QStringLiteral("socketcan") : QString::fromLocal8Bit(plugEnv);
        const QString ifName = devEnv.isEmpty() ? QStringLiteral("can0") : QString::fromLocal8Bit(devEnv);
        if (!canBus.start(plugin, ifName)) {
            qWarning() << "CAN start skipped or failed; set QSC_ENABLE_CAN=0 to silence, or fix" << ifName;
        }
    }

    /*
     * @brief: 高德逆地理 + 实况天气 + 静态地图 URL（Qt Network）；需在 CAN 回调前构造，供 MQTT 遥测读取经纬度。
     * @param: &app — 父对象随进程退出销毁。
     */
    AmapLocationWeatherClient amapWeatherClient(&app);
    engine.rootContext()->setContextProperty(QStringLiteral("AmapSvc"), &amapWeatherClient);

    /*
     * @brief: MQTT 周期/事件上报（需 QSC_ENABLE_MQTT=1）； ingestCanFrame 依赖 CAN 与高德对象已存在。
     */
    VehicleTelemetryMqtt vehicleTelemetry(&app, &amapWeatherClient, &speedMgr, &canBus);
    QObject::connect(&canBus, &CanBusManager::connectionChanged, &vehicleTelemetry,
                     &VehicleTelemetryMqtt::onCanSocketConnectionChanged);

    /*
     * @brief: CAN：转向灯沿用 data[0] 开关；0x200/0x201 为档位 + ADC 小端（与 STM32 SendCAN_PedalSnapshot 一致）；0x103 气囊模拟见 canbusmanager.h。
     */
    QObject::connect(&canBus, &CanBusManager::frameReceived, &canBus,
                     [&turnSignalMgr, &speedMgr, &powerMgr, &vehicleTelemetry](quint32 frameId, const QByteArray &payload) {
                         /*
                          * @brief: 遥测链路：踏板作 STM32 心跳、气囊边沿触发事件；整帧先入 Telemetry 再解析业务。
                          */
                         vehicleTelemetry.ingestCanFrame(frameId, payload);
                         /*
                          * @brief: 不在此处逐帧 qDebug：踏板约 20Hz，控制台会刷屏。
                          */
                         switch (frameId) {
                         case QSC_CAN_ID_LEFT_TURN:
                             /*
                              * @brief: SendCAN_Event：data[0]=state。
                              */
                             turnSignalMgr.setLeftTurn(QscCanProtocol::turnEventIsOn(payload));
                             break;
                         case QSC_CAN_ID_RIGHT_TURN:
                             turnSignalMgr.setRightTurn(QscCanProtocol::turnEventIsOn(payload));
                             break;
                         case QSC_CAN_ID_HAZARD:
                             turnSignalMgr.setHazard(QscCanProtocol::turnEventIsOn(payload));
                             break;
                         case QSC_CAN_ID_THROTTLE: {
                             /*
                              * @brief: SendCAN_PedalSnapshot：data[0]=level，data[1..2]=ADC LE。
                              */
                             quint8 lv = 0;
                             quint16 adc = 0;
                             QscCanProtocol::unpackPedalSnapshotLe(payload, lv, adc);
                             speedMgr.ingestThrottlePedalCan(lv, adc);
                             /*
                              * @brief: 同步踏板快照到功率仿真（FSR402→ADC→0x201）；松油门后车速衰减仍由 SpeedMgr 驱动 PowerMgr。
                              */
                             powerMgr.ingestThrottlePedal(lv, adc);
                             break;
                         }
                         case QSC_CAN_ID_BRAKE: {
                             quint8 lv = 0;
                             quint16 adc = 0;
                             QscCanProtocol::unpackPedalSnapshotLe(payload, lv, adc);
                             speedMgr.ingestBrakePedalCan(lv, adc);
                             powerMgr.ingestBrakePedal(lv, adc);
                             break;
                         }
                         default:
                             break;
                         }
                     });

    vehicleTelemetry.startIfEnabled();

    /*
     * @brief: 向 QML 根上下文注入全局 UI 节拍（毫秒），main.qml 里 uiFrameTimer.interval 依赖此名。
     * @param: 环境变量 QSC_UI_FRAME_INTERVAL_MS 优先；未设且 ≤0 时 ARM 默认 100、其它默认 33。
     * @note: 必须在 engine.load 之前调用，否则 main.qml 中引用 qscUiFrameIntervalMs 会 ReferenceError。
     */
    {
        int intervalMs = qEnvironmentVariableIntValue("QSC_UI_FRAME_INTERVAL_MS");
        if (intervalMs <= 0) {
#if defined(__arm__) || defined(__aarch64__)
            intervalMs = 100;
#else
            intervalMs = 33;
#endif
        }
        engine.rootContext()->setContextProperty(QStringLiteral("qscUiFrameIntervalMs"), QVariant(intervalMs));
    }

    /*
     * @brief: 向 QML 声明「低算力/嵌入式目标」，AvgConsumptionCluster 等会据此降低 Canvas 超采样、描边重绘；ARM 上默认可省 CPU。
     * @param: 环境变量 QSC_FORCE_RICH_UI=1 在板端仍用高画质；QSC_FORCE_LIGHT_UI=1 在 x86 上模拟低端负载。
     * @note: i.MX6ULL 等单核上 Qt Quick 的 Canvas 多为 CPU 光栅，与 Ubuntu x86 同画面不等价，勿盲目以桌面帧率+全特效跑板子。
     */
    {
        bool lowEnd = false;
#if defined(__arm__) || defined(__aarch64__)
        lowEnd = true;
#endif
        if (qEnvironmentVariableIntValue("QSC_FORCE_RICH_UI") == 1)
            lowEnd = false;
        if (qEnvironmentVariableIntValue("QSC_FORCE_LIGHT_UI") == 1)
            lowEnd = true;
        engine.rootContext()->setContextProperty(QStringLiteral("qscRunningOnLowEndArm"), QVariant(lowEnd));
    }

    /*
     * @brief: 进程内默认启用 Qt Quick **软件场景图后端**（等价于固定策略，开机自启动无需在 systemd/desktop 里 export 环境变量）。
     * @note: 嵌入式上 GPU 场景图路径曾与复杂 Quick 内容叠加出现问题；软件场景图走 CPU 光栅更稳。x86 对比性能可设 QSC_QUICK_SG_GL=1。
     * @retval: （无）
     */
    if (qEnvironmentVariableIntValue("QSC_QUICK_SG_GL") != 1)
        QQuickWindow::setSceneGraphBackend(QSGRendererInterface::Software);

    engine.load(url);

    return app.exec();
}
