# Task01 — 第二次合作任务项目工程

## 项目说明

基于 TI MSPM0G3507 的数字存储示波器（DSO）源码。

## 目录结构

```
task01/
├── main.c/h             主程序
├── main.syscfg          SysConfig 配置
├── Drivers/
│   ├── DSO_ADC/         ADC 采集驱动
│   ├── DSO_DAC/         DAC 输出驱动
│   ├── DSO_DISP/        显示驱动
│   ├── DSO_KEY/         按键驱动
│   ├── DSO_MENU/        菜单系统
│   ├── DSO_CAL/         校准模块
│   ├── adg409/          ADG409 模拟开关驱动
│   └── ili9341/         ILI9341 TFT 液晶驱动
├── targetConfigs/       器件目标配置
└── .ccsproject / .cproject / .project  工程文件
```

## 开发环境

- TI Code Composer Studio
- SysConfig 图形化配置
- TI DriverLib
- 目标芯片：MSPM0G3507
