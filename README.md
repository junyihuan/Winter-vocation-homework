# 控制爪子 2.0

STM32F103C8T6 + 两个 UMIP42 一体式步进驱动器（旋转轴、滑轨轴）+ 三个舵机（两个剪叉升降、一个夹爪）。

本版是独立的新工程，不改桌面上的“寒假作业-控制爪子1.0”。用 Keil MDK 打开 [GripperControl2.uvprojx](GripperControl2.uvprojx) 即可构建。

**完整接线表和外加驱动电路见 [WIRING.md](WIRING.md)。不要直接按 1.0 的 EN 接线运行 2.0。**

## 已实现

上电或复位后自动执行一次，不需要按键：

1. 两个剪叉舵机到起始高度、夹爪张开，等待稳定。
2. 旋转轴正转 `MISSION_ROTATE_ANGLE_DEG`，停稳。
3. 滑轨轴正向走 `MISSION_SLIDE_STEPS` 个脉冲，停稳。
4. 两个剪叉舵机下降到取物角度，等待。
5. 夹爪舵机到闭合角度，等待夹紧。
6. **夹爪保持闭合**，两个剪叉舵机抬回起始高度，等待。
7. 滑轨反向走相同脉冲数，停稳；旋转轴反向走相同脉冲数。结束后不再松开夹爪。

只运行一次，不循环，不检测按键、限位或电机报警。复位或重新上电会从当前实际位置再次执行整套流程。

默认脉宽下旋转步数：

`N = round(90 × 3200 / 360) = 800` 个脉冲，返程使用同一个 `N`。

## 2.0 相对 1.0 的关键修改

- 按 UMIP42 手册，`EN+`、`EN-` 悬空时驱动器使能，不需要使能信号。本版删除了全部 EN 输出；**两个驱动器的 EN+、EN- 都保持悬空**，不再接 PB14、PB1 或任何电平。
- 滑轨轴改为 STEP=PB14、DIR=PB15；旋转轴仍为 STEP=PB12、DIR=PB13。四个 STM32 输出都经 NPN 三极管驱动驱动器输入，不能直接连。
- 按“名称已经清楚的库标识不另造别名、重复数值提取为有意义的宏”整理代码；删去逐行说明式注释，只保留时序、接线和标定相关注释。
- 舵机仍由 TIM2_CH1/2/3（PA0/PA1/PA2）输出 50 Hz、500–2500 µs PWM；步进由 TIM3 的 1 MHz 轮询延时产生 STEP/DIR，不启用中断。
- 默认步进半周期 1000 µs（500 Hz），DIR 建立 100 µs 后再发脉冲。低于 UMIP42 的 200 kHz 上限，并满足手册脉冲宽度和方向建立要求。速度、细分和方向都由宏配置。

## 需要改的参数

都在 [Hardware/MissionConfig.h](Hardware/MissionConfig.h)、[Hardware/Motor.c](Hardware/Motor.c) 和 [Hardware/Servo.h](Hardware/Servo.h)：

| 位置 | 宏 | 含义 |
|---|---|---|
| `MissionConfig.h` | `MISSION_*_START_ANGLE`、`MISSION_*_DOWN_ANGLE`、`MISSION_GRIPPER_*_ANGLE` | 三个舵机的起始、下降、夹紧角度 |
| `MissionConfig.h` | `MISSION_ROTATE_ANGLE_DEG` | 旋转轴目标角度 |
| `MissionConfig.h` | `MISSION_ROTATE_PULSES_PER_REV` | 输出轴转一圈的脉冲数 = 驱动器细分脉冲数 × 机械传动比 |
| `MissionConfig.h` | `MISSION_SLIDE_STEPS` | 滑轨单程脉冲数 = 每毫米脉冲数 × 行程（毫米） |
| `MissionConfig.h` | `MISSION_*_SETTLE_MS` | 各段等待时间，仅是保守初值 |
| `Motor.c` | `MOTOR_STEP_HALF_PERIOD_US` | 两轴共用的 STEP 半周期，改大降速；方向建立等待为固定 100 µs |
| `Motor.c` | `MOTOR_ROTATE_DIRECTION_REVERSED`、`MOTOR_SLIDE_DIRECTION_REVERSED` | 若对应轴实际转向与要求相反，把该宏从 `0` 改成 `1`，不要改接线 |
| `Servo.h` | `SERVO_SCISSOR_1_REVERSED`、`SERVO_SCISSOR_2_REVERSED`、`SERVO_GRIPPER_REVERSED` | 若某舵机角度方向相反，把对应宏从 `0` 改成 `1` |
| `Servo.h` | `SERVO_PULSE_MIN_US`、`SERVO_PULSE_MAX_US` | 所用舵机的脉宽范围，默认 500–2500 µs |

**这些数值都只是可编译的示例，不是实机标定结果。** 本版本没有限位、编码器、夹持检测、急停、加减速、失步检测；开环只保证发出设定脉冲数，不保证机构实际到达。首次测试请卸下夹持负载、确认四周安全，并先用更慢的半周期；任何异常直接断开电机电源。不要把本程序用于无人看管的设备。

## 编译和验证状态

截至 2026-12-22，在 Keil MDK ARMCC V5.06 update 5（build 528）下完整重建：

```text
".\Objects\GripperControl2.axf" - 0 Error(s), 0 Warning(s).
Program Size: Code=2878 RO-data=274 RW-data=20 ZI-data=1636
```

已生成 `Objects/GripperControl2.axf`、`Objects/GripperControl2.hex`。

工程也已复制到 `C:\Users\追悔犹及\Desktop\自学\STM32\寒假作业-控制爪子2.0`。本次改写后的 Motor 及相关调用已在工作区完整重建通过；同步时发现桌面副本的 Servo、Delay 等其他模块与工作区不同，当前整个桌面工程尚不能通过编译，未覆盖这些文件。桌面上的 1.0 目录没有改动。

- 已查证（高）：编译和链接结果；StdPeriph 接口、工程结构、无 HAL/LL、无按键/中断/调度。
- 已查证（高）：UMIP42 的端子定义、5–24 V 输入、7–16 mA 输入电流、上升沿计数、脉冲高/低各 ≥2.5 µs、方向提前 ≥50 µs、EN 悬空即使能、拨码表和供电范围来自你提供的 V1.0.1 手册。
- 已查证（高）：STM32F103C8T6 的 PA0/1/2 为 TIM2_CH1/2/3，PB12–PB15 可作普通 GPIO；PA13/14 的 SWD 没有被占用。
- 推断（中）：用 4 个 NPN 把 3.3 V GPIO 变成共阳灌电流输入，结构来自手册图 3.2，但选用具体三极管和电阻值是本方案的电路设计，不是手册指定的成品模块；上电前应以实际器件数据手册复核。
- 未知（未实测）：三只舵机的额定电压/信号高电平、两电机的额定电流、细分、机械角度、速度、行程和夹持力；未在实物上运行，也未用示波器或逻辑分析仪测量波形。

手册依据：你桌面上的 `UMIP42-一体式脉冲型开环步进驱动器用户手册V1.0.1.pdf`。手册印刷页 3–10、PDF 第 6–13 页。

说明：本机没有找到名为 `STM32PWM` 的文件；PWM 部分直接参考了桌面的 `4-4PWM驱动舵机/Hardware/PWM.c` 写法，再扩展到 TIM2 三个通道，未引入 HAL/LL 或第三方库。

## 文件

| 文件 | 作用 |
|---|---|
| `User/main.c` | 初始化、执行一次、保持 |
| `Hardware/Mission.c/.h` | 七步流程 |
| `Hardware/MissionConfig.h` | 角度、步数、等待时间的现场配置 |
| `Hardware/PWM.c/.h` | TIM2 CH1–3 硬件 PWM |
| `Hardware/Servo.c/.h` | 舵机编号到 PWM 通道、角度到脉宽 |
| `Hardware/Motor.c/.h` | STEP/DIR 脉冲、方向、速度 |
| `System/Delay.c/.h` | TIM3 阻塞延时，不使用时间戳或中断 |
| `Start/`、`Library/` | STM32F103 启动文件和标准外设库，未修改 |
| `WIRING.md` | 最终接线、NPN 接口、拨码和整体电源示意 |
