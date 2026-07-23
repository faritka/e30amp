/*
 * The class for the settings
 * 
 */
#ifndef __AMP_SETTINGS_H
#define __AMP_SETTINGS_H

#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/audio/codec.h>
#include <zephyr/logging/log.h>


class AmpSettings
{
    public:
        
        //amplifier gain 12 Db
        static const uint8_t gain12 = 0x0;
        //amplifier gain 20 Db
        static const uint8_t gain20 = 0x1;
        //amplifier gain 26 Db
        static const uint8_t gain26 = 0x2;
        //amplifier gain 32 Db
        static const uint8_t gain32 = 0x3;

        AmpSettings();

        //sets the amplifier gain
        int setGain(); 

        //starts the amplifier
        int start(); 

    private:
        //the gain value that was read from the switch
        int ampGain = 0x2;

        //reads the amplifier gain
        int readGain();

        //reads one of the gain setting pins
        uint8_t readGainPin(const struct gpio_dt_spec *gpio);

};

#endif

