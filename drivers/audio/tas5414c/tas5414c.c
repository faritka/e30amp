/*
 * Copyright (c) 2026 Farit N
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "tas5414c.h"

void tas5414c_write(const struct device *dev, uint8_t reg, uint8_t val)
{
    const struct tas5414c_config *const config = dev->config;

    i2c_reg_write_byte_dt(&config->i2c, reg, val);
    LOG_DBG("%s WR REG:0x%02x VAL:0x%02x", dev->name, reg, val);
}

void tas5414c_read(const struct device *dev, uint8_t reg, uint8_t *val)
{
    const struct tas5414c_config *const config = dev->config;

    i2c_reg_read_byte_dt(&config->i2c, reg, val);
    LOG_DBG("%s RD REG:0x%02x VAL:0x%02x", dev->name, reg, *val);
}

/**
  * @brief Starts the audio amplifier
  * @param dev Pointer to device structure
 */
static void tas5414c_start_output(const struct device *dev)
{
    uint8_t register_value = 0;
    struct tas5414c_data *data = (struct tas5414c_data *)dev->data;

    LOG_DBG("Starting TAS5414C");

    k_msleep(100);

    //transition all non-fault channels to the play mode
    //set the faulty channel to 1
    register_value = 0x00 | data->nonworking_channels;

    LOG_DBG("Set channels to the play state: 0x%02x", register_value);

    tas5414c_write(dev, TAS5414C_EXTERNAL_CONTROL_REGISTER_5, register_value);
    
    //There is a gain ramp when transitioning from MUTE to PLAY 
    //that takes 90 ms to complete.
    k_msleep(100);
    
    tas5414c_read(dev, TAS5414C_EXTERNAL_STATUS_REGISTER_3, &register_value);
    
    LOG_DBG("The register 0x06, play modes: 0x%02x", register_value);
    
    return;
}


/**
  * @brief Stops the audio amplifier
  * @param dev Pointer to device structure
 */
static void tas5414c_stop_output(const struct device *dev)
{
    uint8_t register_value = 0;
    struct tas5414c_data *data = (struct tas5414c_data *)dev->data;

    LOG_DBG("Stopping TAS5414C");

    //transition all non-fault channels to the mute mode
    //set each non-fault channel to 1
    register_value = 0x10 | data->working_channels;

    LOG_DBG("Set channel to the mute state: 0x%02x", register_value);

    tas5414c_write(dev, TAS5414C_EXTERNAL_CONTROL_REGISTER_5, register_value);

    k_msleep(50);

    tas5414c_read(dev, TAS5414C_EXTERNAL_STATUS_REGISTER_3, &register_value);

    LOG_DBG("The register 0x06, mute modes: 0x%02x", register_value);

    
    return;
}


/**
  * @brief Sets the audio amplifier gain for all four channels
  * @param dev Pointer to device structure
  * @param gain The gain value
 */
static int tas5414c_set_gain(const struct device *dev, const int gain)
{
    uint8_t register_value = 0;

    switch(gain) {
        //12 dB
        case 0x00:
            register_value = 0x00;
            break;
        //20 dB
        case 0x01:
            register_value = 0x55;
            break;
        //32 dB
        case 0x03:
            register_value = 0xff;
            break;
        //26 dB
        default:
            register_value = 0xaa;
    }

    //set the gain register
    tas5414c_write(dev, TAS5414C_EXTERNAL_CONTROL_REGISTER_1, register_value);

    LOG_DBG("Set the gain: 0x%02x", register_value);

    return 0;
}

/**
  * @brief Sets the property
  */
static int tas5414c_set_property(const struct device *dev, audio_property_t property,
              audio_channel_t channel, audio_property_value_t val)
{
    //only all channels
    if (channel != AUDIO_CHANNEL_ALL) {
        LOG_ERR("Invalid channel %u", channel);
        return -EINVAL;
    }

    switch (property) {
        case AUDIO_PROPERTY_OUTPUT_VOLUME:
            return (tas5414c_set_gain(dev, val.vol));

        default:
            break;
    }

    return -EINVAL;
}

/**
 * @brief The error interrupt handler
 */
static void tas5414c_int_callback_handler(const struct device *port,
    struct gpio_callback *cb, gpio_port_pins_t pins)
{
    struct tas5414c_data *data = CONTAINER_OF(cb, struct tas5414c_data, fault_cb);

    ARG_UNUSED(pins);

    LOG_INF("In TAS5414C gpio_callback_handler");

    //send the semaphore signal to the child thread
    k_sem_give(&data->irq_sem);

}

/**
 * @brief The error processing thread
 */
static void tas5414c_irq_thread(const struct device *dev)
{
    struct tas5414c_data *data = (struct tas5414c_data *)dev->data;

    LOG_INF("Starting tas5414c_irq_thread\n");

    while (1) {

        //wait for the semaphore forever
        k_sem_take(&data->irq_sem, K_FOREVER);

        LOG_INF("Fault condition processing is starting");

        tas5414c_stop_output(dev);

        LOG_INF("Fault was processed"); 

        k_sem_reset(&data->irq_sem);
    }
}

/**
 * @brief Register the error (fault) interrupt
 */
static int tas5414c_register_error_interrupt(const struct device *dev) 
{
    struct tas5414c_data *data = (struct tas5414c_data *)dev->data;
    const struct tas5414c_config *config = dev->config;
    int ret = 0;
    
    //init the semaphore to send signals to the interrupt processing child thread
    k_sem_init(&data->irq_sem, 0, 1);

    if (config->fault_gpio.port != NULL) {
        if (!device_is_ready(config->fault_gpio.port)) {
            LOG_ERR("INT GPIO not ready");
            return -EINVAL;
        }

        ret = gpio_pin_configure_dt(&config->fault_gpio, GPIO_INPUT | GPIO_ACTIVE_LOW);
        if (ret < 0) {
            LOG_ERR("Failed to configure INT GPIO (err %d)", ret);
            return ret;
        }

        ret = gpio_pin_interrupt_configure_dt(&config->fault_gpio, GPIO_INT_EDGE_TO_ACTIVE);
        if (ret < 0) {
            LOG_ERR("Error %d: failed to configure interrupt on %s pin %d",
                ret, config->fault_gpio.port->name, config->fault_gpio.pin);
            return ret;
        }

        gpio_init_callback(&data->fault_cb, tas5414c_int_callback_handler,
           BIT(config->fault_gpio.pin));

        ret = gpio_add_callback(config->fault_gpio.port, &data->fault_cb);
        if (ret < 0) {
            LOG_ERR("Failed to add INT GPIO callback (err %d)", ret);
            return ret;
        }

        LOG_INF("TAS5414C interrupt callback has been set");
        LOG_DBG("Port: %s, pin: %d", config->fault_gpio.port->name, config->fault_gpio.pin);

        //creates a thread to process a fault. It gets the signal from the IRQ function.
        k_thread_create(&data->irq_thread, data->irq_thread_stack,
            TAS5414C_IRQ_THREAD_STACK_SIZE,
            (k_thread_entry_t)tas5414c_irq_thread, (void *)dev, NULL, NULL,
            K_PRIO_COOP(2),
            0, K_NO_WAIT);


    } else {
        LOG_INF("The fault pin for TAS5414C is not set");
    }

    return 0;
}

/**
 * @brief Configures the driver
 *
 * @param dev Pointer to device structure
 *
 * @retval 0 on success else negative errno code.
 */
static int tas5414c_init(const struct device *dev)
{
    struct tas5414c_data *data = (struct tas5414c_data *)dev->data;
    const struct tas5414c_config *config = dev->config;
    uint8_t register_value = 0;

    data->working_channels = 0x00;
    data->nonworking_channels = 0x00;

    LOG_DBG("Configuring audio amplifier TAS5414C");

#ifdef CONFIG_PM_DEVICE
    //data->pm_state = PM_DEVICE_STATE_ACTIVE;
#endif

    // Get the I2C device
    if (!device_is_ready(config->i2c.bus)) {
        LOG_ERR("Bus device is not ready");
        return -ENODEV;
    }

    k_msleep(10);

    //reset 
    tas5414c_write(dev, TAS5414C_EXTERNAL_CONTROL_REGISTER_5, 0x90);
    k_msleep(200);
        
    //start diagnostics
    tas5414c_write(dev, TAS5414C_EXTERNAL_CONTROL_REGISTER_4, 0x4f);
    
    for (uint8_t i = 0; i <= 10; i++) {
        k_msleep(100);
        
        tas5414c_read(dev, TAS5414C_EXTERNAL_STATUS_REGISTER_4, &register_value);
        
        //diagnostics have been finished
        if (register_value == 0x00) {
            LOG_DBG("Diagnostics have been finished");
            break;
        }
    }

    tas5414c_read(dev, TAS5414C_DIAGNOSTIC_REGISTER_1, &register_value);
    LOG_DBG("Diagnostic register 0x02, value is: 0x%02x", register_value);

    //check if there was any fault in the channel 1
    if ((register_value & 0x0f) == 0) {
        data->working_channels |= 0x01;
    } else {
        data->nonworking_channels |= 0x01;
    }

    //check if there was any fault in the channel 2
    if ((register_value & 0xf0) == 0) {
        data->working_channels |= 0x02;
    } else {
        data->nonworking_channels |= 0x02;
    }

    tas5414c_read(dev, TAS5414C_DIAGNOSTIC_REGISTER_2, &register_value);
    LOG_DBG("Diagnostic register 0x03, value is: 0x%02x", register_value);

    //check if there was any fault in the channel 3
    if ((register_value & 0x0f) == 0) {
        data->working_channels |= 0x04;
    } else {
        data->nonworking_channels |= 0x04;
    }

    //check if there was any fault in the channel 4
    if ((register_value & 0xf0) == 0) {
        data->working_channels |= 0x08;
    } else {
        data->nonworking_channels |= 0x08;
    }

    LOG_INF("Working channels: 0x%02x, nonworking channels: 0x%02x",
        data->working_channels, data->nonworking_channels);

    k_msleep(100);

    //CLIP_OTW pin does not report thermal foldback
    register_value = 0x0c;

    //set the switching frequency
    register_value |= config->pwmfreq;
    tas5414c_write(dev, TAS5414C_EXTERNAL_CONTROL_REGISTER_3, register_value);

    //Set the default gain for all channels
    //tas5414c_write(dev, TAS5414C_EXTERNAL_CONTROL_REGISTER_1, 0xaa);
    tas5414c_set_gain(dev, config->gain);

    //clear up the power-down faults by reading the fault registers
    tas5414c_read(dev, TAS5414C_FAULT_REGISTER_1, &register_value);
    LOG_DBG("Fault register 0x00, value is: 0x%02x", register_value);

    tas5414c_read(dev, TAS5414C_FAULT_REGISTER_2, &register_value);
    LOG_DBG("Fault register 0x01, value is: 0x%02x", register_value);

    k_msleep(100);

    //mute the channels
    tas5414c_stop_output(dev);

    //if auto start
    if (config->autostart) {
        tas5414c_start_output(dev);
    }

    tas5414c_register_error_interrupt(dev);

    return 0;
}

static const struct audio_codec_api tas5414c_api = {
    .start_output = tas5414c_start_output,
    .stop_output = tas5414c_stop_output,
    .set_property = tas5414c_set_property
};

#define TAS5414C_INIT(inst)                                                      \
    static struct tas5414c_data tas5414c_data_##inst = {};                       \
                                                                                 \
    static struct tas5414c_config tas5414c_config_##inst = {                     \
        .i2c = I2C_DT_SPEC_INST_GET(inst),                                       \
        .fault_gpio = GPIO_DT_SPEC_GET(DT_INST(inst, ti_tas5414c), fault_gpios), \
        .pwmfreq = DT_INST_PROP(inst, pwmfreq),                                  \
        .gain = DT_INST_PROP(inst, gain),                                        \
        .autostart = DT_INST_PROP(inst, autostart)                               \
    };                                                                           \
                                                                                 \
    DEVICE_DT_INST_DEFINE(inst, &tas5414c_init,                                  \
        NULL, &tas5414c_data_##inst,                                             \
        &tas5414c_config_##inst, POST_KERNEL,                                    \
        CONFIG_AUDIO_AMPLIFIER_INIT_PRIORITY, &tas5414c_api);

DT_INST_FOREACH_STATUS_OKAY(TAS5414C_INIT)
