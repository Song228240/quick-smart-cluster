#ifndef POWERCONSUMPTIONMANAGER_H
#define POWERCONSUMPTIONMANAGER_H

#include <QObject>

/*
 * @brief: 瞬时功率（仿真）管理：根据油门/刹车 CAN 快照与车速映射仿真 kW，EMA 平滑后供右侧曲线与大字绑定。
 * @note:
 *   - 本期仅有 FSR402→ADC→0x200/0x201，无高压采样；踏板 ADC 语义见 docs/CAN_Protocol.md（adc>3700 视为未踩）。
 *   - 预留 ingestDcBusPowerKw：日后若 MCU/BMS 上报实测功率则切换数据源。
 */

class PowerConsumptionManager : public QObject
{
    Q_OBJECT
    /*
     * @brief: 平滑后的瞬时功率（kW），供 QML 绑定与 appendTrendSample。
     */
    Q_PROPERTY(qreal instantaneousKw READ instantaneousKw NOTIFY instantaneousKwChanged)

public:
    /*
     * @brief: 功率数据来源（预留实测 CAN）。
     */
    enum DataSource {
        SimulatedPedal = 0,
        CanDcBus = 1
    };
    Q_ENUM(DataSource)

    explicit PowerConsumptionManager(QObject *parent = nullptr);

    qreal instantaneousKw() const { return m_smoothedKw; }

public slots:
    /*
     * @brief: 接收油门踏板快照（与 SpeedManager 同源）；内部缓存并重算仿真功率。
     * @param: level — CAN data[0]，0～3；0 表示未踩。
     * @param: adcRaw — 12 位 ADC 小端合成值，0～4095。
     */
    void ingestThrottlePedal(quint8 level, quint16 adcRaw);
    /*
     * @brief: 接收刹车踏板快照；刹车越深仿真功率降幅越大并可叠加模拟回收。
     * @param: level — CAN data[0]，0～3。
     * @param: adcRaw — 同上。
     */
    void ingestBrakePedal(quint8 level, quint16 adcRaw);
    /*
     * @brief: 由 SpeedManager 车速变化驱动，用于踏板模型里的车速增益（滑行时功率仍能回落）。
     * @param: kmh — 当前车速 km/h，0～200。
     */
    void setVehicleSpeedKmh(int kmh);
    /*
     * @brief: 预留：接入直流侧实测功率（kW）；调用后将 dataSource 视为 CanDcBus 直至复位策略另行定义。
     * @param: kw — 实测瞬时功率，放电为正、回收为负（与整车约定一致）。
     */
    void ingestDcBusPowerKw(qreal kw);

signals:
    void instantaneousKwChanged();

private:
    /*
     * @brief: 根据缓存踏板与车速计算目标 kW，经 EMA 更新 m_smoothedKw，必要时 emit。
     */
    void recomputeFromSimulation();
    /*
     * @brief: 将原始踏板 ADC + level 映射为 0～1 踩下深度（高位 ADC = 未踩）。
     */
    static qreal pedalDepthFromSnapshot(quint8 level, quint16 adcRaw);

    qreal m_smoothedKw;

    int m_vehicleSpeedKmh;
    quint8 m_throttleLevel;
    quint16 m_throttleAdc;
    quint8 m_brakeLevel;
    quint16 m_brakeAdc;

    bool m_useCanDcBus;
    qreal m_canInstantKw;

    /*
     * @brief: EMA 系数 α：越大越跟手、越小越平滑。
     */
    qreal m_emaAlpha;

    /*
     * @brief: 滑行/附件基底功率（kW）。
     */
    qreal m_idleKw;
    qreal m_maxThrottleKw;
    qreal m_brakeCutKw;
    qreal m_maxRegenKw;
};

#endif // POWERCONSUMPTIONMANAGER_H
