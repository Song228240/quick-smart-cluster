#ifndef SPEEDMANAGER_H
#define SPEEDMANAGER_H

#include <QObject>
#include <QTimer>

/*
 * @brief: 车速仿真：接收 STM32 踏板快照（档位 + ADC 小端），按档位与当前车速计算每帧加/减速；松油门后先弱衰减再常态衰减。
 */
class SpeedManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int currentSpeed READ currentSpeed NOTIFY currentSpeedChanged)
    Q_PROPERTY(qreal speedProgress READ speedProgress NOTIFY currentSpeedChanged)
    /*
     * @brief: 与 MCU 刹车档位 0～3 一致；松开刹车后为 0。
     */
    Q_PROPERTY(int brakeSeverity READ brakeSeverity NOTIFY telemetryChanged)
    Q_PROPERTY(int throttlePedalLevel READ throttlePedalLevel NOTIFY telemetryChanged)
    Q_PROPERTY(int throttlePedalAdc READ throttlePedalAdc NOTIFY telemetryChanged)
    Q_PROPERTY(int brakePedalLevel READ brakePedalLevel NOTIFY telemetryChanged)
    Q_PROPERTY(int brakePedalAdc READ brakePedalAdc NOTIFY telemetryChanged)
    Q_PROPERTY(qreal lastAccelStepKmh READ lastAccelStepKmh NOTIFY telemetryChanged)
    Q_PROPERTY(qreal lastBrakeStepKmh READ lastBrakeStepKmh NOTIFY telemetryChanged)

public:
    explicit SpeedManager(QObject *parent = nullptr);

    int currentSpeed() const;
    qreal speedProgress() const;
    int brakeSeverity() const;

    int throttlePedalLevel() const { return m_throttleLevelRx; }
    int throttlePedalAdc() const { return m_throttleAdcRx; }
    int brakePedalLevel() const { return m_brakeLevelRx; }
    int brakePedalAdc() const { return m_brakeAdcRx; }
    qreal lastAccelStepKmh() const { return m_lastAccelStepKmh; }
    qreal lastBrakeStepKmh() const { return m_lastBrakeStepKmh; }

public slots:
    /*
     * @brief: 处理一帧油门 CAN（0x201）；level>0 时按档位、ADC、当前车速计算加速度并提速；level=0 停止牵引并进入滑行衰减相位。
     * @param: level — data[0]，0～3；与 MCU CalcPedalLevelFromADC 一致。
     * @param: adcRaw — data[1]|(data[2]<<8) 小端原始 ADC。
     */
    void ingestThrottlePedalCan(quint8 level, quint16 adcRaw);
    /*
     * @brief: 处理一帧刹车 CAN（0x200）；level>0 时持续踩刹车会累积 sustain，减速度加大；level=0 释放刹车。
     */
    void ingestBrakePedalCan(quint8 level, quint16 adcRaw);
    void setSpeed(int speed);
    void resetSpeed();

signals:
    void currentSpeedChanged();
    void telemetryChanged();

private slots:
    void onDecayTimer();

private:
    void updateSpeed(int newSpeed);

    static constexpr int MAX_SPEED_KMH = 200;
    static constexpr qreal DECAY_RATE = 2.0;
    static constexpr int UPDATE_INTERVAL_MS = 100;

    int m_currentSpeed;
    bool m_throttlePressed;
    bool m_brakePressed;

    int m_throttleLevelRx;
    int m_throttleAdcRx;
    int m_brakeLevelRx;
    int m_brakeAdcRx;
    qreal m_lastAccelStepKmh;
    qreal m_lastBrakeStepKmh;

    qint64 m_throttleReleaseAtMs;
    qint64 m_lastBrakeFrameMs;
    qint64 m_brakeSustainAccumMs;

    QTimer *m_decayTimer;
};

#endif // SPEEDMANAGER_H
