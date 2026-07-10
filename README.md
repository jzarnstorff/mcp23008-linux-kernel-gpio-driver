# MCP23008 Linux Kernel GPIO Driver

A simple Linux kernel device driver for [MCP23008](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP23008-and-MCP23008-Data-Sheet-DS20001919.pdf) I2C GPIO expander.


This driver was tested using a Raspberry Pi 3 with kernel: 6.18.34+rpt-rpi-v8

```
pi@raspberrypi:~/mcp23008 $ uname -r
6.18.34+rpt-rpi-v8
pi@raspberrypi:~/mcp23008 $
```

## Building kernel module

```
pi@raspberrypi:~/mcp23008 $ make
make -C /lib/modules/6.18.34+rpt-rpi-v8/build/ M=/home/pi/mcp23008 modules
make[1]: Entering directory '/usr/src/linux-headers-6.18.34+rpt-rpi-v8'
make[2]: Entering directory '/home/pi/mcp23008'
  CC [M]  mcp23008.o
  MODPOST Module.symvers
  CC [M]  mcp23008.mod.o
  CC [M]  .module-common.o
  LD [M]  mcp23008.ko
make[2]: Leaving directory '/home/pi/mcp23008'
make[1]: Leaving directory '/usr/src/linux-headers-6.18.34+rpt-rpi-v8'
pi@raspberrypi:~/mcp23008 $ 
```

## Compiling the device tree overlay

```
pi@raspberrypi:~/mcp23008 $ dtc -@ -O dtb -I dts -o dts/mcp23008_overlay.dtbo dts/mcp23008_overlay.dts 
pi@raspberrypi:~/mcp23008 $ 
```

## Testing at the command line

```
pi@raspberrypi:~/mcp23008 $ sudo insmod mcp23008.ko 
pi@raspberrypi:~/mcp23008 $ sudo dtoverlay dts/mcp23008_overlay.dtbo 
pi@raspberrypi:~/mcp23008 $ 

pi@raspberrypi:~/mcp23008 $ i2cdetect -y 1
     0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f
00:                         -- -- -- -- -- -- -- -- 
10: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- 
20: UU -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- 
30: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- 
40: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- 
50: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- 
60: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- 
70: -- -- -- -- -- -- -- --                         
pi@raspberrypi:~/mcp23008 $ 
pi@raspberrypi:~/mcp23008 $ ls -l /sys/bus/gpio/devices/
total 0
lrwxrwxrwx 1 root root 0 Jan  1  1970 gpiochip0 -> ../../../devices/platform/soc/3f200000.gpio/gpiochip0
lrwxrwxrwx 1 root root 0 Jan  1  1970 gpiochip1 -> ../../../devices/platform/soc/soc:firmware/soc:firmware:virtgpio/gpiochip1
lrwxrwxrwx 1 root root 0 Jan  1  1970 gpiochip2 -> ../../../devices/platform/soc/soc:firmware/soc:firmware:expgpio/gpiochip2
lrwxrwxrwx 1 root root 0 Jul  8 03:55 gpiochip3 -> ../../../devices/platform/soc/3f804000.i2c/i2c-1/1-0020/gpiochip3
pi@raspberrypi:~/mcp23008 $ 
pi@raspberrypi:~/mcp23008 $ gpiodetect 
gpiochip0 [pinctrl-bcm2835] (54 lines)
gpiochip1 [brcmvirt-gpio] (2 lines)
gpiochip2 [raspberrypi-exp-gpio] (8 lines)
gpiochip3 [1-0020] (8 lines)
pi@raspberrypi:~/mcp23008 $ 
pi@raspberrypi:~/mcp23008 $ gpioinfo -c gpiochip3
gpiochip3 - 8 lines:
        line   0:       "LED0"                  input
        line   1:       "LED1"                  input
        line   2:       "LED2"                  input
        line   3:       "LED3"                  input
        line   4:       "LED4"                  input
        line   5:       "LED5"                  input
        line   6:       "LED6"                  input
        line   7:       "LED7"                  input
pi@raspberrypi:~/mcp23008 $ 
pi@raspberrypi:~/mcp23008 $ gpioset -c gpiochip3 LED0=1 LED2=1 LED4=1 LED6=1 
^C
pi@raspberrypi:~/mcp23008 $ gpioget --as-is -c gpiochip3 LED0 LED1 LED2 LED3 LED4 LED5 LED6 LED7
"LED0"=active "LED1"=inactive "LED2"=active "LED3"=inactive "LED4"=active "LED5"=inactive "LED6"=active "LED7"=inactive
pi@raspberrypi:~/mcp23008 $ 
pi@raspberrypi:~/mcp23008 $ # set them all back to inputs
pi@raspberrypi:~/mcp23008 $ gpioget -c gpiochip3 LED0 LED1 LED2 LED3 LED4 LED5 LED6 LED7
"LED0"=inactive "LED1"=inactive "LED2"=inactive "LED3"=inactive "LED4"=inactive "LED5"=inactive "LED6"=inactive "LED7"=inactive
pi@raspberrypi:~/mcp23008 $ 
```
