# 控制爪子 2.0

STM32F103C8T6 + 两个 UMIP42 一体式步进驱动器（旋转轴、滑轨）+ 三个舵机（两个剪叉升降、一个夹爪）。工程使用 StdPeriph V3.5.0，可用 Keil MDK 打开 [GripperControl2.uvprojx](GripperControl2.uvprojx) 编译。

完整接线和外加驱动电路见 [WIRING.md](WIRING.md)。**STM32 的 3.3 V GPIO 不能直接接 UMIP42 的 5–24 V 控制输入。**

## 当前执行流程

上电后自动运行，主循环 `while (1)` 会重复下面的流程：

1. 两个剪叉舵机到 90°、夹爪到 40°，等待 100 ms。
2. 旋转轴和滑轨各正向走 200°，等待 100 ms。
3. 两个剪叉舵机下降到 50°，等待 100 ms。
4. 夹爪到 100°闭合，等待 100 ms；再回到 40°张开，等待 100 ms。
5. 两个剪叉舵机抬回 90°，等待 100 ms。
6. 滑轨和旋转轴各反向走 200°，等待 100 ms。

两个电机的角度到脉冲数换算相同：`脉冲数 = (|角度| × pulsesPerTurn + 180) / 360`，结果四舍五入。默认 `pulsesPerTurn = 3200`，所以 200° 对应约 1778 个脉冲；正数正转，负数反转。当前滑轨也按角度设置，不是毫米标定。

## 代码结构

- [Hardware/Pin.h](Hardware/Pin.h)：集中写全部引脚。PA0、PA1、PA2 是三个舵机 PWM，PB12、PB13 是旋转轴 STEP、DIR，PB14、PB15 是滑轨 STEP、DIR。
- [Hardware/Motor.h](Hardware/Motor.h) / [Hardware/Motor.c](Hardware/Motor.c)：`MotorConfig` 把端口、时钟、STEP/DIR 引脚、每圈脉冲数、半周期和方向取反放在一起。`Motor_Init` 初始化一路电机，`Motor_Move` 按角度控制任意一路电机。
- [Hardware/Servo.h](Hardware/Servo.h) / [Hardware/Servo.c](Hardware/Servo.c)：`ServoConfig` 把 PWM 通道和方向取反放在一起，`Servo_SetAngle` 按单个配置设置角度。
- [Hardware/PWM.c](Hardware/PWM.c) / [Hardware/PWM.h](Hardware/PWM.h)：TIM2_CH1、TIM2_CH2、TIM2_CH3 输出 50 Hz PWM。
- [System/Delay.c](System/Delay.c) / [System/Delay.h](System/Delay.h)：TIM3 的 1 MHz 轮询延时。
- [User/main.c](User/main.c)：定义两路 `MotorConfig`、三个 `ServoConfig` 和六个角度变量，在 `main` 中按流程调用。

添加或调整电机时先看 [Hardware/Pin.h](Hardware/Pin.h)，再在 [User/main.c](User/main.c) 的 `MotorConfig` 里设置参数。主要字段如下：

| 字段 | 含义 |
|---|---|
| `port`、`clock` | 引脚所在端口和对应时钟，当前是 GPIOB、`RCC_APB2Periph_GPIOB` |
| `stepPin`、`dirPin` | STEP、DIR 引脚，分别从 `Pin.h` 取 |
| `pulsesPerTurn` | 电机转一圈需要的脉冲数；当前两个电机都是 3200 |
| `stepHalfPeriodUs` | STEP 高、低电平各持续的微秒数；当前 1000，即 500 Hz |
| `reversed` | 实际转向相反时改为 1 |

舵机的 `channel` 是 TIM2 的通道 1、2、3：当前剪叉舵机 1 用 1，剪叉舵机 2 用 2，夹爪用 3；PA0、PA1、PA2 的对应关系在 `Pin.h`。`reversed` 为 1 时角度反向。

## 编译状态

2026-12-27 使用 Keil MDK ARMCC V5.06 update 5（build 528）在本机命令行完整重建：

```text
Program Size: Code=2888 RO-data=268 RW-data=84 ZI-data=1636
".\Objects\GripperControl2.axf" - 0 Error(s), 0 Warning(s).
```

## 注意

- 当前是开环示例：没有回零、限位、编码器、夹爪到位检测、急停和加减速；断电或复位后不保留位置。
- 角度、速度和脉冲数只是可编译的初值，未按实机行程标定。首次测试先卸下负载、降低速度，并确认方向正确。
- UMIP42 的 `EN+`、`EN−` 保持悬空；PB12–PB15 要经过 NPN 电平转换，不能直接连接驱动器。
- 夹爪当前代码是闭合后立即重新张开，没有“夹住并保持”的步骤；若要真正搬运，需要按机构动作修改流程或增加保持步骤。
