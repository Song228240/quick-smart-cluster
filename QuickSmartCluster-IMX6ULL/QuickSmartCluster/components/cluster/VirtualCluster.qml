import QtQuick 2.12

/*
 * @brief: 左侧虚拟仪表盘（速度盘）：底图与速度弧分层；速度弧为纯白色单段 stroke，由定时 requestPaint 刷新，gaugeProgress 变化不直接触发重绘。
 *         演示进度由 SequentialAnimation 平滑插值 gaugeProgress；速度弧由本地 arcPaintTimer 按固定间隔 requestPaint（interval 与外部 frameTimer 同步，避免 Loader+Connections 在 Qt5.12 嵌入式上接不到 triggered）。
 *         静态底：外圆 45° 线性渐变 + 径向内阴影；内圆 r=172/2 径向渐变起点在圆底 (cy+半径)，#340088→#060712。中心车速、下方 Total+总里程。顶部与弧端数字见各层。
 */
Item {
    id: root

    /*
     * @brief: 主窗口全局节拍 Timer（可选）；在 main.qml 传入同一 id 的 Timer，可与其它界面模块同节拍刷新。
     * @param: frameTimer — 一般为 main.qml 里的 uiFrameTimer；为 null 时改用本组件内 arcPaintTimer（gaugeArcPaintIntervalMs），便于单独预览本 QML。
     * @note: 有值时 arcPaintTimer 的 interval 绑定为该 Timer.interval，节拍与 main 一致；不要在嵌入式上再叠一层 Loader+Connections 接 triggered（易失效）。
     */
    property Timer frameTimer: null

    /*
     * @brief: 是否播放「速度 0→满→0」循环演示；接真实车速时可设为 false，并自行驱动 gaugeProgress（0～1）。
     */
    property bool demoAnimationEnabled: true

    /*
     * @brief: 演示动画单程时长（毫秒）：0→1 与 1→0 各用此时长。
     */
    property int demoHalfCycleMs: 5000

    /*
     * @brief: 仅当 frameTimer 为 null 时，内置 arcPaintTimer 使用的间隔（毫秒）；有全局 frameTimer 时以全局 Timer.interval 为准。
     * @note: 中心大字车速与弧层同一节拍更新，减轻 Text 刷新。
     */
    property int gaugeArcPaintIntervalMs: 33

    /*
     * @brief: 表盘中心显示的车速整数（km/h），来源 gaugeProgress×maxSpeedKmh，仅在弧层 Timer 触发时更新，不与 gaugeProgress 逐帧绑定。
     */
    property int displayedSpeedKmh: 0

    /*
     * @brief: 对外绑定车速等：与 gaugeArcCanvas.gaugeProgress 同一属性，便于在 main.qml 写 vCluster.gaugeProgress。
     * @param: （无额外参数，alias 目标为子 Canvas 的 gaugeProgress。）
     */
    property alias gaugeProgress: gaugeArcCanvas.gaugeProgress

    /*
     * @brief: 表盘速度量程上限（km/h）；gaugeProgress=1 对应该车速；中心数字 = gaugeProgress×本值；默认 0～200。
     */
    property int maxSpeedKmh: 200

    /*
     * @brief: 累计总里程（km），显示在车速下方；接车身总里程信号后在业务侧赋值。
     */
    property int totalOdometerKm: 6666

    /*
     * @brief: 与速度弧 Canvas 相同的几何；0 km/h 在 _ga0 端、满量程在 _ga1 端。
     */
    readonly property real _gaugeArcR: 178 * 0.5
    readonly property int _gaugeLineW: 6
    readonly property real _ga0: 0.7 * Math.PI
    readonly property real _ga1: 2.3 * Math.PI
    /*
     * @brief: 弧端数字中心所在半径：弧条外缘再向外偏移，与弧分离避免重叠。
     */
    readonly property real _speedArcLabelRadius: _gaugeArcR + _gaugeLineW * 0.5 + 10

    /*
     * @brief: 内层圆半径（设计直径 172 → 半径 172/2）；与表盘同心，径向渐变起点在圆周最底点 (cy+半径)，#340088→#060712。
     */
    readonly property real _innerDialR: 172 * 0.5

    width: 250
    height: 280

    onDemoAnimationEnabledChanged: {
        if (demoAnimationEnabled) {
            gaugeArcCanvas.gaugeProgress = 0
        }
    }

    /*
     * @brief: 按定时节拍刷新速度弧画布，并同步中心车速整数；gaugeProgress 仅作数据源，变化不直接 requestPaint。
     * @retval: 无
     */
    function refreshGaugeArcFrame() {
        displayedSpeedKmh = Math.round(gaugeArcCanvas.gaugeProgress * maxSpeedKmh)
        gaugeArcCanvas.requestPaint()
    }

    /*
     * @brief: 速度弧与中心车速的刷新节拍；始终 running，避免「frameTimer 非空时关掉本 Timer、改由 Loader 里 Connections 接 triggered」在 Qt 5.12 / 部分 ARM 上连接失败导致弧永远不重画。
     * @param: frameTimer — 非 null 时 interval 取 frameTimer.interval，与 main.qml 的 uiFrameTimer 一致；为 null 时用 gaugeArcPaintIntervalMs。
     * @note: 与全局 Timer 各跑各的定时器但周期相同，略有相位差，对仪表无影响。
     */
    Timer {
        id: arcPaintTimer
        interval: root.frameTimer !== null ? root.frameTimer.interval : root.gaugeArcPaintIntervalMs
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: root.refreshGaugeArcFrame()
    }

    /*
     * @brief: 是否为低算力 ARM（main.cpp 注入 qscRunningOnLowEndArm）；嵌入式上 Canvas.Cooperative 常与部分 EGL/软件光栅不兼容，导致整盘不画或弧不刷新，故用本标志切换策略。
     * @param: 无；读全局上下文属性，未注入时与 AvgConsumptionCluster 一样视为非 ARM。
     */
    readonly property bool _lowEndArmCanvas: typeof qscRunningOnLowEndArm !== "undefined" && qscRunningOnLowEndArm

    /*
     * @brief: 静态层：外圆线性渐变 + 径向内阴影；内圆(_innerDialR)径向渐变自圆底起色变 #340088→#060712；仅尺寸变化时重绘。
     */
    Canvas {
        id: staticDialCanvas
        anchors.fill: parent
        z: 0
        // @brief: 与动态弧一致用 Immediate，避免多块 Cooperative Canvas 在板端合并绘制异常。
        renderStrategy: Canvas.Immediate

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        Component.onCompleted: requestPaint()

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            var cx = width * 0.5
            var cy = height * 0.5
            // 整表外轮廓半径（与窗口留白一致）
            var outerR = Math.min(width, height) * 0.5 - 4

            /*
             * @brief: 外圆填充 45° 线性渐变（设计：左下 #4A05E3 → 右上 #060712）；k=√½ 使渐变沿对角线。
             * @param: outerR — 外圆半径，渐变端点取外接正方形对角（与早期实现一致）。
             */
            // @brief: 用 sqrt(0.5) 代替 Math.SQRT1_2，避免个别嵌入式 JS 引擎未实现常量导致 k 为 undefined、整盘绘制异常。
            var k = Math.sqrt(0.5)
            var lx0 = cx - outerR * k
            var ly0 = cy + outerR * k
            var lx1 = cx + outerR * k
            var ly1 = cy - outerR * k
            var bgGrd = ctx.createLinearGradient(lx0, ly0, lx1, ly1)
            bgGrd.addColorStop(0, "#4A05E3")
            bgGrd.addColorStop(1, "#060712")
            ctx.fillStyle = bgGrd
            ctx.beginPath()
            ctx.arc(cx, cy, outerR, 0, 2 * Math.PI)
            ctx.closePath()
            ctx.fill()

            /*
             * @brief: 径向渐变叠画，模拟盘缘内阴影（与早期实现同色同参数）；仍只画在 r=outerR 的圆内，与底同一层。
             * @param: blur — 控制内外半径差；inner0/outer1 相对 outerR 与旧代码 r 用法一致。
             */
            var blur = 24
            var sx = cx
            var sy = cy
            var inner0 = Math.max(0, outerR - blur * 2.2)
            var outer1 = outerR + blur * 0.4
            var sh = ctx.createRadialGradient(sx, sy, inner0, sx, sy, outer1)
            sh.addColorStop(0.0, "rgba(111, 0, 255, 0)")
            sh.addColorStop(0.62, "rgba(111, 0, 255, 0)")
            sh.addColorStop(0.82, "rgba(111, 0, 255, 0.28)")
            sh.addColorStop(0.94, "rgba(111, 0, 255, 0.52)")
            sh.addColorStop(1.0, "rgba(111, 0, 255, 0.62)")
            ctx.globalCompositeOperation = "source-over"
            ctx.fillStyle = sh
            ctx.beginPath()
            ctx.arc(cx, cy, outerR, 0, 2 * Math.PI)
            ctx.closePath()
            ctx.fill()

            /*
             * @brief: 内圆 r=172/2（_innerDialR）：径向渐变内 r=0 圆心在内圆圆周最底点 (cx, cy+innerR)；外圆与表盘同心、(cx,cy)、r=innerR；色 #340088→#060712。
             * @param: innerR — 内圆半径，与 _innerDialR 一致。
             */
            var innerR = root._innerDialR
            var bottomX = cx
            var bottomY = cy + innerR - 4
            var innerRad = ctx.createRadialGradient(bottomX, bottomY, 0, cx, cy, innerR)
            innerRad.addColorStop(0, "#340088")
            innerRad.addColorStop(1, "#060712")
            ctx.globalCompositeOperation = "source-over"
            ctx.beginPath()
            ctx.arc(cx, cy, innerR, 0, 2 * Math.PI)
            ctx.closePath()
            ctx.fillStyle = innerRad
            ctx.fill()
        }
    }

    /*
     * @brief: 动态层：由定时 requestPaint；onPaint 内用纯白色单段 arc stroke 画当前进度弧（无渐变、无离屏缓存）。
     */
    Canvas {
        id: gaugeArcCanvas
        anchors.fill: parent
        z: 1
        /*
         * @brief: 桌面开抗锯齿弧边更圆滑；ARM 上部分驱动对 Canvas 多重采样支持差，易花屏/不画，故低端关抗锯齿。
         * @param: _lowEndArmCanvas — 来自根项，与 main.cpp 的 qscRunningOnLowEndArm 一致。
         */
        antialiasing: !root._lowEndArmCanvas
        /*
         * @brief: Immediate 每次 requestPaint 立即光栅，CPU 略高但兼容性最好；Cooperative 在部分嵌入式 Qt Quick 后端上弧层长期空白。
         * @note: 主窗口 uiFrameTimer 在 ARM 上已默认 100ms，Immediate 仍可接受。
         */
        renderStrategy: Canvas.Immediate

        property real gaugeProgress: 0

        /*
         * @brief: 演示用属性动画：0→1 再 1→0 循环；时长由 root.demoHalfCycleMs 控制。
         */
        SequentialAnimation {
            id: demoSequentialAnim
            running: root.demoAnimationEnabled
            loops: Animation.Infinite
            NumberAnimation {
                target: gaugeArcCanvas
                property: "gaugeProgress"
                from: 0
                to: 1
                duration: root.demoHalfCycleMs
            }
            NumberAnimation {
                target: gaugeArcCanvas
                property: "gaugeProgress"
                from: 1
                to: 0
                duration: root.demoHalfCycleMs
            }
        }

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            var cx = width * 0.5
            var cy = height * 0.5
            var gaugeArcR = 178 * 0.5
            var gaugeLineW = 6
            var ga0 = 0.7 * Math.PI
            var ga1 = 2.3 * Math.PI
            var prog = Math.max(0, Math.min(1, gaugeProgress))
            if (prog <= 0) {
                return
            }

            var aEnd = ga0 + (ga1 - ga0) * prog

            /*
             * @brief: 纯白色速度弧：单段 arc + stroke，圆角端点；无渐变、无分段循环，降低 CPU。
             */
            ctx.save()
            ctx.strokeStyle = "#ffffff"
            ctx.lineWidth = gaugeLineW
            ctx.lineJoin = "round"
            ctx.lineCap = "round"
            ctx.beginPath()
            ctx.arc(cx, cy, gaugeArcR, ga0, aEnd, false)
            ctx.stroke()
            ctx.restore()
        }
    }

    /*
     * @brief: 表盘文字：顶部中间标满量程（maxSpeedKmh）；中心为当前车速 + 单位，字号较大；盖在弧之上。
     */
    Item {
        anchors.fill: parent
        // 高于速度弧 Canvas(z:1)，确保所有文字盖在弧与底图之上
        z: 3

        /*
         * @brief: 顶部中间标满量程（与 maxSpeedKmh 一致，默认 200）。
         */
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 12
            text: String(root.maxSpeedKmh / 2)
            color: "#ffffff"
            font.pixelSize: 12
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        /*
         * @brief: 弧线起点端（0 km/h）白字；锚点置于弧外缘半径 _speedArcLabelRadius、角度 _ga0。
         */
        Item {
            width: 0
            height: 0
            x: parent.width * 0.5 + root._speedArcLabelRadius * Math.cos(root._ga0)
            y: parent.height * 0.5 + root._speedArcLabelRadius * Math.sin(root._ga0)
            Text {
                anchors.centerIn: parent
                text: "0"
                color: "#ffffff"
                font.pixelSize: 12
                font.bold: true
            }
        }

        /*
         * @brief: 弧线终点端（满量程 km/h）白字；角度 _ga1，文字随 maxSpeedKmh 变化。
         */
        Item {
            width: 0
            height: 0
            x: parent.width * 0.5 + root._speedArcLabelRadius * Math.cos(root._ga1)
            y: parent.height * 0.5 + root._speedArcLabelRadius * Math.sin(root._ga1)
            Text {
                anchors.centerIn: parent
                text: String(root.maxSpeedKmh)
                color: "#ffffff"
                font.pixelSize: 12
                font.bold: true
            }
        }

        /*
         * @brief: 中间栏：当前车速 + km/h，其下总里程 Total + totalOdometerKm + "km"。
         */
        Column {
            anchors.centerIn: parent
            spacing: 6
            Text {
                /*
                 * @brief: 与弧层共用 Timer 节拍更新的 displayedSpeedKmh，避免随 gaugeProgress 高频绑定刷新。
                 */
                text: String(root.displayedSpeedKmh)
                color: "#ffffff"
                font.pixelSize: 40
                font.bold: true
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Text {
                text: "km/h"
                color: "#ffffff"
                font.pixelSize: 20
                anchors.horizontalCenter: parent.horizontalCenter
            }

            // 与车速块拉开一点距离
            Item {
                width: 1
                height: 4
                anchors.horizontalCenter: parent.horizontalCenter
            }

            /*
             * @brief: 总里程标题行，小字。
             */
            Text {
                text: "Total"
                color: "#ffffff"
                font.pixelSize: 12
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                anchors.horizontalCenter: parent.horizontalCenter
            }

            /*
             * @brief: 总里程数值 + 单位，字号略小于 Total；数值来源 root.totalOdometerKm。
             */
            Text {
                text: String(root.totalOdometerKm) + "km"
                color: "#ffffff"
                font.pixelSize: 10
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                anchors.horizontalCenter: parent.horizontalCenter
            }

            /*
             * @brief: STM32 踏板快照 telemetry（档位 + ADC 小端解析后的数值 + 上一帧加减速度台阶），绑定全局 SpeedMgr。
             */
            Item {
                width: 1
                height: 6
                anchors.horizontalCenter: parent.horizontalCenter
            }
            Text {
                text: {
                    try {
                        return "油门 Lv" + SpeedMgr.throttlePedalLevel + " ADC " + SpeedMgr.throttlePedalAdc
                               + "  Δ+" + SpeedMgr.lastAccelStepKmh.toFixed(1)
                    } catch (e) {
                        return ""
                    }
                }
                color: "#88ffcc"
                font.pixelSize: 9
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                anchors.horizontalCenter: parent.horizontalCenter
            }
            Text {
                text: {
                    try {
                        return "刹车 Lv" + SpeedMgr.brakePedalLevel + " ADC " + SpeedMgr.brakePedalAdc
                               + "  Δ-" + SpeedMgr.lastBrakeStepKmh.toFixed(1)
                    } catch (e) {
                        return ""
                    }
                }
                color: "#ffcc88"
                font.pixelSize: 9
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                anchors.horizontalCenter: parent.horizontalCenter
            }
        }
    }
}
