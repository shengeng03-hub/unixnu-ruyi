#!/system/bin/sh
# Collect ruyi hardware facts for UniXNU board.toml TODOs. Run as root in Termux.
OUT=/sdcard/ruyi-collect.txt
{
  echo "== meminfo"; head -5 /proc/meminfo
  echo "== iomem"; cat /proc/iomem
  echo "== wifi props"; getprop | grep -i wifi
  echo "== wifi firmware"; ls /vendor/firmware 2>/dev/null | grep -iE 'ath|wlan|cnss'
  echo "== goodix dmesg"; dmesg 2>/dev/null | grep -i goodix
  echo "== i2c devices"; ls /sys/bus/i2c/devices
  echo "== spi devices"; ls /sys/bus/spi/devices
  echo "== cmdline"; cat /proc/cmdline
  echo "== partitions"; ls -l /dev/block/by-name | head -60
} > "$OUT" 2>&1
echo "written: $OUT"
