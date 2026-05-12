#include "speedmanager.h"
#include "canprotocol.h"
#include <QDebug>
#include <QDateTime>
#include <cmath>

constexpr int SpeedManager::MAX_SPEED_KMH;
constexpr qreal SpeedManager::DECAY_RATE;
constexpr int SpeedManager::UPDATE_INTERVAL_MS;

SpeedManager::SpeedManager(QObject *parent)
    : QObject(parent)
    , m_currentSpeed(0)
    , m_throttlePressed(false)
    , m_brakePressed(false)
    , m_throttleLevelRx(0)
    , m_throttleAdcRx(0)
    , m_brakeLevelRx(0)
    , m_brakeAdcRx(0)
    , m_lastAccelStepKmh(0)
    , m_lastBrakeStepKmh(0)
    , m_throttleReleaseAtMs(0)
    , m_lastBrakeFrameMs(0)
    , m_brakeSustainAccumMs(0)
{
    m_decayTimer = new QTimer(this);
    m_decayTimer->setInterval(UPDATE_INTERVAL_MS);
    connect(m_decayTimer, &QTimer::timeout, this, &SpeedManager::onDecayTimer);
    m_decayTimer->start();

    qDebug() << "[SpeedManager] 初始化完成，当前车速:" << m_currentSpeed << "km/h";
}

int SpeedManager::currentSpeed() const
{
    return m_currentSpeed;
}

qreal SpeedManager::speedProgress() const
{
    return static_cast<qreal>(m_currentSpeed) / MAX_SPEED_KMH;
}

int SpeedManager::brakeSeverity() const
{
    return m_brakePressed ? m_brakeLevelRx : 0;
}

void SpeedManager::ingestThrottlePedalCan(quint8 level, quint16 adcRaw)
{
    m_throttleLevelRx = level;
    m_throttleAdcRx = static_cast<int>(adcRaw);
    emit telemetryChanged();

    const bool on = (level > 0);
    if (on) {
        m_throttlePressed = true;
        m_throttleReleaseAtMs = 0;

        /*
         * @brief: 每收到一帧加速报文都按「当前车速」重算加速度：高速 rollOff 小；档位 level 与 ADC 越大推力越大。
         */
        const qreal adcN =
            qBound(0.0, adcRaw / static_cast<qreal>(QscCanProtocol::kFsPedalAdcMax), 1.0);
        const qreal lvlW = qBound(0.0, level / 3.0, 1.0);
        const qreal speedRatio = m_currentSpeed / static_cast<qreal>(MAX_SPEED_KMH);
        qreal rollOff = std::pow(1.0 - speedRatio, 1.75);
        if (rollOff < 0.04)
            rollOff = 0.04;

        static constexpr qreal kThrottleGainPerCanFrame = 14.0;
        const int da = qRound(kThrottleGainPerCanFrame * lvlW * adcN * rollOff);
        if (da > 0) {
            const int ns = qMin(m_currentSpeed + da, MAX_SPEED_KMH);
            m_lastAccelStepKmh = static_cast<qreal>(ns - m_currentSpeed);
            updateSpeed(ns);
        } else {
            m_lastAccelStepKmh = 0;
        }
    } else {
        m_throttlePressed = false;
        m_lastAccelStepKmh = 0;
        /*
         * @brief: level=0 记录松开时刻，供 onDecayTimer 先做弱衰减（惯性滑行）再恢复正常衰减。
         */
        if (m_throttleReleaseAtMs == 0)
            m_throttleReleaseAtMs = QDateTime::currentMSecsSinceEpoch();
    }
}

void SpeedManager::ingestBrakePedalCan(quint8 level, quint16 adcRaw)
{
    m_brakeLevelRx = level;
    m_brakeAdcRx = static_cast<int>(adcRaw);
    emit telemetryChanged();

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const bool on = (level > 0);

    if (on) {
        m_brakePressed = true;
        /*
         * @brief: 持续收到刹车帧则累积 sustain，减速度逐渐变大（上限钳制）。
         */
        if (m_lastBrakeFrameMs > 0) {
            const qint64 dt = nowMs - m_lastBrakeFrameMs;
            if (dt > 0 && dt < 600)
                m_brakeSustainAccumMs += dt;
        }
        m_lastBrakeFrameMs = nowMs;

        const qreal adcN =
            qBound(0.0, adcRaw / static_cast<qreal>(QscCanProtocol::kFsPedalAdcMax), 1.0);
        const qreal lvlW = qBound(0.0, level / 3.0, 1.0);
        const qreal speedRatio = m_currentSpeed / static_cast<qreal>(MAX_SPEED_KMH);
        const qreal sustainBoost = 1.0 + qMin(m_brakeSustainAccumMs / 450.0, 2.5);

        static constexpr qreal kBrakeGainPerCanFrame = 11.0;
        int dd = qRound(kBrakeGainPerCanFrame * lvlW * adcN * sustainBoost
                        * (0.75 + 0.45 * speedRatio));
        dd = qMax(1, dd);
        const int ns = qMax(m_currentSpeed - dd, 0);
        m_lastBrakeStepKmh = static_cast<qreal>(m_currentSpeed - ns);
        updateSpeed(ns);
    } else {
        m_brakePressed = false;
        m_lastBrakeFrameMs = 0;
        m_brakeSustainAccumMs = 0;
        m_lastBrakeStepKmh = 0;
    }
}

void SpeedManager::setSpeed(int speed)
{
    const int clampedSpeed = qBound(0, speed, MAX_SPEED_KMH);
    updateSpeed(clampedSpeed);
}

void SpeedManager::resetSpeed()
{
    updateSpeed(0);
}

void SpeedManager::onDecayTimer()
{
    if (m_currentSpeed <= 0) {
        m_throttleReleaseAtMs = 0;
        return;
    }

    /*
     * @brief: 牵引或制动 active 时不在此叠加空气衰减（制动减速已由 CAN 帧完成）。
     */
    if (m_throttlePressed || m_brakePressed)
        return;

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    qreal coastMult = 1.0;
    /*
     * @brief: 松油门后短暂降低衰减系数，表现为「加速停止后的惯性滑行」，随后恢复正常衰减。
     */
    if (m_throttleReleaseAtMs > 0) {
        const qint64 dt = nowMs - m_throttleReleaseAtMs;
        if (dt < 280)
            coastMult = 0.28;
        else if (dt < 720)
            coastMult = 0.62;
        else
            m_throttleReleaseAtMs = 0;
    }

    const qreal decayFactor =
        0.5 + (m_currentSpeed / static_cast<qreal>(MAX_SPEED_KMH)) * 0.5;
    const int decay = qMax(1, qRound(DECAY_RATE * decayFactor * coastMult));

    int newSpeed = m_currentSpeed - decay;
    newSpeed = qMax(newSpeed, 0);

    if (newSpeed != m_currentSpeed) {
        if (m_currentSpeed > 20 || newSpeed == 0)
            qDebug() << "[SpeedManager] 惯性衰减:" << decay << "km/h 新车速=" << newSpeed << "km/h";
        updateSpeed(newSpeed);
    }
}

void SpeedManager::updateSpeed(int newSpeed)
{
    if (m_currentSpeed != newSpeed) {
        m_currentSpeed = newSpeed;
        emit currentSpeedChanged();
    }
}
