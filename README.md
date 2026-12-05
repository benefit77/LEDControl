# LED 光源串口控制台

基于当前目录中的 `光源调用.pdf` 和旧版 DBSController 示例实现的 Qt 5 串口工具。新版协议按
`libledim` 的 4 路定义实现，不依赖 Windows 旧版 `LEDDriver.dll`。

## 功能

- 自动枚举串口，也可手动输入 `/dev/ttyUSB0`、`COM3` 等设备名。
- 内置中文字体，不依赖操作系统是否安装中文语言包。
- 固定使用 9600-8-N-1、无流控，可配置 100–5000 ms 响应超时。
- 按参考界面显示 8 列竖向滑块；CH1–CH4 可操作，CH5–CH8 灰显。
- 4 路独立控制：亮度 0–255、开启、关闭、读取亮度、触发频闪。
- 工作模式：常亮、外部触发、频闪；频闪时间 0–255 ms。
- 异步串口队列，拖动亮度滑块时会合并旧请求，避免界面阻塞。
- 实时显示 TX/RX 原始帧和十六进制字节，记录操作成功与失败原因。
- 保存串口、超时、窗口位置以及各通道参数。

## 协议

每条请求都是 8 字节 ASCII 帧：

```text
$  opcode  channel  '0'  argHi  argLo  xorHi  xorLo
```

校验为前 6 个字节的 XOR。读取亮度返回 8 字节；其他指令返回 `$`（成功）或 `&`（拒绝）。

| opcode | 操作 | 参数 |
| --- | --- | --- |
| `1` | 开启通道 | `0` |
| `2` | 关闭通道 | `0` |
| `3` | 设置亮度 | `0–255` |
| `4` | 读取亮度 | `0` |
| `7` | 触发频闪 | `0` |
| `8` | 设置模式 | `0` 常亮、`1` 外触发、`2` 频闪 |
| `9` | 设置频闪时间 | `0–255` ms |

例如 CH1 设置亮度 56：`$310381D`。

## 编译

依赖 Qt 5 Widgets 和 Qt SerialPort：

```bash
sudo apt install qtbase5-dev libqt5serialport5-dev
mkdir -p build
cd build
qmake ../LEDControl.pro
make -j
```

生成 `build/LEDControl`。

也可以使用 `qtcreator` 打开 `LEDControl.pro`。Windows 下选择已安装 Qt Serial Port 模块的
MSVC 或 MinGW 套件，执行 qmake 后构建即可；源码没有使用平台专用 API。

预编译的 Windows x64 版本位于 `LEDControl-Windows-x64.zip`。解压后直接运行
`LEDControl.exe`，不要只复制 exe，因为同目录中的 Qt DLL 和 `platforms` 文件夹是运行所需的。

## 运行

```bash
./build/LEDControl
./build/LEDControl --port /dev/ttyUSB0
```

Linux 下串口通常属于 `root:dialout`。没有权限时执行：

```bash
sudo usermod -aG dialout "$USER"
```

然后注销并重新登录。

## 验证

```bash
mkdir -p build/tests
cd build/tests
qmake ../../tests/protocol_test.pro
make -j
./protocol_test
cd ../..
python3 tests/smoke_serial.py build/LEDControl
```

协议测试覆盖固定帧、亮度解码和应答码；冒烟测试用伪终端模拟控制器，验证界面能够完成握手并
读取 CH1–CH4。真实硬件仍建议先只连接、读取亮度，再执行开启和频闪操作。

## 内置字体

界面使用并内置文泉驿微米黑，以确保未安装中文语言包的系统也能正常显示。字体文件位于
`fonts/wqy-microhei.ttc`，授权说明见 `fonts/WQY-COPYRIGHT.txt` 和
`fonts/Apache-2.0.txt`。
