# Hi3861 轨迹小车 · OpenHarmony

两路红外负责循迹，HC-SR04 给自主模式提供距离输入。另一条控制路径从 MQTT 收取运动指令。这个仓库包含应用源码、OLED 适配层、浏览器遥控页和可独立运行的规则测试。完整固件需要外部 OpenHarmony 工程。

![Windows 实际测试窗口，展示指令、测距和计时测试](docs/host.png)

## 复现规则测试

安装 Python 3.9+ 与 GCC，进入项目根目录运行。无需连接小车、网络或串口。

```sh
python tests/check.py
```

脚本先核对 GN 源文件路径，再用 C11 和 `-Wall -Wextra -Werror -pedantic` 编译并运行 [测试](tests/test_logic.c)。可用环境变量 `CC` 指定其他编译器。CI 对每次 push 和 pull request 执行同一入口。

## 从输入到动作

```mermaid
flowchart LR
    A[按键] --> B[速度设置与启动]
    B --> C[自主运行]
    D[HC-SR04] --> C
    C --> E[障碍停车]
    E --> C
    I[双路红外] --> F[循迹与终点判定]
    C --> F
    F --> M[电机 PWM]
    W[网页遥控] --> Q[MQTT Broker]
    Q --> P[按字节长度解析命令]
    P --> R[遥控模式与超时停车]
    R --> M
    R --> O[OLED 与状态上报]
    C --> O
```

| 入口 | 行为及边界 |
| --- | --- |
| [自主状态机](drivers/motor/robot_control.c) | 未连接 MQTT 时短按调整速度，长按请求启动。测距低于 15 cm 或超时进入障碍状态，有效距离达到 20 cm 方可恢复。 |
| [循迹](drivers/ir_trace/trace_model.c) | GPIO 11/12 输入，结合中断标志与轮询调整左右 PWM。连续双黑计数参与终点判定。 |
| [遥控协议](mqtt_client/command.c) | 大写 ASCII 指令 `FWD`、`BACK`、`LEFT`、`RIGHT`、`STOP` 或 `SPEED:0` 至 `SPEED:100`。速度为 1–3 位十进制，禁止空格、符号、尾缀或内嵌 NUL。 |
| [时间与距离判据](drivers/motor/motion.h) | 遥控方向命令超过 750 ms 未更新时，控制循环下一次检查会请求停车。该阈值不是对实际制动时间的保证，调度、网络调用和驱动可能引入额外延时。 |

## 板端集成和演示

1. 在支持 Hi3861V100 的 OpenHarmony LiteOS-M 源码树中准备 HiSpark Pegasus 产品配置，确认 CMSIS-RTOS2、IoT 外设、厂商 Wi-Fi、lwIP、Paho MQTT LiteOS 端口可用。核对 [BUILD.gn](BUILD.gn) 中的 SDK 目录和 `//third_party/pahomqtt:pahomqtt_static`。不同 SDK 版本目录可能不同。
2. 将项目目录放入应用组件下并命名为 `my_robot`，在父组件 `features` 中选用 `"my_robot:my_robot"`。不要同时注册占用相同 GPIO 的其他示例。将 [配置模板](network.example.h) 复制为同目录的 `network.local.h`。留空时联网检查不会通过，使用遥控需在本机填入独立实验网络参数。
3. 在 SDK 根目录运行 `hb set` 选择对应产品，再执行 `hb build`。先检查链接结果和引脚复用，再进行独立台架验证。Paho 使用 TCP 1883，网页默认 WebSocket 8083，未启用 TLS，仅限隔离网络和专用临时账号。
4. 演示先运行主机测试，查看超时及回绕断言。上板时先断开电机负载，核对 PWM 和 OLED。在隔离网络打开 [遥控页](mqtt_client/mqtt_web.html)，输入 Broker、命令主题、状态主题及临时账号，发送方向指令并核对停止行为。自主模式另行验证异常测距和恢复阈值。

**验证范围** · 截图是主机回归测试。未在本分支完成 SDK 链接、联网、实车或制动距离测试。遥控模式未接入自主避障逻辑。舵机源文件未列入当前构建，也没有证据表明当前目标实现了蓝牙遥控。

## 翻新候选版

- 修正原 GN 清单中的扁平路径，补齐 OLED 状态显示实现。把 MQTT 命令解析和运动判据从 SDK 相关代码中分离。
- 拒绝截断及格式错误的命令，移除重试时反复申请的消息缓存。修正无回波时错误恢复运动的问题，增加遥控超时处理和主机测试。
- 移除本分支的旧压缩包、课程附件及固定连接信息。旧历史仍需独立处理，原有凭据不得复用。避免提交本地配置和带设备信息的日志。

### 第三方与许可

OLED 头文件标注了原作者及 [上游项目](https://github.com/afiskon/stm32-ssd1306)。Paho 浏览器脚本保留 IBM 版权和 EPL 1.0 / EDL 1.0 声明，固件依赖另由 SDK 提供。仓库未统一授予开源许可。再分发前须核对驱动、字库、脚本和课程材料的授权及随附许可文本。

建议 Topics · `hi3861` `openharmony` `embedded-c` `mqtt` `line-follower` `robotics`

## 提交前检查

把实际连接参数只放在本机的 `network.local.h`。执行 `git add` 后、提交前，在仓库根目录运行以下命令。Windows 可用 `python` 代替 `python3`。

```sh
python3 tests/check_staged.py
python3 tests/test_staged.py
```

第一项读取 Git 暂存区的完整快照，拒绝本机配置、未审核附件、疑似学号或报告文件名及部分硬编码连接参数。修改网络模板、现有演示截图或压缩版 Paho 脚本时，先人工核查隐私，再更新脚本中的 SHA-256 摘要。第二项使用合成样例测试检查规则。失败信息只显示类别和可用行号，请在本机检查暂存内容，避免把原文复制到公开日志。

CI 在推送后才运行，无法阻止已经推送的内容公开。这些规则不能覆盖所有写法，也不扫描历史。发现真实凭据曾被提交时，应先停用或轮换，再处理已有副本。

如需在本机自动拦截，可在审阅钩子与检查脚本后，先用 `git config --get core.hooksPath` 核对现有配置并检查已有钩子。未使用其他钩子时，在该仓库内执行 `git config --local core.hooksPath .githooks`。已有项目钩子时可把检查命令集成到现有流程，避免覆盖。用 `git config --local --unset core.hooksPath` 可撤销上述新设置。钩子只能检查当前提交的文件，不能清除旧提交。
