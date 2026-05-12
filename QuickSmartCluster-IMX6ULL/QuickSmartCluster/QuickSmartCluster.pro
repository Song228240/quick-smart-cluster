QT += quick network serialport concurrent serialbus

qtHaveModule(mqtt) {
    QT += mqtt
    DEFINES += QSC_WITH_QT_MQTT=1
} else {
    message("Qt MQTT module not found: building without QMqttClient (set QT_FATAL_WARNINGS=0). VehicleTelemetryMqtt will no-op until you install libqt5mqtt5 / Qt MQTT dev.")
}

# Qt5/Qt6 头文件依赖 ISO C++11；交叉工具链默认常为 C++98，不显式开启会导致 arm-poky-g++ 编译失败
CONFIG += c++11

# 供桌面调试时定位 scripts/cross_build_imx6ull.py（main.cpp 可选调用）
DEFINES += QUICKSMART_PROJECT_ROOT=\\\"$$PWD\\\"

# 仅执行交叉编译脚本：在工程根目录运行 make imx6ull
imx6ull.commands = python3 $$shell_path($$PWD/scripts/cross_build_imx6ull.py)
imx6ull.target = imx6ull
QMAKE_EXTRA_TARGETS += imx6ull

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
        interfaces/vehicletelemetrymqtt.cpp \
        interfaces/amaplocationweatherclient.cpp \
        interfaces/apputils.cpp \
        interfaces/canbusmanager.cpp \
        interfaces/powerconsumptionmanager.cpp \
        interfaces/runtimememorylogger.cpp \
        interfaces/serialmanager.cpp \
        interfaces/turnsignalmanager.cpp \
        interfaces/speedmanager.cpp \
        main.cpp

RESOURCES += qml.qrc \
    res.qrc

contains(QMAKE_CXX, .*arm.*-linux.*) | contains(QMAKE_CXX, .*poky.*) {
    message("Building for ARM target")

    # 与 CONFIG+=c++11 协同；个别 SDK 下显式写出，避免 qmake 未把标准选项传给当前 CXX
    QMAKE_CXXFLAGS += -std=gnu++11
    QMAKE_CXXFLAGS += -D_GLIBCXX_USE_CXX11_ABI=0

    SYSROOT = /opt/fsl-imx-x11/4.1.15-2.1.0/sysroots/cortexa7hf-neon-poky-linux-gnueabi

    INCLUDEPATH += $$SYSROOT/usr/include

    LIBS += -L$$SYSROOT/usr/lib \
            -lopencv_core \
            -lopencv_imgproc \
            -lopencv_imgcodecs \
            -lopencv_highgui
} else {
    # x86 Linux 本地编译
    message("Building for x86 host")

    # 使用 pkg-config 或手动指定
    CONFIG += link_pkgconfig
    PKGCONFIG += opencv4

    # 如果 pkg-config 不行，手动指定：
    # INCLUDEPATH += /usr/include/opencv4
    # LIBS += -lopencv_core -lopencv_imgproc -lopencv_imgcodecs -lopencv_highgui
}

# Additional import path used to resolve QML modules in Qt Creator's code model
QML_IMPORT_PATH =

# Additional import path used to resolve QML modules just for Qt Quick Designer
QML_DESIGNER_IMPORT_PATH =

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
        interfaces/vehicletelemetrymqtt.h \
        interfaces/amaplocationweatherclient.h \
        interfaces/apputils.h \
        interfaces/canprotocol.h \
        interfaces/canbusmanager.h \
        interfaces/powerconsumptionmanager.h \
        interfaces/runtimememorylogger.h \
        interfaces/serialmanager.h \
        interfaces/turnsignalmanager.h \
        interfaces/speedmanager.h
