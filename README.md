# 控制爪子 2.2

STM32F103C8T6 + 两个 UMIP42 一体式步进驱动器（旋转轴、滑轨）+ 一块 PCA9685 舵机驱动板 + 三个舵机（两个剪叉升降、一个夹爪）。工程使用 StdPeriph V3.5.0，可用 Keil MDK 打开 [GripperControl2.uvprojx](GripperControl2.uvprojx) 编译。

完整接线和外加驱动电路见 [WIRING.md](WIRING.md)。**STM32 的 3.3 V GPIO 不能直接接 UMIP42 的 5–24 V 控制输入。**

## 当前执行流程

上电后自动运行，主循环 `while (1)` 用状态机重复下面的流程。每个等待和电机行程都由 1 ms 系统节拍推进，不再用 `Delay_ms` 卡住整个循环：

1. 两个剪叉舵机到 90°、夹爪到 40°，等待 100 ms。
2. 旋转轴先正向走 200°，到位后滑轨正向走 200°，停留 100 ms。
3. 两个剪叉舵机下降到 50°，等待 100 ms。
4. 夹爪到 100°闭合，等待 100 ms；再回到 40°张开，等待 100 ms。
5. 两个剪叉舵机抬回 90°，等待 100 ms。
6. 滑轨先反向走 200°，到位后旋转轴反向走 200°，等待 100 ms，再开始下一轮。

两个电机的角度到脉冲数换算相同：`脉冲数 = (|角度| × pulsesPerTurn + 180) / 360`，结果四舍五入。默认 `pulsesPerTurn = 3200`，所以 200° 对应约 1778 个脉冲；正数正转，负数反转。当前滑轨也按角度设置，不是毫米标定。电机启动后每 1 ms 翻转一次 STEP，一个脉冲共 2 ms，所以脉冲频率约 500 Hz。

## 舵机驱动板怎么用

1. STM32 的 `PB10` 接 PCA9685 的 `SCL`，`PB11` 接 `SDA`。板上电后程序会自动初始化 I2C2 和 PCA9685，无需另写初始化调用。
2. 驱动板逻辑电源 `VCC` 接 STM32 的 3.3 V；舵机功率电源 `V+` 接独立稳压的 5–6 V（按舵机额定电压）电源正极。**VCC 和 V+ 不是一回事**；若板上有把两者连在一起的跳线，按接线文档处理。
3. STM32、PCA9685 和舵机电源共地；`OE` 接 GND 使能输出；舵机信号线分别接 `CH0`、`CH1`、`CH2`。
4. 三个舵机在 [User/main.c](User/main.c) 中的配置是 `channel = 0、1、2`。改接线后只需改这里的 `.channel`；角度直接改 `scissorUpAngle`、`scissorDownAngle`、`gripperOpenAngle`、`gripperCloseAngle`。

PCA9685 由 25 MHz 内部振荡器产生 16 路共用 PWM。初始化先进入睡眠，把预分频值设为 `floor(25 MHz / (4096 × 50 Hz)) − 1 = 121`，形成 50 Hz、20 ms 周期；每路 12 位计数的分辨率约为 4.88 µs。舵机角度 0–180° 线性映射为 OFF 计数 102–512，即约 500–2500 µs。PCA9685 的 7 位地址默认是 0x40，STM32 标准库函数要传左移后的 8 位地址 0x80。

## 代码结构

- [Hardware/Pin.h](Hardware/Pin.h)：集中写全部引脚。PB10、PB11 是 PCA9685 的 I2C2 SCL、SDA，PB12、PB13 是旋转轴 STEP、DIR，PB14、PB15 是滑轨 STEP、DIR。
- [Hardware/Motor.h](Hardware/Motor.h) / [Hardware/Motor.c](Hardware/Motor.c)：`MotorConfig` 把端口、时钟、STEP/DIR 引脚、每圈脉冲数、半周期和方向取反放在一起，并保存剩余脉冲、进度和忙标志。`Motor_Init` 初始化一路电机，`Motor_Start` 设置方向和目标脉冲数后立即返回，`Motor_Update` 在主循环中翻转 STEP，`Motor_IsBusy` 查询是否到位。
- [Hardware/Servo.h](Hardware/Servo.h) / [Hardware/Servo.c](Hardware/Servo.c)：`ServoConfig` 把 PCA9685 通道和方向取反放在一起，`Servo_Init` 初始化驱动板，`Servo_SetAngle` 按配置设置角度。
- [System/PCA9685.h](System/PCA9685.h) / [System/PCA9685.c](System/PCA9685.c) / [System/PCA9685_Reg.h](System/PCA9685_Reg.h)：新增的 PCA9685 裸机 I2C 驱动、公开接口和寄存器/公式常量。三份文件逐行中文注释。`System/PCA9685.c` 负责 I2C2 收发、有限超时、失败重试和软件总线恢复；`Servo.c` 只做通道检查、角度限幅和方向翻转。
- [User/main.c](User/main.c)：定义两路 `MotorConfig`、三个 `ServoConfig` 和六个角度变量，用状态机按流程调用。
- [User/stm32f10x_it.c](User/stm32f10x_it.c)：SysTick 每 1 ms 中断一次，把 [User/main.c](User/main.c) 中的 `g_SystemTick` 加 1。主循环只比较经过的节拍数，不用自己写延时函数，也不用 TIM3 延时。

舵机调用链：`Servo_Init()` → `PCA9685_Init()` → 初始化 I2C2、写 MODE1/MODE2/PRE_SCALE；`Servo_SetAngle()` → `PCA9685_SetServoAngle()` → `PCA9685_SetPWM()` → 连续写通道的 ON_L/ON_H/OFF_L/OFF_H 四个寄存器。I2C 读写使用标准库 `I2C_Init`、`I2C_CheckEvent`、`I2C_SendData` 等函数。参考代码里的 FreeRTOS 互斥锁和任务延时没有带到本工程（本工程是裸机），改成了有限轮询超时；发送失败最多重试 3 次，并软件复位 I2C2、补 9 个 SCL 时钟后发 STOP。`PCA9685_SetServoUs()` 可以直接按 500–2500 µs 脉宽控制，`PCA9685_ReadReg()`、`PCA9685_WriteReg()` 可用于调试。

添加或调整电机时先看 [Hardware/Pin.h](Hardware/Pin.h)，再在 [User/main.c](User/main.c) 的 `MotorConfig` 里设置参数。主要字段如下：

| 字段 | 含义 |
|---|---|
| `port`、`clock` | 引脚所在端口和对应时钟，当前是 GPIOB、`RCC_APB2Periph_GPIOB` |
| `stepPin`、`dirPin` | STEP、DIR 引脚，分别从 `Pin.h` 取 |
| `pulsesPerTurn` | 电机转一圈需要的脉冲数；当前两个电机都是 3200 |
| `stepHalfPeriodMs` | STEP 高、低电平各持续的毫秒数；当前 1，即 500 Hz |
| `reversed` | 实际转向相反时改为 1 |

舵机的 `channel` 是 PCA9685 的通道号 0–15：当前剪叉舵机 1 用 CH0，剪叉舵机 2 用 CH1，夹爪用 CH2。`reversed` 为 1 时角度反向。若改用其他通道，只改 `.channel`，不要忘记把实物信号线也换到对应 `CHx`。

## 编译状态

2026-12-30 使用 Keil MDK ARMCC V5.06 update 5（build 528）在本机命令行完整重建：

```text
Program Size: Code=3516 RO-data=268 RW-data=132 ZI-data=1636
".\Objects\GripperControl2.axf" - 0 Error(s), 0 Warning(s).
```

## 注意

- 当前是开环示例：没有回零、限位、编码器、夹爪到位检测、急停和加减速；断电或复位后不保留位置。
- 主流程没有 `Delay_ms` 阻塞；PCA9685 的 I2C 初始化仍在主循环开始前执行，通信失败时可能短暂阻塞。运行期间的 100 ms 停留和电机行程等待都靠 SysTick 节拍。
- 角度、速度和脉冲数只是可编译的初值，未按实机行程标定。首次测试先卸下负载、降低速度，并确认方向正确。
- UMIP42 的 `EN+`、`EN−` 保持悬空；PB12–PB15 要经过 NPN 电平转换，不能直接连接驱动器。
- 夹爪当前代码是闭合后立即重新张开，没有“夹住并保持”的步骤；若要真正搬运，需要按机构动作修改流程或增加保持步骤。
- 舵机驱动板只提供了 PCA9685 的三个参考代码文件，没有板卡原理图或丝印图；接线时以实际驱动板丝印为准。Keil 编译通过不等于实际舵机已经被实物测试。
