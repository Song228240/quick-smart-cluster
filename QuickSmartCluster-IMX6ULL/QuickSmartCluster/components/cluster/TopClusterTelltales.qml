import QtQuick 2.12
import QtQuick.Window 2.12
import QtQuick.Controls 2.0

/*
 * @brief: 窗口顶部：左侧两行实况天气；居中日期时间；右侧逆地理地址（字号 locationLabelFontPx 不变，右缘更贴边）。
 * @note: demoLatitude/demoLongitude 模拟天安门，后续可换 GPS；网络请求与 Key 配置见 C++ `AmapSvc`（Qt Network）。
 */
Item {
    id: root

    /*
     * @brief: 左转向灯是否点亮（仅控制显示；闪烁可由外部定时改此属性）。
     * @retval: （属性）
     */
    property bool leftTurnActive: false

    /*
     * @brief: 右转向灯是否点亮。
     * @retval: （属性）
     */
    property bool rightTurnActive: false

    /*
     * @brief: 远近光模式：0=全不显示，1=近光 icon，2=远光 icon。
     * @retval: （属性）
     */
    property int headlightMode: 0

    /*
     * @brief: 相对水平中心的左右偏移（像素）；转向灯对称分布。
     * @retval: （属性）
     */
    property int turnSignalCenterOffset: 104

    /*
     * @brief: 整块相对窗口顶边距（像素）。
     * @retval: （属性）
     */
    property int topEdgeMargin: 12

    /*
     * @brief: 整块左侧/时钟等与窗口边缘间距（像素）；右侧地址单独用 locationRightEdgeMargin 可更贴边。
     * @retval: （属性）
     */
    property int horizontalEdgeMargin: 20

    /*
     * @brief: 右侧地址区与窗口右缘间距（像素）；小于 horizontalEdgeMargin，减少右侧留白且不缩小字号。
     * @retval: （属性）
     */
    property int locationRightEdgeMargin: 8

    /*
     * @brief: 日期时间区域下缘到转向灯行的间距（像素）；数值越大仪表状态越靠下。
     * @retval: （属性）
     */
    property int telltalesRowTopMargin: 14

    /*
     * @brief: 转向灯图标边长（像素）；已缩小便于给时间条让位。
     * @retval: （属性）
     */
    property int turnIconSize: 28

    /*
     * @brief: 远近光图标相对转向灯行的垂直微调（像素）。
     * @retval: （属性）
     */
    property int headlightVerticalOffset: 0
    property int headlightIconSize: 26

    /*
     * @brief: 日期行、时间行字体像素大小（低分辨率屏略增大，便于阅读）。
     * @retval: （属性）
     */
    property int dateFontPx: 15
    property int timeFontPx: 20

    /*
     * @brief: 演示用纬度（度，北京天安门），后续可换真实定位源。
     * @retval: （属性）
     */
    property real demoLatitude: 39.9042

    /*
     * @brief: 演示用经度（度，北京天安门）。
     * @retval: （属性）
     */
    property real demoLongitude: 116.4074

    /*
     * @brief: 顶部定位图标高度（像素）；与经纬度字号成比例增大，低分辨率下仍清晰。
     * @retval: （属性）
     */
    property int locationIconHeight: 22

    /*
     * @brief: 地址主行字号（像素）；480p 等小屏加大，减少误触邻区。
     * @retval: （属性）
     */
    property int locationLabelFontPx: 17

    /*
     * @brief: 天气辅行字号（像素）；略小于地址行。
     * @retval: （属性）
     */
    property int locationWeatherFontPx: 13

    /*
     * @brief: 经纬度条热区左右内扩（像素），扩大可点范围，文字仍由 Row 排版。
     * @retval: （属性）
     */
    property int locationHitPaddingH: 14

    /*
     * @brief: 经纬度条热区上下内扩（像素）。
     * @retval: （属性）
     */
    property int locationHitPaddingV: 10

    /*
     * @brief: 经纬度条最小可点高度（像素），接近常见触控最小目标，低分屏至少 42。
     * @retval: （属性）
     */
    property int locationHitMinHeight: 42

    anchors.left: parent.left
    anchors.right: parent.right
    anchors.top: parent.top

    /*
     * @brief: 总高度 = 顶边距 + max(时间块, 左侧天气块, 右侧地址热区) + 间距 + 转向灯行 + 底留白。
     * @retval: （属性）
     */
    height: topEdgeMargin + Math.max(dateTimeBlock.height, weatherLeftBox.height, locationHitBox.height) + telltalesRowTopMargin + turnIconSize + 10

    /*
     * @brief: 当前系统日期字符串，由 updateClock() 写入。
     * @retval: 形如 yyyy-MM-dd
     */
    property string clockDateText: ""

    /*
     * @brief: 当前系统时间字符串，由 updateClock() 写入。
     * @retval: 形如 hh:mm:ss
     */
    property string clockTimeText: ""

    /*
     * @brief: 右侧主行：优先显示逆地理地址；加载中/错误时给出提示；无 AmapSvc 时退回经纬度字面量。
     * @retval: 单行字符串
     */
    function addressPrimaryLine() {
        if (typeof AmapSvc === "undefined")
            return demoLatitude.toFixed(4) + "°N, " + demoLongitude.toFixed(4) + "°E"
        if (AmapSvc.formattedAddress && AmapSvc.formattedAddress.length > 0)
            return AmapSvc.formattedAddress
        if (AmapSvc.networkBusy)
            return qsTr("定位中…")
        if (AmapSvc.lastErrorMessage && AmapSvc.lastErrorMessage.length > 0)
            return AmapSvc.lastErrorMessage
        return demoLatitude.toFixed(4) + "°N, " + demoLongitude.toFixed(4) + "°E"
    }

    /*
     * @brief: 左侧第一行：天气现象 + 气温；地址就绪后天气请求中显示「天气加载中」。
     * @retval: 字符串。
     */
    function weatherLeftPrimaryLine() {
        if (typeof AmapSvc === "undefined")
            return ""
        if (AmapSvc.networkBusy && AmapSvc.formattedAddress && AmapSvc.formattedAddress.length > 0 && !(AmapSvc.temperatureText && AmapSvc.temperatureText.length > 0))
            return qsTr("天气加载中…")
        var parts = []
        if (AmapSvc.weatherPhenomenon && AmapSvc.weatherPhenomenon.length > 0)
            parts.push(AmapSvc.weatherPhenomenon)
        if (AmapSvc.temperatureText && AmapSvc.temperatureText.length > 0)
            parts.push(AmapSvc.temperatureText)
        return parts.join(" ")
    }

    /*
     * @brief: 左侧第二行：湿度 + 风力（单行合并，避免四行堆叠）。
     * @retval: 字符串。
     */
    function weatherLeftSecondaryLine() {
        if (typeof AmapSvc === "undefined")
            return ""
        if (AmapSvc.networkBusy && AmapSvc.formattedAddress && AmapSvc.formattedAddress.length > 0 && !(AmapSvc.temperatureText && AmapSvc.temperatureText.length > 0))
            return ""
        var h = (AmapSvc.humidityText && AmapSvc.humidityText.length > 0) ? AmapSvc.humidityText : ""
        var w = (AmapSvc.windSummary && AmapSvc.windSummary.length > 0) ? AmapSvc.windSummary : ""
        if (h.length && w.length)
            return h + "  ·  " + w
        return h.length ? h : w
    }

    /*
     * @brief: 从系统时钟读取日期与时间并刷新绑定文本。
     * @param: 无；数据来自 JavaScript Date
     * @retval: 无
     */
    function updateClock() {
        var d = new Date()
        clockDateText = Qt.formatDateTime(d, "yyyy-MM-dd")
        clockTimeText = Qt.formatTime(d, "hh:mm:ss")
    }

    /*
     * @brief: 每秒触发一次，保证时间与系统一致。
     * @param: interval 1000 ms
     * @retval: 无
     */
    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: root.updateClock()
    }

    /*
     * @brief: 防抖定时器：GPS 可能同一帧改纬度、经度，合并为一次逆地理+天气请求。
     */
    Timer {
        id: amapCoordDebounceTimer
        interval: 80
        repeat: false
        onTriggered: {
            if (typeof AmapSvc !== "undefined")
                AmapSvc.applyCoordinatesAndRefresh(root.demoLatitude, root.demoLongitude)
        }
    }

    /*
     * @brief: 首帧即填充日期时间；并把演示经纬度推向高德客户端拉地址与天气。
     */
    Component.onCompleted: {
        root.updateClock()
        if (typeof AmapSvc !== "undefined")
            AmapSvc.applyCoordinatesAndRefresh(root.demoLatitude, root.demoLongitude)
    }

    /*
     * @brief: 演示经纬度被外部更新（将来 GPS）时触发防抖刷新。
     * @note: 使用 `function onFoo(){...}` 满足 Qt 对 Connections 的推荐写法，消除弃用警告。
     */
    Connections {
        target: root

        /*
         * @brief: 纬度变化时重启防抖定时器，合并短时间内的多次坐标写入。
         */
        function onDemoLatitudeChanged() {
            amapCoordDebounceTimer.restart()
        }

        /*
         * @brief: 经度变化时同上。
         */
        function onDemoLongitudeChanged() {
            amapCoordDebounceTimer.restart()
        }
    }

    /*
     * @brief: 顶部居中：第一行日期、第二行时间（系统本地时区）。
     */
    Item {
        id: dateTimeBlock
        anchors.top: parent.top
        anchors.topMargin: root.topEdgeMargin
        anchors.horizontalCenter: parent.horizontalCenter
        height: dateTimeColumn.height
        width: dateTimeColumn.width

        Column {
            id: dateTimeColumn
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 2

            Text {
                /*
                 * @brief: 显示 clockDateText；灰色略弱于时间主行。
                 */
                text: root.clockDateText
                color: "#c8c8c8"
                font.pixelSize: root.dateFontPx
                horizontalAlignment: Text.AlignHCenter
            }
            Text {
                /*
                 * @brief: 显示 clockTimeText；加粗白色便于扫读。
                 */
                text: root.clockTimeText
                color: "#ffffff"
                font.pixelSize: root.timeFontPx
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    /*
     * @brief: 左上角：实况天气固定两行（天气+气温 / 湿度+风力）；不展示接口 reporttime，嵌入式更易扫读。
     */
    Item {
        id: weatherLeftBox
        anchors.verticalCenter: dateTimeBlock.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: root.horizontalEdgeMargin
        width: weatherLeftColumn.width
        height: weatherLeftColumn.height

        Column {
            id: weatherLeftColumn
            spacing: 5
            /*
             * @brief: 左侧栏宽度：略增以利两行排版，仍保留中间时钟空间。
             */
            property int colW: Math.min(248, Math.max(100, root.width * 0.31))

            Text {
                width: parent.colW
                text: root.weatherLeftPrimaryLine()
                visible: text.length > 0
                color: "#eaeaea"
                /*
                 * @brief: 首行略大于辅行，嵌入式可读；未改动右侧地址字号 locationLabelFontPx。
                 */
                font.pixelSize: root.locationWeatherFontPx + 3
                font.bold: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignLeft
            }
            Text {
                width: parent.colW
                text: root.weatherLeftSecondaryLine()
                visible: text.length > 0
                color: "#c8c8c8"
                font.pixelSize: root.locationWeatherFontPx + 1
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignLeft
            }
        }
    }

    /*
     * @brief: 顶部信息区右侧：定位图标 + 逆地理地址一行；点击打开高德静态地图弹窗。
     * @note: parent 与 dateTimeBlock 垂直居中对齐，避免压到中央时间。
     */
    Item {
        id: locationHitBox
        anchors.verticalCenter: dateTimeBlock.verticalCenter
        anchors.right: parent.right
        anchors.rightMargin: root.locationRightEdgeMargin
        /*
         * @brief: 在文字外加宽高，扩大触控命中区域（低分辨率难点准）。
         */
        width: locationRow.implicitWidth + 2 * root.locationHitPaddingH
        height: Math.max(root.locationHitMinHeight, locationRow.implicitHeight + 2 * root.locationHitPaddingV)

        Row {
            id: locationRow
            anchors.centerIn: parent
            spacing: 6

            Image {
                /*
                 * @brief: 资源 resources/position.svg，与文字同排。
                 */
                height: root.locationIconHeight
                width: height
                fillMode: Image.PreserveAspectFit
                smooth: true
                source: "qrc:/images/resources/position.svg"
            }
            Column {
                /*
                 * @brief: 仅保留逆地理主行，天气已移至左上角 weatherLeftBox。
                 */
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                /*
                 * @brief: 地址 Text 最大宽度 300px（强制）；超出换行；窄屏时不小于 96。
                 */
                property int colW: Math.min(300, Math.max(96, Math.floor(root.width * 0.48)))

                Text {
                    id: locationAddressText
                    /*
                     * @brief: 绑定 AmapSvc 逆地理结果或状态提示。
                     */
                    width: parent.colW
                    text: root.addressPrimaryLine()
                    color: "#ffffff"
                    font.pixelSize: root.locationLabelFontPx
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignRight
                }
            }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            /*
             * @brief: 打开静态地图弹窗；URL 由 AmapSvc.staticMapUrl1024() 生成。
             */
            onClicked: mapPreviewPopup.open()
        }
    }

    /*
     * @brief: 居中模态弹窗：高德静态地图；Flickable 拖动；滚轮与双指仅在本地放大/缩小当前图片（不重新请求）；标题栏 ± 仍可调高德层级并拉图。
     * @note: URL 由 `AmapSvc.staticMapUrl1024()` 使用 staticMapZoom；Key 见 interfaces/amaplocationweatherclient.cpp。
     */
    Popup {
        id: mapPreviewPopup
        parent: Window.window ? Window.window.contentItem : root.parent
        modal: true
        /*
         * @brief: 不抢键盘焦点，降低与嵌入式输入法/焦点链冲突的概率。
         */
        focus: false
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        /*
         * @brief: 弹窗边距略增，配合更大字号标题与按钮，适合低分辨率触控。
         */
        padding: 16

        /*
         * @brief: 交给 Image 的 HTTPS URL；关闭弹窗时清空以释放缓存引用。
         * @retval: 字符串，可能为空（未配置 Key 或尚未拼装）。
         */
        property string amapStaticMapUrl: ""

        /*
         * @brief: 错误提示文案（未配置 Key、或 Image 加载失败时由脚本/Image 回调写入）。
         * @retval: 字符串。
         */
        property string amapMapErrorText: ""

        readonly property real _winW: Window.window ? Window.window.width : (root.parent ? root.parent.width : 800)
        readonly property real _winH: Window.window ? Window.window.height : (root.parent ? root.parent.height : 480)

        width: Math.min(_winW * 0.92, 720)
        height: Math.min(_winH * 0.78, 460)
        anchors.centerIn: parent

        /*
         * @brief: 使用 C++ 拼装静态地图 URL（固定 1024×1024；zoom 取自 AmapSvc.staticMapZoom，参见高德 staticmap）。
         * @retval: 无；写入 amapStaticMapUrl / amapMapErrorText。
         */
        function rebuildAmapStaticUrl() {
            mapPreviewPopup.amapMapErrorText = ""
            if (typeof AmapSvc === "undefined") {
                mapPreviewPopup.amapStaticMapUrl = ""
                mapPreviewPopup.amapMapErrorText = qsTr("AmapSvc 未注入（请检查 main.cpp 注册）。")
                return
            }
            var url = AmapSvc.staticMapUrl1024()
            if (!url || url.length === 0) {
                mapPreviewPopup.amapStaticMapUrl = ""
                mapPreviewPopup.amapMapErrorText = qsTr("未配置高德 Key：请在 interfaces/amaplocationweatherclient.cpp 内填写 kUserAmapWebServiceKeyInSource，或设置环境变量 QSC_AMAP_WEB_KEY。")
                return
            }
            mapPreviewPopup.amapStaticMapUrl = url
        }

        /*
         * @brief: 按固定步数调节高德静态图 zoom（仅标题栏「+/−」使用）；到达 1 或 17 时不再变化。
         * @param: steps — int；+1 表示放大一级（zoom 数字变大、地图更近），−1 表示缩小一级。
         * @retval: 无；内部调用 rebuildAmapStaticUrl() 重新拉图。
         */
        function bumpStaticMapZoomBySteps(steps) {
            if (steps === 0 || typeof AmapSvc === "undefined")
                return
            var z = AmapSvc.staticMapZoom + steps
            z = Math.max(1, Math.min(17, z))
            if (z === AmapSvc.staticMapZoom)
                return
            AmapSvc.staticMapZoom = z
            rebuildAmapStaticUrl()
        }

        /*
         * @brief: 仅对当前已显示的静态图做「放大镜」式缩放（改 mapDragImage.scale），不向高德重新请求。
         * @param: direction — int；>0 放大一档，<0 缩小一档（内部乘/除固定倍数并夹在 1～maxLocalMapScale）。
         * @param: vx — real，锚点在地图可视区内的 x（与 mapImageFlick 坐标一致，一般为鼠标滚轮位置）。
         * @param: vy — real，锚点 y。
         * @retval: 无
         */
        function applyLocalMapWheelZoom(direction, vx, vy) {
            if (mapPreviewPopup.amapStaticMapUrl.length <= 0)
                return
            var maxS = mapViewportItem.maxLocalMapScale
            var stepFactor = mapViewportItem.localMapWheelStepFactor
            var S_old = mapDragImage.scale
            var S_new = S_old * (direction > 0 ? stepFactor : (direction < 0 ? 1 / stepFactor : 1))
            S_new = Math.max(1, Math.min(maxS, S_new))
            if (Math.abs(S_new - S_old) < 1e-5)
                return
            var cx = mapImageFlick.contentX + vx
            var cy = mapImageFlick.contentY + vy
            var ratio = S_new / S_old
            var nx = cx * ratio - vx
            var ny = cy * ratio - vy
            mapDragImage.scale = S_new
            var maxX = Math.max(0, mapImageFlick.contentWidth - mapImageFlick.width)
            var maxY = Math.max(0, mapImageFlick.contentHeight - mapImageFlick.height)
            mapImageFlick.contentX = Math.max(0, Math.min(maxX, nx))
            mapImageFlick.contentY = Math.max(0, Math.min(maxY, ny))
        }

        /*
         * @brief: 把静态图内容的几何中心对齐到地图可视区（Flickable）中心；高德 markers 在图中心时，定位点即落在屏幕中间。
         * @retval: 无；依赖当前 mapDragImage.scale 与 mapImageFlick 的 contentWidth/Height、width/height。
         */
        function centerStaticMapInViewport() {
            if (mapPreviewPopup.amapStaticMapUrl.length <= 0)
                return
            var vw = mapImageFlick.width
            var vh = mapImageFlick.height
            if (vw < 1 || vh < 1)
                return
            var cw = mapImageFlick.contentWidth
            var ch = mapImageFlick.contentHeight
            var maxX = Math.max(0, cw - vw)
            var maxY = Math.max(0, ch - vh)
            var nx = (cw - vw) / 2
            var ny = (ch - vh) / 2
            mapImageFlick.contentX = Math.max(0, Math.min(maxX, nx))
            mapImageFlick.contentY = Math.max(0, Math.min(maxY, ny))
        }

        /*
         * @brief: 弹窗布局完成后再触发 URL 拼装，避免偶发尺寸为 0。
         * @param: interval 80 ms，一次性触发。
         */
        Timer {
            id: amapLayoutTimer
            interval: 80
            repeat: false
            onTriggered: mapPreviewPopup.rebuildAmapStaticUrl()
        }

        /*
         * @brief: 图片 Ready 后延后一帧再算居中，避免 Flickable.width/height 尚未更新导致算错。
         */
        Timer {
            id: centerMapAfterReadyTimer
            interval: 0
            repeat: false
            onTriggered: mapPreviewPopup.centerStaticMapInViewport()
        }

        onOpened: {
            mapPreviewPopup.amapStaticMapUrl = ""
            mapPreviewPopup.amapMapErrorText = ""
            /*
             * @brief: 每次打开弹窗将缩放重置为 15，便于对比；+/- 再按需调整。
             */
            if (typeof AmapSvc !== "undefined")
                AmapSvc.staticMapZoom = 15
            amapLayoutTimer.start()
        }

        onAboutToHide: {
            amapLayoutTimer.stop()
            centerMapAfterReadyTimer.stop()
            mapPreviewPopup.amapStaticMapUrl = ""
            mapPreviewPopup.amapMapErrorText = ""
        }

        background: Rectangle {
            color: "#1e1e22"
            radius: 8
            border.width: 1
            border.color: "#444448"
        }

        contentItem: Column {
            id: mapPopupColumn
            spacing: 10
            width: Math.max(50, mapPreviewPopup.width - 2 * mapPreviewPopup.padding)

            Item {
                id: mapPopupHeaderRow
                width: parent.width
                /*
                 * @brief: 标题栏高度：容纳标题、缩放工具条与关闭按钮。
                 */
                height: Math.max(48, mapTitleText.implicitHeight, zoomToolbar.implicitHeight, closeMapButton.implicitHeight)

                Text {
                    id: mapTitleText
                    anchors.left: parent.left
                    anchors.right: zoomToolbar.left
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    /*
                     * @brief: 弹窗标题：优先显示逆地理地址摘要。
                     */
                    text: {
                        if (typeof AmapSvc !== "undefined" && AmapSvc.formattedAddress && AmapSvc.formattedAddress.length > 0)
                            return qsTr("地图（高德）— ") + AmapSvc.formattedAddress
                        return qsTr("地图（高德）— ") + root.demoLatitude.toFixed(4) + "°N, " + root.demoLongitude.toFixed(4) + "°E"
                    }
                    color: "#f0f0f0"
                    font.pixelSize: 18
                    font.bold: true
                    elide: Text.ElideRight
                    wrapMode: Text.NoWrap
                }

                Row {
                    id: zoomToolbar
                    anchors.right: closeMapButton.left
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 6

                    Button {
                        id: zoomOutButton
                        /*
                         * @brief: 缩小一级 zoom（更远视图）；低至 1 级禁用。
                         */
                        text: qsTr("−")
                        font.pixelSize: 20
                        font.bold: true
                        topPadding: 8
                        bottomPadding: 8
                        leftPadding: 14
                        rightPadding: 14
                        enabled: typeof AmapSvc !== "undefined" && AmapSvc.staticMapZoom > 1
                        onClicked: {
                            mapPreviewPopup.bumpStaticMapZoomBySteps(-1)
                        }
                    }
                    Text {
                        id: zoomLevelLabel
                        /*
                         * @brief: 显示当前静态图 zoom（与 AmapSvc.staticMapZoom 同步）。
                         */
                        text: (typeof AmapSvc !== "undefined") ? (qsTr("缩放") + " " + AmapSvc.staticMapZoom) : qsTr("缩放 —")
                        color: "#dddddd"
                        font.pixelSize: 15
                        font.bold: true
                        verticalAlignment: Text.AlignVCenter
                    }
                    Button {
                        id: zoomInButton
                        /*
                         * @brief: 放大一级 zoom（更近视图）；高至 17 级禁用。
                         */
                        text: qsTr("+")
                        font.pixelSize: 20
                        font.bold: true
                        topPadding: 8
                        bottomPadding: 8
                        leftPadding: 14
                        rightPadding: 14
                        enabled: typeof AmapSvc !== "undefined" && AmapSvc.staticMapZoom < 17
                        onClicked: {
                            mapPreviewPopup.bumpStaticMapZoomBySteps(1)
                        }
                    }
                }

                Button {
                    id: closeMapButton
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("关闭")
                    font.pixelSize: 17
                    topPadding: 12
                    bottomPadding: 12
                    leftPadding: 22
                    rightPadding: 22
                    onClicked: mapPreviewPopup.close()
                }
            }

            Item {
                id: mapViewportItem
                /*
                 * @brief: 静态图可视区域；内部 Flickable 支持鼠标/手指拖动浏览大图。
                 */
                width: parent.width
                height: Math.max(160, mapPreviewPopup.height - mapPopupHeaderRow.height - 2 * mapPreviewPopup.padding - mapPopupColumn.spacing - 14)
                clip: true

                /*
                 * @brief: 本地缩放上限（与 PinchHandler.maximumScale 一致），滚轮/捏合都不会超过该倍数。
                 */
                readonly property real maxLocalMapScale: 4
                /*
                 * @brief: 滚轮每「一档」对 scale 的乘法因子（略大于 1，手感接近逐级放大）。
                 */
                readonly property real localMapWheelStepFactor: 1.12

                Flickable {
                    id: mapImageFlick
                    anchors.fill: parent
                    /*
                     * @brief: 不设 flickableDirection：嵌入式部分裁剪版 Qt 对枚举名/裸整数校验不一致（曾出现 unknown enumeration）。
                     * @note: 默认 Auto 策略在 contentWidth/Height 大于视口时仍可在横向与纵向拖动（与高正方形图 + 扁视口场景匹配）。
                     */
                    interactive: mapPreviewPopup.amapStaticMapUrl.length > 0
                    /*
                     * @brief: 内容尺寸含双指缩放系数 scale（scale 由 PinchHandler 写在 Image 上）；原点取左上角便于与 Flickable 内容宽高一致。
                     */
                    contentWidth: mapDragImage.width * mapDragImage.scale
                    contentHeight: mapDragImage.height * mapDragImage.scale

                    Image {
                        id: mapDragImage
                        /*
                         * @brief: 将静态图宽度拉伸到与 Popup 内可视区同宽，竖向超出部分通过 Flickable 拖动查看。
                         * @note: 图源为 1024×1024，此处显示为「可视宽度 × 可视宽度」正方形，避免横向留白。
                         */
                        width: Math.max(1, mapImageFlick.width)
                        height: width
                        /*
                         * @brief: 与 contentWidth/contentHeight 计算一致：从左上角缩放，避免拖动区域与视觉错位。
                         */
                        transformOrigin: Item.TopLeft
                        asynchronous: true
                        cache: false
                        smooth: true
                        fillMode: Image.Stretch
                        source: mapPreviewPopup.amapStaticMapUrl
                        visible: mapPreviewPopup.amapStaticMapUrl.length > 0

                        /*
                         * @brief: 仪表盘触控双指捏合：在当前已加载的静态图上做像素级放大（1～maxLocalMapScale），不发起新的高德静态图请求。
                         * @note: 需要更远/更近的真实地图比例尺时用标题栏 ±（会改 staticMapZoom 并拉图）。
                         */
                        PinchHandler {
                            minimumScale: 1
                            maximumScale: mapViewportItem.maxLocalMapScale
                        }

                        /*
                         * @brief: 新图就绪或失败时更新提示；就绪时复位本地 scale，并把滚动条调到「图中心对准视口中心」（定位点在图心时不跑偏）。
                         */
                        onStatusChanged: {
                            if (status === Image.Ready) {
                                mapPreviewPopup.amapMapErrorText = ""
                                mapDragImage.scale = 1
                                centerMapAfterReadyTimer.restart()
                            } else if (status === Image.Error && mapPreviewPopup.amapStaticMapUrl.length > 0) {
                                mapPreviewPopup.amapMapErrorText = qsTr("地图图片加载失败（网络、HTTPS 证书、Key 类型或域名白名单等）。")
                            }
                        }
                    }
                }

                /*
                 * @brief: 叠在 Flickable 之上拦截滚轮／触控板滚动，只做本地放大缩小图片（锚点为指针下像素）；不调用高德 zoom。
                 */
                MouseArea {
                    id: mapWheelCapture
                    anchors.fill: parent
                    /*
                     * @brief: 不接管鼠标按键与触控按下，仅用于 wheel 信号；避免挡住单指拖动地图。
                     */
                    acceptedButtons: Qt.NoButton
                    hoverEnabled: true
                    z: 1
                    onWheel: {
                        if (mapPreviewPopup.amapStaticMapUrl.length <= 0)
                            return
                        wheel.accepted = true
                        /*
                         * @brief: angleDelta 典型 ±120；仅有 pixelDelta 时用阈值减少触控板高频事件的逐级抖动。
                         */
                        var ad = wheel.angleDelta.y
                        var pd = wheel.pixelDelta.y
                        var dir = 0
                        if (ad !== 0)
                            dir = ad > 0 ? 1 : -1
                        else if (Math.abs(pd) >= 40)
                            dir = pd < 0 ? 1 : -1
                        if (dir === 0)
                            return
                        /*
                         * @brief: wheel.x/y 相对本 MouseArea，与 Flickable 视口对齐，用于缩放时固定指针下的地图点。
                         */
                        mapPreviewPopup.applyLocalMapWheelZoom(dir, wheel.x, wheel.y)
                    }
                }

                Text {
                    /*
                     * @brief: Key 缺失或加载失败时的提示，叠在地图区域上方可读。
                     * @note: z 高于 mapWheelCapture（MouseArea），否则错误文案会被滚轮热区盖住。
                     */
                    z: 2
                    anchors.fill: parent
                    visible: mapPreviewPopup.amapMapErrorText.length > 0
                    text: mapPreviewPopup.amapMapErrorText
                    color: "#ffaaaa"
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }

    /*
     * @brief: 左转向；锚在日期时间块下方，整体下移。
     */
    Image {
        id: leftTurnImage
        anchors.top: dateTimeBlock.bottom
        anchors.topMargin: root.telltalesRowTopMargin
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: -root.turnSignalCenterOffset

        width: root.turnIconSize
        height: root.turnIconSize
        fillMode: Image.PreserveAspectFit
        smooth: true
        source: "qrc:/images/resources/left_turn_light.svg"
        visible: root.leftTurnActive
    }

    /*
     * @brief: 右转向；与左转对称。
     */
    Image {
        id: rightTurnImage
        anchors.top: dateTimeBlock.bottom
        anchors.topMargin: root.telltalesRowTopMargin
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: root.turnSignalCenterOffset

        width: root.turnIconSize
        height: root.turnIconSize
        fillMode: Image.PreserveAspectFit
        smooth: true
        source: "qrc:/images/resources/right_turn_light.svg"
        visible: root.rightTurnActive
    }

    /*
     * @brief: 远近光 states：off / lowBeam / highBeam。
     */
    Item {
        id: headlightRoot
        anchors.top: dateTimeBlock.bottom
        anchors.topMargin: root.telltalesRowTopMargin + root.headlightVerticalOffset
        anchors.horizontalCenter: parent.horizontalCenter

        width: root.headlightIconSize
        height: root.headlightIconSize

        Image {
            id: nearBeamImage
            anchors.centerIn: parent
            width: root.headlightIconSize
            height: root.headlightIconSize
            fillMode: Image.PreserveAspectFit
            smooth: true
            source: "qrc:/images/resources/short_light.svg"
            visible: false
        }

        Image {
            id: farBeamImage
            anchors.centerIn: parent
            width: root.headlightIconSize
            height: root.headlightIconSize
            fillMode: Image.PreserveAspectFit
            smooth: true
            source: "qrc:/images/resources/far_light.svg"
            visible: false
        }

        state: {
            if (root.headlightMode === 1)
                return "lowBeam"
            if (root.headlightMode === 2)
                return "highBeam"
            return "off"
        }

        states: [
            State {
                name: "off"
                PropertyChanges {
                    target: nearBeamImage
                    visible: false
                }
                PropertyChanges {
                    target: farBeamImage
                    visible: false
                }
            },
            State {
                name: "lowBeam"
                PropertyChanges {
                    target: nearBeamImage
                    visible: true
                }
                PropertyChanges {
                    target: farBeamImage
                    visible: false
                }
            },
            State {
                name: "highBeam"
                PropertyChanges {
                    target: nearBeamImage
                    visible: false
                }
                PropertyChanges {
                    target: farBeamImage
                    visible: true
                }
            }
        ]
    }
}
