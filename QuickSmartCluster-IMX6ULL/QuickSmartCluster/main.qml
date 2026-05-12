import QtQuick 2.12
import QtQuick.Window 2.12
import QtQuick.Controls 2.0
import QtQml 2.12
import "components/CustomComponents"
import "components/cluster"
import "components/center"

/*
 * @brief: 应用主窗口；仅负责布局与模块引用。具体控件见 components/cluster、components/center。
 */
Window {
    /*
     * @brief: 读取 C++ 在 main.cpp 里注入的 qscUiFrameIntervalMs；若用 qmlscene 直接打开导致未注入，则退回 33，避免 ReferenceError。
     * @retval: Timer 间隔毫秒数，正整数。
     */
    function uiFrameMsOrDefault() {
        try {
            var v = qscUiFrameIntervalMs
            return (v > 0) ? v : 33
        } catch (e) {
            return 33
        }
    }

    width: 800
    height: 480
    visible: true
    title: qsTr("Hello World")

    Rectangle {
        id: bg
        anchors {
            fill: parent
        }
        color: "black"
    }

    /*
     * @brief: 顶部转向灯（左/右对称）+ 远近光 states；绑定 TurnSignalMgr 实现闪烁效果。
     * @param: leftTurnActive — 绑定 TurnSignalMgr.leftTurnVisible，由 CAN 消息控制闪烁
     * @param: rightTurnActive — 绑定 TurnSignalMgr.rightTurnVisible，由 CAN 消息控制闪烁
     * @param: headlightMode — 远近光模式（0=关闭，1=近光，2=远光），暂时固定为 0 待后续实现
     */
    TopClusterTelltales {
        id: topTelltales
        leftTurnActive: TurnSignalMgr.leftTurnVisible
        rightTurnActive: TurnSignalMgr.rightTurnVisible
        headlightMode: 0
    }

    /*
     * @brief: 全局 UI 帧节拍（毫秒），与主窗口内需要「同一步调刷新」的组件共用。
     * @param: interval — 默认由 main.cpp 注入 qscUiFrameIntervalMs（ARM 板常为 100；x86 开发机为 33）；运行前可设环境变量 QSC_UI_FRAME_INTERVAL_MS 覆盖。
     * @note: VirtualCluster 等通过 frameTimer 绑定本对象；i.MX6ULL 上 Canvas 吃 CPU，板子上勿盲目用 16～33，否则易见单核 50%～70%。
     *         若右侧平均功耗表「几乎不动/卡死」，见 main.cpp 的 qscRunningOnLowEndArm、QSC_FORCE_RICH_UI 与 AvgConsumptionCluster 的趋势降载说明。
     */
    Timer {
        id: uiFrameTimer
        interval: uiFrameMsOrDefault()
        running: true
        repeat: true
        /*
         * @brief: 启动后立即触发一帧，避免首屏弧/车速空白等待 interval。
         */
        triggeredOnStart: true
    }

    /*
     * @brief: 左侧虚拟仪表盘（白色速度弧）；关闭演示动画，绑定 SpeedMgr 的实际车速。
     * @param: frameTimer — 绑定全局 uiFrameTimer，与主界面共用节拍刷新。
     * @param: demoAnimationEnabled — 设为 false 关闭自动演示动画，由 CAN 报文控制车速。
     * @param: gaugeProgress — 绑定 SpeedMgr.speedProgress（0～1 对应 0～200 km/h）。
     */
    VirtualCluster {
        id: vCluster
        /*
         * @brief: 使用主窗口全局 Timer，与后续其它模块同节拍刷新，便于界面同步。
         * @param: uiFrameTimer — 来源本文件上方 id 为 uiFrameTimer 的 Timer，interval 在彼处统一配置。
         */
        frameTimer: uiFrameTimer
        /*
         * @brief: 关闭演示动画，由 CAN 油门/刹车报文控制实际车速显示。
         */
        demoAnimationEnabled: false
        /*
         * @brief: 绑定车速管理器的速度比例，0.0～1.0 对应 0～200 km/h。
         */
        gaugeProgress: SpeedMgr.speedProgress
        anchors {
            verticalCenter: parent.verticalCenter
            left: parent.left
            leftMargin: 20
        }
    }

    /*
     * @brief: 右侧瞬时功率（kW）：大字绑定 PowerMgr.instantaneousKw；曲线样点由下方 powerTrendBridge 在 kW 每次变化时 append（与 EMA 同步）。
     */
    AvgConsumptionCluster {
        id: avgConsumptionCluster
        yAxisMin: -28
        yAxisMax: 110
        consumptionUnitText: "kW"
        bottomCaptionText: "POWER"
        displayedAvgWhPerKm: PowerMgr.instantaneousKw
        /*
         * @brief: 右侧不设 frameTimer（保持 null），由 AvgConsumptionCluster 内部用较慢的独定时器刷新趋势，避免与左侧同节拍导致每 33/100ms 多刷一整块大 Canvas 拖住整界。
         *         若必须与左侧严格同帧，可在此写 frameTimer: uiFrameTimer 并视板子算力在组件内再改 trendFrameIntervalMs 等。
         */
        /*
         * @brief: 关闭演示数据生成；功率样点由下方 QtObject 属性桥接「瞬间功率变化 → appendTrendSample」。
         */
        demoDataEnabled: false
        anchors {
            verticalCenter: parent.verticalCenter
            right: parent.right
            rightMargin: 20
        }
    }

    /*
     * @brief: 轻量「桥」对象：用属性绑定接住 C++ PowerMgr.instantaneousKw 的 NOTIFY，在 onKwChanged 里向右推曲线样点。
     * @note: 为何不用 Connections：(1) Qt 5.15 起隐式 `onInstantaneousKwChanged:` 在 Connections 里已弃用；(2) Qt 5.12 上 `function onInstantaneousKwChanged(){}` 又不会自动挂到信号。此处用 **绑定属性 + onKwChanged** 在 5.12/5.15 行为一致且无弃用告警。
     * @param: kw — 与 PowerMgr.instantaneousKw 同步的镜像，仅用于触发 onKwChanged。
     */
    QtObject {
        id: powerTrendBridge
        property real kw: PowerMgr.instantaneousKw
        onKwChanged: {
            avgConsumptionCluster.appendTrendSample(kw)
        }
    }

    /*
     * @brief: 中部车体与灯光图层。
     */
    CarWithLights {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 150
    }

    /*
     * @brief: 中部偏下的道路示意层。
     */
    RoadMapPreview {
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 120
    }
}
