# PID 调参助手

一个基于 Qt 6 的桌面调试工具，集成了串口调试、TCP/UDP 网络调试、PID 参数整定、串级 PID 观测和实时趋势曲线显示，适合单片机、嵌入式控制器、运动控制或飞控相关项目的联调使用。

## 功能特性

- 支持 `串口 / TCP Server / TCP Client / UDP` 四种通信方式
- 支持自动解析 `键值对 / CSV / JSON` 格式的数据帧
- PID 页面支持外环、内环双环串级 PID 参数整定
- `Kp / Ki / Kd / 设定值 / 窗口点数` 已统一禁用鼠标滚轮误触
- 实时趋势图同屏显示：
  - 期望值
  - 当前值
  - PID 输出
- 支持内置仿真，可在没有下位机时先验证调参界面
- 左侧导航栏支持收起展开
- 页面支持滚轮上下滑动，布局会随窗口宽度自动适配
- 已提供 Windows 便携版和 NSIS 安装包

## 推荐数据协议

推荐使用键值对格式，兼容性最好：

```text
target=100,current=84.2,output=28.5,innerTarget=33.1,innerCurrent=30.4,innerOutput=19.6
```

也支持以下格式：

### CSV

```text
100,84.2,28.5,30.4
```

或者带时间戳：

```text
1234,100,84.2,28.5,33.1,30.4,19.6
```

### JSON

```json
{
  "target": 100,
  "current": 84.2,
  "output": 28.5,
  "innerTarget": 33.1,
  "innerCurrent": 30.4,
  "innerOutput": 19.6
}
```

## 项目结构

项目已经按模块拆分，便于后续维护和扩展：

- `main.cpp`
  - 程序入口
- `mainwindow.h`
  - 主窗口声明、控件成员、通信与 PID 接口定义
- `mainwindow.cpp`
  - 主窗口构造与初始化入口
- `mainwindow_ui.cpp`
  - 界面构建、主题样式、响应式布局、侧栏与页面结构
- `mainwindow_transport.cpp`
  - 串口/TCP/UDP 通信、日志、收发、解析入口
- `mainwindow_pid.cpp`
  - PID 数据解析、图表刷新、仿真、参数同步与下发
- `CMakeLists.txt`
  - Qt Widgets / SerialPort / Charts / Network 构建配置

## 构建环境

- Qt 6.5.3
- MinGW 11.2.0
- CMake 3.16+
- Windows

## 构建方式

### Debug

```powershell
cmake -S . -B build\Desktop_Qt_6_5_3_MinGW_64_bit-Debug
cmake --build build\Desktop_Qt_6_5_3_MinGW_64_bit-Debug
```

### Release

```powershell
cmake -S . -B build\Desktop_Qt_6_5_3_MinGW_64_bit-Release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=D:/code_environment/QT/6.5.3/mingw_64 -DCMAKE_CXX_COMPILER=D:/code_environment/QT/Tools/mingw1120_64/bin/g++.exe -DCMAKE_MAKE_PROGRAM=D:/code_environment/STM32CubeCLT_1.18.0/Ninja/bin/ninja.exe
cmake --build build\Desktop_Qt_6_5_3_MinGW_64_bit-Release
```

## 安装与运行

### 便携版

便携版目录中包含 Qt 运行依赖，双击 `PID_tools.exe` 即可运行。

### NSIS 安装包

已生成 NSIS 安装包版本，安装后会：

- 安装到 `%LocalAppData%\PID_tools`
- 创建桌面快捷方式
- 创建开始菜单入口
- 提供卸载程序

## 使用说明

### 串口/网络助手页

可以在顶部选择传输方式：

- 串口
- TCP Server
- TCP Client
- UDP

页面包含三块核心区域：

- 收发日志
- 发送区
- 通信设置

其中状态栏会显示：

- 本地地址/端口
- 远程地址/端口
- 当前连接状态

### PID 调参页

PID 页面主要包含：

- 目标值 / 当前值 / PID 输出状态卡片
- 大尺寸实时趋势图
- 外环 PID 参数设置
- 内环 PID 参数设置
- 操作区与仿真控制

趋势图颜色约定：

- 黄线：期望值
- 蓝线：当前值
- 橙色虚线：PID 输出

## 后续可扩展方向

- Modbus RTU / Modbus TCP
- MQTT 调试
- 实时图表缩放与拖动
- 参数配置文件导入导出
- 多设备连接页签
- 更完整的安装器图标、版本信息和自动升级

## 说明

本项目当前以 Windows 桌面调试为主要目标，适合本地联调与现场调参场景。
