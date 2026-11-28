# 01 · LED 点灯

> STM32F103ZET6（正点原子 精英V2）上的第一个实验，GPIO 输出。
> 完成日期：2026-11-28

## 目标

**不照抄例程**，从零自己写 GPIO 初始化，实现：

- 红灯亮 200ms
- 绿灯亮 500ms
- 交替循环

例程原本是「两灯各 500ms 同步闪烁」，改需求是为了逼自己理解代码，而不是复制粘贴。

## 硬件连接

| 器件 | 引脚 | 有效电平 |
|---|---|---|
| LED0（红色 DS0） | **PB5** | **低电平点亮** |
| LED1（绿色 DS1） | **PE5** | **低电平点亮** |

- 主控：STM32F103ZET6，Cortex-M3，72MHz
- 下载方式：板载 CH340 串口 ISP（一键下载），COM5

## 实现思路

```
1. HAL_Init()                    HAL 库初始化
2. sys_stm32_clock_init()        HSI 8MHz → PLL ×9 → 72MHz
3. delay_init(72)                告诉延时函数当前主频
4. 使能 GPIOB / GPIOE 时钟        APB2 总线
5. 配置 PB5 / PE5 为推挽输出       GPIO_MODE_OUTPUT_PP
6. 先把两个灯关掉                 建立确定的初始状态
7. while(1) 里交替闪烁 + 延时
```

核心代码见 [`User/main.c`](User/main.c)。

## 关键知识点

### 1. 为什么是「低电平点亮」

LED 的接法是：

```
3.3V ──[限流电阻]──[LED]── GPIO引脚
```

- 引脚输出 **0V（低）** → 两端有压差 → 有电流 → **亮**
- 引脚输出 **3.3V（高）** → 两端等电位 → 无电流 → **灭**

所以代码里 `GPIO_PIN_RESET` 是开灯、`GPIO_PIN_SET` 是关灯。**参数含义和直觉相反**，是因为硬件接法决定的，不是程序写反了。

### 2. 时钟不使能，后面全白搭

STM32 为了省电，**每个外设的时钟默认是关闭的**。没调用 `__HAL_RCC_GPIOB_CLK_ENABLE()`，之后往 GPIOB 寄存器写任何东西都无效。

**而且它不会报错**——代码看起来完全正确，就是没反应。这是 STM32 入门第一大坑。

### 3. 为什么 HAL 用 BSRR 而不是 ODR

```c
GPIOx->BSRR = GPIO_Pin;                   // 置高
GPIOx->BSRR = (uint32_t)GPIO_Pin << 16u;  // 拉低
```

直接写 `ODR` 需要「读 → 改 → 写回」三步，中间若被中断打断会丢失修改（竞态）。
`BSRR` 写 0 不影响任何引脚，一次写入即可精确控制单个引脚，**是原子操作**。

### 4. 引脚号的来源

**引脚号由硬件决定，不是软件能选的。** 获取途径（可靠性排序）：

1. 原理图（SCH）—— 最权威
2. 驱动头文件里的 `#define XXX_GPIO_PIN`
3. 例程的 `readme.txt`
4. 实测反证（改成别的引脚看灯亮不亮）

## 踩坑记录

格式：现象 → 原因 → 解决

### 坑 1：把函数定义写进了 main() 里面

- **现象**：编译报错，红叉停在新函数的 `{` 上，提示 `function definition is not allowed here`
- **原因**：C 语言不允许嵌套定义函数，函数必须平级
- **解决**：删掉 `void led_init(void)` 和它的花括号，让代码直接成为 `main` 的一部分

### 坑 2：`led_init` 重复定义

- **现象**：编译能过，链接阶段报 `L6200E: Symbol led_init multiply defined`
- **原因**：`main.c` 里写了一个 `led_init`，`led.c` 里还有一个同名的全局函数
- **解决**：不要重新定义同名函数，把初始化代码直接平铺进 `main()`

### 坑 3：`LED0_PIN_5` 这个宏不存在

- **现象**：Keil 里该标识符下有红色波浪线，编译报 `undefined identifier`
- **原因**：自己臆造了宏名。`led.h` 里实际定义的是 `LED0_GPIO_PIN`
- **解决**：用 `Ctrl + 鼠标左键` 点标识符，能跳转说明有定义，跳不了就是不存在

### 坑 4：定义了初始化函数却忘了调用

- **现象**：编译 0 Error，烧录后灯完全不亮
- **原因**：写了 `led_init()` 但 `main()` 里没调用，GPIO 从来没被配置过
- **解决**：初始化代码必须实际执行到

### 坑 5：`GPIO_MODE_AF_PP` 误用

- **现象**：`Mode` 填成 `AF_PP` 后，`HAL_GPIO_WritePin` 完全不起作用
- **原因**：`AF` = Alternate Function 复用模式，引脚被片上外设接管，CPU 写它无效
- **解决**：普通输出用 `GPIO_MODE_OUTPUT_PP`（推挽）或 `GPIO_MODE_OUTPUT_OD`（开漏）

## 编译与烧录

**编译**：Keil MDK 5.36（ARMCC 5）+ STM32F1xx_DFP，按 `F7`

```
Program Size: Code=5262 RO-data=362 RW-data=28 ZI-data=1900
0 Error(s), 0 Warning(s)
```

**烧录**：ATK-XISP（串口 ISP，走板载 CH340）

| 参数 | 值 |
|---|---|
| 端口 | COM5 |
| 波特率 | 76800 |
| 文件 | `Output/atk_f103.hex` |

## 文件结构

```
01-blink/
├── Drivers/
│   ├── BSP/LED/           led.c / led.h（厂商驱动，本实验未使用）
│   ├── SYSTEM/            delay、sys、usart（时钟与延时）
│   ├── CMSIS/             芯片头文件、启动文件
│   └── STM32F1xx_HAL_Driver/   ST 官方 HAL 库
├── Projects/MDK-ARM/
│   └── atk_f103.uvprojx   Keil 工程文件
├── User/main.c            ★ 自己写的代码
└── readme.txt             厂商原始说明（实验引脚分配）
```

## 下一课

`02 · 按键输入` —— GPIO 输入模式、上拉/下拉、按键消抖、轮询 vs 中断。
