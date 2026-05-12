# i.MX 6UltraLite 参考手册 — 第 24 章中文译文

> 来源：工程内 `docs/IMX6UL参考手册.pdf` 提取文本（Chapter 24 Flexible Controller Area Network / FLEXCAN）。  
> 译文由机器翻译 API 自英文生成，**未对技术含义做改写**；寄存器名、位名、信号名等仍以原文为准。  
> 若与 PDF 原版有出入，**以 NXP 英文原版手册为准**。

---

Chapter 24
灵活控制器局域网（ FLEXCAN ）
24.1概述
Flexible Controller Area Network (FLEXCAN)模块是一种
控制器根据CAN 2.0B协议实施CAN协议
规格。
CAN协议主要设计用于车辆串行数据总线会议
该领域的具体要求：实时处理，在EMI中可靠运行

车辆环境、成本效益和所需带宽。FLEXCAN
模块是CAN协议规范的完整实现，它支持
标准和扩展消息帧。 支持64个消息缓冲区。

24.1.1框图
下图显示了一般框图，其中描述了FLEXCAN模块中实现的主要子块，包括

存储邮箱、Rx全局掩码寄存器、Rx单个掩码寄存器、Rx FIFO
和Rx FIFO ID过滤器。
提供对64个邮箱和6深度Rx FIFO的支持。 子模块的功能将在后续章节中进行描述。

i.MX 6UltraLite应用处理器参考手册，修订版1 ， 2016年4月
飞思卡尔半导体公司

1025

概述

IPS

IRQ

控制
房东
接口

寄存器

MB 0
Rx
匹配

MB 1
MB 5

Tx
仲裁

MB 63

RAM
FlexCAN

Tx Pin

RX Pin

协议
发动机

CAN Bus
图24-1. FLEXCAN框图

i.MX 6UltraLite应用处理器参考手册，修订版1 ， 2016年4月
1026

飞思卡尔半导体公司

第二十四章柔性控制器局域网（ FLEXCAN ）

24.1.2 FLEXCAN模块功能
FLEXCAN模块包括以下独特的传统功能：
• 2.0B版
•标准数据和远程帧
•扩展数据和远程帧

•零到八个字节的数据长度
•可编程比特率高达1 Mb/sec
•与内容相关的寻址
• 8字节数据长度的灵活邮箱
•每个邮箱可配置为Rx或Tx ，均支持标准和扩展
messages
•每个邮箱的单个处方掩码寄存器
•全功能Rx FIFO ，可存储6帧和内部指针
处理
•变速器中止功能

•强大的Rx FIFO ID过滤功能，能够将传入的ID与128匹配
扩展， 256个标准或512个部分（ 8位） ID ，最多32个单独掩码
capability
•与之前的FLEXCAN版本100%向后兼容
•未使用的结构空间可用作通用RAM空间
•仅收听模式功能
•可编程回送模式，支持自检操作

•可编程传输优先级方案：最低ID、最低缓冲区数或
最高优先级
•基于16位自由运行计时器的时间戳
•全球网络时间，由特定消息同步
•与传输介质（外部收发器）无关的可屏蔽中断
假定）
•由于高优先级消息的仲裁方案，延迟时间短
•低功耗模式，可编程唤醒总线活动

•可配置的Glitch滤波器宽度，用于在唤醒时过滤CAN总线上的噪音
•远程请求帧可以自动处理或通过软件处理。
•正常模式下的ID过滤器配置
•位时间设置和配置位只能在冻结模式下写入
• Tx邮箱状态（最低优先级缓冲区或空缓冲区）
•同步位状态，通知模块与CAN总线同步
•传输消息的CRC状态

•匹配过程中邮箱和Rx FIFO之间可选择的优先级
i.MX 6UltraLite应用处理器参考手册，修订版1 ， 2016年4月
飞思卡尔半导体公司

1027

概述

24.1.3操作模式
FLEXCAN模块有四种功能模式：正常模式（用户和主管）、
冻结模式、仅侦听模式和回送模式。 还有两个低功耗
模式：禁用模式和停止模式。

•正常模式（用户或主管） ：
在正常模式下，模块操作接收和/或传输消息帧，
错误得到正常处理，所有CAN协议功能都已启用。用户和
主管模式在访问某些受限控制寄存器方面有所不同。
•冻结模式：
当MCR寄存器中的FRZ位被断言时，它被启用。 如果启用，则冻结模式

在MCR中设置HALT位或在MCU请求调试模式时输入
mCR寄存器中的FRZ_ACK位由FlexCAN断言。在此
模式，不进行帧的传输或接收，并且与CAN总线同步
已丢失。有关详细信息，请参阅冻结模式。
•仅收听模式：
当控制寄存器中的LOM位被断言时，模块进入此模式。在

此模式下，传输被禁用，所有错误计数器被冻结，模块运行
处于CAN错误被动模式。 仅由另一个CAN站确认的消息
将收到。如果FLEXCAN检测到尚未确认的消息，它将
标记BIT0错误（无需更改REC ） ，就好像它试图确认
消息。
•环回模式：

当控制寄存器中的LPB位被断言时，模块进入此模式。在此
模式下， FLEXCAN执行可用于自检操作的内部环回。
发射器的比特流输出在内部反馈到接收器输入。
FLEXCAN_RX输入引脚被忽略， FLEXCAN_TX输出转到隐性
状态（逻辑“1” ）。FLEXCAN在传输和处理其

自己传输的消息作为从远程节点接收的消息。在这种模式下，
FLEXCAN忽略CAN帧确认字段中ACK槽期间发送的位
以确保正确接收自己的消息。 发送和接收中断都是
已生成。
•模块禁用模式：

i.MX 6UltraLite应用处理器参考手册，修订版1 ， 2016年4月
1028

飞思卡尔半导体公司

第二十四章柔性控制器局域网（ FLEXCAN ）

当MCR寄存器中的MDIS位被断言并
lPM_ACK由FlexCAN断言。 禁用时，模块请求
禁用CAN协议引擎和控制器主机接口子模块的时钟。 退出此模式是通过否定MCR寄存器中的MDIS位来完成的。请参阅
有关详细信息，请参阅模块禁用模式。
•停止模式：

当在ARM级别请求停止模式时，进入此低功耗模式，
MCR寄存器中的LPM_ACK位由FlexCAN断言。 在停止模式下，
模块将自己置于非活动状态，然后通知机械臂时钟可以
在全球范围内关闭。 退出此模式发生在停止模式请求
移除或在CAN总线和自唤醒机制上检测到活动时

已启用。有关详细信息，请参阅停止模式。

24.2外部信号
FLEXCAN模块有两个I/O信号。
表24-1. FLEXCAN外部信号
信号
FLEXCAN1_RX

FLEXCAN1_TX

FLEXCAN2_RX

FLEXCAN2_TX

说明

电极片

模式

FLEXCAN接收PIN。此PIN是
来自CAN总线的接收引脚
收发器。主导状态是
由逻辑电平“0”表示。
隐性状态表示为
逻辑级别“1”。

ENET1_RX_DATA1

ALT4

LCD_DATA09

ALT8

SD1_DATA1

ALT3

UART3_RTS_B

ALT2

FLEXCAN传输引脚。此引脚是
传输引脚到CAN总线
收发器。主导状态是
由逻辑电平“0”表示。
隐性状态表示为
逻辑级别“1”。

ENET1_RX_DATA0

ALT4

LCD_DATA08

ALT8

SD1_DATA0

ALT3

UART3_CTS_B

ALT2

FLEXCAN接收PIN。此PIN是
来自CAN总线的接收引脚
收发器。主导状态是
由逻辑电平“0”表示。

隐性状态表示为
逻辑级别“1”。

ENET1_TX_DATA0

ALT4

LCD_DATA11

ALT8

SD1_DATA3

ALT3

UART2_RTS_B

ALT2

FLEXCAN传输引脚。此引脚是
传输引脚到CAN总线
收发器。主导状态是
由逻辑电平“0”表示。
隐性状态表示为
逻辑级别“1”。

ENET1_RX_EN

ALT4

LCD_DATA10

ALT8

SD1_DATA2

ALT3

UART2_CTS_B

ALT2

方向
I

O

I

O

i.MX 6UltraLite应用处理器参考手册，修订版1 ， 2016年4月
飞思卡尔半导体公司

1029

时钟

24.3时钟
此处提供的表格描述了FLEXCAN的时钟源。
有关时钟设置、配置和选通，请参阅时钟控制器模块（ CCM ）
信息。
表24-2. FLEXCAN时钟
时钟名称

时钟根

说明

ipg_clk

ipg_clk_root

外设时钟

ipg_clk_chi

ipg_clk_root

CHI CLOCK

ipg_clk_pe

can_clk_root

协议引擎时钟

ipg_clk_pe_nogate

can_clk_root

协议引擎时钟（无门控）

ipg_clk_s

ipg_clk_root

外设存取时钟

mem_ram_CLK

ipg_clk_root

RAM时钟

24.4消息缓冲区结构
消息缓冲区地址： Base + 0x0080-0x047C
FLEXCAN模块使用的消息缓冲区结构如图所示
可在此处找到。

扩展帧和标准帧（分别为29位标识符和11位标识符）
表示在CAN规范中使用。
表24-3.消息缓冲区结构
31 30 29 28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10 9
0x0

0x4 PRIO

代码

S I R DLC
R
T
D
R
R
E

身份证件标准

8

7

6

5

4

3

2

1

0

时间戳

ID扩展

0x8数据字节0

数据字节1

数据字节2

数据字节3

0xC数据字节4

数据字节5

数据字节6

数据字节7

代码-消息缓冲区代码

i.MX 6UltraLite应用处理器参考手册，修订版1 ， 2016年4月
1030

飞思卡尔半导体公司

第二十四章柔性控制器局域网（ FLEXCAN ）

计划工作站（ CPU ）和FLEXCAN可以访问（读取或写入）此4位字段
模块本身，作为消息缓冲区匹配和仲裁过程的一部分。

编码如下表所示。 有关其他功能说明，请参阅
信息。
表24-4. Rx缓冲区的消息缓冲区代码
代码说明

SRV1

Rx代码
之前

RRS3

Rx代码
之后

接收
新
框架

评论

successfu
l
reception2

0b0000 ： INACTIVEMB未激活。

未激活

-

-

-

MB不参与匹配
流程。

0b0100:空-

空

-

完整

-

成功接收帧时（之后

布展流程，详见布展） ，
代码字段会自动更新为
已满。

完整

是

完整

-

阅读C/S单词，然后
解锁MB （ SRV ）并不会使
代码返回为空。 它仍然是满的。如果
新帧被移动到MB之后的MB
已维修，但代码仍保持满。
有关匹配详细信息，请参阅匹配流程
与完整代码相关。

否

泛滥成灾-

如果MB已满，则将新帧移动到
在计划工作站（ CPU ）为其提供服务之前，代码
字段会自动更新为溢出。
有关详细信息，请参阅匹配流程
溢出行为。

是

完整

-

如果代码字段指示超限，
计划工作站（ CPU ）已维护MB ，当新帧
移动到MB ，代码将返回完整。

否

泛滥成灾-

如果代码字段已经指示超限，
必须移动另一个新帧， MB

将再次被覆盖，代码将
保持超支。请参阅匹配流程
了解有关超限行为的详细信息。

TANSWER (0
0b1110 ）

远程应答被配置为识别
接收到远程请求帧，之后
MB设置为传输响应帧。
代码自动更改为TANSWER
(0b1110).请参阅匹配过程
详情。

MB处于活动状态且
空。
0b0010 ：满MB。

0b0110 ：超限超限

MB正在被覆盖
进入一个完整的缓冲区。

0b1010 ： RANSWER4 - RANSWER A帧已配置
识别遥控器
请求框架和
传输响应
框架作为回报。

如果CTRL2 [RRS]被否定，则发送响应
每当远程请求帧带有
收到相同的ID。
-

1

此代码在匹配期间被忽略，
仲裁过程。请参阅匹配过程
了解详情。

表格在下一页继续……

i.MX 6UltraLite应用处理器参考手册，修订版1 ， 2016年4月
飞思卡尔半导体公司

1031

消息缓冲区结构

表24-4. Rx缓冲区的消息缓冲区代码（续）
代码说明

SRV1

Rx代码
之前
接收
新
框架

代码[0] = 1b1 ：忙- BUSY5
FlexCAN正在更新
mB的内容。
计划工作站（ CPU ）不得
访问MB。

RRS3

Rx代码
之后

评论

successfu
l
reception2
-

完整

-

泛滥成灾-

表示MB正在更新，它将
自动反转，不会干扰
下一个代码。

1. SRV ：服务型MB。 MB通过读取计时器或其他MB读取和解锁。
2.在将帧移动到MB （布置过程）后，帧被视为成功接收。 请参阅布置以了解
details)
3.远程请求从CTRL2寄存器存储位。 有关详细信息，请参阅CTRL2。

4.代码4 'b1010不被视为Tx ，带有此代码的MB不应中止。
5.请注意，对于Tx MB ，读取时应忽略忙位，除非MCR寄存器中设置了AEN位。如果此位
，则对应的MB不参与匹配过程。

表24-5. Tx缓冲区的消息缓冲区代码
代码说明

Tx代码
在tx之前
框架

MB
RT
R

Tx代码
之后
成功
transmissio
n

评论

0b1000 ：未激活-未激活
MB未激活

-

-

MB不参与仲裁程序。

0b1001:中止MB被中止

中止

-

-

MB不参与仲裁程序。

0b1100 ：数据-

数据

0

未激活

无条件传输数据帧一次。传输后，
MB自动返回非活动状态。

0b1100 ：远程-远程
MB是Tx遥控器
请求帧(MB)
RTR必须为1)

1

空

无条件传输远程请求帧一次。之后
传输时， MB会自动变为Rx Empty MB
使用相同的身份证件。

0b1110: TANSWER
- MB是Tx
响应帧
从传入的
远程请求
框架

-

RANSWER

这是一个中间代码，会自动写入
由于与远程请求帧匹配而导致的CHI MB。
远程响应帧将无条件传输

一次，然后代码将自动返回到RANSWER
（ 0b1010 ） ， CPU也可以用同样的效果写出这个代码。

MB是Tx数据
帧（ MB RTR
必须为0 ）

TANSWER

远程响应帧可以是数据帧或
另一个远程请求帧，具体取决于RTR位值。
有关详细信息，请参阅匹配流程和仲裁流程。

SRR -替代远程请求

i.MX 6UltraLite应用处理器参考手册，修订版1 ， 2016年4月
1032

飞思卡尔半导体公司

第二十四章柔性控制器局域网（ FLEXCAN ）

固定隐性钻头，仅在扩展格式中使用。 用户必须将其设置为“1” ，用于
传输（ Tx缓冲区） ，并将与CAN总线上接收的值一起存储，用于
Rx接收缓冲区。它可以作为隐性或显性接收。如果FLEXCAN

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

receives this bit as dominant, then it is interpreted as arbitration loss.
1= Recessive value is compulsory for transmission in Extended Format frames
0= Dominant is not a valid value for transmission in Extended Format frames
IDE - ID Extended Bit
This bit identifies whether the frame format is standard or extended. It is also used as part
of the reception filter.
1= Frame format is extended
0= Frame format is standard

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

RTR - Remote Transmission Request
This bit affects the behavior of Remote Frames and is part of the reception filter. Refer to
the tables above and RRS bit in Control 2 Register (FLEXCAN_CTRL2) for additional
details.
If FLEXCAN transmits this bit as '1' (recessive) and receives it as '0' (dominant), it is
interpreted as arbitration loss. If this bit is transmitted as '0' (dominant), then if it is

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

received as '1' (recessive), the FLEXCAN module treats it as bit error. If the value
received matches the value transmitted, it is considered as a successful bit transmission.
1= Indicates the current MB has a Remote Frame to be transmitted if MB is Tx. If the
MB is Rx then incoming Remote Request Frames may be stored.
0= Indicates the current MB has a Data Frame to be transmitted. In Rx MB it may be
considered in matching processes.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

DLC - Length of Data in Bytes
This 4-bit field is the length (in bytes) of the Rx or Tx data, which is located in offset
0x08 through 0x0F of the MB space (see the first table above). In reception, this field is
written by the FLEXCAN module, copied from the DLC (Data Length Code) field of the
received frame. In transmission, this field is written by the ARM and corresponds to the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

DLC field value of the frame to be transmitted. When RTR=1, the Frame to be
transmitted is a Remote Frame and does not include the data field, regardless of the
Length field. The DLC field indicates which DATA BYTEs are valid as shown in the
table below.
TIME STAMP - Free-Running Counter Time Stamp

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1033

Rx FIFO Structure

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This 16-bit field is a copy of the Free-Running Timer, captured for Tx and Rx frames at
the time when the beginning of the Identifier field appears on the CAN bus.
PRIO - Local priority
This 3-bit field is only used when MCR[LPRIO_EN] bit is asserted and it only makes
sense for Tx mailboxes. These bits are not transmitted. They are appended to the regular
ID to define the transmission priority. See Arbitration process.
ID - Frame Identifier

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

In Standard Frame format, only the 11 most significant bits (28 to 18) are used for frame
identification in both receive and transmit cases. The 18 least significant bits are ignored.
In Extended Frame format, all bits are used for frame identification in both receive and
transmit cases.
DATA BYTE 0-7 - Data Field
Up to eight bytes can be used for a data frame.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

For Rx frames, the data is stored as it is received from the CAN bus. DATA BYTE (n) is
valid only if n is less than DLC as shown in the table below.
For Tx frames, the CPU prepares the data field to be transmitted within the frame.
Table 24-6. DATA BYTEs validity
DLC

Valid DATA BYTEs

0

none

1

DATA BYTE 0

2

DATA BYTE 0-1

3

DATA BYTE 0-2

4

DATA BYTE 0-3

5

DATA BYTE 0-4

6

DATA BYTE 0-5

7

DATA BYTE 0-6

8

DATA BYTE 0-7

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

24.5 Rx FIFO Structure
When the MCR[RFEN] bit is set, the memory area from $80 to $DC (which is normally
occupied by MBs 0 to 5) is used by the reception FIFO engine.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1034

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

The region 0x80-0x8C contains the output of the FIFO which must be read by the CPU as

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

a Message Buffer. This output contains the oldest message received and not read yet. The
region 0x90-0xDC is reserved for internal use of the FIFO engine.
An additional memory area, that starts at 0xE0 and may extend up to 0x2DC (normally
occupied by MBs 6 up to 37) depending on the CTRL2[RFFN] field setting, contains the
ID Filter Table (configurable from 8 to 128 memory positions) that specifies filtering

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

criteria for accepting frames into the FIFO.Table 24-7 shows the Rx FIFO data structure.
Each ID Filter Table Element occupies an entire 32-bit word and can be compounded by
one, two or four Identifier Acceptance Filters (IDAF) depending on the MCR[IDAM]
field setting. Table 24-8, Table 24-9 and Table 24-10 show the IDAF indexation. Table
24-11 show the three different formats that the IDAF can assume, depending on the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

MCR[IDAM] field setting. Note that all elements of the table must have the same format.
See Rx FIFO for more information.
Out of reset, the ID Filter Table flexible memory area defaults to 0xE0 and only extends
to 0xFC, which corresponds to MBs 6 to 7 for RFFN=0.
Table 24-7. Rx FIFO Structure
31 30 29 28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10 9
0x80

S I

R DLC

8

7

6

5

4

3

2

1

0

TIME STAMP

R D T
R E R
0x84
0x88

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

ID Standard

ID Extended

Data Byte 0

Data Byte 1

Data Byte 2

Data Byte 3

0x8C Data Byte 4

Data Byte 5

Data Byte 6

Data Byte 7

0x90

Reserved

to
0xDC
0xE0

ID Filter Table Element 0

0xE4

ID Filter Table Element 1

0xE8

ID Filter Table Elements 2 through 125

to
0x2D
4
0x2D ID Filter Table Element 126
8
0x2D ID Filter Table Element 127
C

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Freescale Semiconductor, Inc.

1035

Rx FIFO Structure

Table 24-8. Position of ID Filter Table Elements in format A
Element 31

0

0

IDAF0

1

IDAF1

2

Identifier Acceptance Filter 2 through 125

through
125
126

IDAF126

127

IDAF127

Table 24-9. Position of ID Filter Table Elements in format B
Element 31

16 15

0

IDAF0

IDAF1

1

IDAF2

IDAF3

2

Identifier Acceptance Filter 4 through 251

0

through
125
126

IDAF252

IDAF253

127

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

IDAF254

IDAF255

Table 24-10. Position of ID Filter Table Elements in format C
Element 31

24 23

16 15

8

7

0

0

IDAF0

IDAF1

IDAF2

IDAF3

1

IDAF4

IDAF5

IDAF6

IDAF7

2

Identifier Acceptance Filter 8 through 503

through
125
126

IDAF504

IDAF505

IDAF506

IDAF507

127

IDAF508

IDAF509

IDAF510

IDAF511

Table 24-11. Identifier Acceptance Filter Format A,B and C

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Format 31 30 29 28 27 26 25 24 23 22 21 20 19 18 17 16 15 14 13 12 11 10 9

8

7

6

5

4

A

R ID RXIDA
T E
(Standard = 29-19, Extended = 29-1)
R

B

R ID RXIDB_0
T E
(Standard = 29-19, Extended = 29-16)
R

R ID RXIDB_1
T E
(Standard = 13-3, Extended = 13-0)
R

C

RXIDC_0

RXIDC_2

RXIDC_1

3

2

1

0

RXIDC_3

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1036

Freescale Semiconductor, Inc.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Chapter 24 Flexible Controller Area Network (FLEXCAN)

Table 24-11. Identifier Acceptance Filter Format A,B and C
(Std/Ext = 31-24)

(Std/Ext = 23-16)

(Std/Ext = 15-8)

(Std/Ext = 7-0)

RTR - Remote Frame
This bit specifies whether Remote Request Frames are accepted into the FIFO if they
match the target ID in Formats A and B. If Format C is chosen the acceptance does not
depend on whether the frame is a Remote Request Frame or not.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

1= Remote Frames can be accepted and data frames are rejected
0= Remote Frames are rejected and data frames can be accepted
IDE - Extended Frame
Specifies if either Extended or Standard Format frames are accepted into the FIFO if they
match the target ID in Formats A and B. If Format C is chosen the acceptance does not
depend on whether the frame is of the Extended or Standard Format.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

1= Extended frames can be accepted and standard frames are rejected
0= Extended frames are rejected and standard frames can be accepted
RXIDA - Rx Frame Identifier (Format A)
Specifies an ID to be used as acceptance criteria for the FIFO. In the Standard Format
(IDAF's or incoming frame's IDE bit is negated), only the 11 most significant bits (29 to
19 ) are used for frame identification. In the Extended Format (both IDAF's and incoming

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

frame's IDE are asserted), all bits are used.
RXIDB_0, RXIDB_1 - Rx Frame Identifier (Format B)
Specifies an ID to be used as acceptance criteria for the FIFO. In the Standard Format
(IDAF's or incoming frame's IDE bit is negated), the 11 most significant bits (29 to 19
and 13 to 3 ) are used for frame identification. In the Extended Format (both IDAF's and

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

incoming frame's IDE are asserted), all 14 bits of the field are compared with the 14 most
significant bits of the Identifier of the incoming frame. The 15 least significant bits of the
Identifier of an incoming Extended Format frame do not affect the acceptance.
RXIDC_0, RXIDC_1, RXIDC_2, RXIDC_3 - Rx Frame Identifier (Format C)
Specifies an ID to be used as acceptance criteria for the FIFO. In both Standard Format

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

and Extended Format, all 8 bits of the field are compared to the 8 most significant bits of
the Identifier of the incoming frame. The 3 least significant bits of the Identifier of an
incoming Standard Format frame and the 21 least significant bits of the Identifier of an
incoming Extended Format frame do not affect the acceptance.
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1037

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Functional Description

24.6 Functional Description
This section provides a complete functional description of the block.

24.6.1 Functional Overview
The FLEXCAN module is a CAN protocol engine with a very flexible mailbox system
for transmitting and receiving CAN frames.
The mailbox system consists of a set of 64 Message Buffers (MB) that store
configuration and control data, time stamp, message ID and data (see Message Buffer

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Structure). The memory corresponding to the first 38 MBs can be configured to support a
FIFO reception scheme with a powerful ID filtering mechanism, capable of checking
incoming frames against a table of IDs (up to 128 extended IDs or 256 standard IDs or
512 8-bit ID slices), with individual mask register for up to 32 ID Filter Table elements.
Simultaneous reception through FIFO and mailbox is supported. For mailbox reception, a

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

matching algorithm makes it possible to store received frames only into MBs that have
the same ID. A masking scheme makes it possible to match the ID programmed on the
MB with a range of Identifiers on received CAN frames. For transmission, an arbitration
algorithm decides the prioritization of MBs to be transmitted based on the message ID
(optionally augmented by 3 local priority bits) or the MB ordering.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Before proceeding with the functional description, an important concept must be
explained. A Message Buffer is said to be "active" at a given time if it can participate in
both the Matching and Arbitration processes. An Rx MB with a 0b0000 code is inactive
(refer to Table 24-4). Similarly, a Tx MB with a 0b1000 or 0b1001 code is also inactive
(refer to Table 24-5).

24.6.2 Transmit Process

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

In order to transmit a CAN frame, the CPU must prepare a Message Buffer for
transmission by executing the procedure found here.
1. Check if the respective interruption bit is set and clear it.
2. If the MB is active (transmission pending), write the ABORT code (0b1001) to the
CODE field of the Control and Status word to request an abortion of the
transmission. Wait for the corresponding IFLAG to be asserted by polling the IFLAG

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

register or by the interrupt request if enabled by the respective IMASK. Then read
back the CODE field to check if the transmission was aborted or transmitted (see
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1038

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

Transmission Abort Mechanism). If backwards compatibility is desired (MCR[AEN]

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

bit negated), just write the INACTIVE code (0b1000) to the CODE field to inactivate
the MB but then the pending frame may be transmitted without notification (see
Message Buffer Inactivation).
3. Write the ID word.
4. Write the data bytes.
5. Write the DLC, Control and Code fields of the Control and Status word to activate
the MB.
Once the MB is activated, it will participate into the arbitration process and eventually be

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

transmitted according to its priority.
At the end of the successful transmission, the value of the Free Running Timer at the time
of the second bit of frame's Identifier field is written into the MB's Time Stamp field, the
CODE field in the Control and Status word is updated, the CRC Register is updated, a
status flag is set in the Interrupt Flag Register and an interrupt is generated if allowed by

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the corresponding Interrupt Mask Register bit. The new CODE field after transmission
depends on the code that was used to activate the MB in step four (see Table 24-4 and
Table 24-5 in Message Buffer Structure)
When the Abort feature is enabled (MCR[AEN] bit is asserted), after the Interrupt Flag is
asserted for a Mailbox configured as transmit buffer, the Mailbox is blocked, therefore

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the CPU is not able to update it until it negates the Interrupt Flag. It means that the CPU
must clear the corresponding IFLAG before starting to prepare this MB for a new
transmission or reception.

24.6.3 Arbitration process
The arbitration process scans the Mailboxes searching the Tx one that holds the message
to be sent in the next opportunity. This Mailbox is called the arbitration winner.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The scan starts from the lowest Mailbox number and runs toward the higher ones.
The arbitration process is triggered in the following events:
• From the CRC field of the CAN frame. The start point depends on the
CTRL2[TASD] field value. See Control 2 Register (FLEXCAN_CTRL2) for details.
• During the error delimiter field of the CAN frame
• During the Overload Delimiter field of a CAN frame.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• When the winner is inactivated and the CAN bus has still not reached the first bit of
the Intermission field.
• When ARM write to the C/S word of a winner MB and the CAN bus has still not
reached the first bit of the Intermission field.
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1039

Functional Description

• When CHI is in Idle state and ARM writes to the C/S word of any MB.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• When FlexCAN exits Bus Off state
• Upon leaving Freeze Mode or Low Power Mode
If the arbitration process does not manage to evaluate all Mailboxes before the CAN bus
has reached the first bit of the Intermission field the temporary arbitration winner is
invalidated and the FlexCAN will not compete for the CAN bus in the next opportunity.
The arbitration process selects the winner among the active Tx Mailboxes at the end of

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the scan according to both CTRL1[LBUF] and MCR[LPRIO_EN] bits settings.

24.6.3.1 Lowest Mailbox number first
If CTRL1[LBUF] bit is asserted the first (lowest number) active Tx Mailbox found is the
arbitration winner. MCR[LPRIO_EN] bit has no effect when CTRL1[LBUF] is asserted.

24.6.3.2 Highest Mailbox priority first
If CTRL1[LBUF] bit is negated then the arbitration process searches the active Tx

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Mailbox with the highest priority, and this Mailbox would have a higher probability to
win the arbitration on CAN bus.
The sequence of bits considered for this arbitration is called the arbitration value of the
Mailbox. The highest priority Tx Mailbox is the one that has the least arbitration value
among all Tx Mailboxes.
If two or more Mailboxes have equivalent arbitration values the lowest Mailbox number
is the arbitration winner.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The composition of the arbitration value depends on MCR[LPRIO_EN] bit setting.
24.6.3.2.1

Local Priority disabled

If MCR[LPRIO_EN] bit is negated the arbitration value is built in the exact sequence of
bits as they would be transmitted in a CAN frame (see Table 24-12) in such a way that
the Local Priority is disabled.
Table 24-12. Composition of the arbitration value when Local Priority is
disabled
Format

Mailbox Arbitration Value (32 bits)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Standard

Standard ID

RTR

IDE

-

-

(IDE = 0)

(11 bits)

(1 bit)

(1 bit)

(18 bits)

(1 bit)

Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1040

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

Table 24-12. Composition of the arbitration value when Local Priority is disabled
(continued)
Extended

Extended ID[28:18 ]

SRR

IDE

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Extended ID[17:0 ]

RTR

(IDE = 1)

(11 bits)

(1 bit)

(1 bit)

(18 bits)

(1 bit)

24.6.3.2.2

Local Priority enabled

If Local Priority is desired MCR[LPRIO_EN] must be asserted.
In this case the Mailbox PRIO field is included at the very left of the arbitration value
(see the table below).
Table 24-13. Composition of the arbitration value when Local Priority is
enabled
Format

Mailbox Arbitration Value (35 bits)

Standard

PRIO

Standard ID

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

RTR

IDE

-

-

(IDE = 0)

(3 bits)

(11 bits)

(1 bit)

(1 bit)

(18 bits)

(1 bit)

Extended

PRIO

Extended ID[28:18 ](11 bits)

SRR

IDE

Extended ID[17:0 ]

RTR

(IDE = 1)

(3 bits)

(1 bit)

(1 bit)

(18 bits)

(1 bit)

As the PRIO field is the most significant part of the arbitration value Mailboxes with low
PRIO values have higher priority than Mailboxes with high PRIO values regardless the
rest of their arbitration values.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Note that the PRIO field is not part of the frame on the CAN bus. Its purpose is only to
affect the internal arbitration process.
Once the arbitration winner is found, its content is copied to a hidden auxiliary MB called
Tx Serial Message Buffer (Tx SMB), which has the same structure as a normal MB but is
not user accessible. This operation is called "move-out" and after it is done, write access

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

to the corresponding MB is blocked (if the AEN bit in MCR is asserted). The write
access is released in the following events:
• After the MB is transmitted
• FlexCAN enters in Freeze Mode or Bus Off
• FlexCAN loses the bus arbitration or there is an error during the transmission
At the first opportunity window on the CAN bus, the message on the Tx SMB is
transmitted according to the CAN protocol rules. FlexCAN transmits up to eight data

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

bytes, even if the DLC (Data Length Code) field value is greater than that.
Arbitration process can be triggered in the following situations:
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1041

Functional Description

• During Rx and Tx frames from CAN CRC field to end of frame. Arbitration start
point depends on instantiation parameters NUMBER_OF_MB and TASD.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Additionally, TASD value may be changed (see Control 2 Register
(FLEXCAN_CTRL2)) to optimize the arbitration start point.
• During CAN Bus Off state from TX_ERR_CNT=124 to 128. Arbitration start point
depends on instantiation parameters NUMBER_OF_MB and TASD. Additionally,
TASD value may be changed (see Control 2 Register (FLEXCAN_CTRL2)) to
optimize the arbitration start point.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• During C/S write by CPU in Bus Idle. First C/S write starts arbitration process and a
second C/S write during this same arbitration restarts the process. If other C/S writes
are performed, Tx arbitration process is pending. If there is no arbitration winner
after arbitration process has finished, then TX arbitration machine begins a new
arbitration process.
• Arbitration winner deactivation during a valid arbitration window.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• Upon Leave Freeze Mode. If there is a re-synchronization during WaitForBusIdle
arbitration process is restarted.
Arbitration process stops in the following situation:
• All Mailboxes were scanned.
• A Tx active Mailbox is found in case of Lowest Buffer feature enabled.
• Arbitration winner inactivation or abort during any arbitration process.
• There was not enough time to finish Tx arbitration process. For instance, a

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

deactivation was performed near the end of frame). In this case arbitration process is
pending.
• Error or Overload flag in the bus.
• Low Power or Freeze Mode request in Idle state
Arbitration is considered pending as described below:
• It was not possible to finish arbitration process in time.
• C/S write during arbitration if write is performed in a MB which number is lower
than the Tx arbitration pointer.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• Any C/S write if there is no Tx Arbitration process in progress.
• Rx Match has just updated a Rx Code to Tx Code.
• Entering Bus off state.
C/S write during arbitration has the following effect:
• If C/S write is performed in the arbitration winner, a new process is restarted
immediately.
• C/S write during arbitration if write is performed in a MB which number is higher
than the Tx arbitration pointer.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1042

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

24.6.4 Receive Process
To be able to receive CAN frames into a Mailbox, the CPU must prepare it for reception
by executing the steps listed here.
1. If the Mailbox is active (either Tx or Rx) inactivate the Mailbox (see Message Buffer

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Inactivation), preferably with a safe inactivation (see Transmission Abort
Mechanism);
2. Write the ID word;
3. Write the EMPTY code (0b0100) to the CODE field of the Control and Status word
to activate the Mailbox.
Once the Mailbox is activated in the third step, it will be able to receive frames that
match the programmed filter. At the end of a successful reception, the Mailbox is updated
by the move-in process (see Move-in) as follows:

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

1. The received Data field (8 bytes at most) is stored;
2. The received Identifier field is stored;
3. The value of the Free Running Timer at the time of the second bit of frame's
Identifier field is written into the Mailbox Time Stamp field;
4. The received SRR, IDE, RTR and DLC fields are stored;
5. The CODE field in the Control and Status word is updated. (see Table 24-4 and
Table 24-5 in Section Message Buffer Structure)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

6. A status flag is set in the Interrupt Flag Register and an interrupt is generated if
allowed by the corresponding Interrupt Mask Register bit.
The recommended way for the CPU servicing (read) the frame received in a Mailbox is
using the following procedure:
1. Read the Control and Status word of that Mailbox;
2. Check if the BUSY bit is deasserted, indicating that the Mailbox is locked. Repeat

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

step 1) while it is asserted. See Message Buffer Lock Mechanism;
3. Read the contents of the Mailbox. Once Mailbox is locked now, its contents won't be
modified by FlexCAN Move-in processes. See Move-in;
4. Acknowledge the proper flag at IFLAG registers;
5. Read the Free Running Timer. It is optional but recommended to unlock Mailbox as
soon as possible and make it available for reception.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The CPU should synchronize to frame reception by the status flag bit for the specific
Mailbox in one of the IFLAG Registers and not by the CODE field of that Mailbox.
Polling the CODE field does not work because once a frame was received and the CPU
services the Mailbox (by reading the C/S word followed by unlocking the Mailbox), the
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1043

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Functional Description

CODE field will not return to EMPTY. It will remain FULL. If the CPU tries to
workaround this behavior by writing to the C/S word to force an EMPTY code after
reading the Mailbox without a prior safe inactivation, a newly received message
matching the filter of that Mailbox may be lost.
In summary: never do polling by reading directly the C/S word of the Mailboxes. Instead,
read the IFLAG registers.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Note that the received frame's Identifier field is always stored in the matching Mailbox,
thus the contents of the ID field in a Mailbox may change if the match was due to
masking. Note also that FlexCAN does receive frames transmitted by itself if there exists
a matching Rx Mailbox, provided the MCR[SRX_DIS] bit is not asserted. If
MCR[SRX_DIS] bit is asserted, FlexCAN will not store messages transmitted by itself in

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

any MB, even if it contains a matching MB, and no interrupt flag or interrupt signal will
be generated due to the frame reception.
To be able to receive CAN messages through the Rx FIFO, the CPU must enable and
configure the Rx FIFO during Freeze Mode (see Rx FIFO). Upon receiving the Frames
Available in Rx FIFO interrupt (see Interrupt Masks 1 Register (FLEXCAN_IMASK1),

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

bit IFLAG[BUF5I] - Frames available in Rx FIFO), the CPU should service the received
frame using the following procedure:
1. Read the Control and Status word (optional - needed only if a mask was used for IDE
and RTR bits);
2. Read the ID field (optional - needed only if a mask was used);
3. Read the Data field;
4. Read the RXFIR register (optional);
5. Clear the Frames Available in Rx FIFO interrupt by writing 1 to IFLAG[BUF5I] bit

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

(mandatory - releases the MB and allows the CPU to read the next Rx FIFO entry)

24.6.5 Matching Process
The matching process scans the MB memory looking for Rx MBs programmed with the
same ID as the one received from the CAN bus.
If the FIFO is enabled, the priority of scanning can be selected between Mailboxes and
FIFO filters. In any case, the matching starts from the lowest number Message Buffer

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

toward the higher ones. If no match is found within the first structure then the other is
scanned subsequently. In the event that the FIFO is full, the matching algorithm will
always look for a matching MB outside the FIFO region.
As the frame is being received, it is stored in a hidden auxiliary MB called Rx Serial
Message Buffer (Rx SMB).
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1044

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

The matching process start point depends on the following conditions:
• if the received frame is a remote frame, the start point is the CRC field of the frame;
• if the received frame is a data frame with DLC field equal to zero, the start point is
the CRC field of the frame;
• if the received frame is a data frame with DLC field different than zero, the start

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

point is the DATA field of the frame;
If a matching ID is found in the FIFO table or in one of the Mailboxes, the contents of the
SMB will be transferred to the FIFO or to the matched Mailbox by the move-in process.
If any CAN protocol error is detected then no match results will be transferred to the
FIFO or to the matched Mailbox at the end of reception.
The matching process scans all matching elements of both Rx FIFO (if enabled) and

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

active Rx Mailboxes (CODE is EMPTY, FULL, OVERRUN or RANSWER) in search of
a successful comparison with the matching elements of the Rx SMB that is receiving the
frame on the CAN bus. The SMB has the same structure of a Mailbox. The reception
structures (Rx FIFO or Mailboxes) associated with the matching elements that had a
successful comparison are the matched structures . The matching winner is selected at the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

end of the scan among those matched structures and depends on conditions described
ahead. Please, refer to the following table for details.
Table 24-14. Matching architecture
Structure

SMB[RTR]

CTRL2[RRS]

CTRL2[EACEN]

MB[IDE]

MB[RTR]

MB[ID]1

MB[CODE]

Mailbox

0

-

0

cmp2

no_cmp3

cmp_msk4

EMPTY or
FULL or
OVERRUN

Mailbox

0

-

1

cmp_msk

cmp_msk

cmp_msk

EMPTY or
FULL or
OVERRUN

Mailbox

1

0

-

cmp

no_cmp

cmp

RANSWER

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Mailbox

1

1

0

cmp

no_cmp

cmp_msk

EMPTY or
FULL or
OVERRUN

Mailbox

1

1

1

cmp_msk

cmp_msk

cmp_msk

EMPTY or
FULL or
OVERRUN

FIFO5

-

-

-

cmp_msk

cmp_msk

cmp_msk

-

1. For Mailbox structure, If SMB[IDE] is asserted, the ID is 29 bits (ID Standard + ID Extended). In case of SMB[IDE] to be
negated, the ID is only 11 bits (ID Standard). Please, refer to Message Buffer Structure for ID details. For FIFO structure,

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the ID depends on IDAM. Please, refer to Rx FIFO Structure for IDAM details.
2. cmp: Compares the SMB contents with the MB contents regardless the masks.
3. no_cmp: The SMB contents are not compared with the MB contents.
4. cmp_msk: Compares the SMB contents with MB contents taking into account the masks.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1045

Functional Description

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

5. SMB[IDE] and SMB[RTR] are not taken into account when IDAM is type C.

A reception structure is free-to-receive when any of the following conditions is satisfied:
• the CODE field of the Mailbox is EMPTY;
• the CODE field of the Mailbox is either FULL or OVERRUN and it has already been
serviced (the C/S word was read by the ARM and unlocked as described in Message
Buffer Lock Mechanism);

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• the CODE field of the Mailbox is either FULL or OVERRUN and an inactivation is
performed. (see Message Buffer Inactivation)
• the Rx FIFO is not full.
The scan order for Mailboxes and Rx FIFO is from the matching element with lowest
number to the higher ones.
The matching winner search for Mailboxes is affected by the MCR[IRMQ] bit. If it is

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

negated the matching winner is the first matched Mailbox regardless if it is free-toreceive or not. If it is asserted, the matching winner is selected according to the priority
below:
1. the first free-to-receive matched Mailbox;
2. the last non free-to-receive matched Mailbox.
It is possible to select the priority of scan between Mailboxes and Rx FIFO by the
CTRL2[MRP] bit.
If the selected priority is Rx FIFO first:

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• if the Rx FIFO is a matched structure and is free-to-receive then the Rx FIFO is the
matching winner regardless of the scan for Mailboxes;
• otherwise (the Rx FIFO is not a matched structure or is not free-to-receive), then the
matching winner is searched among Mailboxes as described above.
If the selected priority is Mailboxes first:
• if a free-to-receive matched Mailbox is found, it is the matching winner regardless
the scan for Rx FIFO;

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• if no matched Mailbox is found, then the matching winner is searched in the scan for
the Rx FIFO;
• if both conditions above are not satisfied and a non free-to-receive matched Mailbox
is found then the matching winner determination is conditioned by the MCR[IRMQ]
bit:
• if MCR[IRMQ] bit is negated the matching winner is the first matched Mailbox;

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• if MCR[IRMQ] bit is asserted the matching winner is the Rx FIFO if it is a freeto-receive matched structure, otherwise the matching winner is the last non freeto-receive matched Mailbox.
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1046

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

Please, refer to the table below for a summary of matching possibilities.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

If a non-safe Mailbox inactivation (see Message Buffer Inactivation) occurs during
matching process and the Mailbox inactivated is the temporary matching winner then the
temporary matching winner is invalidated. The matching elements scan is not stopped nor
restarted, it continues normally. The consequence is that the current matching process
works as if the matching elements compared before the inactivation did not exist,

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

therefore a message may be lost.
Suppose, for example, that the FIFO is disabled, IRMQ is enabled and there are two MBs
with the same ID, and FlexCAN starts receiving messages with that ID. Let us say that
these MBs are the second and the fifth in the array. When the first message arrives, the
matching algorithm will find the first match in MB number 2. The code of this MB is

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

EMPTY, so the message is stored there. When the second message arrives, the matching
algorithm will find MB number 2 again, but it is not "free-to-receive", so it will keep
looking and find MB number 5 and store the message there. If yet another message with
the same ID arrives, the matching algorithm finds out that there are no matching MBs
that are "free-to-receive", so it decides to overwrite the last matched MB, which is

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

number 5. In doing so, it sets the CODE field of the MB to indicate OVERRUN.
Table 24-15. Matching Possibilities and Resulting Reception Structures
RFEN

IRMQ

MRP

Matched in MB

Matched in
FIFO

Reception
Structure

Description

No FIFO, only MB, match is always MB first
0

0

X1

None2

-3

None

-

FirstMB

Frame lost by no match

0

0

X

Free4

0

1

X

None

-

None

0

1

X

Free

-

FirstMB

0

1

X

NotFree

-

LastMB

Overrun

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Frame lost by no match

Frame lost by no match

FIFO enabled, no match in FIFO is as if FIFO does not exist
1

0

X

None

None5

None

1

0

X

Free

None

FirstMB

1

1

X

None

None

None

1

1

X

Free

None

FirstMB

1

1

X

NotFree

None

LastMB

X

NotFull6

FIFO
None

Frame lost by no match
Overrun

FIFO enabled, Queue disabled
1

0

0

1

0

0

None

Full7

1

0

0

Free

Full

FirstMB

1

0

0

NotFree

Full

FirstMB

1

0

1

None

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

NotFull

FIFO

1

0

1

None

Full

None

Frame lost by FIFO full (FIFO Overflow)

Frame lost by FIFO full (FIFO Overflow)

Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1047

Functional Description

Table 24-15. Matching Possibilities and Resulting Reception Structures
(continued)
RFEN

IRMQ

MRP

Matched in MB

Matched in
FIFO

Reception
Structure

1

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

0

1

Free

X

FirstMB

1

0

1

NotFree

X

FirtsMB

Description

Overrun

FIFO enabled, Queue enabled
1

1

0

X

NotFull

FIFO

1

1

0

None

Full

None

1

1

0

Free

Full

FirstMB

1

1

0

NotFree

Full

LastMB

1

1

1

None

NotFull

FIFO

1

1

1

Free

X

FirstMB

1

1

1

NotFree

NotFull

FIFO

1

1

1

NotFree

Full

LastMB

Frame lost by FIFO full (FIFO Overflow)
Overrun

Overrun

1.
2.
3.
4.

It is a don't care condition.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Matched in MB "None" means that the frame has not matched any MB (free-to-receive or non-free-to-receive).
It is a forbidden condition.
Matched in MB "Free" means that the frame matched at least one MB free-to-receive regardless it has matched MBs nonfree-to-receive.
5. Matched in FIFO "None" means that the frame has not matched any filter in FIFO. It is as the FIFO didn't exist
(CTRL2[RFEN]=0).

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

6. Matched in FIFO "NotFull" means that the frame has matched a FIFO filter and has empty slots to receive it.
7. Matched in FIFO "Full" means that the frame has matched a FIFO filter but couldn't store it because it has no empty slots
to receive it.

The ability to match the same ID in more than one MB can be exploited to implement a
reception queue (in addition to the full featured FIFO) to allow more time for ARM to

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

service the MBs. By programming more than one MB with the same ID, received
messages will be queued into the MBs. ARM can examine the Time Stamp field of the
MBs to determine the order in which the messages arrived.
Matching to a range of IDs is possible by using ID Acceptance Masks. FlexCAN
supports individual masking per MB. Please refer to Rx Mailboxes Global Mask Register

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

(FLEXCAN_RXMGMASK) . During the matching algorithm, if a mask bit is asserted,
then the corresponding ID bit is compared. If the mask bit is negated, the corresponding
ID bit is "don't care". Please note that the Individual Mask Registers are implemented in
RAM, so they are not initialized out of reset. Also, they can only be programmed while
the module is in Freeze Mode , otherwise they are blocked by hardware.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FlexCAN also supports an alternate masking scheme with only four mask registers
(RGXMASK, RX14MASK, RX15MASK and RXFGMASK) for backward
compatibility. This alternate masking scheme is enabled when the IRMQ bit in the MCR
Register is negated.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1048

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

24.6.6 Move Process

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

There are two types of move process, namely move-in and move-out.

24.6.6.1 Move-in
The move-in process is the copy of a message received by an Rx SMB to a Rx Mailbox
or FIFO that has matched it. If the move destination is the Rx FIFO, attributes of the
message are also copied to the RXFIR FIFO. Each Rx SMB has its own move-in process,
but only one is performed at a given time as described ahead.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The move-in starts only when the message held by the Rx SMB has a corresponding
matching winner (see Matching Process) and all of the following conditions are true:
• the CAN bus has reached or let past either:
• the second bit of Intermission field next to the frame that carried the message
that is in the Rx SMB;
• the first bit of an overload frame next to the frame that carried the message that
is in the Rx SMB;

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• there is no ongoing matching process;
• the destination Mailbox is not locked by ARM;
• there is no ongoing move-in process from another Rx SMB. If more than one movein processes are to be started at the same time both are performed and the newest
substitutes the oldest.
The term pending move-in is used throughout the document and stands for a move-to-be
that still does not satisfy all of the aforementioned conditions.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The move-in is cancelled and the Rx SMB is able to receive another message if any of
the following conditions is satisfied:
• the destination Mailbox is inactivated after the CAN bus has reached the first bit of
Intermission field next to the frame that carried the message and its matching process
has finished;
• there is a previous pending move-in to the same destination Mailbox.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• the Rx SMB is receiving a frame transmitted by the FlexCAN itself and the selfreception is disabled;
• any CAN protocol error is detected.
Note that the pending move-in is not cancelled if the module enters in Freeze or Low
Power Mode. It only stays on hold waiting for exiting Low Power Mode and to be
unlocked. If an MB is unlocked during Freeze Mode, the move-in happens immediately.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1049

Functional Description

The move-in process consists of the following steps:
1. if the message is destined to the Rx FIFO, push IDHIT into the RXFIR FIFO;
2. reads the words DATA0-3 and DATA4-7 from the Rx SMB;
3. writes it in the words DATA0-3 and DATA4-7 of the Rx Mailbox;
4. reads the words Control/Status and ID from the Rx SMB;

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

5. writes it in the words Control/Status and ID of the Rx Mailbox, updating the CODE
field according to Table 24-4.
The move-in process is not atomic, in such a way that it is immediately cancelled by the
inactivation of the destination Mailbox (see Message Buffer Inactivation) and in this case

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the Mailbox may be left partially updated, thus incoherent. The exception is if the movein destination is an Rx FIFO Message Buffer, then the process cannot be cancelled.
The BUSY Bit (least significant bit of the CODE field) of the destination Message Buffer
is asserted while the move-in is being performed in such a way that ARM beware that the
Message Buffer content is temporarily incoherent.

24.6.6.2 Move-out

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The move-out process is the copy of the content from a Tx Mailbox to the Tx SMB when
a message for transmission is available (see Arbitration process).
The move-out occurs in the following conditions:
• the first bit of Intermission field;
• during Bus off field when TX Error Counter is in the 124 to 128 range;
• during BusIdle field
• during Wait For Bus Idle field
The move-out process is not atomic. Only ARM has priority to access the memory

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

concurrently out of BusIdle state. In BusIdle, the move-out has the lowest priority to the
concurrent memory accesses.

24.6.7 Data Coherence
In order to maintain data coherency and FlexCAN proper operation, the ARM must obey
the rules described in
Any form of ARM accessing an MB structure within FlexCAN other than those specified
may cause FlexCAN to behave in an unpredictable way.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1050

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

24.6.7.1 Transmission Abort Mechanism
The abort mechanism provides a safe way to request the abortion of a pending
transmission. A feedback mechanism is provided to inform ARM if the transmission was
aborted or if the frame could not be aborted and was transmitted instead.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

In order to abort a transmission, ARM must write a specific abort code (0b1001) to the
CODE field of the Control and Status word. The active MBs configured as transmission
must be aborted first and then they may be updated. If the abort code is written to a
Mailbox that is currently being transmitted, or to a Mailbox that was already loaded into
the SMB for transmission, the write operation is blocked and the MB is kept active, but

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the abort request is captured and kept pending until one of the following conditions are
satisfied:
• The module loses the bus arbitration
• There is an error during the transmission
• The module is put into Freeze Mode
• The module enters in BusOff state
• There is an overload frame
If none of conditions above are reached, the MB is transmitted correctly, the interrupt

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

flag is set in the IFLAG register and an interrupt to the ARM is generated (if enabled).
The abort request is automatically cleared when the interrupt flag is set. In the other hand,
if one of the above conditions is reached, the frame is not transmitted, therefore the abort
code is written into the CODE field, the interrupt flag is set in the IFLAG and an interrupt
is (optionally) generated to ARM.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

If ARM writes the ABORT code before the transmission begins internally, then the write
operation is not blocked, therefore the MB is updated and the interrupt flag is set. In this
way ARM just needs to read the abort code to make sure the active MB was safely
inactivated . Although the AEN bit is asserted and ARM wrote the abort code, in this
case the MB is inactivated and not aborted, because the transmission did not start yet.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

One Mailbox is only aborted when the abort request is captured and kept pending until
one of the previous conditions are satisfied.
The abort procedure can be summarized as follows:
1. ARM checks the corresponding IFLAG and clears it, if asserted.
2. ARM writes 0b1001 into the CODE field of the C/S word.
3. ARM waits for the corresponding IFLAG indicating that the frame was either
transmitted or aborted.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

4. ARM reads the CODE field to check if the frame was either transmitted
(CODE=0b1000) or aborted (CODE=0b1001).
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1051

Functional Description

5. It is necessary to clear the corresponding IFLAG in order to allow the MB to be
reconfigured.

24.6.7.2 Message Buffer Inactivation

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Inactivation is a mechanism provided to protect the Mailbox against updates by the
FlexCAN internal processes, thus allowing ARM to rely on Mailbox data coherence after
having updated it, even in Normal Mode.
If a Mailbox is inactivated it does not participate neither in the arbitration nor in the
matching process until it is reactivated. See Transmit Process and Receive Process for

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

more detailed instruction on how to inactivate and reactivate a Mailbox.
In order to inactivate a Mailbox ARM must update its CODE field to INACTIVE (either
0b0000 or 0b1000).
As the user is not able to synchronize the CODE field update with the FlexCAN internal
processes an inactivation can lead to undesirable results:
• a frame in the bus that matches the filtering of the inactivated Rx Mailbox may be

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

lost without notice, even if there are other Mailboxes with the same filter;
• a frame containing the message within the inactivated Tx Mailbox may be
transmitted without notice.
In order to eliminate such risk and perform a safe inactivation ARM must use the
following mechanism along with the inactivation itself:
• for Tx Mailboxes, the Transmission Abort (see Transmission Abort Mechanism);

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The inactivation automatically unlocks the Mailbox (see Message Buffer Lock
Mechanism).
Message Buffers that are part of the Rx FIFO cannot be inactivated. There is no write
protection on FIFO region by FlexCAN. ARM must keep the data coherence into FIFO
region when RFEN is asserted.

24.6.7.3 Message Buffer Lock Mechanism
Besides MB inactivation, FlexCAN has another data coherence mechanism for the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

receive process. When ARM reads the Control and Status word of an Rx MB with codes
FULL or OVERRUN, FlexCAN assumes that ARM wants to read the whole MB in an
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1052

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

atomic operation, and thus it sets an internal lock flag for that MB. The lock is released

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

when ARM reads the Free Running Timer (global unlock operation), or when it reads the
Control and Status word of another MB regardless of its code or when ARM writes into
C/S word from locked MB. The MB locking is done to prevent a new frame to be written
into the MB while ARM is reading it.
The locking mechanism only applies to Rx MBs that are not part of FIFO and have a

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

code different than INACTIVE (0b0000) or EMPTY1 (0b0100). Also, Tx MBs can not
be locked.
Suppose, for example, that the FIFO is disabled and the second and the fifth MBs of the
array are programmed with the same ID, and FlexCAN has already received and stored
messages into these two MBs. Suppose now that the ARM decides to read MB number 5
and at the same time another message with the same ID is arriving. When ARM reads the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Control and Status word of MB number 5, this MB is locked. The new message arrives
and the matching algorithm finds out that there are no "free-to-receive" MBs, so it
decides to override MB number 5. However, this MB is locked, so the new message can
not be written there. It will remain in the SMB waiting for the MB to be unlocked, and
only then will be written to the MB. If the MB is not unlocked in time and yet another

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

new message with the same ID arrives, then the new message overwrites the one on the
SMB and there will be no indication of lost messages either in the CODE field of the MB
or in the Error and Status Register.
While the message is being moved-in from the SMB to the MB, the BUSY bit on the
CODE field is asserted. If ARM reads the Control and Status word and finds out that the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

BUSY bit is set, it should defer accessing the MB until the BUSY bit is negated.
If the BUSY bit is asserted or if the MB is empty, then reading the Control and Status
word does not lock the MB.
Inactivation takes precedence over locking. If ARM inactivates a locked Rx Mailbox,
then its lock status is negated and the Mailbox is marked as invalid for the current
matching round. Any pending message on the SMB will not be transferred anymore to

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the Mailbox.An MB is unlocked when ARM reads the Free Running Timer Register (see
Free Running Timer Register (FLEXCAN_TIMER)), or the C/S word of another MB.
Lock and unlock mechanisms have the same functionality in both Normal and Freeze
modes.
An unlock during Normal or Freeze mode results in the move-in of the pending message.
However, the move-in is postponed if an unlock occurs during any of the low power

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

modes (see in Modes of Operation specific information on Module Disable or Stop
modes) and it will take place only when the module resumes to Normal or Freeze modes.
1.

In previous FlexCAN versions, reading the C/S word locks the MB even if it is EMPTY. This behavior is maintained when
the IRMQ bit is negated.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1053

Functional Description

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

24.6.8 Rx FIFO
The receive-only FIFO is enabled by asserting the RFEN bit in the MCR.
The reset value of this bit is zero to maintain software backward compatibility with
previous versions of the module that did not have the FIFO feature. The FIFO is 6message deep, therefore when the FIFO is enabled, the memory region occupied by the
first 6 Message Buffers is reserved for use of the FIFO engine (see Rx FIFO Structure).

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

ARM can read the received messages sequentially, in the order they were received, by
repeatedly reading a Message Buffer structure at the output of the FIFO.
The IFLAG[BUF5I] (Frames available in Rx FIFO) is asserted when there is at least one
frame available to be read from the FIFO. An interrupt is generated if it is enabled by the
corresponding mask bit. Upon receiving the interrupt, ARM can read the message

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

(accessing the output of the FIFO as a Message Buffer) and the RXFIR register and then
clear the interrupt. If there are more messages in the FIFO the act of clearing the interrupt
updates the output of the FIFO with the next message and update the RXFIR with the
attributes of that message, reissuing the interrupt to ARM. Otherwise, the flag remains
negated. The output of the FIFO is only valid when the IFLAG[BUF5I] is asserted.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The IFLAG[BUF6I] (Rx FIFO Warning) is asserted when the number of unread
messages within the Rx FIFO is increased to 5 from 4 due to the reception of a new one,
meaning that the Rx FIFO is almost full. The flag remains asserted until ARM clears it.
The IFLAG[BUF7I] (Rx FIFO Overflow) is asserted when an incoming message was lost
because the Rx FIFO is full. Note that the flag will not be asserted when the Rx FIFO is

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

full and the message was captured by a Mailbox. The flag remains asserted until the
ARM clears it.
Clearing one of those three flags does not affect the state of the other two.
An interrupt is generated if an IFLAG bit is asserted and the corresponding mask bit is
asserted too.
A powerful filtering scheme is provided to accept only frames intended for the target

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

application, thus reducing the interrupt servicing work load. The filtering criteria is
specified by programming a table of up to 128 32-bit registers, according to
CTRL2[RFFN] setting, that can be configured to one of the following formats (see also
Rx FIFO Structure):
• Format A: 128 IDAFs (extended or standard IDs including IDE and RTR)
• Format B: 256 IDAFs (standard IDs or extended 14-bit ID slices including IDE and
RTR)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• Format C: 512 IDAFs (standard or extended 8-bit ID slices)
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1054

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

Every frame available in the FIFO has a corresponding IDHIT (Identifier Acceptance
Filter Hit Indicator) that can be read by accessing the RXFIR register. The

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

RXFIR[IDHIT] field refers to the message at the output of the FIFO and is valid whilst
the IFLAG[BUF5I] flag is asserted. The RXFIR register must be read only before
clearing the flag, which guarantees that the information refers to the correct frame within
the FIFO.
Up to thirty two elements of the ID Filter Table are individually affected by the
Individual Mask Registers (RXIMR0 - RXIMR31), according to CTRL2[RFFN] setting

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

(refer to Control 2 Register (FLEXCAN_CTRL2)), allowing very powerful filtering
criteria to be defined. If the MCR[IRMQ] bit is negated (or if the RXIMR are not
available for the particular MCU), then the FIFO ID Filter Table is affected by
RXFGMASK.

24.6.9 CAN Protocol Related Features

24.6.9.1 Remote Frames
Remote frame is a special kind of frame. The user can program a mailbox to be a Remote

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Request Frame by writing the mailbox as Transmit with the RTR bit set to '1'. After the
remote request frame is transmitted successfully, the mailbox becomes a Receive
Message Buffer, with the same ID as before.
When a remote request frame is received by FlexCAN, it can be treated in three ways,
depending on Remote Request Storing (CTRL2[RRS]) and Rx FIFO Enable
(MCR[RFEN]) bits:

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• If RRS is negated the frame's ID is compared to the IDs of the Transmit Message
Buffers with the CODE field 0b1010. If there is a matching ID, then this mailbox
frame will be transmitted. Note that if the matching mailbox has the RTR bit set, then
FlexCAN will transmit a remote frame as a response. The received remote request
frame is not stored in a receive buffer. It is only used to trigger a transmission of a

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

frame in response. The mask registers are not used in remote frame matching, and all
ID bits (except RTR) of the incoming received frame should match. In the case that a
remote request frame was received and matched a mailbox, this message buffer
immediately enters the internal arbitration process, but is considered as normal Tx
mailbox, with no higher priority. The data length of this frame is independent of the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

DLC field in the remote frame that initiated its transmission.
• If RRS is asserted the frame's ID is compared to the IDs of the receive mailboxes
with the CODE field 0b0100, 0b0010 or 0b0110. If there is a matching ID, then this
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1055

Functional Description

mailbox will store the remote frame in the same fashion of a data frame. No

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

automatic remote response frame will be generated. The mask registers are used in
the matching process.
• If RFEN is asserted FlexCAN will not generate an automatic response for remote
request frames that match the FIFO filtering criteria. If the remote frame matches one
of the target IDs, it will be stored in the FIFO and presented to the ARM. Note that
for filtering formats A and B, it is possible to select whether remote frames are

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

accepted or not. For format C, remote frames are always accepted (if they match the
ID).Remote Request Frames are considered as normal frames, and generate a FIFO
overflow when a successful reception occurs and the FIFO is already full.

24.6.9.2 Overload Frames
FLEXCAN does transmit overload frames due to detection of following conditions on
CAN bus:
• Detection of a dominant bit in the first/second bit of Intermission

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• Detection of a dominant bit at the 7th bit (last) of End of Frame field (Rx frames)
• Detection of a dominant bit at the 8th bit (last) of Error Frame Delimiter or Overload
Frame Delimiter

24.6.9.3 Time Stamp
The value of the Free Running Timer is sampled at the beginning of the Identifier field on
the CAN bus, and is stored at the end of "move-in" in the TIME STAMP field, providing
network behavior with respect to time.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Note that the Free Running Timer can be reset upon a specific frame reception, enabling
network time synchronization. Refer to TSYN description in Control 1 Register
(FLEXCAN_CTRL1).

24.6.9.4 Protocol Timing
The FLEXCAN module supports a variety of means to setup bit timing parameters that
are required by the CAN protocol. The Control Register has various fields used to control

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

bit timing parameters: PRESDIV, PROPSEG, PSEG1, PSEG2 and RJW. See Control 1
Register (FLEXCAN_CTRL1) .

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1056

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

The PRESDIV field controls a prescaler that generates the Serial Clock (Sclock), whose
period defines the 'time quantum' used to compose the CAN waveform. A time quantum

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

is the atomic unit of time handled by the CAN engine.

fTq =

fCANCLK
(Prescaler value)

A bit time is subdivided into three segments2 (reference Table 24-16):
• SYNC_SEG: This segment has a fixed length of one time quantum. Signal edges are
expected to happen within this section
• Time Segment 1: This segment includes the Propagation Segment and the Phase
Segment 1 of the CAN standard. It can be programmed by setting the PROPSEG and

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the PSEG1 fields of the CTRL Register so that their sum (plus 2) is in the range of 4
to 16 time quanta
• Time Segment 2: This segment represents the Phase Segment 2 of the CAN standard.
It can be programmed by setting the PSEG2 field of the CTRL Register (plus 1) to be
2 to 8 time quanta long

Bit Rate =

2.

fTq
(number of Time Quanta)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

For further explanation of the underlying concepts please refer to ISO/DIS 11519-1, Section 10.3. Reference also the
Bosch CAN 2.0A/B protocol specification dated September 1991 for bit timing.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1057

Functional Description

NRZ Signal

SYNC_SEG

1

Time Segment 1
(PROP_SEG + PSEG1 +2)

TIme Segment 2
(PSEG2 +1)

2 ... 8

4 ... 16

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

8 ... 25 Time Quanta
= 1 Bit Time

Transmit Point

Sample Point
(single or triple sampling)

Figure 24-2. Segments within the Bit Time

Whenever CAN bit is used as a measure of duration (e.g. MCR[FRZ_ACK] and
MCR[LPM_ACK] in Module Configuration Register (FLEXCAN_MCR)), the number
of peripheral clocks in one CAN bit can be calculated as:

NCCP =

fsys x [1 + (PSEG1 + 1) + (PSEG2 + 1) + (PROPSEG + 1)] x (PRESDIV + 1)
fCANCLK

where:

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

NCCP is the number of peripheral clocks in one CAN bit;
fCANCLK is the Protocol Engine (PE) Clock in Hz;
fSYS is the frequency of operation of the system (CHI) clock, in Hz;
PSEG1 is the value in CTRL1[PSEG1] field;
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1058

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

PSEG2 is the value in CTRL1[PSEG2] field;

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

PROPSEG is the value in CTRL1[PROPSEG] field;
PRESDIV is the value in CTRL1[PRESDIV] field.
For example, 180 CAN bits = 180 x NCCP peripheral clock periods.
Figure 24-2 gives an overview of the CAN compliant segment settings and the related
parameter values.
Table 24-16. Time Segment Syntax
Syntax

Description

SYNC_SEG

System expects transitions to occur on the bus during this period.

Transmit Point

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

A node in transmit mode transfers a new value to the CAN bus at this point.

Sample Point

A node samples the bus at this point. If the three samples per bit option is selected, then this
point marks the position of the third sample.

Table 24-17. CAN Standard Compliant Bit Time Segment Settings
Time Segment 1

Time Segment 2

Re-synchronization Jump Width

5 .. 10

2

1 .. 2

4 .. 11

3

1 .. 3

5 .. 12

4

1 .. 4

6 .. 13

5

1 .. 4

7 .. 14

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

6

1 .. 4

8 .. 15

7

1 .. 4

9 .. 16

8

1 .. 4

24.6.9.5 Arbitration and Matching Timing
During normal reception and transmission of frames, the matching, arbitration, move-in
and move-out processes are executed during certain time windows inside the CAN frame,
as shown in the following figures.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1059

Functional Description

Start Move

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

(bit 2)
DLC (4)

EOF (7)

DATA and/ or CRC (15 to79)

Interm

Move-in
Window

Matching WIndow (26 to90 bits)

Figure 24-3. Matching and Move-In Time Windows

Arb
Start Move
Process (bit 1)

Start Arbitration
(delayed by TASD)
CRC (15)

EOF (7)

Interm

Move-out
Window

Arbitration Window (25 bits)

Figure 24-4. Arbitration and Move-Out Time Windows

BusOff
0

1

2

ECR [TX_ERR_CNT]
(Transmit Error Counter)

3

...

123

124

125

126

TASD
Count

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Arb
Process

Move-out
Window

...

128

Figure 24-5. Arbitration at the end of Bus Off and Move-Out Time Windows

When doing matching and arbitration, FlexCAN needs to scan the whole Message Buffer
memory during the available time window. In order to have sufficient time to do that, the
following requirements must be observed:
• A valid CAN bit timing must be programmed, as indicated in Table 24-17

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• The peripheral clock frequency can not be smaller than the oscillator clock
frequency, i.e. the PLL can not be programmed to divide down the oscillator clock
• There must be a minimum ratio between the peripheral clock frequency and the CAN
bit rate, as specified in the following table.
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1060

Freescale Semiconductor, Inc.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Chapter 24 Flexible Controller Area Network (FLEXCAN)

Table 24-18. Minimum Ratio Between Peripheral Clock Frequency and CAN
Bit Rate
Number of Message Buffers

RFEN

Minimum Number of Peripheral
Clocks per CAN bit

16 and 32

0

16

64

0

25

16

1

16

32

1

17

64

1

30

A direct consequence of the first requirement is that the minimum number of time quanta

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

per CAN bit must be 8, so the oscillator clock frequency should be at least 8 times the
CAN bit rate. The minimum frequency ratio specified in Table 24-18 can be achieved by
choosing a high enough peripheral clock frequency when compared to the oscillator clock
frequency, or by adjusting one or more of the bit timing parameters (PRESDIV,
PROPSEG, PSEG1, PSEG2). As an example, taking the case of 64 MBs, if the oscillator

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

and peripheral clock frequencies are equal and the CAN bit timing is programmed to
have 8 time quanta per bit, then the prescaler factor (PRESDIV + 1) should be at least 2.
For prescaler factor equal to one and CAN bit timing with 8 time quanta per bit, the ratio
between peripheral and oscillator clock frequencies should be at least 2.

24.6.10 Modes of Operation Details

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The FlexCAN module has four functional modes (Normal Mode, Freeze Mode, ListenOnly Mode and Loop-Back Mode) and two low power modes (Disable Mode and Stop
Mode).
See in Modes of Operation an introductory description of all these modes of operation.
The following sub-sections bring functional details on Freeze mode and the low power
modes.

24.6.10.1 Freeze Mode
This mode is requested by ARM through the assertion of the HALT bit in the MCR

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Register or when the MCU is put into Debug Mode . In both cases it is also necessary
that the FRZ bit is asserted in the MCR Register and the module is not in any of the low
power modes (Disable, Stop). The acknowledgement is obtained through the assertion by
the FlexCAN of FRZ_ACK bit in the same register. The ARM must only consider the
FlexCAN in Freeze Mode when both request and acknowledgement conditions are
satisfied.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1061

Functional Description

When Freeze Mode is requested during transmission or reception, FlexCAN does the
following:
• Waits to be in either Intermission, Passive Error, Bus Off or Idle state
• Waits for all internal activities like arbitration, matching, move-in and move-out to
finish. Pending move-in is not taken in account

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• Ignores the FLEXCAN_RX input pin and drives the FLEXCAN_TX pin as recessive
• Stops the prescaler, thus halting all CAN protocol activities
• Grants write access to the Error Counters Register, which is read-only in other modes
• Sets the NOT_RDY and FRZ_ACK bits in MCR
After requesting Freeze Mode, the user must wait for the FRZ_ACK bit to be asserted in
MCR before executing any other action, otherwise FlexCAN may operate in an

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

unpredictable way. In Freeze mode, all memory mapped registers are accessible, except
for CTRL1[CLK_SRC] bit that can be read but cannot be written.
Exiting Freeze Mode is done in one of the following ways:
• ARM negates the FRZ bit in the MCR Register
• The ARM is removed from Debug Mode and the HALT bit is negated
The FRZ_ACK bit is negated after protocol engine recognizes the negation of freeze

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

request. Once out of Freeze Mode, FlexCAN tries to re-synchronize to the CAN bus by
waiting for 11 consecutive recessive bits.

24.6.10.2 Module Disable Mode
This low power mode is normally used to temporarily disable a complete FlexCAN
block, with no power consumption. It is requested by the ARM through the assertion of
the MDIS bit in the MCR Register and the acknowledgement is obtained through the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

assertion by the FlexCAN of the LPM_ACK bit in the same register. The ARM must
only consider the FlexCAN in Disable Mode when both request and acknowledgement
conditions are satisfied.
If the module is disabled during Freeze Mode, it requests to disable the clocks to the PE
and CHI sub-modules, sets the LPM_ACK bit and negates the FRZ_ACK bit. The ability
to shut down the clocks depends on how FlexCAN is integrated into the MCU. If the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

module is disabled during transmission or reception, FlexCAN does the following:
• Waits to be in either Idle or Bus Off state, or else waits for the third bit of
Intermission and then checks it to be recessive
• Waits for all internal activities like arbitration, matching, move-in and move-out to
finish. Pending move-in is not taken in account
• Ignores its FLEXCAN_RX input pin and drives its FLEXCAN_TX pin as recessive

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1062

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

• May shut down the clocks to the PE and CHI sub-modules, depending on how
FlexCAN is integrated into the MCU
• Sets the NOT_RDY and LPM_ACK bits in MCR
The Bus Interface Unit continues to operate, enabling the ARM to access memory

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

mapped registers, except the Rx Mailboxes Global Mask Registers, the Rx Buffer 14
Mask Register, the Rx Buffer 15 Mask Register, the Rx FIFO Global Mask Register. The
Rx FIFO Information Register, the Message Buffers, the Rx Individual Mask Registers,
and the reserved words within RAM may not be accessed when the module is in Disable
Mode depending on how FlexCAN RAM is integrated into the ARM. Exiting from this

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

mode is done by negating the MDIS bit by ARM, which make FlexCAN requests to
resume the clocks and negates the LPM_ACK bit after CAN protocol engine recognizes
the negation of disable mode requested by ARM.

24.6.10.3 Stop Mode
This is a system low power mode in which system clocks can be stopped for maximum
power savings.. To enter stop mode, the CPU should manually assert a global Stop Mode

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

request (see the CAN1_STOP_REQ and CAN2_STOP_REQ bit in the register
IOMUXC_GPR4)and check the acknowledgement asserted by the FlexCAN (see the
CAN1_STOP_ACK and CAN2_STOP_ACK in the register IOMUXC_GPR4) . The
CPU must only consider the FlexCAN in Stop Mode when both request and
acknowledgement conditions are satisfied.
If FlexCAN receives the global Stop Mode request during Freeze Mode, it sets the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

LPM_ACK bit, negates the FRZ_ACK bit and then sends the Stop Acknowledge signal
to the CPU, in order to shut down the clocks globally. If Stop Mode is requested during
transmission or reception, FlexCAN does the following:
• Waits to be in either Idle or Bus Off state, or else waits for the third bit of
Intermission and checks it to be recessive
• Waits for all internal activities like arbitration, matching, move-in and move-out to

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

finish.Pending move-in is not taken in account
• Ignores its FLEXCAN_RX input pin and drives its FLEXCAN_TX pin as recessive
• Sets the NOT_RDY and LPM_ACK bits in MCR
• Sends a Stop Acknowledge signal to the CPU, so that it can shut down the clocks
globally
Exiting Stop Mode is done in one of the following ways:
• ARM resuming the clocks and removing the Stop Mode request

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• ARM resuming the clocks and Stop Mode request as a result of the Self Wake
mechanism
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1063

Functional Description

In the Self Wake mechanism, if the SLF_WAK bit in MCR Register was set at the time
FlexCAN entered Stop Mode, then upon detection of a recessive to dominant transition

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

on the CAN bus, FlexCAN sets the WAK_INT bit in the ESR Register and, if enabled by
the WAK_MSK bit in MCR, generates a Wake Up interrupt to the ARM. Upon receiving
the interrupt, the ARM should resume the clocks and remove the Stop Mode request
manually. FlexCAN will then wait for 11 consecutive recessive bits to synchronize to the
CAN bus. As a consequence, it will not receive the frame that woke it up.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The sensitivity to CAN bus activity can be modified by applying a low-pass filter
function to the FLEXCAN_RX input line while in Stop Mode. See the WAK_SRC bit in
Module Configuration Register (FLEXCAN_MCR) . This feature can be used to protect
FlexCAN from waking up due to short glitches on the CAN bus lines. Such glitches can
result from electromagnetic interference within noisy environments, the glitch filter width

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

can be set in Glitch Filter Width Register (FLEXCAN_GFWR).

24.6.11 Interrupts
The module can generate up to 70 interrupt sources (64 interrupts due to message buffers
and 6 interrupts due to Ored interrupts from MBs, Bus Off, Error, Tx Warning, Rx
Warning and Wake Up)).
The number of actual sources depends on the configured number of message buffers.
Each one of the message buffers can be an interrupt source, if its corresponding IMASK

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

bit is set. There is no distinction between Tx and Rx interrupts for a particular buffer,
under the assumption that the buffer is initialized for either transmission or reception.
Each of the buffers has assigned a flag bit in the IFLAG Registers. The bit is set when the
corresponding buffer completes a successful transmission/reception and is cleared when
the ARM writes it to '1' (unless another interrupt is generated at the same time).

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

If the Rx FIFO is enabled (bit RFEN on MCR set), the interrupts corresponding to MBs 0
to 7 have a different behavior. Bit 7 of the IFLAG1 becomes the "FIFO Overflow" flag;
bit 6 becomes the FIFO Warning flag, bit 5 becomes the "Frames Available in FIFO flag"
and bits 4-0 are unused. See Interrupt Flags 1 Register (FLEXCAN_IFLAG1) for more
information.
A combined interrupt for all MBs is also generated by an Or of all the interrupt sources

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

from MBs. This interrupt gets generated when any of the Mailboxes or FIFO generates an
interrupt. The ARM must read the IFLAG Registers to determine which MB or FIFO
caused the interrupt.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1064

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

The other 5 interrupt sources (Bus Off, Error, Tx Warning, Rx Warning and Wake Up

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

generate interrupts like the MB ones, and can be read from both the Error and Status
Register 1 and 2. The Bus Off, Error, Tx Warning and Rx Warning interrupt mask bits
are located in the Control 1 Register and the Wake-Up interrupt mask bit is located in the
MCR.

24.7 Initialization/Application Information
This section provide instructions for initializing the FLEXCAN module.

24.7.1 FLEXCAN Initialization Sequence

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The FLEXCAN module may be reset in two ways:
• SOC level hard reset which resets all memory mapped registers asynchronously
• SOFT_RST bit in MCR, which resets some of the memory mapped registers
synchronously
Soft reset is synchronous and has to follow an internal request/acknowledge procedure
across clock domains. Therefore, it may take some time to fully propagate its effects. The

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

SOFT_RST bit remains asserted while soft reset is pending, so software can poll this bit
to know when the reset has completed. Also, soft reset can not be applied while clocks
are shut down in any of the low power modes. The low power mode should be exited and
the clocks resumed before applying soft reset.
After the module is enabled (MDIS bit negated), FLEXCAN automatically goes to

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Freeze Mode. In Freeze Mode, FLEXCAN is un-synchronized to the CAN bus, the
HALT and FRZ bits in MCR Register are set, the internal state machines are disabled and
the FRZ_ACK and NOT_RDY bits in the MCR Register are set. The FLEXCAN_TX pin
is in recessive state and FLEXCAN does not initiate any transmission or reception of
CAN frames. Note that the Message Buffers and the Rx Individual Mask Registers are

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

not affected by reset, so they are not automatically initialized.
For any configuration change/initialization it is required that FLEXCAN is put into
Freeze Mode. The following is a generic initialization sequence applicable to the
FLEXCAN module:
• Initialize the Module Configuration Register
• Enable the individual filtering per MB and reception queue features by setting
the IRMQ bit
• Enable the warning interrupts by setting the WRN_EN bit

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1065

FLEXCAN Memory Map/Register Definition

• If required, disable frame self reception by setting the SRX_DIS bit
• Enable the FIFO by setting the RFEN bit
• Enable the abort mechanism by setting the AEN bit
• Enable the local priority feature by setting the LPRIO_EN bit
• Initialize the Control Register

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• Determine the bit timing parameters: PROPSEG, PSEG1, PSEG2, RJW
• Determine the bit rate by programming the PRESDIV field
• Determine the internal arbitration mode (LBUF bit)
• Initialize the Message Buffers
• The Control and Status word of all Message Buffers must be initialized
• If FIFO was enabled, the 8-entry ID table must be initialized
• Other entries in each Message Buffer should be initialized as required

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• Initialize the Rx Individual Mask Registers
• Set required interrupt mask bits in the IMASK Registers (for all MB interrupts), in
CTRL Register (for Bus Off and Error interrupts) and in MCR Register for Wake-Up
interrupt
• Negate the HALT bit in MCR
Starting with the last event, FLEXCAN attempts to synchronize to the CAN bus.

24.8 FLEXCAN Memory Map/Register Definition

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The complete memory map for a FLEXCAN module with 64 MBs capability is shown in
the following table. Each individual register is identified by its complete name and the
corresponding mnemonic. The access type can be Supervisor (S) or Unrestricted (U).
Most of the registers can be configured to have either Supervisor or Unrestricted access
by programming the SUPV bit in the MCR Register. The MCR register allows only

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Supervisor access regardless the SUPV bit state.
The FLEXCAN module stores CAN messages for transmission and reception using a
Mailboxes and Rx FIFO structure.
FLEXCAN memory map
Absolute
address
(hex)

Register name

Width
Access
(in bits)

Reset value

Section/
page

209_0000

Module Configuration Register (FLEXCAN1_MCR)

32

R/W

5980_000Fh 24.8.1/1068

209_0004

Control 1 Register (FLEXCAN1_CTRL1)

32

R/W

0000_0000h

24.8.2/1073

209_0008

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Free Running Timer Register (FLEXCAN1_TIMER)

32

R/W

0000_0000h

24.8.3/1076

Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1066

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

FLEXCAN memory map (continued)
Absolute
address
(hex)

Register name

Width
Access
(in bits)

Reset value

Section/
page

209_0010

Rx Mailboxes Global Mask Register

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

(FLEXCAN1_RXMGMASK)

32

R/W

FFFF_FFFFh 24.8.4/1076

209_0014

Rx Buffer 14 Mask Register (FLEXCAN1_RX14MASK)

32

R/W

FFFF_FFFFh 24.8.5/1077

209_0018

Rx Buffer 15 Mask Register (FLEXCAN1_RX15MASK)

32

R/W

FFFF_FFFFh 24.8.6/1078

209_001C

Error Counter Register (FLEXCAN1_ECR)

32

R/W

0000_0000h

24.8.7/1079

209_0020

Error and Status 1 Register (FLEXCAN1_ESR1)

32

R/W

0000_0000h

24.8.8/1080

209_0024

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Interrupt Masks 2 Register (FLEXCAN1_IMASK2)

32

R/W

0000_0000h

24.8.9/1084

209_0028

Interrupt Masks 1 Register (FLEXCAN1_IMASK1)

32

R/W

0000_0000h

24.8.10/
1084

209_002C

Interrupt Flags 2 Register (FLEXCAN1_IFLAG2)

32

R/W

0000_0000h

24.8.11/
1085

209_0030

Interrupt Flags 1 Register (FLEXCAN1_IFLAG1)

32

R/W

0000_0000h

24.8.12/
1085

209_0034

Control 2 Register (FLEXCAN1_CTRL2)

32

R/W

0000_0000h

24.8.13/
1087

209_0038

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Error and Status 2 Register (FLEXCAN1_ESR2)

32

R

0000_0000h

24.8.14/
1093

209_0044

CRC Register (FLEXCAN1_CRCR)

32

R

0000_0000h

24.8.15/
1095

209_0048

Rx FIFO Global Mask Register (FLEXCAN1_RXFGMASK)

32

R/W

FFFF_FFFFh

24.8.16/
1096

209_004C

Rx FIFO Information Register (FLEXCAN1_RXFIR)

32

R

0000_0000h

24.8.17/
1097

209_0880

Rx Individual Mask Registers
(FLEXCAN1_RXIMR0_RXIMR63)

32

R/W

0000_0000h

24.8.18/
1098

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

209_09E0

Glitch Filter Width Registers (FLEXCAN1_GFWR)

32

R/W

0000_007Fh

24.8.19/
1098

209_4000

Module Configuration Register (FLEXCAN2_MCR)

32

R/W

5980_000Fh 24.8.1/1068

209_4004

Control 1 Register (FLEXCAN2_CTRL1)

32

R/W

0000_0000h

24.8.2/1073

209_4008

Free Running Timer Register (FLEXCAN2_TIMER)

32

R/W

0000_0000h

24.8.3/1076

209_4010

Rx Mailboxes Global Mask Register
(FLEXCAN2_RXMGMASK)

32

R/W

FFFF_FFFFh 24.8.4/1076

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

209_4014

Rx Buffer 14 Mask Register (FLEXCAN2_RX14MASK)

32

R/W

FFFF_FFFFh 24.8.5/1077

209_4018

Rx Buffer 15 Mask Register (FLEXCAN2_RX15MASK)

32

R/W

FFFF_FFFFh 24.8.6/1078

209_401C

Error Counter Register (FLEXCAN2_ECR)

32

R/W

0000_0000h

24.8.7/1079

209_4020

Error and Status 1 Register (FLEXCAN2_ESR1)

32

R/W

0000_0000h

24.8.8/1080

209_4024

Interrupt Masks 2 Register (FLEXCAN2_IMASK2)

32

R/W

0000_0000h

24.8.9/1084

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

209_4028

Interrupt Masks 1 Register (FLEXCAN2_IMASK1)

32

R/W

0000_0000h

24.8.10/
1084

209_402C

Interrupt Flags 2 Register (FLEXCAN2_IFLAG2)

32

R/W

0000_0000h

24.8.11/
1085

Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1067

FLEXCAN Memory Map/Register Definition

FLEXCAN memory map (continued)
Absolute
address
(hex)

Register name

Width

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Access
(in bits)

Reset value

Section/
page

209_4030

Interrupt Flags 1 Register (FLEXCAN2_IFLAG1)

32

R/W

0000_0000h

24.8.12/
1085

209_4034

Control 2 Register (FLEXCAN2_CTRL2)

32

R/W

0000_0000h

24.8.13/
1087

209_4038

Error and Status 2 Register (FLEXCAN2_ESR2)

32

R

0000_0000h

24.8.14/
1093

209_4044

CRC Register (FLEXCAN2_CRCR)

32

R

0000_0000h

24.8.15/
1095

209_4048

Rx FIFO Global Mask Register (FLEXCAN2_RXFGMASK)

32

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

R/W

FFFF_FFFFh

24.8.16/
1096

209_404C

Rx FIFO Information Register (FLEXCAN2_RXFIR)

32

R

0000_0000h

24.8.17/
1097

209_4880

Rx Individual Mask Registers
(FLEXCAN2_RXIMR0_RXIMR63)

32

R/W

0000_0000h

24.8.18/
1098

209_49E0

Glitch Filter Width Registers (FLEXCAN2_GFWR)

32

R/W

0000_007Fh

24.8.19/
1098

24.8.1 Module Configuration Register (FLEXCANx_MCR)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This register defines global system configurations, such as the module operation mode
(e.g., low power) and maximum message buffer configuration.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1068

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

30

29

28

27

26

25

23

22

21

20

19

18

17

16

SOFT_RST

SUPV

WAK_SRC

Reserved

SRX_DIS

FRZ_ACK
WAK_MSK

IRMQ

Reset

0

1

0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

1

1

0

0

1

1

0

0

0

0

0

0

0

Bit

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

Reserved

AEN

0

0

0

1

1

1

MDIS

FRZ RFEN

HALT

SLF_
WAK

LPRIO_EN

R

24

LPM_ACK

31

NOT_RDY

Bit

WRN_EN

Address: Base address + 0h offset

W

Reserved

Reserved

R

IDAM

MAXMB

W

Reset

0

0

0

0

0

0

0

0

0

1

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1069

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCAN Memory Map/Register Definition

FLEXCANx_MCR field descriptions
Field

Description

31
MDIS

This bit controls whether FLEXCAN is enabled or not. When disabled, FLEXCAN shuts down the clocks to
the CAN Protocol Interface and Message Buffer Management sub-modules. This is the only bit in MCR not
affected by soft reset. See Module Disable Mode for more information.
1
0

30
FRZ

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The FRZ bit specifies the FLEXCAN behavior when the HALT bit in the MCR Register is set or when
Debug Mode is requested at ARM level. When FRZ is asserted, FLEXCAN is enabled to enter Freeze
Mode. Negation of this bit field causes FLEXCAN to exit from Freeze Mode.
1
0

29
RFEN

FIFO enabled
FIFO not enabled

Assertion of this bit puts the FLEXCAN module into Freeze Mode. The ARM should clear it after initializing

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the Message Buffers and Control Register. No reception or transmission is performed by FLEXCAN before
this bit is cleared. Freeze Mode can not be entered while FLEXCAN is in any of the low power modes.See
Freeze Mode for more information
1
0

27
NOT_RDY

Enabled to enter Freeze Mode
Not enabled to enter Freeze Mode

This bit controls whether the Rx FIFO feature is enabled or not. When RFEN is set, MBs 0 to 5 cannot be

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

used for normal reception and transmission because the corresponding memory region (0x80-0xDC) is
used by the FIFO engine as well as additional MBs (up to 32, depending on CTRL2[RFFN] setting) which
are used as Rx FIFO ID Filter Table elements.RFEN also impacts the definition of the minimum number of
peripheral clocks per CAN bit as described in Table 24-18 (see Arbitration and Matching Timing).This bit

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

can only be written in Freeze mode as it is blocked by hardware in other modes.
1
0

28
HALT

Disable the FLEXCAN module
Enable the FLEXCAN module

Enters Freeze Mode if the FRZ bit is asserted.
No Freeze Mode request.

This read-only bit indicates that FLEXCAN is either in Disable Mode, Stop Mode or Freeze Mode. It is
negated once FLEXCAN has exited these modes.
1
0

FLEXCAN module is either in Disable Mode, Stop Mode or Freeze Mode

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCAN module is either in Normal Mode, Listen-Only Mode or Loop-Back Mode

26
WAK_MSK

This bit enables the Wake Up Interrupt generation.

25
SOFT_RST

When this bit is asserted, FlexCAN resets its internal state machines and some of the memory mapped
registers. The following registers are reset: MCR (except the MDIS bit), TIMER, ECR, ESR1, ESR2,
IMASK1, IMASK2, IFLAG1, IFLAG2 and CRCR. Configuration registers that control the interface to the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

CAN bus are not affected by soft reset. The following registers are unaffected:

1
0

Wake Up Interrupt is enabled
Wake Up Interrupt is disabled

CTRL1, CTRL2, RXIMR0_RXIMR63, RXGMASK, RX14MASK, RX15MASK, RXFGMASK, RXFIR and all
Message Buffers
The SOFT_RST bit can be asserted directly by the ARM when it writes to the MCR Register. It may take

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

some time to fully propagate its effect. The SOFT_RST bit remains asserted while reset is pending, and is
automatically negated when reset completes. Therefore, software can poll this bit to know when the soft
reset has completed.
Soft reset cannot be applied while clocks are shut down in any of the low power modes. The module
should be first removed from low power mode, and then soft reset can be applied.
Table continues on the next page...

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1070

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

FLEXCANx_MCR field descriptions (continued)
Field

Description
1
0

24
FRZ_ACK

This read-only bit indicates that FLEXCAN is in Freeze Mode and its prescaler is stopped. The Freeze
Mode request cannot be granted until current transmission or reception processes have finished.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Therefore the software can poll the FRZ_ACK bit to know when FLEXCAN has actually entered Freeze
Mode. If Freeze Mode request is negated, then this bit is negated once the FLEXCAN prescaler is running
again. If Freeze Mode is requested while FLEXCAN is in any of the low power modes, then the FRZ_ACK
bit will only be set when the low power mode is exited. See Freeze Mode for more information
1
0

23
SUPV

0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCAN is either in Disable Mode, or Stop mode
FLEXCAN not in any of the low power modes

This bit defines whether the integrated low-pass filter is applied to protect the FLEXCAN_RX input from
spurious wake up. See Stop Mode for more information. This bit can only be written in Freeze mode as it
is blocked by hardware in other modes.
1
0

18
-

TWRN_INT and RWRN_INT bits are set when the respective error counter transition from <96 to ≥ 96.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

TWRN_INT and RWRN_INT bits are zero, independent of the values in the error counters.

This read-only bit indicates that FLEXCAN is either in Disable Mode or Stop Mode. Either of these low
power modes can not be entered until all current transmission or reception processes have finished, so
the ARM can poll the LPM_ACK bit to know when FLEXCAN has actually entered low power mode. See
Module Disable Mode, and Stop Mode for more information
1
0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

19
WAK_SRC

FLEXCAN Self Wake Up feature is enabled
FLEXCAN Self Wake Up feature is disabled

When asserted, this bit enables the generation of the TWRN_INT and RWRN_INT flags in the Error and
Status Register. If WRN_EN is negated, the TWRN_INT and RWRN_INT flags will always be zero,
independent of the values of the error counters, and no warning interrupt will ever be generated.This bit

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

can only be written in Freeze mode as it is blocked by hardware in other modes.
1
0

20
LPM_ACK

FlexCAN is in Supervisor Mode. Affected registers allow only Supervisor access. Unrestricted access
behaves as though the access was done to an unimplemented register location
FlexCAN is in User Mode. Affected registers allow both Supervisor and Unrestricted accesses

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit enables the Self Wake Up feature when FLEXCAN is in Stop Mode. If this bit had been asserted
by the time FLEXCAN entered Stop Mode, then FLEXCAN will look for a recessive to dominant transition
on the bus during these modes. If a transition from recessive to dominant is detected during Stop Mode,
then FLEXCAN generates, if enabled to do so, a Wake Up interrupt to the ARM so that it can resume the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

clocks globally and FlexCAN can request to resume the clocks. This bit can not be written while the
module is in Stop Mode.
1
0

21
WRN_EN

FLEXCAN in Freeze Mode, prescaler stopped
FLEXCAN not in Freeze Mode, prescaler running

This bit configures some of the FLEXCAN registers to be either in Supervisor or User Mode. Reset value
of this bit is '1', so the affected registers start with Supervisor access allowance only. This bit can only be

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

written in Freeze mode as it is blocked by hardware in other modes.
1

22
SLF_WAK

Reset the registers
No reset request

FLEXCAN uses the filtered FLEXCAN_RX input to detect recessive to dominant edges on the CAN
bus
FLEXCAN uses the unfiltered FLEXCAN_RX input to detect recessive to dominant edges on the CAN
bus.

This field is reserved.
Reserved
Table continues on the next page...

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1071

FLEXCAN Memory Map/Register Definition

FLEXCANx_MCR field descriptions (continued)
Field

Description

17
SRX_DIS

This bit defines whether FlexCAN is allowed to receive frames transmitted by itself. If this bit is asserted,
frames transmitted by the module will not be stored in any MB, regardless if the MB is programmed with

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

an ID that matches the transmitted frame, and no interrupt flag or interrupt signal will be generated due to
the frame reception. This bit can only be written in Freeze mode as it is blocked by hardware in other
modes.
1
0

16
IRMQ

This bit indicates whether Rx matching process will be based either on individual masking and queue or
on masking scheme with RXMGMASK, RX14MASK and RX15MASK, RXFGMASK. This bit can only be

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

written in Freeze mode as it is blocked by hardware in other modes.
1
0

15–14
13
LPRIO_EN

Individual Rx masking and queue feature are enabled.
Individual Rx masking and queue feature are disabled.For backward compatibility, the reading of C/S
word locks the MB even if it is EMPTY.

This field is reserved.
Reserved
This bit is provided for backwards compatibility reasons. It controls whether the local priority feature is

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

enabled or not. It is used to extend the ID used during the arbitration process. With this extended ID
concept, the arbitration process is done based on the full 32-bit word, but the actual transmitted ID still has
11-bit for standard frames and 29-bit for extended frames.This bit can only be written in Freeze mode as it
is blocked by hardware in other modes.
1
0

12
AEN

Self reception disabled
Self reception enabled

Local Priority enabled

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Local Priority disabled

This bit is supplied for backwards compatibility reasons. When asserted, it enables the Tx abort feature.
This feature guarantees a safe procedure for aborting a pending transmission, so that no frame is sent in
the CAN bus without notification. This bit can only be written in Freeze mode as it is blocked by hardware
in other modes.Write Abort code into Rx Mailboxes can cause unpredictable results when the MCR[AEN]

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

is asserted.
1
0

Abort enabled
Abort disabled

11–10
-

This field is reserved.
Reserved

9–8
IDAM

This 2-bit field identifies the format of the elements of the Rx FIFO filter table, as shown below. Note that
all elements of the table are configured at the same time by this field (they are all the same format). See
Rx FIFO Structure. This bit can only be written in Freeze mode as it is blocked by hardware in other
modes.
00
01
10
11

7
MAXMB

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Format A One full ID (standard or extended) per ID filter Table element.
Format B Two full standard IDs or two partial 14-bit extended IDs per ID filter Table element.
Format C Four partial 8-bit IDs (standard or extended) per ID filter Table element.
Format D All frames rejected.

This field is reserved.
Reserved
This 7-bit field defines the number of the last Message Buffers that will take part in the matching and

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

arbitration processes. The reset value (0x0F) is equivalent to 16 MB configuration. This field can only be
written in Freeze Mode as it is blocked by hardware in other modes
Number of the last MB = MAXMB.
Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1072

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCANx_MCR field descriptions (continued)
Field

Description
NOTE: Additionally, the value of MAXMB must encompass the FIFO size defined by CTRL2[RFFN]
MAXMB also impacts the definition of the minimum number of peripheral clocks per CAN bit as described
in Table 24-18 (see Arbitration and Matching Timing).

24.8.2 Control 1 Register (FLEXCANx_CTRL1)
This register is defined for specific FLEXCAN control features related to the CAN bus,

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

such as bit-rate, programmable sampling point within an Rx bit, Loop Back Mode, Listen
Only Mode, Bus Off recovery behavior and interrupt enabling (Bus-Off, Error, Warning).
It also determines the Division Factor for the clock prescaler.
Address: Base address + 4h offset
Bit

31

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

R

PRESDIV

RJW

PSEG1

PSEG2

Reset

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

Bit

15

14

13

12

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

11

10

9

8

7

6

5

4

3

2

1

0

BOFF_MSK

ERR_
MSK

Reserved

LPB

TWRN_MSK

RWRN_MSK

Reserved

SMP

BOFF_REC

W

0

0

0

0

0

0

0

0

0

R

W

Reset

0

TSYN LBUF LOM

0

0

0

PROP_SEG

0

0

0

FLEXCANx_CTRL1 field descriptions
Field

Description

31–24
PRESDIV

This 8-bit field defines the ratio between the PE clock frequency and the Serial Clock (Sclock) frequency.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The Sclock period defines the time quantum of the CAN protocol. For the reset value, the Sclock
frequency is equal to the PE clock frequency. The Maximum value of this register is 0xFF, that gives a
minimum Sclock frequency equal to the PE clock frequency divided by 256.For more information refer to
Protocol Timing. This field can only be written in Freeze mode as it is blocked by hardware in other
modes.
Table continues on the next page...

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1073

FLEXCAN Memory Map/Register Definition

FLEXCANx_CTRL1 field descriptions (continued)
Field

Description
Sclock frequency = CPI clock frequency / (PRESDIV+1)

23–22
RJW

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This 2-bit field defines the maximum number of time quanta1 that a bit time can be changed by one resynchronization. The valid programmable values are 0-3. This field can only be written in Freeze mode as
it is blocked by hardware in other modes
Resync Jump Width = RJW + 1.

21–19
PSEG1

This 3-bit field defines the length of Phase Buffer Segment 1 in the bit time. The valid programmable

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

values are 0-7. This field can only be written in Freeze mode as it is blocked by hardware in other modes
Phase Buffer Segment 1 = (PSEG1 + 1) x Time-Quanta.

18–16
PSEG2

This 3-bit field defines the length of Phase Buffer Segment 2 in the bit time. The valid programmable
values are 1-7. This field can only be written in Freeze mode as it is blocked by hardware in other modes
Phase Buffer Segment 2 = (PSEG2 + 1) x Time-Quanta.

15
BOFF_MSK

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit provides a mask for the Bus Off Interrupt.

14
ERR_MSK

This bit provides a mask for the Error Interrupt.

1
0

1
0

Bus Off interrupt enabled
Bus Off interrupt disabled

Error interrupt enabled
Error interrupt disabled

13
-

This field is reserved.
Reserved

12
LPB

This bit configures FlexCAN to operate in Loop-Back Mode. In this mode, FlexCAN performs an internal

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

loop back that can be used for self test operation. The bit stream output of the transmitter is fed back
internally to the receiver input. The FLEXCAN_RX input pin is ignored and the FLEXCAN_TX output goes
to the recessive state (logic '1'). FlexCAN behaves as it normally does when transmitting, and treats its
own transmitted message as a message received from a remote node. In this mode, FlexCAN ignores the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

bit sent during the ACK slot in the CAN frame acknowledge field, generating an internal acknowledge bit to
ensure proper reception of its own message. Both transmit and receive interrupts are generated. This bit
can only be written in Freeze mode as it is blocked by hardware in other modes.
1
0

11
TWRN_MSK

This bit provides a mask for the Tx Warning Interrupt associated with the TWRN_INT flag in the Error and

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Status Register. This bit is read as zero when MCR[WRN_EN] bit is negated. This bit can only be written if
MCR[WRN_EN] bit is asserted.
1
0

10
RWRN_MSK

Loop Back enabled
Loop Back disabled

Tx Warning Interrupt enabled
Tx Warning Interrupt disabled

This bit provides a mask for the Rx Warning Interrupt associated with the RWRN_INT flag in the Error and

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Status Register. This bit is read as zero when MCR[WRN_EN] bit is negated. This bit can only be written if
MCR[WRN_EN] bit is asserted.
1
0

Rx Warning Interrupt enabled
Rx Warning Interrupt disabled

9–8
-

This field is reserved.
Reserved

7
SMP

This bit defines the sampling mode of CAN bits at the FLEXCAN_RX. This bit can only be written in
Freeze mode as it is blocked by hardware in other modes.
Table continues on the next page...

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1074

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

FLEXCANx_CTRL1 field descriptions (continued)
Field

Description
1
0

6
BOFF_REC

This bit defines how FLEXCAN recovers from Bus Off state. If this bit is negated, automatic recovering

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

from Bus Off state occurs according to the CAN Specification 2.0B. If the bit is asserted, automatic
recovering from Bus Off is disabled and the module remains in Bus Off state until the bit is negated by the
user. If the negation occurs before 128 sequences of 11 recessive bits are detected on the CAN bus, then
Bus Off recovery happens as if the BOFF_REC bit had never been asserted. If the negation occurs after

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

128 sequences of 11 recessive bits occurred, then FLEXCAN will re-synchronize to the bus by waiting for
11 recessive bits before joining the bus. After negation, the BOFF_REC bit can be re-asserted again
during Bus Off, but it will only be effective the next time the module enters Bus Off. If BOFF_REC was
negated when the module entered Bus Off, asserting it during Bus Off will not be effective for the current
Bus Off recovery.
1
0

5
TSYN

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Timer Sync feature enabled
Timer Sync feature disabled

This bit defines the ordering mechanism for Message Buffer transmission. When asserted, the LPRIO_EN
bit does not affect the priority arbitration.This bit can only be written in Freeze mode as it is blocked by
hardware in other modes.
1
0

3
LOM

Automatic recovering from Bus Off state disabled
Automatic recovering from Bus Off state enabled, according to CAN Spec 2.0 part B

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit enables a mechanism that resets the free-running timer each time a message is received in
Message Buffer 0. This feature provides means to synchronize multiple FLEXCAN stations with a special
"SYNC" message (i.e., global network time). If the RFEN bit in MCR is set (FIFO enabled), the first
available Mailbox, according to CTRL2[RFFN] setting, is used for timer synchronization instead of

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

MB0.This bit can only be written in Freeze mode as it is blocked by hardware in other modes.
1
0

4
LBUF

Three samples are used to determine the value of the received bit: the regular one (sample point) and
2 preceding samples, a majority rule is used
Just one sample is used to determine the bit value

Lowest number buffer is transmitted first
Buffer with highest priority is transmitted first

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit configures FLEXCAN to operate in Listen Only Mode. In this mode, transmission is disabled, all
error counters are frozen and the module operates in a CAN Error Passive mode. Only messages
acknowledged by another CAN station will be received. If FLEXCAN detects a message that has not been
acknowledged, it will flag a BIT0 error (without changing the REC), as if it was trying to acknowledge the
message.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Listen-Only Mode acknowledgement can be obtained by the state of ESR1[FLT_CONF] field which is
Passive Error when Listen-Only Mode is entered. There can be some delay between the Listen-Only
Mode request and acknowledge.
This bit can only be written in Freeze mode as it is blocked by hardware in other modes.
1
0

PROP_SEG

FLEXCAN module operates in Listen Only Mode
Listen Only Mode is deactivated

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This 3-bit field defines the length of the Propagation Segment in the bit time. The valid programmable
values are 0-7. This field can only be written in Freeze mode as it is blocked by hardware in other modes
Propagation Segment Time = (PROPSEG + 1) * Time-Quanta.
Time-Quantum = one Sclock period.

1. One time quantum is equal to the Sclock period.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Freescale Semiconductor, Inc.

1075

FLEXCAN Memory Map/Register Definition

24.8.3 Free Running Timer Register (FLEXCANx_TIMER)
This register represents a 16-bit free running counter that can be read and written by the
ARM. The timer starts from $0000 after Reset, counts linearly to $FFFF, and wraps
around.
The timer is clocked by the FLEXCAN bit-clock (which defines the baud rate on the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

CAN bus). During a message transmission/reception, it increments by one for each bit
that is received or transmitted. When there is no message on the bus, it counts using the
previously programmed baud rate. During Freeze Mode, disable, and stop mode, the
timer is not incremented.
The timer value is captured at the beginning of the identifier field of any frame on the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

CAN bus. This captured value is written into the Time Stamp entry in a message buffer
after a successful reception or transmission of a message.
If bit CTRL1[TSYN] is asserted the Timer is reset whenever a message is received in the
first available Mailbox, according to CTRL2[RFFN] setting.
ARM can write to this register anytime. However, if the write occurs at the same time

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

that the Timer is being reset by a reception in the first Mailbox, then the write value is
discarded.
Reading this register affects the Mailbox Unlocking procedure. For additional details,
refer to Message Buffer Lock Mechanism.
Address: Base address + 8h offset
Bit
R
W

31

Reset

0

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

Reserved
0

0

0

0

0

0

0

0

8

7

6

5

4

3

2

1

0

0

0

0

0

0

0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

0

TIMER
0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

FLEXCANx_TIMER field descriptions
Field

Description

31–16
-

This field is reserved.
Reserved

TIMER

TIMER

24.8.4 Rx Mailboxes Global Mask Register
(FLEXCANx_RXMGMASK)
RXMGMASK is provided for legacy support. Asserting the MCR[IRMQ] bit causes the
RXMGMASK Register to have no effect on the module operation.
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1076

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

RXMGMASK is used to mask the filter fields of all Rx MBs, excluding MBs 14-15,
which have individual mask registers.
This register can only be written in Freeze mode as it is blocked by hardware in other
modes.
Table 24-19. Rx Mailboxes Global Mask usage
SMB[RTR]1

CTRL2[RRS]

CTRL2[EACEN]

Mailbox filter fields
MB[RTR]

0

-

0

MB[IDE]

-

-

Note2

Note3

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

MB[ID]

reserved

MG[28:0]

MG[31:29]

0

-

1

MG[31]

MG[30]

MG[28:0]

MG[29]

1

0

-

-

-

-

MG[31:0]

1

1

0

-

-

MG[28:0]

MG[31:29]

1

1

1

MG[31]

MG[30]

MG[28:0]

MG[29]

1. RTR bit of the Incoming Frame. It is saved into an auxiliary MB called Rx Serial Message Buffer (Rx SMB).
2. If CTRL2[EACEN] bit is negated the RTR bit of Mailbox is never compared with the RTR bit of the Incoming Frame (Rx
SMB[RTR]).

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

3. If CTRL2[EACEN] bit is negated the IDE bit of Mailbox is always compared with the IDE bit of the Incoming Frame (Rx
SMB[IDE]).
Address: Base address + 10h offset
Bit
R
W

31

Reset

1

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

1

1

1

1

1

1

1

1

1

1

1

1

1

1

MG31_MG0
1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

FLEXCANx_RXMGMASK field descriptions
Field

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Description

MG31_MG0

These bits mask the Mailbox filter bits as shown in the figure above. Note that the alignment with the ID
word of the Mailbox is not perfect as the two most significant MG bits affect the fields RTR and IDE which
are located in the Control and Status word of the Mailbox. Rx Mailboxes Global Mask Register
(FLEXCAN_RXMGMASK) shows in detail which MG bits mask each Mailbox filter field.
1
0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The corresponding bit in the filter is checked against the one received
the corresponding bit in the filter is "don't care"

24.8.5 Rx Buffer 14 Mask Register (FLEXCANx_RX14MASK)
RX14MASK is provided for legacy support, asserting the MCR[IRMQ] bit causes the
RX14MASK to have no effect on the module operation.
RX14MASK is used to mask the filter fields of Message Buffer 14.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This register can only be programmed while the module is in Freeze Mode as it is
blocked by hardware in other modes.
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1077

FLEXCAN Memory Map/Register Definition
Address: Base address + 14h offset
Bit
R
W

31

Reset

1

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

1

1

1

1

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

1

1

1

1

1

1

1

1

1

RX14M31_RX14M0
1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

FLEXCANx_RX14MASK field descriptions
Field

Description

RX14M31_
RX14M0

These bits mask Mailbox 14 filter bits in the same fashion as RXMGMASK masks other Mailboxes filters
(see Rx Mailboxes Global Mask Register (FLEXCAN_RXMGMASK))
1
0

The corresponding bit in the filter is checked
the corresponding bit in the filter is "don't care"

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

24.8.6 Rx Buffer 15 Mask Register (FLEXCANx_RX15MASK)
RX15MASK is provided for legacy support, asserting the MCR[IRMQ] bit causes the
RX15MASK Register to have no effect on the module operation.
RX15MASK is used to mask the filter fields of Message Buffer 15.
This register can only be programmed while the module is in Freeze Mode as it is
blocked by hardware in other modes.
Address: Base address + 18h offset
Bit
R
W

31

Reset

1

30

29

28

27

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

1

1

1

1

1

1

1

1

1

1

1

1

1

RX15M31_RX15M0
1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

FLEXCANx_RX15MASK field descriptions
Field

Description

RX15M31_
RX15M0

These bits mask Mailbox 15 filter bits in the same fashion as RXMGMASK masks other Mailboxes filters
(see Rx Mailboxes Global Mask Register (FLEXCAN_RXMGMASK)).
1
0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The corresponding bit in the filter is checked
the corresponding bit in the filter is "don't care"

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1078

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

24.8.7 Error Counter Register (FLEXCANx_ECR)
This register has 2 8-bit fields reflecting the value of two FLEXCAN error counters:

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Transmit Error Counter (Tx_Err_Counter field) and Receive Error Counter
(Rx_Err_Counter field). The rules for increasing and decreasing these counters are
described in the CAN protocol and are completely implemented in the FLEXCAN
module. Both counters are read only except in Freeze Mode, where they can be written
by the ARM.
FLEXCAN responds to any bus state as described in the protocol, e.g. transmit 'Error

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Active' or 'Error Passive' flag, delay its transmission start time ('Error Passive') and avoid
any influence on the bus when in 'Bus Off' state. The following are the basic rules for
FLEXCAN bus state transitions.
• If the value of Tx_Err_Counter or Rx_Err_Counter increases to be greater than or
equal to 128, the FLT_CONF field in the Error and Status Register is updated to
reflect 'Error Passive' state.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• If the FLEXCAN state is 'Error Passive', and either Tx_Err_Counter or
Rx_Err_Counter decrements to a value less than or equal to 127 while the other
already satisfies this condition, the FLT_CONF field in the Error and Status Register
is updated to reflect 'Error Active' state.
• If the value of Tx_Err_Counter increases to be greater than 255, the FLT_CONF
field in the Error and Status Register is updated to reflect 'Bus Off' state, and an

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

interrupt may be issued. The value of Tx_Err_Counter is then reset to zero.
• If FLEXCAN is in 'Bus Off' state, then Tx_Err_Counter is cascaded together with
another internal counter to count the 128th occurrences of 11 consecutive recessive
bits on the bus. Hence, Tx_Err_Counter is reset to zero and counts in a manner where
the internal counter counts 11 such bits and then wraps around while incrementing

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the Tx_Err_Counter. When Tx_Err_Counter reaches the value of 128, the
FLT_CONF field in the Error and Status Register is updated to be 'Error Active' and
both error counters are reset to zero. At any instance of dominant bit following a
stream of less than 11 consecutive recessive bits, the internal counter resets itself to
zero without affecting the Tx_Err_Counter value.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• If during system start-up, only one node is operating, then its Tx_Err_Counter
increases in each message it is trying to transmit, as a result of acknowledge errors
(indicated by the ACK_ERR bit in the Error and Status Register). After the transition
to 'Error Passive' state, the Tx_Err_Counter does not increment anymore by
acknowledge errors. Therefore the device never goes to the 'Bus Off' state.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

• If the Rx_Err_Counter increases to a value greater than 127, it is not incremented
further, even if more errors are detected while being a receiver. At the next
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1079

FLEXCAN Memory Map/Register Definition

successful message reception, the counter is set to a value between 119 and 127 to
resume to 'Error Active' state.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Address: Base address + 1Ch offset
Bit
R
W

31

Reset

0

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

Reserved
0

0

0

0

0

0

0

0

13

12

11

10

9

8

7

6

Rx_Err_Counter
0

0

0

0

0

0

0

0

0

0

0

0

0

5

4

3

2

1

0

0

0

Tx_Err_Counter
0

0

0

0

0

0

0

0

FLEXCANx_ECR field descriptions
Field
31–16
-

Description
This field is reserved.
Reserved

15–8
Rx_Err_Counter
Rx_Err_Counter

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Tx_Err_Counter Tx_Err_Counter

24.8.8 Error and Status 1 Register (FLEXCANx_ESR1)
This register reflects various error conditions, some general status of the device and it is
the source of four interrupts to the ARM.
The ARM read action clears bits 15-10, therefore the reported error conditions(bits
15-10) are those that occurred since the last time the ARM read this register. Bits 9-3 are
status bits.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Some bits in this register are read-only and some are not.
Table 24-20. FlexCAN State
SYNCH

IDLE

TX

RX

FlexCAN state

0

0

0

0

Not synchronized to CAN bus

1

1

x

x

Idle

1

0

1

0

Transmitting

1

0

0

1

Receiving

other combinations

Reserved

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1080

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Address: Base address + 20h offset
31

30

29

28

27

26

25

24

23

22

21

20

19

18

SYNCH

Bit

TWRN_INT

RWRN_INT

Reset

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

Bit

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

R

BIT0_ERR

ACK_ERR

CRC_ERR

FRM_ERR

STF_
ERR

TX_WRN

RX_WRN

IDLE

TX

FLT_CONF

RX
BOFF_INT

ERR_INT

WAK_INT

16

BIT1_ERR

R

17

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

Reserved

W

W

Reset

0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCANx_ESR1 field descriptions
Field

Description

31–19
-

This field is reserved.
Reserved

18
SYNCH

This read-only flag indicates whether the FlexCAN is synchronized to the CAN bus and able to participate
in the communication process. It is set and cleared by the FlexCAN. Refer to Table 24-20
1
0

17
TWRN_INT

FlexCAN is synchronized to the CAN bus
FlexCAN is not synchronized to the CAN bus

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

If the WRN_EN bit in MCR is asserted, the TWRN_INT bit is set when the TX_WRN flag transition from '0'
to '1', meaning that the Tx error counter reached 96. If the corresponding mask bit in the Control Register
(TWRN_MSK) is set, an interrupt is generated to the ARM. This bit is cleared by writing it to '1'. When
WRN_EN is negated, this flag is masked. ARM must clear this flag before disabling the bit. Otherwise it

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

will be set when the WRN_EN is set again. Writing '0' has no effect. This flag is not generated during "Bus
Off" state. This bit is not updated during Freeze mode.
1
0

The Tx error counter transition from < 96 to >= 96
No such occurrence
Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1081

FLEXCAN Memory Map/Register Definition

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCANx_ESR1 field descriptions (continued)
Field

Description

16
RWRN_INT

If the WRN_EN bit in MCR is asserted, the RWRN_INT bit is set when the RX_WRN flag transition from '0'
to '1', meaning that the Rx error counters reached 96. If the corresponding mask bit in the Control Register
(RWRN_MSK) is set, an interrupt is generated to the ARM. This bit is cleared by writing it to '1'. When

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

WRN_EN is negated, this flag is masked. ARM must clear this flag before disabling the bit. Otherwise it
will be set when the WRN_EN is set again. Writing '0' has no effect. This bit is not updated during Freeze
mode.
1
0

15
BIT1_ERR

The Rx error counter transition from < 96 to >= 96
No such occurrence

This bit indicates when an inconsistency occurs between the transmitted and the received bit in a
message.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit is not set by a transmitter in case of arbitration field or ACK slot, or in case of a node sending a
passive error flag that detects dominant bits.
1
0

14
BIT0_ERR

This bit indicates when an inconsistency occurs between the transmitted and the received bit in a
message.
1
0

13
ACK_ERR

An ACK error occurred since last read of this register
No such occurrence

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit indicates that a CRC Error has been detected by the receiver node, i.e., the calculated CRC is
different from the received.
1
0

11
FRM_ERR

At least one bit sent as dominant is received as recessive
No such occurrence

This bit indicates that an Acknowledge Error has been detected by the transmitter node, i.e., a dominant
bit has not been detected during the ACK SLOT.
1
0

12
CRC_ERR

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

At least one bit sent as recessive is received as dominant
No such occurrence

A CRC error occurred since last read of this register.
No such occurrence

This bit indicates that a Form Error has been detected by the receiver node, i.e., a fixed-form bit field
contains at least one illegal bit.
1
0

A Form Error occurred since last read of this register
No such occurrence

10
STF_ERR

This bit indicates that a Stuffing Error has been detected.

9

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

TX_WRN

This bit indicates when repetitive errors are occurring during message transmission.

8
RX_WRN

This bit indicates when repetitive errors are occurring during message reception.

7
IDLE

1
0

1
0

1
0

A Stuffing Error occurred since last read of this register.
No such occurrence.

TX_Err_Counter ≥ 96
No such occurrence

Rx_Err_Counter ≥ 96
No such occurrence

This bit indicates when CAN bus is in IDLE state.Refer to Table 24-20.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1082

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

FLEXCANx_ESR1 field descriptions (continued)
Field

Description
1
0

6
TX

5–4
FLT_CONF

CAN bus is now IDLE
No such occurrence

This bit indicates if FLEXCAN is transmitting a message.Refer to Table 24-20.
1
0

FLEXCAN is transmitting a message

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCAN is receiving a message

If the LOM bit in the Control Register is asserted, after some delay that depends on the CAN bit timing the
FLT_CONF field will indicate "Error Passive". The very same delay affects the way how FLT_CONF
reflects an update to ECR register by the ARM. It may be necessary up to one CAN bit time to get them
coherent again.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Since the Control Register is not affected by soft reset, the FLT_CONF field will not be affected by soft
reset if the LOM bit is asserted.
This 2-bit field indicates the Confinement State of the FLEXCAN module, as shown in below:
00
01
1x

3
RX

2
BOFF_INT

This bit indicates if FlexCAN is receiving a message. Refer to Table 24-20.
1
0

FLEXCAN module entered 'Bus Off' state
No such occurrence

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit indicates that at least one of the Error Bits (bits 15-10) is set. If the corresponding mask bit in the
Control Register (ERR_MSK) is set, an interrupt is generated to the ARM. This bit is cleared by writing it to
'1'.Writing '0' has no effect.
1
0

0
WAK_INT

FLEXCAN is transmitting a message
FLEXCAN is receiving a message

This bit is set when FLEXCAN enters 'Bus Off' state. If the corresponding mask bit in the Control Register

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

(BOFF_MSK) is set, an interrupt is generated to the ARM. This bit is cleared by writing it to '1'. Writing '0'
has no effect.
1
0

1
ERR_INT

Error Active
Error Passive
Bus off

Indicates setting of any Error Bit in the Error and Status Register
No such occurrence

When FLEXCAN is Stop Mode and a recessive to dominant transition is detected on the CAN bus and if

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the WAK_MSK bit in the MCR Register is set, an interrupt is generated to the ARM. This bit is cleared by
writing it to '1'. When SLF_WAK is negated, this flag is masked. ARM must clear this flag before disabling
the bit. Otherwise it will be set when the SLF_WAK is set again. Writing '0' has no effect
1
0

Indicates a recessive to dominant transition received on the CAN bus when the FLEXCAN module is
in Stop Mode
No such occurrence

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1083

FLEXCAN Memory Map/Register Definition

24.8.9 Interrupt Masks 2 Register (FLEXCANx_IMASK2)
This register allows any number of a range of 32 Message Buffer Interrupts to be enabled
or disabled. It contains one interrupt mask bit per buffer, enabling the ARM to determine

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

which buffer generates an interrupt after a successful transmission or reception (i.e. when
the corresponding IFLAG2 bit is set).
Address: Base address + 24h offset
Bit
R
W

31

Reset

0

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

0

0

0

0

0

0

0

0

0

0

0

0

0

BUF63M_BUF32M
0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

FLEXCANx_IMASK2 field descriptions
Field

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Description

BUF63M_
BUF32M

Each bit enables or disables the respective FLEXCAN Message Buffer (MB32 to MB63) Interrupt.
Setting or clearing a bit in the IMASK2 Register can assert or negate an interrupt request, if the
corresponding IFLAG2 bit is set.
1
0

The corresponding buffer Interrupt is enabled
The corresponding buffer Interrupt is disabled

24.8.10 Interrupt Masks 1 Register (FLEXCANx_IMASK1)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This register allows to enable or disable any number of a range of 32 Message Buffer
Interrupts. It contains one interrupt mask bit per buffer, enabling the ARM to determine
which buffer generates an interrupt after a successful transmission or reception (i.e.,
when the corresponding IFLAG1 bit is set).
Address: Base address + 28h offset
Bit
R
W

31

Reset

0

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

8

7

6

5

4

3

2

1

0

0

0

0

0

0

0

0

0

0

0

0

0

0

BUF31M_BUF0M
0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

FLEXCANx_IMASK1 field descriptions
Field

Description

BUF31M_BUF0M Each bit enables or disables the respective FLEXCAN Message Buffer (MB0 to MB31) Interrupt.
Setting or clearing a bit in the IMASK1 Register can assert or negate an interrupt request, if the
corresponding IFLAG1 bit is set

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1084

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

FLEXCANx_IMASK1 field descriptions (continued)
Field

Description
1
0

The corresponding buffer Interrupt is enabled
The corresponding buffer Interrupt is disabled

24.8.11 Interrupt Flags 2 Register (FLEXCANx_IFLAG2)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This register defines the flags for 32 Message Buffer interrupts. It contains one interrupt
flag bit per buffer. Each successful transmission or reception sets the corresponding
IFLAG2 bit. If the corresponding IMASK2 bit is set, an interrupt will be generated. The
interrupt flag must be cleared by writing it to '1'. Writing '0' has no effect.Before updating
MCR[MAXMB] field, ARM must treat the IFLAG2 bits which MB value is greater than

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the MCR[MAXMB] to be updated, otherwise they will keep set and be inconsistent with
the amount of MBs available.
Address: Base address + 2Ch offset
Bit
R
W

31

Reset

0

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

BUF63I_BUF32I
0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

FLEXCANx_IFLAG2 field descriptions
Field

Description

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

BUF63I_BUF32I Each bit flags the respective FLEXCAN Message Buffer (MB32 to MB63) interrupt.
1
0

The corresponding buffer has successfully completed transmission or reception
No such occurrence

24.8.12 Interrupt Flags 1 Register (FLEXCANx_IFLAG1)
This register defines the flags for 32 Message Buffer interrupts and FIFO interrupts. It
contains one interrupt flag bit per buffer. Each successful transmission or reception sets

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the corresponding IFLAG1 bit. If the corresponding IMASK1 bit is set, an interrupt will
be generated. The Interrupt flag must be cleared by writing it to '1'. Writing '0' has no
effect.
When the RFEN bit in the MCR is set (Rx FIFO enabled), the function of the 8 least
significant interrupt flags (BUF7I - BUF0I) is changed to support the FIFO operation.
BUF7I, BUF6I and BUF5I indicate operating conditions of the FIFO, while BUF4I to

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

BUF0I are not used. Before enabling the RFEN, ARM must service the IFLAGS asserted
i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1085

FLEXCAN Memory Map/Register Definition

in the Rx FIFO region (see Rx FIFO). Otherwise, these IFLAGS will mistakenly show
the related MBs now belonging to FIFO as having contents to be serviced. When the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

RFEN is negated, the FIFO flags must be cleared. The same care must be taken when a
RFFN value is selected extending Rx FIFO filters beyond MB7 (see Control 2 Register
(FLEXCAN_CTRL2)). For example, when RFFN is 0x8, the MB0-23 range is occupied
by Rx FIFO filters and related IFLAGS must be cleared.
Before updating MCR[MAXMB] field, ARM must service the IFLAG1 which MB value

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

is greater than the MCR[MAXMB] to be updated, otherwise they will keep set and be
inconsistent with the amount of MBs available.
Address: Base address + 30h offset
Bit

31

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

R

BUF31I_BUF8I

Reset

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

Bit

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

BUF7I

BUF6I

BUF5I

W

0

0

0

R

BUF31I_BUF8I
W

Reset

0

0

0

0

0

0

0

0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

BUF4I_BUF0I

0

0

0

0

0

FLEXCANx_IFLAG1 field descriptions
Field
31–8
BUF31I_BUF8I

7
BUF7I

Description
Each bit flags the respective FLEXCAN Message Buffer (MB8 to MB31) interrupt.
1
0

The corresponding MB has successfully completed transmission or reception
No such occurrence

If the Rx FIFO is not enabled, this bit flags the interrupt for MB7.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

If the MCR[RFEN] bit is asserted, this flag indicates that a message was lost because Rx FIFO is full. Note
that the flag will not be asserted when the Rx FIFO is full and the message was captured by a Mailbox.
This flag is cleared by the FlexCAN whenever the bit MCR[RFEN] is changed by ARM writes.
1
0

6
BUF6I

MB7 completed transmission/reception or FIFO overflow
No such occurrence

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

If the Rx FIFO is not enabled, this bit flags the interrupt for MB6.
If the MCR[RFEN] bit is asserted, this flag indicates when the number of unread messages within the Rx
FIFO is increased to 5 from 4 due to the reception of a new one, meaning that the Rx FIFO is almost full.
Note that if the flag is cleared while the number of unread messages is greater than 4 it will not assert

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

again until the number of unread messages within the Rx FIFO is decreased to equal or less than 4.
This flag is cleared by the FlexCAN whenever the bit MCR[RFEN] is changed by ARM writes.
Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1086

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

FLEXCANx_IFLAG1 field descriptions (continued)
Field

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Description
1
0

5
BUF5I

MB6 completed transmission/reception or FIFO almost full
No such occurrence

If the Rx FIFO is not enabled, this bit flags the interrupt for MB5. If the Rx FIFO is enabled, this flag
indicates that at least one frame is available to be read from the Rx FIFO.
This flag is cleared by the FlexCAN whenever the bit MCR[RFEN] is changed by ARM writes.
1
0

BUF4I_BUF0I

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

MB5 completed transmission/reception or frames available in the FIFO
No such occurrence

If the Rx FIFO is not enabled, these bits flag the interrupts for MB0 to MB4. If the Rx FIFO is enabled,
these flags are not used and must be considered as reserved locations.
These flags are cleared by the FlexCAN whenever the bit MCR[RFEN] is changed by ARM writes.
1
0

Corresponding MB completed transmission/reception
No such occurrence

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

24.8.13 Control 2 Register (FLEXCANx_CTRL2)
This register contains control bits for CAN errors, FIFO features and mode selection.
Table 24-21. Rx FIFO Filters
RFFN[3:0] Number of Rx FIFO
filters

Message Buffers
occupied by Rx
FIFO and ID Filter
Table

Remaining
Available
Mailboxes1

Rx FIFO ID Filter
Table Elements
Affected by Rx
Individual Masks2

Rx FIFO ID Filter
Table Elements
Affected by Rx
FIFO Global Mask2

0x0

8

MB 0-7

MB 8-63

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Elements 0-7

none

0x1

16

MB 0-9

MB 10-63

Elements 0-9

Elements 10-15

0x2

24

MB 0-11

MB 12-63

Elements 0-11

Elements 12-23

0x3

32

MB 0-13

MB 14-63

Elements 0-13

Elements 14-31

0x4

40

MB 0-15

MB 16-63

Elements 0-15

Elements 16-39

0x5

48

MB 0-17

MB 18-63

Elements 0-17

Elements 18-47

0x6

56

MB 0-19

MB 20-63

Elements 0-19

Elements 20-55

0x7

64

MB 0-21

MB 22-63

Elements 0-21

Elements 22-63

0x8

72

MB 0-23

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

MB 24-63

Elements 0-23

Elements 24-71

0x9

80

MB 0-25

MB 26-63

Elements 0-25

Elements 26-79

0xA

88

MB 0-27

MB 28-63

Elements 0-27

Elements 28-87

0xB

96

MB 0-29

MB 30-63

Elements 0-29

Elements 30-95

0xC

104

MB 0-31

MB 32-63

Elements 0-31

Elements 32-103

0xD

112

MB 0-33

MB 34-63

Elements 0-31

Elements 32-111

0xE

120

MB 0-35

MB 36-63

Elements 0-31

Elements 32-119

0xF

128

MB 0-37

MB 38-63

Elements 0-31

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Elements 32-127

1. The number of the last remaining available mailboxes is defined by the MCR[MAXMB] field.
2. If Rx Individual Mask Registers are not enabled then all Rx FIFO filters are affected by the Rx FIFO Global Mask.

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1087

FLEXCAN Memory Map/Register Definition

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Each group of eight filters occupies a memory space equivalent to two Message Buffers
which means that the more filters are implemented the less Mailboxes will be available.
Considering that the Rx FIFO occupies the memory space originally reserved for MB0-5,
RFFN should be programmed with a value corresponding to a number of filters not
greater than the number of available memory words which can be calculated as follows:

(SETUP_MB - 6) x 4

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

where SETUP_MB is MAXMB.
The number of remaining Mailboxes available will be:

SETUP_MB - 8 - (RFFN x 2)
If the Number of Rx FIFO Filters programmed through RFFN exceeds the SETUP_MB
value, the exceeding ones will not be functional.Unshaded regions in Table 24-22
indicate the valid combinations of MAXMB, RFEN and RFFN, shaded regions are not
functional.
Table 24-22. Valid Combinations of MAXMB, RFEN and RFFN
RFF
N

0

0

1

2

3

4

5

6

7

8

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

9

10

11

12

13

14

15

RFE
N

0

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

MAX
MB
0-6
7-8
9 - 10
11 12
13
-14
15 16
17
-18
19 20
21 22
Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1088

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

RFF
N

0

0

1

2

3

4

5

6

7

8

9

10

11

12

13

14

15

RFE
N

0

1

1

1

1

1

1

1

1

1

1

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

1

1

1

1

1

1

18

17

16

MRP

RRS

EACEN

Table 24-22. Valid Combinations of MAXMB, RFEN and RFFN (continued)

MAX
MB
23 24
25 26
27 28
29
-30
31 32
33 34
35 36
37 63

Bit

31

29

28

Reserved

WRMFRZ

Address: Base address + 34h offset
30

R

27

26

25

24

23

22

RFFN

21

20

19

TASD

W

0

Reset

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

Bit

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

0

0

0

0

0

0

0

R

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Reserved
W

Reset

0

0

0

0

0

0

0

0

0

FLEXCANx_CTRL2 field descriptions
Field

Description

31
-

must be written as 0

30–29
-

This field is reserved.
Reserved
Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1089

FLEXCAN Memory Map/Register Definition

FLEXCANx_CTRL2 field descriptions (continued)
Field
28
WRMFRZ

Description

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Enable unrestricted write access to FlexCAN memory in Freeze mode. This bit can only be written in
Freeze mode and has no effect out of Freeze mode.
1
0

Enable unrestricted write access to FlexCAN memory
Keep the write access restricted in some regions of FlexCAN memory

27–24
RFFN

This 4-bit field defines the number of Rx FIFO filters according to Table 24-21. The maximum selectable

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

number of filters is determined by the ARM. This field can only be written in Freeze mode as it is blocked
by hardware in other modes. RFFN defines a number of Message Buffers occupied by Rx FIFO and ID
Filter (see Table 24-21) that may not exceed the number of available Mailboxes present in module,
defined by MCR[MAXMB].Default RFFN value is 0x0, which leads to a total of 8 Rx FIFO filters, occupies

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the first 8 Message Buffers (MB 0-7) and makes available the next Message Buffers (MB 8-63) for
Mailboxes. As a second example, when RFFN is set to 0xD, there will be 112 Rx FIFO filters, located in
MB 0-33, and MB 34-63 are available for Mailboxes. Notice that, in this case, individual masks (RXIMR)
will just cover Rx FIFO filters in 0-31 range, and filters 32-111 will use RXFGMASK. In case of reducing

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

the number of last Message Buffers, MCR[MAXMB] (see Module Configuration Register
(FLEXCAN_MCR)) can be adjusted by the application to minimum of 33, in order to give room to the Rx
FIFO and its ID Filter Table defined by RFFN. On the contrary, if the application sets MCR[MAXMB] to 16,
for instance, the maximum RFFN is limited to 0x4. RFFN also impacts the definition of the minimum

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

number of peripheral clocks per CAN bit as described in Table 24-18 (see Arbitration and Matching
Timing).

23–19
TASD

This 5-bit field indicates how many CAN bits the Tx arbitration process start point can be delayed from the
first bit of CRC field on CAN bus. This field can only be written in Freeze mode as it is blocked by
hardware in other modes.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This field is useful to optimize the transmit performance based on factors such as: peripheral/serial clock
ratio, CAN bit timing and number of MBs. The duration of an arbitration process, in terms of CAN bits, is
directly proportional to the number of available MBs and CAN baud rate and inversely proportional to the
peripheral clock frequency.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The optimal arbitration timing is that in which the last MB is scanned right before the first bit of the
Intermission field of a CAN frame. Therefore, if there are few MBs and the system/serial clock ratio is high
and the CAN baud rate is low then the arbitration can be delayed and vice-versa.
If TASD is 0 then the arbitration start is not delayed, thus ARM has less time to configure a Tx MB for the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

next arbitration, but more time is reserved for arbitration. In the other hand, if TASD is 24 then ARM can
configure a Tx MB later and less time is reserved for arbitration.
If too little time is reserved for arbitration the FlexCAN may be not able to find winner MBs in time to
compete with other nodes for the CAN bus. If the arbitration ends too much time before the first bit of

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Intermission field then there is a chance that ARM reconfigure some Tx MBs and the winner MB is not the
best to be transmitted.
The reset value is different on various platforms, according to their peripheral clock frequency, number of
MBs and target CAN baud rate.
The optimal configuration for TASD can be calculated as:
Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1090

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

FLEXCANx_CTRL2 field descriptions (continued)
Field

Description

TASD = 25 -

fCANCLK x [MAXMB + 3 - (RFEN x 8) - (RFEN x RFFN x 2)] x 2

fsys x [1 + (PSEG1 + 1) + (PSEG2 + 1) + (PROPSEG + 1)] x (PRESDIV + 1)

where:
fCANCLK is the Protocol Engine (PE) Clock in Hz; PE clock is derrived from CAN_CLK_ROOT in CCM. See
Clock Root Generator

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

fSYS is the peripheral clock in Hz;
MAXMB is the value in CTRL1[MAXMB] field;
RFEN is the value in CTRL1[RFEN] bit;
RFFN is the value in CTRL2[RFFN] field;
PSEG1 is the value in CTRL1[PSEG1] field;
PSEG2 is the value in CTRL1[PSEG2] field;
PROPSEG is the value in CTRL1[PROPSEG] field;
PRESDIV is the value in CTRL1[PRESDIV] field.
Please refer to Arbitration process and Protocol Timing for more details.
18
MRP

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

If this bit is set the matching process starts from the Mailboxes and if no match occurs the matching
continues on the Rx FIFO. This bit can only be written in Freeze mode as it is blocked by hardware in
other modes.
1
0

17
RRS

Matching starts from Mailboxes and continues on Rx FIFO
Matching starts from Rx FIFO and continues on Mailboxes

If this bit is asserted Remote Request Frame is submitted to a matching process and stored in the

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

corresponding Message Buffer in the same fashion of a Data Frame. No automatic Remote Response
Frame will be generated.
If this bit is negated the Remote Request Frame is submitted to a matching process and an automatic
Remote Response Frame is generated if a Message Buffer with CODE=0b1010 is found with the same ID.
This bit can only be written in Freeze mode as it is blocked by hardware in other modes.
1
0

16
EACEN

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit controls the comparison of IDE and RTR bits within Rx Mailboxes filters with their corresponding
bits in the incoming frame by the matching process. This bit does not affect matching for Rx FIFO. This bit
can only be written in Freeze mode as it is blocked by hardware in other modes.
1
0

-

Remote Request Frame is stored
Remote Response Frame is generated

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Enables the comparison of both Rx Mailbox filter's IDE and RTR bit with their corresponding bits within
the incoming frame. Mask bits do apply.
Rx Mailbox filter's IDE bit is always compared and RTR is never compared despite mask bits.

This field is reserved.
Table continues on the next page...

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1091

FLEXCAN Memory Map/Register Definition

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCANx_CTRL2 field descriptions (continued)
Field

Description
Reserved

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1092

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

24.8.14 Error and Status 2 Register (FLEXCANx_ESR2)
This register reflects various interrupt flags and some general status.
Address: Base address + 38h offset
Bit

31

30

29

28

27

26

25

24

23

22

21

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

20

19

18

17

16

LPTM

R

Reserved

W

Reset

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

Bit

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

VPS

IMB

0

0

0

0

0

0

Reserved

R

Reserved

W

Reset

0

0

0

0

0

0

0

0

0

0

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1093

FLEXCAN Memory Map/Register Definition

FLEXCANx_ESR2 field descriptions
Field

Description

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

31–23
-

This field is reserved.
Reserved

22–16
LPTM

If ESR2[VPS] is asserted, his 7-bit field indicates the lowest number inactive Mailbox (refer to IMB bit
description). If there is no inactive Mailbox then the Mailbox indicated depends on CTRL1[LBUF] bit value.
If CTRL1[LBUF] bit is negated then the Mailbox indicated is the one which has the greatest arbitration

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

value (see Highest Mailbox priority first). If CTRL1[LBUF] bit is asserted then the Mailbox indicated is the
highest number active Tx Mailbox. If a Tx Mailbox is being transmitted it is not considered in LPTM
calculation. If ESR2[IMB] is not asserted and a frame is transmitted successfully, LPTM is updated with its
Mailbox number.

15
-

This field is reserved.
Reserved

14
VPS

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This bit indicates whether IMB and LPTM contents are currently valid or not. VPS is asserted upon every
complete Tx arbitration process unless the ARM writes to Control and Status word of a Mailbox that has
already been scanned (i.e. it is behind Tx Arbitration Pointer) during the Tx arbitration process. If there is
no inactive Mailbox and only one Tx Mailbox which is being transmitted then VPS is not asserted. VPS is

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

negated upon the start of every Tx arbitration process or upon a write to Control and Status word of any
Mailbox.ESR2[VPS] is not affected by any ARM write into Control Status (C/S) of a MB which is blocked
by abort mechanism. When MCR[AEN] is asserted, the abort code write in C/S of a MB that is been
transmitted (pending abort), or any write attempt into a Tx MB with IFLAG set is blocked.
1
0

13
IMB

Contents of IMB and LPTM are valid

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Contents of IMB and LPTM are invalid

If ESR2[VPS] is asserted, this bit indicates whether there is any inactive Mailbox (CODE field is either
0b1000 or 0b0000).
This bit is asserted in the following cases:
(1) During arbitration, if a LPTM is found and it is inactive.
(2) If IMB is not asserted and a frame is transmitted successfully.
(3) This bit is cleared in all start of arbitration (see Arbitration process).

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

LPTM mechanism have the following behavior: if a MB is successfully transmitted and ESR2[IMB]=0 (no
inactive Mailbox), then ESR2[VPS] and ESR2[IMB] are asserted and the index related to the MB just
transmitted is loaded into ESR2[LPTM].
1
0

-

If ESR2[VPS] is asserted, there is at least one inactive Mailbox. LPTM content is the number of the
first one.
If ESR2[VPS] is asserted, the ESR2[LPTM] is not an inactive Mailbox.

This field is reserved.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Reserved

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1094

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

24.8.15 CRC Register (FLEXCANx_CRCR)
This register provides information about the CRC of transmitted messages
Address: Base address + 44h offset
Bit

31

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

MBCRC

R

Reserved

W

Reset

0

0

0

0

0

0

0

0

0

0

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

0

0

0

0

0

0

Bit

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

0

0

0

0

0

0

0

TXCRC

Reserved

R

W

Reset

0

0

0

0

0

0

0

0

0

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1095

FLEXCAN Memory Map/Register Definition

FLEXCANx_CRCR field descriptions
Field

Description

31–23
-

This field is reserved.
Reserved

22–16
MBCRC

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This field indicates the number of the Mailbox corresponding to the value in TXCRC field.

15
-

This field is reserved.
Reserved

TXCRC

This field indicates the CRC value of the last message transmitted. This field is updated at the same time
the Tx Interrupt Flag is asserted.

24.8.16 Rx FIFO Global Mask Register (FLEXCANx_RXFGMASK)
If Rx FIFO is enabled RXFGMASK is used to mask the Rx FIFO ID Filter Table

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

elements that do not have a corresponding RXIMR according to CTRL2[RFFN] field
setting.
This register can only be written in Freeze Mode as it is blocked by hardware in other
modes.
Table 24-23. Rx FIFO Global Mask usage
Rx FIFO

Identifier Acceptance Filter fields
RTR

ID Filter Table

IDE

RXIDA

RXIDB

RXIDC

reserved

Elements Format
(MCR[IDAM])
A

FGM[31]

FGM[30]

FGM[29:1]

-

B

FGM[31]

FGM[30]

-

FGM[29:16]

FGM[15]

FGM[14]

-

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FGM[0]
-

FGM[13:0]
1

C

-

-

-

FGM[31:24]
FGM[23:16]
FGM[15:8]
FGM[7:0]
2

1. If MCR[IDAM] field is equivalent to the format B only the fourteen most significant bits of the Identifier of the incoming
frame are compared with the Rx FIFO filter.
2. If MCR[IDAM] field is equivalent to the format C only the eight most significant bits of the Identifier of the incoming frame
are compared with the Rx FIFO filter.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1096

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)
Address: Base address + 48h offset
Bit
R
W

31

Reset

1

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

1

1

1

1

1

1

1

1

1

1

1

1

1

1

FGM31_FGM0
1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

1

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

FLEXCANx_RXFGMASK field descriptions
Field

Description

FGM31_FGM0

These bits mask the ID Filter Table elements bits in a perfect alignment.Rx FIFO Global Mask Register
(FLEXCAN_RXFGMASK) shows in detail which FGM bits mask each IDAF field. Clear this register has
the effect of disabling the ID Filter.
1
0

The corresponding bit in the filter is checked
The corresponding bit in the filter is "don't care"

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

24.8.17 Rx FIFO Information Register (FLEXCANx_RXFIR)
RXFIR provides information on Rx FIFO.
This register is the port through which ARM accesses the output of the RXFIR FIFO
located in RAM. The RXFIR FIFO is written by the FlexCAN whenever a new message
is moved into the Rx FIFO as well as its output is updated whenever the output of the Rx
FIFO is updated with the next message. Refer to Rx FIFO to find instructions on reading
this register.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Address: Base address + 4Ch offset
Bit

31

30

29

28

27

26

25

24

23

22

R

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

0

0

0

0

0

0

0

0

0

0

0

0

0

4

3

2

1

0

0

0

0

0

IDHIT

Reserved

W
Reset

21

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

FLEXCANx_RXFIR field descriptions
Field

Description

31–9
-

This field is reserved.
Reserved

IDHIT

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

This 9-bit field indicates which Identifier Acceptance Filter (see Rx FIFO Structure) was hit by the received
message that is in the output of the Rx FIFO. (refer to Rx FIFO for details) If multiple filters match the
incoming message ID then the first matching IDAF found (lowest number) by the matching process is
indicated. This field is valid only while the IFLAG[BUF5I] is asserted.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1097

FLEXCAN Memory Map/Register Definition

24.8.18 Rx Individual Mask Registers
(FLEXCANx_RXIMR0_RXIMR63)
RXIMR are used as acceptance masks for ID filtering in Rx MBs and the Rx FIFO. If the
Rx FIFO is not enabled, one mask register is provided for each available Mailbox,
providing ID masking capability on a per Mailbox basis.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

When the Rx FIFO is enabled (MCR[RFEN] bit is asserted), up to 32 Rx Individual
Mask Registers can apply to the Rx FIFO ID Filter Table elements on a one-to-one
correspondence depending on CTRL2[RFFN] setting. Refer to Control 2 Register
(FLEXCAN_CTRL2) for details.
RXIMR can only be written by the ARM while the module is in Freeze Mode, otherwise
they are blocked by hardware.

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The Individual Rx Mask Registers are not affected by reset and must be explicitly
initialized prior to any reception.
Address: Base address + 880h offset
Bit
R
W

31

Reset

0

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

4

3

2

1

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

MI31_MI0
0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

0

FLEXCANx_RXIMR0_RXIMR63 field descriptions
Field

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Description

MI31_MI0

These bits mask both Mailbox filter and Rx FIFO ID Filter Table element in distinct ways.
For Mailbox filter refer to Rx Mailboxes Global Mask Register (FLEXCAN_RXMGMASK).
For Rx FIFO ID Filter Table element refer to Rx FIFO Global Mask Register (FLEXCAN_RXFGMASK).
1
0

The corresponding bit in the filter is checked
the corresponding bit in the filter is "don't care"

24.8.19 Glitch Filter Width Registers (FLEXCANx_GFWR)

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

The Glitch Filter just takes effects when FLEXCAN enters the STOP mode.
Address: Base address + 9E0h offset
Bit

31

30

29

28

27

26

25

24

23

22

21

20

19

18

17

16

15

14

13

12

11

10

9

8

7

6

5

0

R

0

0

0

0

0

0

0

0

0

0

0

0

3

2

1

0

1

1

1

GFWR

W
Reset

4

0

0

0

0

0

0

0

0

0

0

0

0

0

1

1

1

1

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1098

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

Freescale Semiconductor, Inc.

Chapter 24 Flexible Controller Area Network (FLEXCAN)

FLEXCANx_GFWR field descriptions
Field

Description

31–8
Reserved

This read-only field is reserved and always has the value 0.

GFWR

It determines the Glitch Filter Width. The width will be divided from Oscillator clock by GFWR values. By
default, it is 5.33 μs when the oscillator is 24 MHz.
Filter Pulse Width = [(GFWR FIELD + 1) x (1 / Osc. Frequency)]

【翻译请求失败 HTTP 429，请稍后重试。原文片段如下】

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
Freescale Semiconductor, Inc.

1099

FLEXCAN Memory Map/Register Definition

i.MX 6UltraLite Applications Processor Reference Manual, Rev. 1, 04/2016
1100

Freescale Semiconductor, Inc.

