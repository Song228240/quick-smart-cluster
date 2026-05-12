#include "turnsignalmanager.h"
#include <QDebug>

/*
 * @brief: 转向灯闪烁间隔（毫秒）；500ms 对应 1Hz 闪烁频率（每秒亮灭一次）
 */
static constexpr int BLINK_INTERVAL_MS = 500;

TurnSignalManager::TurnSignalManager(QObject *parent)
    : QObject(parent)
    , m_blinkState(false)
    , m_leftTurnOn(false)
    , m_rightTurnOn(false)
    , m_hazardActive(false)
    , m_leftVisible(false)
    , m_rightVisible(false)
{
    /*
     * @brief: 创建闪烁定时器，设置间隔并连接槽函数
     */
    m_blinkTimer = new QTimer(this);
    m_blinkTimer->setInterval(BLINK_INTERVAL_MS);
    connect(m_blinkTimer, &QTimer::timeout, this, &TurnSignalManager::onBlinkTimer);
}

bool TurnSignalManager::leftTurnVisible() const
{
    return m_leftVisible;
}

bool TurnSignalManager::rightTurnVisible() const
{
    return m_rightVisible;
}

bool TurnSignalManager::hazardActive() const
{
    return m_hazardActive;
}

void TurnSignalManager::setLeftTurn(bool on)
{
    /*
     * @brief: 如果双闪灯正在激活，忽略单独的转向灯请求（双闪优先级更高）
     */
    if (m_hazardActive && on) {
        qDebug() << "[TurnSignal] 忽略左转请求：双闪灯已激活";
        return;
    }

    if (m_leftTurnOn == on) {
        return; /* 状态未改变，不做处理 */
    }

    m_leftTurnOn = on;
    qDebug() << "[TurnSignal] 左转向灯:" << (on ? "开启" : "关闭");

    /*
     * @brief: 开启左转向灯时，自动关闭右转向灯（互斥逻辑）
     */
    if (on && m_rightTurnOn) {
        m_rightTurnOn = false;
        updateRightVisible(false);
        qDebug() << "[TurnSignal] 自动关闭右转向灯（互斥）";
    }

    /*
     * @brief: 根据当前状态管理定时器和可见性
     */
    if (on || m_rightTurnOn || m_hazardActive) {
        /* 有灯需要闪烁，启动定时器 */
        if (!m_blinkTimer->isActive()) {
            m_blinkTimer->start();
            m_blinkState = true; /* 第一次立即亮 */
        }
        updateLeftVisible(m_blinkState);
    } else {
        /* 所有灯都关闭，停止定时器 */
        m_blinkTimer->stop();
        updateLeftVisible(false);
    }
}

void TurnSignalManager::setRightTurn(bool on)
{
    /*
     * @brief: 如果双闪灯正在激活，忽略单独的转向灯请求
     */
    if (m_hazardActive && on) {
        qDebug() << "[TurnSignal] 忽略右转请求：双闪灯已激活";
        return;
    }

    if (m_rightTurnOn == on) {
        return; /* 状态未改变，不做处理 */
    }

    m_rightTurnOn = on;
    qDebug() << "[TurnSignal] 右转向灯:" << (on ? "开启" : "关闭");

    /*
     * @brief: 开启右转向灯时，自动关闭左转向灯（互斥逻辑）
     */
    if (on && m_leftTurnOn) {
        m_leftTurnOn = false;
        updateLeftVisible(false);
        qDebug() << "[TurnSignal] 自动关闭左转向灯（互斥）";
    }

    /*
     * @brief: 根据当前状态管理定时器和可见性
     */
    if (on || m_leftTurnOn || m_hazardActive) {
        /* 有灯需要闪烁，启动定时器 */
        if (!m_blinkTimer->isActive()) {
            m_blinkTimer->start();
            m_blinkState = true; /* 第一次立即亮 */
        }
        updateRightVisible(m_blinkState);
    } else {
        /* 所有灯都关闭，停止定时器 */
        m_blinkTimer->stop();
        updateRightVisible(false);
    }
}

void TurnSignalManager::setHazard(bool on)
{
    if (m_hazardActive == on) {
        return; /* 状态未改变 */
    }

    m_hazardActive = on;
    emit hazardActiveChanged();
    qDebug() << "[TurnSignal] 双闪灯:" << (on ? "开启" : "关闭");

    if (on) {
        /*
         * @brief: 开启双闪灯时，保留转向灯开关状态但不单独闪烁
         *         双闪模式下，两个灯由同一个定时器控制同时闪烁
         */
        if (!m_blinkTimer->isActive()) {
            m_blinkTimer->start();
            m_blinkState = true;
        }
        /* 双闪开启时，两个灯都亮（同步闪烁） */
        updateLeftVisible(m_blinkState);
        updateRightVisible(m_blinkState);
    } else {
        /*
         * @brief: 关闭双闪灯后，恢复到之前的转向灯状态（如果有）
         */
        if (m_leftTurnOn || m_rightTurnOn) {
            /* 恢复到单灯闪烁模式 */
            updateLeftVisible(m_leftTurnOn && m_blinkState);
            updateRightVisible(m_rightTurnOn && m_blinkState);
        } else {
            /* 没有转向灯开启，停止定时器并关闭所有灯 */
            m_blinkTimer->stop();
            updateLeftVisible(false);
            updateRightVisible(false);
        }
    }
}

void TurnSignalManager::turnOffAll()
{
    qDebug() << "[TurnSignal] 关闭所有灯光";

    m_blinkTimer->stop();
    m_blinkState = false;
    m_leftTurnOn = false;
    m_rightTurnOn = false;
    m_hazardActive = false;

    updateLeftVisible(false);
    updateRightVisible(false);
    emit hazardActiveChanged();
}

void TurnSignalManager::onBlinkTimer()
{
    /*
     * @brief: 每次定时器触发，切换闪烁状态（亮 <-> 灭）
     */
    m_blinkState = !m_blinkState;

    if (m_hazardActive) {
        /* 双闪模式：两个灯同步闪烁 */
        updateLeftVisible(m_blinkState);
        updateRightVisible(m_blinkState);
    } else {
        /* 单灯模式：各自根据开关状态闪烁 */
        updateLeftVisible(m_leftTurnOn && m_blinkState);
        updateRightVisible(m_rightTurnOn && m_blinkState);
    }
}

void TurnSignalManager::updateLeftVisible(bool visible)
{
    if (m_leftVisible != visible) {
        m_leftVisible = visible;
        emit leftTurnVisibleChanged();
    }
}

void TurnSignalManager::updateRightVisible(bool visible)
{
    if (m_rightVisible != visible) {
        m_rightVisible = visible;
        emit rightTurnVisibleChanged();
    }
}
