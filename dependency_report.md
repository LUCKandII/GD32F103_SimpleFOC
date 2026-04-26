# GD32F103TBU6 项目目录依赖分析

## 概述

本项目编译依赖两个外部目录：
1. `Drivers/GD32F10x_Firmware_Library_V2.7.0/` - **必须保留**
2. `Arduino-FOC/` - 可以删除
3. `Arduino-FOC-drivers/` - 可以删除

---

## 1. GD32F10x_Firmware_Library_V2.7.0

**状态：必须保留**

### 依赖方式

Makefile 中通过以下规则编译：
```makefile
DRIVER_CSRCS = $(wildcard $(DRIVERS_SRC)/GD32F10x_standard_peripheral/Source/*.c)
```
其中 `DRIVERS_SRC = $(PROJECT_ROOT)/Drivers`。

### 实际被编译的文件

所有 `Drivers/GD32F10x_standard_peripheral/Source/gd32f10x_*.c` 文件都会被编译：
- `gd32f10x_timer.c` - TIMER外设驱动（TIM1/TIM6等）
- `gd32f10x_gpio.c` - GPIO驱动
- `gd32f10x_rcu.c` - RCU时钟驱动
- `gd32f10x_adc.c` - ADC驱动
- `gd32f10x_dma.c` - DMA驱动
- `gd32f10x_exti.c` - 外部中断驱动
- 等等（共22个驱动文件）

### 头文件依赖

被编译的`.c`文件通过以下路径查找头文件：
```
-I$(DRIVERS_SRC)/CMSIS
-I$(DRIVERS_SRC)/CMSIS/GD/GD32F10x/GD32F10x/Include
-I$(DRIVERS_SRC)/GD32F10x_standard_peripheral/Include
```

### 包含的关键文件

| 文件 | 用途 |
|------|------|
| `Drivers/CMSIS/GD/GD32F10x/GD32F10x/Include/gd32f10x.h` | GD32芯片主头文件 |
| `Drivers/GD32F10x_standard_peripheral/Include/gd32f10x_timer.h` | TIMER寄存器定义 |
| `Drivers/GD32F10x_standard_peripheral/Include/gd32f10x_gpio.h` | GPIO寄存器定义 |
| `Drivers/GD32F10x_standard_peripheral/Include/gd32f10x_rcu.h` | RCU时钟定义 |

### 头文件包含关系

```
gd32f10x.h
  ├── gd32f10x_libopt.h
  │   └── 包含所有 standard_peripheral 的头文件
  └── (各外设具体头文件)
```

---

## 2. Arduino-FOC

**状态：可以删除**

### 依赖方式

Makefile 中作为 include path：
```makefile
INC = ...
       -I$(PROJECT_ROOT)/Arduino-FOC/src
```

但经过实际检查：
- **没有任何 Core/Src 下的 .c 文件直接 #include Arduino-FOC 的内容**
- **Core/Inc/ 下已创建独立的standalone版本替代品**

### 本地替代文件

| Arduino-FOC 原文件 | 本地替代文件 | 说明 |
|-------------------|-------------|------|
| `Arduino-FOC/src/foc_utils.h` | `Core/Inc/foc_utils.h` | SimpleFOC工具函数，独立版本 |
| `Arduino-FOC/src/common/time_utils.h` | `Core/Inc/time_utils.h` | 时间工具函数，独立版本 |
| `Arduino-FOC/src/BLDCMotor.h` | 未使用 | 当前实现为自定义六步换相 |
| `Arduino-FOC/src/drivers/hardware_api.h` | `Core/Inc/simplefoc_gd32.h` | 硬件抽象层声明 |

### 头文件查找顺序

Makefile 中的 include 顺序：
```
1. -I$(PROJECT_ROOT)/Core/Inc          ← 本地文件优先
2. -I$(DRIVERS_SRC)/CMSIS
3. -I$(DRIVERS_SRC)/CMSIS/GD/GD32F10x/GD32F10x/Include
4. -I$(DRIVERS_SRC)/GD32F10x_standard_peripheral/Include
5. -I$(PROJECT_ROOT)/Arduino-FOC/src   ← 未被使用
```

由于 Core/Inc 排在最前面，`#include "foc_utils.h"` 会找到 `Core/Inc/foc_utils.h` 而非 `Arduino-FOC/src/foc_utils.h`。

---

## 3. Arduino-FOC-drivers

**状态：可以删除**

### 依赖方式

**无任何引用**

### 检查结果

- 不在 Makefile 的 include 路径中
- 无任何 .c 或 .h 文件 #include 此目录
- 仅在 `readme.md` 和其自身的 README.md 中被提及

---

## 总结

| 目录 | 编译依赖 | 可否删除 |
|------|---------|---------|
| `GD32F10x_Firmware_Library_V2.7.0/` | 是 | 否 |
| `Arduino-FOC/` | 仅作include路径，无实际引用 | 可以 |
| `Arduino-FOC-drivers/` | 无 | 可以 |

### 删除建议

如果确认不需要参考 Arduino-FOC 源码进行开发，可以执行：
```bash
rm -rf Arduino-FOC Arduino-FOC-drivers
```

同时建议从 Makefile 中移除无用的 include 路径：
```makefile
# 删除这一行
-I$(PROJECT_ROOT)/Arduino-FOC/src
```

---

## 附：编译产物依赖链

```
main.c
├── main.h
├── systick.h          ← Core/Inc (本地)
├── gpio.h              ← Core/Inc (本地)
└── simplefoc_gd32.h   ← Core/Inc (本地)
    ├── gd32f10x.h       → Drivers/GD32F10x_Firmware_Library_V2.7.0/...
    ├── foc_utils.h     → Core/Inc (本地，优先于Arduino-FOC)
    ├── time_utils.h    → Core/Inc (本地)
    └── systick.h       → Core/Inc (本地)
```
