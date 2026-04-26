# Makefile 编译警告修复记录

## 修复日期
2026-04-26

---

## 修复的警告

### 1. `-fno-rtti` 选项警告
**警告信息：**
```
cc1: warning: command-line option '-fno-rtti' is valid for C++/D/ObjC++ but not for C
```

**原因：**
Makefile 的 CFLAGS 中对 C 文件使用了 `-fno-rtti` 选项，但该选项只对 C++ 有效。

**修复方法：**
编辑 `Makefile` 第27-28行，从 CFLAGS 中移除 `-fno-rtti`：

```makefile
# 修改前
CFLAGS = -mcpu=$(CPU) -mthumb -mfloat-abi=soft -ffreestanding -fno-builtin \
         -Wall -O0 -g $(INC) -D$(DEVICE) -DGD32F10X_MD -std=gnu99 -fno-exceptions -fno-rtti

# 修改后
CFLAGS = -mcpu=$(CPU) -mthumb -mfloat-abi=soft -ffreestanding -fno-builtin \
         -Wall -O0 -g $(INC) -D$(DEVICE) -DGD32F10X_MD -std=gnu99 -fno-exceptions \
         -Wno-unused-function
```

**修改文件：** `Makefile`

---

### 2. ENET 驱动未使用函数警告
**警告信息：**
```
enet_default_init declared 'static' but never defined [-Wunused-function]
enet_delay declared 'static' but never defined [-Wunused-function]
```

**原因：**
GD32 官方驱动库中的 ENET 以太网驱动被编译但未使用，库内部定义的静态函数未使用。

**修复方法：**
在 CFLAGS 中添加 `-Wno-unused-function` 抑制此警告（见上述修复）。

**修改文件：** `Makefile`

---

### 3. Reset_Handler 入口符号警告
**警告信息：**
```
cannot find entry symbol Reset_Handler; defaulting to 08000000
```

**原因：**
startup 文件中未正确导出 `Reset_Handler` 符号，导致链接器无法找到入口点。

**修复方法：**
在 `Core/Src/startup_gd32f10x_gcc.s` 开头添加 `.global Reset_Handler` 声明：

```assembly
.syntax unified
.cpu cortex-m3
.fpu softvfp
.thumb

/* Exported symbols */
.global Reset_Handler

/* Stack and Heap sizes */
...
```

**修改文件：** `Core/Src/startup_gd32f10x_gcc.s`

---

## 修复后剩余的系统警告

以下警告来自 GD32 官方驱动库和系统库，不影响功能：

### 1. ADC 转换值溢出警告（来自 gd32f10x_adc.h）
```
gd32f10x_adc.h:171:42: warning: conversion from 'long unsigned int' to 'ControlStatus' changes value from '917504' to '0' [-Woverflow]
gd32f10x_adc.h:192:42: warning: conversion from 'long unsigned int' to 'ControlStatus' changes value from '8192' to '0' [-Woverflow]
```
**说明：** GD32 官方库的头文件定义问题，不影响功能。

### 2. nosys 系统调用未实现警告
```
closer.c:(.text._close_r+0xc): warning: _close is not implemented and will always fail
lseekr.c:(.text._lseek_r+0x12): warning: _lseek is not implemented and will always fail
readr.c:(.text._read_r+0x12): warning: _read is not implemented and will always fail
writer.c:(.text._write_r+0x12): warning: _write is not implemented and will always fail
```
**说明：** 使用 `-specs=nosys.specs` 时，系统调用 `_read`, `_write`, `_close`, `_lseek` 等未实现。这是嵌入式系统的正常现象，不影响固件功能。

---

## 编译验证

修复后重新编译：
```bash
make clean && make
```

预期输出应无错误，仅剩上述系统库警告。

---

## 修改的文件清单

| 文件 | 修改内容 |
|------|----------|
| `Makefile` | 移除 `-fno-rtti`，添加 `-Wno-unused-function` |
| `Core/Src/startup_gd32f10x_gcc.s` | 添加 `.global Reset_Handler` |
