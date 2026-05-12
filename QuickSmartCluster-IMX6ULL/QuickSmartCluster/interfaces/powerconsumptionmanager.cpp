#include "powerconsumptionmanager.h"

#include <QtGlobal>

namespace {

/*
 * @brief: 与 docs/CAN_Protocol.md 一致：adc > 3700 视为未踩（level 亦为 0）。
 */
constexpr quint16 kAdcReleasedAbove = 3700;

/*
 * @brief: 无油门时的车速相关负载仿真（kW，按 speedRatio²），便于滑行降速时曲线仍略有变化。
 */
constexpr qreal kCoastLoadKw = 14.0;

} // namespace

PowerConsumptionManager::PowerConsumptionManager(QObject *parent)
    : QObject(parent)
    , m_smoothedKw(0)
    , m_vehicleSpeedKmh(0)
    , m_throttleLevel(0)
    , m_throttleAdc(0)
    , m_brakeLevel(0)
    , m_brakeAdc(0)
    , m_useCanDcBus(false)
    , m_canInstantKw(0)
    , m_emaAlpha(0.38)
    , m_idleKw(4.0)
    , m_maxThrottleKw(88.0)
    , m_brakeCutKw(42.0)
    , m_maxRegenKw(48.0)
{
    /*
     * @brief: 初值设为怠速基底 EMA，避免首帧从 0 跳变过大。
     */
    m_smoothedKw = m_idleKw;
    recomputeFromSimulation();
    /*
     * @brief: 保证 QML Connections 至少收到一次信号以灌入首帧曲线样点。
     */
    emit instantaneousKwChanged();
}

void PowerConsumptionManager::ingestThrottlePedal(quint8 level, quint16 adcRaw)
{
    m_throttleLevel = level;
    m_throttleAdc = adcRaw;
    if (!m_useCanDcBus)
        recomputeFromSimulation();
}

void PowerConsumptionManager::ingestBrakePedal(quint8 level, quint16 adcRaw)
{
    m_brakeLevel = level;
    m_brakeAdc = adcRaw;
    if (!m_useCanDcBus)
        recomputeFromSimulation();
}

void PowerConsumptionManager::setVehicleSpeedKmh(int kmh)
{
    const int bounded = qBound(0, kmh, 200);
    if (m_vehicleSpeedKmh == bounded)
        return;
    m_vehicleSpeedKmh = bounded;
    if (!m_useCanDcBus)
        recomputeFromSimulation();
}

void PowerConsumptionManager::ingestDcBusPowerKw(qreal kw)
{
    /*
     * @brief: 预留实测路径：启用后踏板模型不再覆盖瞬时计算。
     */
    m_useCanDcBus = true;
    m_canInstantKw = kw;

    const qreal prev = m_smoothedKw;
    m_smoothedKw = m_emaAlpha * kw + (1.0 - m_emaAlpha) * m_smoothedKw;
    if (!qFuzzyCompare(1.0 + prev, 1.0 + m_smoothedKw))
        emit instantaneousKwChanged();
}

qreal PowerConsumptionManager::pedalDepthFromSnapshot(quint8 level, quint16 adcRaw)
{
    /*
     * @brief: level==0 或未越过释放阈值视为深度 0；否则 ADC 越低踩得越狠。
     */
    if (level == 0 || adcRaw > kAdcReleasedAbove)
        return 0;
    const qreal span = static_cast<qreal>(kAdcReleasedAbove);
    qreal d = (span - static_cast<qreal>(adcRaw)) / span;
    d = qBound(0.0, d, 1.0);
    /*
     * @brief: 与离散档位结合：轻档同样抬高下限，避免仅靠 ADC 时曲线太平。
     */
    const qreal lvl = qBound(0.0, static_cast<qreal>(level) / 3.0, 1.0);
    return qBound(0.0, d * (0.55 + 0.45 * lvl), 1.0);
}

void PowerConsumptionManager::recomputeFromSimulation()
{
    /*
     * @brief: 车速因子：低速踏板功率基准略低，高速略降上限以外的写法此处做轻微抬高以示「功耗上去」。
     */
    const qreal speedRatio = m_vehicleSpeedKmh / 200.0;
    const qreal throttleBoost = 1.0 + 0.28 * speedRatio;

    const qreal thrDepth = pedalDepthFromSnapshot(m_throttleLevel, m_throttleAdc);
    const qreal brkDepth = pedalDepthFromSnapshot(m_brakeLevel, m_brakeAdc);

    /*
     * @brief: 牵引分量：怠速 + 与车速²相关的滑行负载（无踏板时仍有微弱起伏）+ 油门深度 × 峰值 × 车速修正。
     */
    qreal instant = m_idleKw + kCoastLoadKw * speedRatio * speedRatio;
    instant += m_maxThrottleKw * thrDepth * throttleBoost;

    /*
     * @brief: 刹车优先：削减牵引项并叠加与车速相关的模拟回收（负功率趋向）。
     */
    const qreal brakeDiminish = m_brakeCutKw * brkDepth * (0.85 + 0.15 * throttleBoost);
    instant -= brakeDiminish;

    const qreal regen = m_maxRegenKw * brkDepth * qBound(0.0, speedRatio, 1.0);
    instant -= regen;

    const qreal prev = m_smoothedKw;
    m_smoothedKw = m_emaAlpha * instant + (1.0 - m_emaAlpha) * m_smoothedKw;
    if (!qFuzzyCompare(1.0 + prev, 1.0 + m_smoothedKw))
        emit instantaneousKwChanged();
}
