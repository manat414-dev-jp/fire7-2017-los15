#!/system/bin/sh
# Configure 512 MiB ZRAM swap if not already active via swapon_all.
if ! grep -q '^/dev/block/zram0 ' /proc/swaps 2>/dev/null; then
    echo 536870912 > /sys/block/zram0/disksize
    /system/bin/mkswap /dev/block/zram0
    /system/bin/swapon /dev/block/zram0
fi
