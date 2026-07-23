# TAS5414C software for Zephyr RTOS and STM32

The [TAS5414C](https://www.ti.com/product/TAS5414C) is a simple automotive audio
amplifier chip. 
28 Watts per channel, 4 channels, 6- to 24-Volt supply, Single-Ended analog input Class-D
audio amplifier with I2C diagnostics and settings.

It provides beautiful and pretty loud sound using only 12 Volts. 
It requires only a small heatsink and doesn't produce much heat.

The chip accepts I2C commands to start tests, find out which channels have faults, load settings and start audio.

## Getting Started

Before getting started, make sure you have a proper Zephyr development
environment. You can follow the official
[Zephyr Getting Started Guide](https://docs.zephyrproject.org/latest/getting_started/index.html).

### Documentation

[BMW E30 audio amplifier TAS5414C](http://hobby.farit.ru/tas5414c-amplifier/).

### Initialization

The first step is to initialize the workspace folder (``my-workspace``) where
the ``e30amp`` and all Zephyr modules will be cloned. You can do
that by running:

```shell
# initialize my-workspace for the e30amp application (main branch)
west init -m https://github.com/faritka/e30amp --mr main my-workspace
# update Zephyr modules
cd my-workspace
west update
```

### Configuration

The application is based on a custom board that fits inside of the BMW E30 
Blaupunkt «Quadro-Booster» amplifier.

### Build & Run

The application can be built by running:

```shell
west build -b $BOARD -s app
```

where `$BOARD` is the target board.

Once you have built the application you can flash it by running:

```shell
west flash
```
