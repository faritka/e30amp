/*
 * Copyright (c) 2024 Farit N
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef TAS5414C_DRIVER_H__
#define TAS5414_DRIVER_H__

#define DT_DRV_COMPAT ti_tas5414c

#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/audio/codec.h>
#include <zephyr/pm/device.h>
#include <zephyr/sys/printk.h>
#include <soc.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(tas5414c, LOG_LEVEL_DBG);


//Fault Register 1 Protection
#define TAS5414C_FAULT_REGISTER_1 0x00
//Fault Register 2 Protection
#define TAS5414C_FAULT_REGISTER_2 0x01
//Diagnostic Register 1 Load Diagnostics
#define TAS5414C_DIAGNOSTIC_REGISTER_1 0x02
//Diagnostic Register 2 Load Diagnostics
#define TAS5414C_DIAGNOSTIC_REGISTER_2 0x03
//External Status Register 1 Fault Detection
#define TAS5414C_EXTERNAL_STATUS_REGISTER_1 0x04
//External Status Register 2 Output State of Individual Channels
#define TAS5414C_EXTERNAL_STATUS_REGISTER_2 0x05
//External Status Register 3 Play and Mute Modes
#define TAS5414C_EXTERNAL_STATUS_REGISTER_3 0x06
//External Status Register 4 Load Diagnostics
#define TAS5414C_EXTERNAL_STATUS_REGISTER_4 0x07
//External Control Register 1 Gain Select
#define TAS5414C_EXTERNAL_CONTROL_REGISTER_1 0x08
//External Control Register 2 Overcurrent Control
#define TAS5414C_EXTERNAL_CONTROL_REGISTER_2 0x09
//External Control Register 3 Switching Frequency Select and Clip_OTW Configuration
#define TAS5414C_EXTERNAL_CONTROL_REGISTER_3 0x0A
//External Control Register 4 Load Diagnostics and Master/Slave Control
#define TAS5414C_EXTERNAL_CONTROL_REGISTER_4 0x0B
//External Control Register 5 Output Control
#define TAS5414C_EXTERNAL_CONTROL_REGISTER_5 0x0C
//External Control Register 6 Output Control
#define TAS5414C_EXTERNAL_CONTROL_REGISTER_6 0x0D
//External Control Register 7 Miscellaneous Selection
#define TAS5414C_EXTERNAL_CONTROL_REGISTER_7 0x10
//External Status Register 5 Overtemperature and Thermal Foldback Status
#define TAS5414C_EXTERNAL_STATUS_REGISTER_5 0x13

#define TAS5414C_IRQ_THREAD_STACK_SIZE 1024

/** @brief Driver config data */
struct tas5414c_config {
    struct i2c_dt_spec i2c;

    //The fault GPIO indicates an error, usually a power error 
    struct gpio_dt_spec fault_gpio;

    //switching PWM frequency
    uint8_t pwmfreq;

    //amplifier gain
    uint8_t gain;

    //auto start the amplifier
    uint8_t autostart;
};

/** @brief Driver instance data */
struct tas5414c_data {
    //called when there is an interrupt on the fault gpio pin
    struct gpio_callback fault_cb;

    //working channels without faults
    uint8_t working_channels;
    //non-woking channels with faults
    uint8_t nonworking_channels;

#ifdef CONFIG_PM_DEVICE
    uint32_t pm_state;
#endif

    //the thread processes interrupts
    struct k_thread irq_thread;
    struct k_sem irq_sem;
    K_KERNEL_STACK_MEMBER(irq_thread_stack, TAS5414C_IRQ_THREAD_STACK_SIZE);
};


static void tas5414c_read(const struct device *dev, uint8_t reg, uint8_t *val);
static void tas5414c_write(const struct device *dev, uint8_t reg, uint8_t val);


#endif
