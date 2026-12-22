# 基于 STM32F103C8 的超声波倒车雷达与 MPU6050 姿态显示

## 1. 项目简介

本项目基于 **STM32F103C8T6** 和 STM32F10x 标准外设库，完成了一个集超声波测距、MPU6050 姿态解算、OLED 显示、按键阈值调节、LED 分区报警和串口数据输出于一体的小型嵌入式系统。

主要功能如下：

- 使用 HC-SR04 超声波模块测量前方距离；
- 使用 MPU6050 的 DMP 输出 Pitch、Roll、Yaw 三轴姿态角，同时读取三轴加速度和角速度；
- 使用 0.96 寸 OLED 实时显示距离、阈值和姿态数据；
- 通过 PB0、PB1 两个按键调节报警阈值；
- 根据距离与阈值的关系，控制 LED 执行快闪、慢闪和熄灭三种状态；
- 通过 USART1 输出角度 CSV 数据和调试信息，可配合 VOFA+ 等上位机查看。

## 2. 硬件平台与接线

### 2.1 主控与供电

| 项目 | 参数 |
| --- | --- |
| 主控芯片 | STM32F103C8T6 |
| 系统主频 | 72 MHz |
| Flash / RAM | 64 KB / 20 KB |
| 下载调试 | ST-Link，SWD 接口（PA13/SWDIO、PA14/SWCLK） |
| 供电 | 3.3 V / 5 V，所有模块共地 |

### 2.2 引脚分配

| 模块 | 模块引脚 | STM32 引脚 | 说明 |
| --- | --- | --- | --- |
| OLED | SCL | PB8 | 软件 I2C |
| OLED | SDA | PB9 | 软件 I2C |
| MPU6050 | SCL | PB10 | 软件 I2C |
| MPU6050 | SDA | PB11 | 软件 I2C |
| HC-SR04 | TRIG | PB12 | 触发输出 |
| HC-SR04 | ECHO | PB13 | 回响输入 |
| 按键 1 | 信号端 | PB1 | 阈值增加，低电平有效 |
| 按键 2 | 信号端 | PB0 | 阈值减小，低电平有效 |
| LED1 | 正极经限流电阻 | PA1 | 低电平点亮 |
| LED2 | 正极经限流电阻 | PA2 | 预留，当前程序未使用 |
| USART1 | TXD | PA9 | 115200，8 位数据，1 位停止位，无校验 |
| USART1 | RXD | PA10 | 当前只发送，未使用接收 |

> 注意：HC-SR04 建议使用 5 V 供电，ECHO 输出为 5 V 电平；如果长期使用，建议在 ECHO 与 PB13 之间加电平转换或分压，避免直接灌入 3.3 V 引脚。MPU6050 和 OLED 使用 3.3 V 供电。

## 3. 功能说明

### 3.1 OLED 显示

OLED 使用软件 I2C 驱动，显示内容按行排列：

- 第 1 行：显示当前距离（第 4 列开始）和报警阈值（第 12 列开始）；超声波超时显示 `---`；
- 第 2 行：Pitch 俯仰角（第 1 列开始）和 gx 角速度（第 8 列开始）；
- 第 3 行：Roll 横滚角和 gy 角速度；
- 第 4 行：Yaw 偏航角和 gz 角速度。

角度单位为度，角速度单位为 MPU6050 原始值。DMP 输出的 Yaw 存在缓慢漂移属于正常现象。

### 3.2 超声波测距

- HC-SR04 的 TRIG 由 PB12 输出触发脉冲，ECHO 由 PB13 读取；
- TIM4 配置为 1 μs 自由运行计数器（PSC = 71，ARR = 65535），用于测量回响高电平时间；
- 程序会等待回响上升沿和下降沿，超时后返回无效值 `SR04_DISTANCE_INVALID`（65535）；
- 主循环每次测距后延时 100 ms，避免多次回响互相干扰。

### 3.3 MPU6050 姿态解算

- 使用 InvenSense 提供的 MPU6050 驱动程序（`inv_mpu.c`、`inv_mpu_dmp_motion_driver.c` 等）；
- 上电后调用 `MPU6050_Init()` 和 `MPU6050_DMP_Init()`，完成器件初始化、DMP 固件加载和 DMP 使能；
- 主循环调用 `MPU6050_DMP_Get_Data(&Pitch, &Roll, &Yaw)`，返回 0 表示读取成功；
- 同时通过 `MPU_Get_Gyroscope()` 和 `MPU_Get_Accelerometer()` 读取原始三轴角速度和加速度，用于 OLED 显示。

### 3.4 按键与阈值

- 报警阈值变量 `AlarmThreshold` 初始值为 100 cm；
- 每次按 PB1（按键 1），阈值增加 5 cm；每次按 PB0（按键 2），阈值减少 5 cm；
- 阈值限制在 20～200 cm 之间；
- 按键采用上拉输入，按下接地，`Key_GetNum()` 会等待按键松开后返回键值。

### 3.5 LED 报警逻辑

设当前距离为 D，阈值为 T：

| 条件 | LED1 状态 |
| --- | --- |
| D ≤ T / 2 | 快闪：每次主循环翻转一次（约 100 ms 翻转一次） |
| T / 2 < D ≤ T | 慢闪：每 5 次主循环翻转一次（约 500 ms 翻转一次） |
| D > T | 熄灭 |

超声波测距超时时，LED1 也会熄灭，避免误报。

### 3.6 串口输出

USART1 通过 PA9 输出，波特率 115200，8N1。程序输出以下内容：

- DMP 读取成功时：`Roll,Pitch,Yaw` 格式的 CSV 数据行；
- 每次测距：`Distance: <数值> cm` 或 `Distance: timeout`；
- 每次循环：`Threshold: <阈值> cm`。

如果使用 VOFA+ 的 FireWater 引擎观察三轴姿态，角度数据行为 `Roll,Pitch,Yaw`，通道顺序为 Roll、Pitch、Yaw。`Distance` 和 `Threshold` 是调试信息；如上位机只识别纯 CSV 数据，可在 `User/main.c` 中注释掉这两类 `Serial_Printf` 调用，只保留角度数据行。

## 4. 软件结构与文件说明

```
10-1 软件I2C读写MPU6050/
├─ Start/                 启动文件、内核文件和系统文件
│  ├─ startup_stm32f10x_md.s
│  ├─ core_cm3.c/.h
│  ├─ stm32f10x.h
│  ├─ system_stm32f10x.c/.h
├─ Library/               STM32F10x 标准外设库
├─ Hardware/              外设驱动
│  ├─ OLED.c/.h           0.96 寸 OLED 驱动（PB8/PB9 软件 I2C）
│  ├─ MyI2C.c/.h          软件 I2C 通用函数
│  ├─ Key.c/.h            按键驱动（PB0/PB1）
│  ├─ LED.c/.h            LED 驱动（PA1/PA2）
│  ├─ Serial.c/.h         USART1 驱动和 Serial_Printf
│  ├─ Timer.c/.h          TIM4 1 μs 时基
│  ├─ sr04.c/.h           HC-SR04 超声波驱动
│  └─ Mpu6050/            MPU6050 驱动与 DMP 官方库
│     ├─ MPU6050_I2C.c/.h
│     ├─ mpu6050.c/.h
│     ├─ inv_mpu.c/.h
│     ├─ inv_mpu_dmp_motion_driver.c/.h
│     ├─ dmpKey.h
│     └─ dmpmap.h
├─ System/                Delay 延时函数和 sys 位操作宏
├─ User/                  main.c、stm32f10x_conf.h、stm32f10x_it.c/.h
├─ RTE/                   Keil RTE 配置
├─ DebugConfig/           Keil 调试配置
├─ Objects/               编译输出（目标文件、axf、map 等）
├─ Listings/              汇编列表和 map 文件
├─ Project.uvprojx        Keil 工程文件
└─ README.md              本说明文档
```

## 5. 编译与下载

### 5.1 编译环境

- Keil MDK-ARM 5.43a（其他支持 ARM Compiler 5 的 MDK 版本也可）；
- ARM Compiler 5（本工程使用 V5.06 update 5，build 528）；
- 器件包：`Keil.STM32F1xx_DFP 2.4.1`。

### 5.2 编译步骤

1. 用 Keil 打开 `Project.uvprojx`；
2. 在 `Options for Target → Target` 中选择 `Use default compiler version 5` 或 V5.06 编译器；
3. 确认 `Options for Target → Device` 中器件为 `STM32F103C8`，System Viewer File 指向 `STM32F103xx.svd`；
4. 按 F7 编译，Build Output 应显示 `0 Error(s)`；
5. 使用 ST-Link 连接 PA13/PA14，按 F8 下载程序。

### 5.3 调试与下载

- 调试器选择 ST-Link Debugger，接口为 SWD；
- 下载前确认 BOOT0 = 0，BOOT1 任意（通常接地）；
- 如果 Flash 下载报“Could not load file …Project.axf”，说明工程没有成功链接，请先查看 Build Output 中的 `L6218E` 等链接错误，不要直接下载旧文件。

## 6. 使用步骤

1. 按接线表连接 OLED、MPU6050、HC-SR04、按键和 LED；
2. 将 USB 转 TTL 模块的 RX 接 PA9，GND 与板子共地；
3. 上电后 OLED 初始化并显示数据，MPU6050 的 DMP 初始化；
4. 将手放在超声波模块前方移动，观察距离变化和 LED 报警；
5. 按 PB1 / PB0 调节阈值，观察屏幕右下阈值和 LED 触发区间变化；
6. 打开串口助手或 VOFA+，设置波特率 115200，即可查看角度和距离数据；
7. 需要观察姿态时，可在 VOFA+ 中使用 FireWater 引擎，角度通道为 Roll、Pitch、Yaw。

## 7. 常见问题与注意事项

1. **编译报 `Undefined symbol mpu_dmp_get_data`**：早期代码引用了一个不存在的函数名。本工程实际使用的是 `MPU6050_DMP_Get_Data()`（在 `Hardware/Mpu6050/inv_mpu.c` 中提供），请确认 `inv_mpu.c` 和 `inv_mpu_dmp_motion_driver.c` 已加入工程。
2. **角度不变化**：先确认 MPU6050 的 SCL/SDA 接在 PB10/PB11，供电为 3.3 V，I2C 地址为 0x68；再确认 `MPU6050_DMP_Init()` 已执行。DMP 初始化失败时程序不会主动报错，可以先用原始加速度数据确认 I2C 通信正常。
3. **DMP 数据更新慢**：DMP 的 FIFO 输出频率为 100 Hz，而主循环约 120 ms 读取一次；如果发现姿态更新不够及时，可提高读取频率或适当降低 `DEFAULT_MPU_HZ`（在 `inv_mpu.h` 中）。
4. **OLED 不显示**：检查 PB8/PB9 接线和 OLED 供电，确认 OLED 的 I2C 地址与驱动一致（0x3C/0x3D 视模块而定，当前驱动为常见 0x3C）。
5. **超声波一直显示 `---`**：检查 TRIG/ECHO 是否接反、模块是否 5 V 供电，以及 ECHO 回响是否被正确读取。
6. **串口没有数据**：检查 PA9 是否接到 USB-TTL 的 RX、是否共地、波特率是否为 115200；程序当前只使用 USART1 发送。
7. **LED 不亮**：LED 为低电平点亮，若模块为高电平点亮，需要修改 `LED.c` 中的电平逻辑。

## 8. 开发与提交记录

本项目使用 Git 进行版本管理，主要阶段如下：

1. **基础工程**：搭建 OLED、MPU6050 和超声波测距基础工程，完成串口调试输出；
2. **DMP 移植**：引入 InvenSense DMP 驱动，读取并显示 Pitch、Roll、Yaw；
3. **功能完成**：增加按键阈值调节、距离分区 LED 报警和超时处理；
4. **接口与输出修正**：修复 DMP 函数接口，改用 `Serial_Printf` 输出姿态角，保证串口打印稳定；
5. **文档完成**：补充 README，说明接线、功能、编译方法和注意事项。

## 9. 作者

钟启胜（网络工程 网络26-3，学号 26034460331）

---

如无特别说明，本工程中的 STM32F10x 标准外设库和 InvenSense MPU6050 DMP 驱动版权归各自原作者所有。
