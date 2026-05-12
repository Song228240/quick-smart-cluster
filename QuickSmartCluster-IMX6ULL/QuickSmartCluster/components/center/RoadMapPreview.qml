import QtQuick 2.12

/*
 * @brief: 中间偏下的道路示意图层（rode.svg）；仅占位布局，后续可接导航/路径逻辑。
 */
Item {
    id: root
    width: 200
    height: 200

    Image {
        id: sourceImage
        anchors.fill: parent
        source: "qrc:/images/resources/rode.svg"
        visible: true
    }
}
