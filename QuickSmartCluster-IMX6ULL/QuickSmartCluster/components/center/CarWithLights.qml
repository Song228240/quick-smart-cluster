import QtQuick 2.12

/*
 * @brief: 中间区域「车身 + 外灯/内灯」叠图；可见性仍由 C++ 注入的 SerialMgr 控制。
 *         BlurProvider 为 rootContext 全局属性，无需 import。
 */
Item {
    id: root
    implicitWidth: 200
    implicitHeight: 280

    Image {
        id: carImg
        anchors.centerIn: parent
        width: 100
        height: width
        source: "qrc:/images/resources/car.svg"

        Image {
            id: outLightImage
            anchors {
                centerIn: parent
                verticalCenterOffset: -100
            }
            width: 200
            height: 150
            source: "qrc:/images/resources/out-light.svg"
            Component.onCompleted:  {
                if (BlurProvider.loadImage(source)) {
                    console.log("load blured image")
                    outLightImage.source = BlurProvider.getBlurImageUrl()
                    console.log("source", outLightImage.source)
                }
            }

            visible: SerialMgr.outLightVisible
            Image {
                id: innerLightImage
                anchors {
                    bottom: outLightImage.bottom
                    horizontalCenter: outLightImage.horizontalCenter
                }
                width: 100
                height: 100
                source: "qrc:/images/resources/inner-light.svg"
                visible: SerialMgr.innerLightVisible
                Component.onCompleted:  {
                    if (BlurProvider.loadImage(source)) {
                        console.log("load blured image")
                        innerLightImage.source = BlurProvider.getBlurImageUrl()
                        console.log("source", innerLightImage.source)
                    }
                }
            }
        }
    }
}
