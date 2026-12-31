# TapDemo · ESP32-S3 振动反馈实验

轻敲压电探头，当振动强度达到阈值时，ESP32-S3 通过功放驱动振动喇叭，连续振动 **3 次**。上电自动运行，无需发送串口指令。

[查看程序 TapDemo.ino](./TapDemo.ino) · [Arduino IDE](https://www.arduino.cc/en/software/) · [乐鑫 LEDC 文档](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/ledc.html)

## 硬件与接线

准备 ESP32-S3 开发板、USB 数据线、带模拟输出的压电振动模块及探头、杜邦线、3.5 mm 音频线、带 AUX 输入的功放、匹配的独立电源和振动喇叭。

断电后按板上丝印接线。黑色探头原有的红黑线保留在传感器模块上。

| 接口 | 连接位置 |
| --- | --- |
| 传感器 VCC | ESP32-S3 的 3V3 |
| 传感器 GND | ESP32-S3 的 GND |
| 传感器 AO / AD0 | GPIO4（板上标记 4） |
| 传感器 DO | 留空 |
| 功放 AUX 信号线（本例红线） | GPIO5（板上标记 5），经衰减和隔直电路接入 |
| 功放 AUX 地线（本例黑线） | ESP32-S3 的 GND |
| 振动喇叭正负线 | 功放同一声道的 OUT+、OUT− |
| 功放电源 | 按功放标注的电压、极性和电流要求独立供电 |

**线色仅供参考。** 换线后用万用表确认插头触点。对于普通三段式立体声 AUX 插头，可用尖端接左声道信号、尾套接地，中环单独绝缘。

GPIO5 输出 3.3 V PWM 方波。接普通单端 AUX 输入时，可参考以下接法，具体以功放输入规格为准。

```mermaid
flowchart LR
    A[GPIO5] --> B[10 kΩ 电阻] --> C((分压点))
    C --> D[1 µF 无极性电容] --> E[AUX 左声道]
    C --> F[1 kΩ 电阻] --> G[开发板 GND]
    G --- H[AUX 地]
```

不要用 GPIO 直接驱动喇叭，也不要将功放 OUT− 接到开发板 GND。首次测试将音量调至最低，把探头和喇叭放在两个独立支撑面上，避免振动传回探头。

## 上传程序

1. [下载 Arduino IDE 2.3.11（Windows 64 位安装包）](https://github.com/arduino/arduino-ide/releases/download/2.3.11/arduino-ide_2.3.11_Windows_64bit.exe) 并安装，在开发板管理器中安装 Espressif Systems 的 **esp32 3.x** 开发包。程序使用 3.x 的 `ledcAttach` 接口，无需额外安装传感器库。
2. 将仓库根目录的 `TapDemo.ino` 复制到本地同名草图目录 `TapDemo/TapDemo.ino`，用 Arduino IDE 打开副本。这样可以保留仓库原有目录结构。
3. 用 USB 数据线连接开发板，点击 **Select Board**，搜索 `ESP32S3`，选择 **ESP32S3 Dev Module**。端口选插入设备后新增的 COM 口，例如 COM3。
4. 点击 **✓ Verify** 编译，再点击 **→ Upload** 上传。看到 `Done uploading` 后，打开 **Tools → Serial Monitor**，波特率设为 **115200**。
5. 开启功放，逐渐调高音量。轻敲探头一次，等串口显示 `Ready` 后再敲下一次。

## 判断是否运行正常

串口输出示例：

```text
System Ready
Wave:19
Wave:21
Wave:97
Triggered! Wave:97
Ready
```

程序每 50 ms 计算一组 ADC 读数的峰峰值 `Wave = 最大值 - 最小值`。它表示相对振动幅度，单位为 ADC 计数，不能直接换算为分贝。

当 `Wave >= 60` 时，喇叭振动 3 次，每次 150 ms，中间间隔 200 ms。反馈和冷却期间暂停采样，从触发到恢复约需 **3.85 秒**。程序只判断幅度，无法区分敲击、其他机械振动和电气干扰。

## 参数调整

编辑草图顶部常量后重新上传。振动次数由 `REPEAT_COUNT` 决定。

| 常量 | 默认值 | 用途 |
| --- | ---: | --- |
| THRESHOLD | 60 | 触发阈值，越低越容易触发 |
| SAMPLE_TIME | 50 ms | 每次统计的时间窗口 |
| FREQUENCY | 100 Hz | PWM 输出频率 |
| PWM_RESOLUTION | 12 位 | 输出值 2048 对应约 50% 占空比 |
| DURATION | 150 ms | 单次振动时长 |
| INTERVAL | 200 ms | 两次振动之间的停顿 |
| REPEAT_COUNT | 3 | 每组振动次数 |
| COOLDOWN | 3000 ms | 一组反馈结束后的等待时间 |

**校准建议**：先关闭功放，观察 30 秒静止读数，再轻敲 5 次。若静止最大值低于轻敲最小峰值，可把阈值设在两者之间。此前桌面测试中静止约为 17～22，直接敲击时曾达到 97～209。更换安装位置后需重新测量。

## 常见问题

| 现象 | 检查方法 |
| --- | --- |
| 安静时反复响 | 先关闭功放观察是否仍有 `Triggered!`。若有，检查 GPIO4、共地和底噪。若消失，优先检查机械反馈及功放供电干扰。当前程序冷却后直接恢复采样，持续超阈值会再次触发。 |
| 敲击后没有反应 | 等待 `Ready`，查看 Wave 是否达到阈值，确认接的是模拟输出。 |
| 有触发日志但喇叭不响 | 检查功放独立电源、音量、AUX 接触和喇叭端子。 |
| LEDC initialization failed | 先恢复 100 Hz、12 位配置，确认开发板型号和 esp32 开发包版本。 |
| 串口被占用 | 关闭其他串口监视器或采集脚本，重新选择实际端口。 |

## 📥 资源下载

[点击下载震动版完整资料（ZIP）](https://github.com/dengqiquan/revenger_zaoyingou/raw/refs/heads/main/震动版.zip)


