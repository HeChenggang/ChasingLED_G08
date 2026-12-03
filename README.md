# ChasingLED_G08

基于 **STM32F103VET6**（野火指南者开发板）的 8 路流水灯工程，使用 **STM32CubeMX + CMake + GCC (`arm-none-eabi`)** 构建。

## 硬件与外设配置

- **MCU**: STM32F103VET6 (LQFP100, HSE 8 MHz + PLL × 9 -> SYSCLK 72 MHz)
- **调试接口**: SWD (`PA13` SWDIO, `PA14` SWCLK)
- **LED 输出 (8 路，推挽输出，默认高电平)**: `PB8` ~ `PB15`
- **按键输入 (开发板自带按键，内部下拉，高电平有效)**:
  - `PA0` (`KEY_MODE`, 板载 `K1`)
  - `PC13` (`KEY_STEP`, 板载 `K2`)
- **定时器**: `TIM2`（Prescaler = 7199, Period = 99，定时周期 10 ms，已开启中断）

## 目录结构

```text
ChasingLED_G08/
├── Core/                 # 应用入口与外设初始化源码/头文件 (main, gpio, tim, it, msp)
├── Drivers/              # STM32F1xx HAL 驱动与 CMSIS
├── Tasks/                # 流水灯业务逻辑模块
│   ├── Inc/              # 任务头文件 (running_light.h)
│   └── Src/              # 任务源码 (running_light.c)
├── cmake/                # 工具链与 CubeMX 生成的 CMake 配置
├── docs/                 # 原理图与开发板硬件规格书
├── ChasingLED_G08.ioc    # STM32CubeMX 工程配置文件
├── CMakeLists.txt        # 顶层 CMake 构建脚本
├── CMakePresets.json     # CMake Debug/Release 预设
├── STM32F103xx_FLASH.ld  # 链接脚本
└── startup_stm32f103xe.s # 启动文件
```

## 构建方法

确保已安装 `cmake`、`ninja` 和 `arm-none-eabi-gcc` 并加入环境变量 `PATH`。

```bash
# 配置并编译 Debug 版本
cmake --preset Debug
cmake --build --preset Debug

# 配置并编译 Release 版本
cmake --preset Release
cmake --build --preset Release
```

编译产物默认输出在 `build/Debug/` 或 `build/Release/` 目录下。

## 参考文档

- [原理图](docs/Schematics.png)
- [野火 STM32F103 指南者开发板硬件规格书](docs/%5B野火%5DSTM32F103_指南者开发板硬件规格书.pdf)
