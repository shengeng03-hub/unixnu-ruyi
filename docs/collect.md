# 真机采集清单（MIX Flip，root Termux）

跑 `scripts/collect-device-info.sh` 后把生成的 `/sdcard/ruyi-collect.txt` 发回。
手动等价命令：

```sh
su
cat /proc/meminfo | head -5          # RAM总量 -> dram_size/owned_memory_size
cat /proc/iomem                      # 内存映射/reserved区
getprop | grep -i wifi               # Wi-Fi芯片线索
ls /vendor/firmware | grep -iE 'ath|wlan|cnss'
dmesg | grep -i goodix               # 触摸IC型号
ls /sys/bus/i2c/devices              # 触摸总线地址
ls /sys/bus/spi/devices
cat /proc/cmdline                    # 面板/启动参数复核
```

fastboot（需第二台手机或 recovery 的 fastboot 模式）：
```sh
fastboot getvar max-download-size
fastboot getvar product              # 应为 ruyi
```

## 2026-12-23 采集结果与仍缺项

已确认：12GB版（MemTotal 11442704 kB）、DDR基址0x80000000、
RAM段（首段0x816e1000，高段0x880000000-0xaffffefff，合计约
11.19GiB）、GICD 0x17100000/GICR 0x17180000-0x1737ffff、
Wi-Fi cnss PCIe 0000:01:00.0 BAR 0x60400000-0x605fffff、
UFS 0x1d84000、EPSS四域0x17d91000起、Goodix触摸在跑
（i2c 10-003b/0068/0069等，spi2.0/3.0/4.0）。

仍缺与采集方法：
- fastboot max-download-size：第二台手机/电脑连fastboot模式
  `fastboot getvar max-download-size`。
- 触摸IC精确型号：`dmesg | grep -iE 'goodix.*(probe|chip|ic|version)'`
  取开机段（避开gf_irq刷屏）；或
  `cat /sys/bus/i2c/devices/10-*/name /sys/bus/spi/devices/spi*/modalias`。
- Wi-Fi芯片精确型号：`cat /sys/bus/pci/devices/0000:01:00.0/vendor
  /sys/bus/pci/devices/0000:01:00.0/device`；或
  `ls /vendor/firmware/wlan* /vendor/firmware_mnt/image/kiwi`。
- 帧缓冲stride/方向：首次GOP亮屏拍照验证，或
  `cat /sys/class/graphics/fb0/virtual_size /sys/class/graphics/fb0/stride`。
- owned_memory_size/dram_size handoff窗口：stage2对照ipados
  profile与ADT工具定值，非采集项。
