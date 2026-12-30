# wdt_ct_oss, wdt_ss_api
A Linux tool to operate weida's controller to get info or upgrade firmware.<br />

  make: to build the test library and test app.<br />
  make clean: to clean the whole project.<br />

The device is accessed by hidraw by default. Use `-i i2c` to access it by i2c-dev (`modprobe i2c-dev` first):

    wdt_ct_oss -s                          # hidraw
    wdt_ct_oss -i i2c -s                   # i2c, scan for the device
    wdt_ct_oss -i i2c -l /dev/i2c-3 -s     # i2c, use the specified bus

Copyright 2025 Weida Hi-Tech Co., Ltd (http://www.weidahitech.com/).

