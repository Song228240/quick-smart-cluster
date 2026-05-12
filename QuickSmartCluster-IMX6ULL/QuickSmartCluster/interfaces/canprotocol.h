#ifndef CANPROTOCOL_H
#define CANPROTOCOL_H

#include <QtGlobal>
#include <QByteArray>
#include <QVariantList>

/*
 * @brief: IMX 侧 CAN 载荷解析，与当前 STM32 `main.c` 行为对齐（踏板快照 + 转向灯事件）。
 * @note:
 *   - 转向灯 / 双闪 / **气囊模拟** `SendCAN_Event`：`0x100`～`0x103` 同一布局；data[0]=state(0/1)，data[1..2]=uint16 value **小端**，data[3]=0。
 *   - 刹车 0x200 / 油门 0x201 `SendCAN_PedalSnapshot`：data[0]=档位 level 0～3（0=未踩），
 *     data[1..2]=ADC 原始值 0～4095 **小端**（低字节在先），data[3]=0。
 */

namespace QscCanProtocol {

constexpr int kPayloadDlcExpected = 4;

constexpr quint16 kFsPedalAdcMax = 4095;

/*
 * @brief: 解析踏板快照帧（0x200 / 0x201）；ADC 按 MCU 与小端：`adcRaw = data[1] | (data[2] << 8)`。
 * @param: payload — CAN payload。
 * @param: level — 输出 data[0]，0～3。
 * @param: adcRaw — 输出 12 位量级原始 ADC。
 * @retval: payload 长度 ≥3 为 true。
 */
inline bool unpackPedalSnapshotLe(const QByteArray &payload, quint8 &level, quint16 &adcRaw)
{
    level = 0;
    adcRaw = 0;
    if (payload.size() < 3)
        return false;
    level = static_cast<quint8>(static_cast<unsigned char>(payload.at(0)));
    const quint8 lo = static_cast<quint8>(static_cast<unsigned char>(payload.at(1)));
    const quint8 hi = static_cast<quint8>(static_cast<unsigned char>(payload.at(2)));
    adcRaw = static_cast<quint16>(static_cast<quint16>(lo) | (static_cast<quint16>(hi) << 8));
    return true;
}

/*
 * @brief: 转向灯事件帧 data[0]：1=开，0=关。
 */
inline bool turnEventIsOn(const QByteArray &payload)
{
    if (payload.size() < 1)
        return false;
    return static_cast<unsigned char>(payload.at(0)) != 0;
}

/*
 * @brief: 通用按字节读出前 4 字节（仿真 / 其它 ID 兼容）。
 */
inline void unpackPayloadBestEffortBytes(const QByteArray &payload,
                                         quint8 &b0,
                                         quint8 &b1,
                                         quint8 &b2,
                                         quint8 &b3)
{
    b0 = b1 = b2 = b3 = 0;
    const int n = payload.size();
    if (n >= 1)
        b0 = static_cast<quint8>(static_cast<unsigned char>(payload.at(0)));
    if (n >= 2)
        b1 = static_cast<quint8>(static_cast<unsigned char>(payload.at(1)));
    if (n >= 3)
        b2 = static_cast<quint8>(static_cast<unsigned char>(payload.at(2)));
    if (n >= 4)
        b3 = static_cast<quint8>(static_cast<unsigned char>(payload.at(3)));
}

inline void unpackPayloadBestEffort(const QVariantList &payload,
                                    quint8 &b0,
                                    quint8 &b1,
                                    quint8 &b2,
                                    quint8 &b3)
{
    QByteArray bytes;
    bytes.reserve(payload.size());
    for (int i = 0; i < payload.size(); ++i)
        bytes.append(static_cast<char>(static_cast<unsigned char>(payload.at(i).toUInt() & 0xFFU)));
    unpackPayloadBestEffortBytes(bytes, b0, b1, b2, b3);
}

} // namespace QscCanProtocol

#endif // CANPROTOCOL_H
