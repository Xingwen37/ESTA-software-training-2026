# DSO - 数字存储示波器 (MSPM0G3507)

基于 TI MSPM0G3507 的数字存储示波器。

## 功能

- 双通道 ADC 采样
- TFT 液晶显示 (ILI9341)
- 按键菜单交互
- DAC 信号输出
- ADG409 模拟开关通道切换
- 校准功能

## 目录结构

```
DSO/
├── Drivers/
│   ├── DSO_ADC/       ADC 采集驱动
│   ├── DSO_DAC/       DAC 输出驱动
│   ├── DSO_DISP/      显示驱动
│   ├── DSO_KEY/       按键驱动
│   ├── DSO_MENU/      菜单系统
│   ├── DSO_CAL/       校准模块
│   ├── adg409/        ADG409 模拟开关驱动
│   └── ili9341/       ILI9341 TFT 驱动
├── main.c/h           主程序入口
└── targetConfigs/     器件配置
```

## 开发环境

- TI Code Composer Studio
- SysConfig 图形化配置
- TI DriverLib
