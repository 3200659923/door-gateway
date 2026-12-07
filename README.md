# 智能门禁控制终端（door-gateway）

基于 **GEC6818（Cortex-A9 + 嵌入式 Linux）** 作主控、**STM32F407** 作从机驱动 MG996R 舵机的双处理器智能门禁系统。主控负责人机界面、网络通信、权限与记录；从机负责实时性要求高的 PWM 舵机控制和门磁采集，两者通过 UART 以自定义帧协议通信。

## 系统架构

```
人脸识别主机 / 上位机 (Ubuntu, doorctl.py)
        │  TCP/IP :8888  JSON 指令（带 Token）
        ▼
GEC6818 主控（嵌入式 Linux）
  ├─ LVGL 8.3 触摸界面（8 个页面）
  ├─ 业务状态机 door_fsm（关锁 / 开锁 / 告警）
  ├─ 白名单、开门记录链表、按天日志
  └─ TCP Server（多客户端，最多 8 路）
        │  UART /dev/ttySAC1  115200 8N1
        │  帧格式 AA 55 CMD DATA CRC_L CRC_H（CRC16-Modbus）
        ▼
STM32F407 从机（FreeRTOS）
  ├─ TIM3_CH3 / PB0 → 50Hz PWM → MG996R 舵机（20° 锁 / 160° 开）
  └─ PE4 门磁采集，状态变化主动上报
```

## 功能清单

**基础功能**

1. TCP Server 接收上位机开门指令（JSON，端口 8888）
2. 下发开锁指令给 STM32 并回读门磁状态
3. LVGL 图形界面：开门、开门记录、白名单管理、远程开门
4. 开门记录链表，断电重启从 `records.txt` 恢复
5. 离线本地白名单校验（工号 + 密码双因子）
6. 运行日志按天归档到 `logs/door_YYYY-MM-DD.log`
7. 管理密码保护 + 敏感操作留痕
8. 门开启 30 秒未关弹窗告警

**进阶功能**

- **Token 防重放**：指令携带 `ts + nonce + sign`，签名用 FNV-1a 32 位，服务器校验 ±60 秒时间窗、签名一致性、nonce 未重复
- **防尾随**：同一工号 30 秒内重复开门判定为尾随异常并单独记录
- **门磁真实回读**：从机上报的门磁状态与软件状态做混合判定，从机离线时自动退化为软件模拟
- **断链降级**：串口打不开或从机无应答时，系统仍可运行（LED 模拟开锁）

## 目录结构

```
app/main.c          主程序入口（单个编译单元）
app/main.h          配色宏、样式工具、时间同步、全部事件回调
app/main_screens.inc 8 个屏幕构建函数 + 定时器 + main()
service/door_fsm.c  门锁状态机：关锁/开锁/告警、防尾随
hal/hal_door.c      串口驱动：CRC16、帧收发、ACK 重试、门磁解析
data/               白名单、开门记录链表、按天日志
comm/net_server.c   TCP 多客户端服务、Token 校验
storage/admin.c     管理密码存储与校验
include/            公共头文件
```

> `app/main.c` 实际由 `main.h` + `main_screens.inc` 按顺序展开而成，等价于原来的单个 main.c。
> 想恢复成单文件，执行：
> ```bash
> cat app/main.h app/main_screens.inc > app/main.c
> ```

## 与从机的串口协议

| 字段 | 长度 | 说明 |
|---|---|---|
| 帧头 | 2 | `0xAA 0x55` |
| 命令 | 1 | `0x01` 开门 / `0x02` 关门 / `0x03` 门磁上报 / `0x04` ACK |
| 数据 | 1 | 门磁状态或 ACK 回显 |
| CRC | 2 | CRC16-Modbus（多项式 0xA001，初值 0xFFFF），只算命令 + 数据 |

常用帧：

```
开门  AA 55 01 00 00 20
关门  AA 55 02 00 00 D0
```

## 上位机指令（TCP 8888）

```python
{"id":"1001","pwd":"123456","ts":"1796445229","nonce":"a1b2c3d4","sign":"1A2B3C4D"}
{"cmd":"close"}        # 关门
{"cmd":"pull"}         # 拉取全部记录
{"cmd":"heartbeat"}    # 心跳
```

应答码：

| ack | 含义 |
|---|---|
| 0 | 成功 / 已受理 |
| -1 | 连接已满 |
| -2 | 工号未登记 |
| -3 | 密码错误 |
| -4 | 缺少密码 |
| -5 | Token 缺失或已过期 |
| -6 | 签名错误或指令重放 |

## 演示脚本

```bash
./doorctl.py 1001 123456 1     # 工号开门
./doorctl.py 1001 123456 9     # 查看记录
./doorctl.py 1001 123456 8     # 心跳
./token_demo.py                # Token 防重放四场景演示
python3 timesrv.py             # 时间服务（板子无 RTC 电池，开机对时 8889）
```

默认账号：`1001 张三 / 1002 李四 / 1003 王五`，开门密码均为 `123456`，管理密码 `123456`。

## 构建

目标平台 arm-linux-gnueabihf，依赖 LVGL 8.3（含 lv_ime_pinyin 拼音输入法）。

```bash
export PATH=$PATH:/usr/local/arm/5.4.0/usr/bin
make
```

交叉编译产物 `door_gateway` 静态链接，通过 NFS 挂载到板子上直接运行。

### 中文字库

`ui/zh_font.c` 由 `lv_font_conv` 生成（24px / 4bpp），体积约 8.4MB，**未纳入版本库**。需要时自行生成：

```bash
python3 make_gb2312.py     # 生成 6763 个 GB2312 汉字清单
touch extra_chars.txt      # 补充全角标点等 GB2312 未覆盖字符
./gen_font.sh              # 需要字体文件与 lv_font_conv
```

`extra_chars.txt` 里已内置全角标点与常用符号，往里面加字后重跑 `./gen_font.sh` 即可，每个汉字约增加 200 字节。

## 已知说明

- 板子没有 RTC 电池，开机时间会退回 1970，因此启动时先连上位机 8889 端口取时间，失败则按编译时间校准
- 屏幕尺寸 800×480
- STM32 从机工程为独立的 FreeRTOS 工程，见配套仓库
