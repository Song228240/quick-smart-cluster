#ifndef TURNSIGNALMANAGER_H
#define TURNSIGNALMANAGER_H

#include <QObject>
#include <QTimer>

/*
 * @brief: 转向灯管理器；处理左转、右转、双闪灯的逻辑，包括互斥控制和闪烁效果。
 *         与 CanBusManager 配合，接收 CAN 消息后更新状态，供 QML 绑定显示。
 * @note: 左右转向灯互斥（开左关右，开右关左），双闪灯独立于转向灯状态。
 */
class TurnSignalManager : public QObject
{
    Q_OBJECT
    /*
     * @brief: 左转向灯是否可见（用于 QML 绑定，包含闪烁逻辑）
     * @retval: true 显示（亮），false 隐藏（灭）
     */
    Q_PROPERTY(bool leftTurnVisible READ leftTurnVisible NOTIFY leftTurnVisibleChanged)
    /*
     * @brief: 右转向灯是否可见（用于 QML 绑定，包含闪烁逻辑）
     * @retval: true 显示（亮），false 隐藏（灭）
     */
    Q_PROPERTY(bool rightTurnVisible READ rightTurnVisible NOTIFY rightTurnVisibleChanged)
    /*
     * @brief: 双闪灯（危险报警灯）是否激活
     * @retval: true 双闪激活，左右灯同时闪烁；false 未激活
     */
    Q_PROPERTY(bool hazardActive READ hazardActive NOTIFY hazardActiveChanged)

public:
    explicit TurnSignalManager(QObject *parent = nullptr);

    /*
     * @brief: 获取左转向灯当前可见状态
     * @retval: 左转向灯是否应该显示
     */
    bool leftTurnVisible() const;
    /*
     * @brief: 获取右转向灯当前可见状态
     * @retval: 右转向灯是否应该显示
     */
    bool rightTurnVisible() const;
    /*
     * @brief: 获取双闪灯激活状态
     * @retval: 双闪灯是否激活
     */
    bool hazardActive() const;

public slots:
    /*
     * @brief: 开启或关闭左转向灯（通过 CAN 消息触发）
     * @param: on — true 开启左转向灯，false 关闭
     * @note: 开启左转向灯时会自动关闭右转向灯（互斥逻辑）
     */
    void setLeftTurn(bool on);
    /*
     * @brief: 开启或关闭右转向灯（通过 CAN 消息触发）
     * @param: on — true 开启右转向灯，false 关闭
     * @note: 开启右转向灯时会自动关闭左转向灯（互斥逻辑）
     */
    void setRightTurn(bool on);
    /*
     * @brief: 开启或关闭双闪灯（通过 CAN 消息或按钮触发）
     * @param: on — true 开启双闪，false 关闭
     * @note: 双闪灯独立于转向灯状态，开启时左右灯同时闪烁
     */
    void setHazard(bool on);
    /*
     * @brief: 关闭所有转向灯和双闪灯（恢复到初始状态）
     */
    void turnOffAll();

signals:
    void leftTurnVisibleChanged();
    void rightTurnVisibleChanged();
    void hazardActiveChanged();

private slots:
    /*
     * @brief: 闪烁定时器槽函数；每次触发时切换灯的可见性，实现闪烁效果
     */
    void onBlinkTimer();

private:
    /*
     * @brief: 更新左转向灯的可见性并发送信号
     * @param: visible — 新的可见状态
     */
    void updateLeftVisible(bool visible);
    /*
     * @brief: 更新右转向灯的可见性并发送信号
     * @param: visible — 新的可见状态
     */
    void updateRightVisible(bool visible);

    /*
     * @brief: 闪烁状态标志；true 表示当前处于"亮"的阶段，false 表示"灭"的阶段
     */
    bool m_blinkState;
    /*
     * @brief: 左转向灯开关状态；true 表示用户开启了左转（不一定正在亮，受闪烁控制）
     */
    bool m_leftTurnOn;
    /*
     * @brief: 右转向灯开关状态；true 表示用户开启了右转（不一定正在亮，受闪烁控制）
     */
    bool m_rightTurnOn;
    /*
     * @brief: 双闪灯激活状态；true 表示双闪开启
     */
    bool m_hazardActive;
    /*
     * @brief: 左转向灯当前实际可见状态（供 QML 读取）
     */
    bool m_leftVisible;
    /*
     * @brief: 右转向灯当前实际可见状态（供 QML 读取）
     */
    bool m_rightVisible;
    /*
     * @brief: 闪烁定时器；控制转向灯闪烁频率（默认 500ms 间隔，即 1Hz 闪烁）
     */
    QTimer *m_blinkTimer;
};

#endif // TURNSIGNALMANAGER_H
