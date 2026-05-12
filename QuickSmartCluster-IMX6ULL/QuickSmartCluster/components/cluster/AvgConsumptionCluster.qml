import QtQuick 2.12

/*
 * @brief: 右侧平均能耗表盘：与 VirtualCluster 同尺寸；外圈 45° 渐变 + 盘缘内阴影；中间为深色圆 + 白描边。
 *         中间区域为「自右向左」滚动趋势（桌面可贝塞尔、ARM 默认折线）、可选网格；底部大数字 + 小标题叠在曲线上方。默认与左侧解耦、低速率刷新以减轻整机负载。
 *         演示模式下由定时节拍向缓冲区尾部推入新点、头部丢弃旧点，呈示波器式平移；接实车/CAN 时可设 demoDataEnabled 为 false，并周期性调用 appendTrendSample(…)。
 */
Item {
    id: root

    width: 250
    height: 250

    /*
     * @brief: 为 null 时用内置 trendFrameTimer 按 trendFrameIntervalMs 刷新；若绑定主窗口 uiFrameTimer 则与左侧同节拍（会加重整机负载，仅特殊需求时设）。
     * @param: frameTimer — 全局 Timer 引用，可为 null。默认 null，避免与左侧同一高频节拍叠加大 Canvas 重绘。
     */
    property Timer frameTimer: null

    /*
     * @brief: 为 true 时由本组件内部用正弦+噪声生成样点，并令 displayedAvgWhPerKm 约等于当前窗口内样点平均；为 false 时样点与主读数由业务通过 appendTrendSample / 属性赋值维护。
     */
    property bool demoDataEnabled: true

    /*
     * @brief: 无外部 frameTimer 时，右侧趋势专用定时间隔。与左表解耦；ARM 默认 400ms、桌面 120ms，少抢主线程。可再改大以进一步减负。
     */
    property int trendFrameIntervalMs: (typeof qscRunningOnLowEndArm !== "undefined" && qscRunningOnLowEndArm) ? 400 : 120

    /*
     * @brief: 横轴点数；ARM 20、桌面 40，再减轻路径长度与 bezier/折线段数。
     */
    property int sampleCount: (typeof qscRunningOnLowEndArm !== "undefined" && qscRunningOnLowEndArm) ? 20 : 40

    /*
     * @brief: 纵轴映射下界/上界（Wh/km 与业务一致即可）；样点会钳制在此区间内，避免越界画飞。
     */
    property real yAxisMin: 150
    property real yAxisMax: 320

    /*
     * @brief: 中间背景圆半径（与 innerBg 绘制一致），单位 px，用于计算曲线裁剪与坐标。
     */
    readonly property real _innerBgCircleR: 105

    /*
     * @brief: 演示用相位，单位弧度；每帧自增，供正弦基线使用。
     */
    property real _demoPhase: 0

    /*
     * @brief: 各时刻的瞬时/短时平均样点，索引 0 最左（最旧）、length-1 最右（最新）。
     * @note: 更新时必须整体赋值新数组（勿长期原地 mutate），否则部分平台上 Canvas.onPaint 不会把 root.powerSamples 当作依赖刷新，出现「底下数字变、曲线不动」。
     */
    property var powerSamples: []

    /*
     * @brief: 平均能耗主读数（Wh/km），底部大字；演示模式下每帧用窗口内样点平均覆盖，实车可改 demoDataEnabled 为 false 后由 CAN 直接赋值本属性。
     */
    property real displayedAvgWhPerKm: 210

    /*
     * @brief: 能耗单位，保留属性便于将来恢复单位行；当前设计仅大数字+AVG，单位可由业务再扩展。
     */
    property string consumptionUnitText: "Wh/km"

    /*
     * @brief: 底部主数字下方小标题，图中为 "AVG"。
     */
    property string bottomCaptionText: "AVG"

    /*
     * @brief: 趋势 Canvas 超采样倍率；全平台默认 1.0 以省离屏像素与缩放开销，把右侧对整机影响压到最小。要更清晰可在 main 里设 1.5～2.0（仅桌面建议）。
     */
    property real trendLineOversample: 1.0

    /*
     * @brief: 为 true 时多画一层宽半透明描边；默认全关，只描主色一遍，最省 CPU。需要柔边时在 main 里对 AvgConsumptionCluster 设 true。
     */
    property bool trendCurveSoftGlow: false

    /*
     * @brief: 为 true 时用 cubic 贝塞尔拼接；false 时用折线 lineTo 连接各点。ARM 上默认 false，少大量曲线求值与 bezier 命令。
     */
    property bool useSmoothBezierCurve: typeof qscRunningOnLowEndArm === "undefined" || !qscRunningOnLowEndArm

    /*
     * @brief: 为 true 时画横向参考线。ARM 默认不画以省 CPU；桌默认画。拖机时可在 main 里设 false。
     */
    property bool showTrendHGrid: typeof qscRunningOnLowEndArm === "undefined" || !qscRunningOnLowEndArm

    /*
     * @brief: 组件完成时按 sampleCount 用初值填充满环形缓冲，避免首帧空数组。
     * @retval: 无
     */
    Component.onCompleted: {
        var a = []
        /*
         * @brief: 用纵轴中点填满环形缓冲，便于切换单位（如 kW）后首屏落在刻度中间而非旧 demo 常数 210。
         */
        var mid = (root.yAxisMin + root.yAxisMax) * 0.5
        for (var i = 0; i < root.sampleCount; i++) {
            a.push(mid)
        }
        root.powerSamples = a
    }

    /*
     * @brief: 实车/仿真向趋势缓冲推入一个新点：丢弃最左一点、在右侧追加，形成从右往左的滚动；不自动改 displayedAvgWhPerKm（由业务赋值）。
     * @param: whPerkm — 当前采样的 Wh/km，来源 CAN 或模型。
     * @retval: 无
     */
    function appendTrendSample(whPerkm) {
        var a = root.powerSamples
        if (!a || a.length < 1) {
            return
        }
        /*
         * @brief: slice 拷贝再 shift/push 后赋回 powerSamples，触发属性变更以便 Canvas 脏区与 bindings 生效。
         */
        var v = Math.max(root.yAxisMin, Math.min(root.yAxisMax, whPerkm))
        var next = a.slice()
        next.shift()
        next.push(v)
        root.powerSamples = next
        if (trendLineCanvas) {
            trendLineCanvas.requestPaint()
        }
    }

    /*
     * @brief: 演示用：根据 _demoPhase 生成下一采样的 Wh/km，在 yAxis 范围内；用于无真实数据时的动效。
     * @retval: number，下一采样值。
     */
    function _demoNextSample() {
        var ms = root.trendFrameIntervalMs
        if (ms < 1) {
            ms = 90
        }
        /* 定时节拍比早期 33ms 慢时，每拍多走相角，使波形视速度不要明显变慢。 */
        root._demoPhase += 0.11 * (ms / 33.0)
        var base = 210 + 24 * Math.sin(root._demoPhase) + 9 * Math.sin(root._demoPhase * 1.9)
        var n = 5 * (Math.random() - 0.5)
        return Math.max(root.yAxisMin, Math.min(root.yAxisMax, base + n))
    }

    /*
     * @brief: 用当前 powerSamples 算术平均更新 displayedAvgWhPerKm，仅 demoDataEnabled 为 true 时在 refresh 中调用。
     * @retval: 无
     */
    function _updateDisplayedFromBuffer() {
        var a = root.powerSamples
        if (!a || a.length < 1) {
            return
        }
        var s = 0
        for (var j = 0; j < a.length; j++) {
            s += a[j]
        }
        root.displayedAvgWhPerKm = s / a.length
    }

    /*
     * @brief: 由右侧专用定时器或（若绑定了 frameTimer）全局节拍调用：演示模式推样点、重绘趋势 Canvas。默认不与左侧同节拍，减轻整机压力。
     * @retval: 无
     */
    function refreshTrendFrame() {
        if (root.demoDataEnabled) {
            var a = root.powerSamples
            if (a && a.length > 0) {
                var nb = a.slice()
                nb.shift()
                nb.push(root._demoNextSample())
                root.powerSamples = nb
            }
            root._updateDisplayedFromBuffer()
        }
        /*
         * @brief: demoDataEnabled 为 false 时不在此推样点：由 main.qml 通过 Connections 接 PowerMgr.instantaneousKwChanged，每变一次 appendTrendSample 一次，曲线才跟手；若仅依赖本 Timer 低频采样会显得卡顿。
         */
        if (trendLineCanvas) {
            trendLineCanvas.requestPaint()
        }
    }

    /*
     * @brief: 无全局 frameTimer 时本地节拍，参数与 root.trendFrameIntervalMs 一致。
     */
    Timer {
        id: trendFrameTimer
        interval: root.trendFrameIntervalMs
        running: root.frameTimer === null
        repeat: true
        triggeredOnStart: true
        onTriggered: root.refreshTrendFrame()
    }

    /*
     * @brief: 当 frameTimer 非空时，接其 triggered 到 refreshTrendFrame，与 main 的 uiFrameTimer 同步。
     */
    Loader {
        id: globalFrameTickForTrend
        active: root.frameTimer !== null
        sourceComponent: Component {
            /*
             * @brief: Qt 5.15+ 起 Connections 的 onSignal 内联写法已弃用，须写成 function onSignal() { }，避免运行时 deprecation 提示。
             */
            Connections {
                target: root.frameTimer
                function onTriggered() {
                    root.refreshTrendFrame()
                }
            }
        }
    }

    /*
     * @brief: 静态表盘底：外圆线性渐变 + 径向内阴影；线性渐变相对 VirtualCluster 对 x 镜像。
     */
    Canvas {
        id: staticDialCanvas
        anchors.fill: parent
        z: 0

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        Component.onCompleted: requestPaint()

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            var cx = width * 0.5
            var cy = height * 0.5
            var outerR = Math.min(width, height) * 0.5 - 4

            /* 外圈 45° 渐变，右表竖直轴镜像。 */
            var k = Math.SQRT1_2
            var lx0 = cx + outerR * k
            var ly0 = cy + outerR * k
            var lx1 = cx - outerR * k
            var ly1 = cy - outerR * k
            var bgGrd = ctx.createLinearGradient(lx0, ly0, lx1, ly1)
            bgGrd.addColorStop(0, "#4A05E3")
            bgGrd.addColorStop(1, "#060712")
            ctx.fillStyle = bgGrd
            ctx.beginPath()
            ctx.arc(cx, cy, outerR, 0, 2 * Math.PI)
            ctx.closePath()
            ctx.fill()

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
        }
    }

    /*
     * @brief: 中间背景圆：黑→紫径向 + 白描边。
     */
    Canvas {
        id: innerBgCircleCanvas
        anchors.fill: parent
        z: 1
        antialiasing: true
        renderStrategy: Canvas.Cooperative

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        Component.onCompleted: requestPaint()

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            var cx = width * 0.5
            var cy = height * 0.5
            var r = root._innerBgCircleR
            var rad = ctx.createRadialGradient(cx, cy, 0, cx, cy, r)
            rad.addColorStop(0, "#000000")
            rad.addColorStop(0.62, "#000000")
            rad.addColorStop(1, "#336001EF")
            ctx.save()
            ctx.beginPath()
            ctx.arc(cx, cy, r, 0, 2 * Math.PI)
            ctx.closePath()
            ctx.fillStyle = rad
            ctx.fill()
            ctx.strokeStyle = "rgba(255, 255, 255, 0.3)"
            ctx.lineWidth = 2
            ctx.stroke()
            ctx.restore()
        }
    }

    /*
     * @brief: 包一层以 clip+居中；子 Canvas 用逻辑边长的 trendLineOversample 倍作为像素缓冲，再 scale 回逻辑尺寸，使斜线/曲线在栅格化时更细腻，减轻「锯齿」感。
     */
    Item {
        id: trendLineHost
        anchors.fill: parent
        z: 2
        clip: true

        /*
         * @brief: 在较高分辨率下绘制曲线、网格与端点，最终视觉尺寸仍与 250 盘一致；子项的 scale 在 transformOrigin: Center 下以中心为基准缩小。
         */
        Canvas {
            id: trendLineCanvas
            width: Math.max(1, Math.round(trendLineHost.width * root.trendLineOversample))
            height: Math.max(1, Math.round(trendLineHost.height * root.trendLineOversample))
            anchors.centerIn: parent
            antialiasing: true
            /*
             * @brief: Immediate — appendTrendSample 每次请求立刻重绘；Cooperative 在部分嵌入式 GPU/驱动上会合并掉短时连续的 requestPaint，曲线看起来像卡住。
             */
            renderStrategy: Canvas.Immediate
            transformOrigin: Item.Center
            scale: 1.0 / root.trendLineOversample

            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            Component.onCompleted: requestPaint()

            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                if (root.width < 0.1) {
                    return
                }
                /*
                 * @brief: 缓冲区分辨率与 QML 逻辑宽度 root.width(250) 的比；所有「设计稿 250px 下」的线宽/半径都乘 k，在屏幕上的物理粗细不变。
                 */
                var k = width / root.width
                var cx = width * 0.5
                var cy = height * 0.5
                var innerR = (root._innerBgCircleR - 4) * k
                var padL = 8 * k
                var padR = 8 * k
                var padT = 30 * k
                var padB = 52 * k
                var px0 = cx - innerR + padL
                var px1 = cx + innerR - padR
                var py0 = cy - innerR + padT
                var py1 = cy + innerR - padB
                var pw = px1 - px0
                var ph = py1 - py0
                if (pw < 1 || ph < 1) {
                    return
                }
                var ymin = root.yAxisMin
                var ymax = root.yAxisMax
                var yspan = ymax - ymin
                if (yspan < 1e-6) {
                    yspan = 1
                }

                var samples = root.powerSamples
                if (!samples || samples.length < 2) {
                    return
                }

                /*
                 * @brief: 将 Wh/km 值映射为画布 y（二维坐标 y 向下增大，故大数值在图上方要反过来）。
                 * @param: val — 样点；py0, py1 — 绘图带上/下边；ymin, ymax — 数据域。
                 * @retval: 像素 y。
                 */
                function valueToY(val) {
                    var t = (val - ymin) / yspan
                    t = Math.max(0, Math.min(1, t))
                    return py1 - t * ph
                }

                var pts = []
                var n = samples.length
                for (var i = 0; i < n; i++) {
                    var x = px0 + (i / (n - 1)) * pw
                    var yv = valueToY(samples[i])
                    pts.push({
                        "x": x,
                        "y": yv
                    })
                }

                var ni = pts.length

                /*
                 * @brief: 用相邻点与前后邻点算 Catmull-Rom 等价的 cubic 控制点，整段 bezier 拼接成平滑线（Canvas 2D 通用写法）。
                 * @param: p0~p3 — 连续四点；p1~p2 为当前段；返回 cp1, cp2 两个控制点。
                 */
                function ctrlForSegment(p0, p1, p2, p3) {
                    return {
                        "cp1x": p1.x + (p2.x - p0.x) / 6,
                        "cp1y": p1.y + (p2.y - p0.y) / 6,
                        "cp2x": p2.x - (p3.x - p1.x) / 6,
                        "cp2y": p2.y - (p3.y - p1.y) / 6
                    }
                }

                /*
                 * @brief: 将当前 pts 的整条平滑样条写进 path，供先宽描后细描，避免重复循环代码。
                 * @param: ctx0 — 2D 上下文，须处于 beginPath 之前调用本函数，内部会 moveTo/bezier 闭合整条路径。
                 * @retval: 无
                 */
                function appendSmoothCurveToPath(ctx0) {
                    ctx0.moveTo(pts[0].x, pts[0].y)
                    for (var seg = 0; seg < ni - 1; seg++) {
                        var p0b = seg > 0 ? pts[seg - 1] : pts[0]
                        var p1b = pts[seg]
                        var p2b = pts[seg + 1]
                        var p3b = seg < ni - 2 ? pts[seg + 2] : p2b
                        var c = ctrlForSegment(p0b, p1b, p2b, p3b)
                        ctx0.bezierCurveTo(c.cp1x, c.cp1y, c.cp2x, c.cp2y, p2b.x, p2b.y)
                    }
                }

                /*
                 * @brief: 折线路径，仅 lineTo，供 ARM/低端时替代贝塞尔，CPU 更省。
                 * @param: ctx0 — 2D 上下文；依赖 pts 与 ni。
                 * @retval: 无
                 */
                function appendPolylineToPath(ctx0) {
                    ctx0.moveTo(pts[0].x, pts[0].y)
                    for (var ii = 1; ii < ni; ii++) {
                        ctx0.lineTo(pts[ii].x, pts[ii].y)
                    }
                }

                /*
                 * @brief: 按 useSmoothBezierCurve 选样条或折线，供光晕/主描边共用同一路径策略。
                 * @param: ctx0 — 2D 上下文。
                 * @retval: 无
                 */
                function appendMainCurveToPath(ctx0) {
                    if (root.useSmoothBezierCurve) {
                        appendSmoothCurveToPath(ctx0)
                    } else {
                        appendPolylineToPath(ctx0)
                    }
                }

                ctx.save()
                ctx.beginPath()
                ctx.arc(cx, cy, innerR, 0, 2 * Math.PI)
                ctx.closePath()
                ctx.clip()

                if (root.showTrendHGrid) {
                    /* 横向参考线；ARM 上 showTrendHGrid 为 false 时整段不画。 */
                    ctx.strokeStyle = "rgba(100, 100, 110, 0.35)"
                    ctx.lineWidth = Math.max(0.5, 1.0 * k)
                    for (var g = 0; g < 3; g++) {
                        var gy = py0 + (g / 2) * (py1 - py0)
                        ctx.beginPath()
                        ctx.moveTo(px0, gy)
                        ctx.lineTo(px1, gy)
                        ctx.stroke()
                    }
                }

                ctx.lineCap = "round"
                ctx.lineJoin = "round"
                if (root.trendCurveSoftGlow) {
                    /* 宽半透明底描边。 */
                    ctx.beginPath()
                    appendMainCurveToPath(ctx)
                    ctx.strokeStyle = "rgba(0, 229, 255, 0.22)"
                    ctx.lineWidth = 5.5 * k
                    ctx.stroke()
                }
                /* 主色实线。 */
                ctx.beginPath()
                appendMainCurveToPath(ctx)
                ctx.strokeStyle = "#00E5FF"
                ctx.lineWidth = 2.2 * k
                ctx.stroke()

                /* 最右侧最新点：白心 + 青淡描边。 */
                var last = pts[ni - 1]
                var dotR = 4.0 * k
                ctx.beginPath()
                ctx.arc(last.x, last.y, dotR, 0, 2 * Math.PI)
                ctx.fillStyle = "#ffffff"
                ctx.fill()
                ctx.lineWidth = 1.2 * k
                ctx.strokeStyle = "rgba(0, 229, 255, 0.5)"
                ctx.stroke()

                ctx.restore()
            }
        }
    }

    /*
     * @brief: 前景文字：仅底部大数字 + 小标题（如 AVG）；叠在曲线上方。
     */
    Item {
        anchors.fill: parent
        z: 4

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 25
            spacing: 4
            Text {
                id: mainNumber
                /* 演示/业务共用：无小数，与图一致。 */
                text: String(Math.round(root.displayedAvgWhPerKm))
                color: "#ffffff"
                font.pixelSize: 36
                font.bold: true
                anchors.horizontalCenter: parent.horizontalCenter
            }
            Text {
                text: root.bottomCaptionText
                color: "#999999"
                font.pixelSize: 11
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                anchors.horizontalCenter: parent.horizontalCenter
            }
        }
    }
}
