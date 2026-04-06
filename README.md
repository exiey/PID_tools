# PID 调参助手

基于 Qt 6 的桌面调试工具，集成串口调试、TCP/UDP 网络调试、PID 参数整定、串级 PID 观测和实时趋势曲线显示，适合单片机、嵌入式控制器、运动控制、飞控等场景的联调使用。

## 项目亮点

- 支持 `串口 / TCP Server / TCP Client / UDP` 四种通信方式
- 支持自动解析 `键值对 / CSV / JSON` 三种数据格式
- 支持外环、内环双环串级 PID 参数整定
- 支持实时趋势图显示：
  - 期望值
  - 当前值
  - PID 输出
- 支持仿真模式，无下位机也能先验证界面和流程
- 支持滚轮上下滑动页面，自适应窗口布局
- 已处理常见滚轮误触问题，参数控件不会因滚轮误改值
- 已提供便携版和 NSIS 安装包

## 界面预览

建议在仓库中后续补充截图，例如：

- `docs/images/serial-page.png`
- `docs/images/pid-page.png`
- `docs/images/installer.png`

示例展示区域建议放：

- 串口/网络助手页面
- PID 调参页面
- 安装包界面

## 功能概览

### 1. 串口与网络调试

支持以下通信模式：

- 串口
- TCP Server
- TCP Client
- UDP

支持功能：

- 发送与接收日志
- HEX 发送
- 自动追加换行
- 时间戳日志
- 本地/远程地址显示
- 串口参数设置
- 统一的数据流解析入口

### 2. PID 调参

支持以下调参能力：

- 外环 PID
- 内环 PID
- 串级 PID 参数下发
- 设定值调整
- 曲线窗口点数控制
- 快照请求
- 内置仿真

### 3. 实时趋势图

趋势图颜色约定：

- 黄线：期望值
- 蓝线：当前值
- 橙色虚线：PID 输出

图表用于快速观察：

- 跟踪误差
- 输出变化趋势
- 双环调节效果

## 推荐数据协议

推荐使用键值对格式，兼容性最好：

```text
target=100,current=84.2,output=28.5,innerTarget=33.1,innerCurrent=30.4,innerOutput=19.6
```

### CSV 示例

```text
100,84.2,28.5,30.4
```

带时间戳的 CSV：

```text
1234,100,84.2,28.5,33.1,30.4,19.6
```

### JSON 示例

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

## 快速开始

### 方式一：直接运行便携版

如果目录中已经包含 Qt 运行依赖，双击：

```text
PID_tools.exe
```

即可直接运行。

### 方式二：使用 NSIS 安装包

安装包安装后会：

- 安装到 `%LocalAppData%\PID_tools`
- 创建桌面快捷方式
- 创建开始菜单入口
- 写入卸载信息

## 构建环境

- Qt 6.5.3
- MinGW 11.2.0
- CMake 3.16+
- Windows

## 本地构建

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

## 项目结构

- `main.cpp`
  - 程序入口
- `mainwindow.h`
  - 主窗口声明、控件成员、通信与 PID 接口定义
- `mainwindow.cpp`
  - 主窗口构造与初始化入口
- `mainwindow_ui.cpp`
  - 界面搭建、主题样式、响应式布局、侧栏与页面结构
- `mainwindow_transport.cpp`
  - 串口/TCP/UDP 通信、日志、收发、解析入口
- `mainwindow_pid.cpp`
  - PID 数据解析、图表刷新、仿真、参数同步与下发
- `CMakeLists.txt`
  - Qt Widgets / SerialPort / Charts / Network 构建配置

## 使用说明

### 串口/网络助手页

页面包含三块核心区域：

- 收发日志
- 发送区
- 通信设置

状态区会显示：

- 本地地址/端口
- 远程地址/端口
- 当前连接状态

### PID 调参页

页面包含：

- 目标值 / 当前值 / PID 输出状态卡片
- 大尺寸实时趋势图
- 外环 PID 参数设置
- 内环 PID 参数设置
- 操作区与仿真控制

## 安装包说明

当前项目已支持：

- 便携版运行目录
- NSIS 安装包

如果后续继续完善，可以补：

- 自定义应用图标
- 安装器图标
- 版本号
- 发布页二进制下载

## 路线图

- [x] 串口助手页面
- [x] PID 调参页面
- [x] 实时趋势图
- [x] TCP Server / TCP Client / UDP
- [x] 串级 PID 支持
- [x] 滚轮误触保护
- [x] 模块化多文件拆分
- [x] NSIS 安装包
- [ ] 图表拖拽与缩放
- [ ] 参数配置导入导出
- [ ] 多连接会话管理
- [ ] Modbus RTU / Modbus TCP
- [ ] MQTT 调试支持

## License

当前仓库尚未补充正式许可证文件。

如果准备作为开源项目长期维护，建议补一个 `LICENSE`，常见选择：

- MIT
- Apache-2.0
- GPL-3.0

## 说明

本项目当前以 Windows 桌面调试为主要目标，适合本地联调与现场调参场景。
