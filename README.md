# BluetoothCar_HC05

一个基于HC-05蓝牙模块的智能小车项目，支持通过蓝牙进行远程控制。

## 📋 项目简介

本项目是一个使用HC-05蓝牙模块的嵌入式小车系统，主要用于实现蓝牙无线控制小车的运动。项目包含完整的硬件驱动代码和多个使用示例。

## 🛠️ 技术栈

- **主要语言**: C (86.7%)
- **辅助语言**: JavaScript (8.6%)
- **编译工具**: Makefile (2.1%)
- **其他**: HTML, Assembly, Linker Script

## 📁 项目结构

```
BluetoothCar_HC05/
├── Car_example/           # 小车示例代码
├── WHEELTEC_C07A_Bluetooth/  # WHEELTEC C07A蓝牙小车模块
├── example1/              # 示例1
└── example2/              # 示例2
```

## 🚀 快速开始

### 硬件需求

- HC-05蓝牙模块
- 嵌入式开发板
- 电机驱动模块
- 其他相关配件

### 编译和烧录

```bash
# 进入项目目录
cd BluetoothCar_HC05

# 编译项目
make

# 烧录到开发板
make flash
```

### 蓝牙配置

1. 确保HC-05模块已正确接线
2. 默认配对码：1234 或 0000
3. 波特率：9600 bps

## 📚 示例说明

### example1
基础蓝牙通信示例，包含：
- 蓝牙初始化
- 数据接收和发送
- 基本的小车控制逻辑

### example2
进阶控制示例，包含：
- 更复杂的运动控制
- 多命令处理
- 反馈机制

### Car_example
完整的小车项目示例

### WHEELTEC_C07A_Bluetooth
WHEELTEC品牌蓝牙小车模块的相关代码

## 🎮 控制命令

常见的蓝牙控制命令（具体根据代码实现）：

| 命令 | 功能 |
|------|------|
| F | 前进 |
| B | 后退 |
| L | 左转 |
| R | 右转 |
| S | 停止 |

## 🔧 开发环境

建议使用以下工具：

- **IDE**: Keil uVision 或 VS Code + STM32CubeMX
- **工具链**: ARM GNU Embedded Toolchain
- **下载器**: J-Link 或 ST-Link

## 📖 文档

- [HC-05 蓝牙模块手册](https://www.electronicwings.com/sensors-modules/hc-05-bluetooth-module)
- 项目中的示例代码包含详细注释

## ⚠️ 注意事项

1. 确保蓝牙模块供电正确（通常为5V或3.3V）
2. 注意TX/RX接线的方向
3. 烧录程序前务必检查配置
4. 首次使用建议先运行示例代码测试

## 📝 许可证

未指定（可根据需要选择合适的开源许可证）

## 🤝 贡献

欢迎提交Issue和Pull Request！

## 📞 联系方式

如有问题，欢迎在Issues中讨论。

---

**最后更新**: 2026-07-26
