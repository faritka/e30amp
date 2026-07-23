#include <AmpSettings.h>

LOG_MODULE_DECLARE(amp, LOG_LEVEL_DBG);

AmpSettings::AmpSettings()
{
    readGain();
}

/**
 @brief Reads switch pins to find out the current gain
 */ 
int AmpSettings::readGain()
{
    int ret = 0;
    const struct gpio_dt_spec gainCom = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), gaincom_gpios);
    const struct gpio_dt_spec gain12Pin = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), gain12_gpios);
    const struct gpio_dt_spec gain20Pin = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), gain20_gpios);
    const struct gpio_dt_spec gain26Pin = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), gain26_gpios);
    const struct gpio_dt_spec gain32Pin = GPIO_DT_SPEC_GET(DT_PATH(zephyr_user), gain32_gpios);

    LOG_DBG("Getting readGain from the switch");

    //first set HIGH the gaincom pin
    if (!device_is_ready(gainCom.port)) {
        LOG_ERR("Error: GPIO gainCom %s is not ready\n", gainCom.port->name);
        return 1;
    } else {    
        //active when the level is high
        ret = gpio_pin_configure_dt(&gainCom, GPIO_OUTPUT_HIGH);
        if (ret != 0) {
            LOG_ERR("Error %d: failed to configure %s pin %d\n",
                ret, gainCom.port->name, gainCom.pin);
            return ret;
        }
    }

    ret = gpio_pin_set_dt(&gainCom, 1);
    if (ret != 0) {
        LOG_ERR("Error %d: pin set gainCom %s pin %d\n",
            ret, gainCom.port->name, gainCom.pin);
        return ret;
    }

    k_msleep(10);

    //now read each pin and find out which one is active high
    if (readGainPin(&gain12Pin)) {
        this->ampGain = AmpSettings::gain12;
    } else if (readGainPin(&gain20Pin)) {
        this->ampGain = AmpSettings::gain20;
    } else if (readGainPin(&gain26Pin)) {
        this->ampGain = AmpSettings::gain26;
    } else if (readGainPin(&gain32Pin)) {
        this->ampGain = AmpSettings::gain32;
    }

    LOG_DBG("Amplifier gain: %d", this->ampGain);

    //disable the HIGH level on the gainCom pin
    ret = gpio_pin_set_dt(&gainCom, 0);
    if (ret != 0) {
        LOG_ERR("Error %d: pin set gainCom %s pin %d\n",
            ret, gainCom.port->name, gainCom.pin);
    }

    ret = gpio_pin_configure_dt(&gainCom, GPIO_INPUT);

    return ret;
}

uint8_t AmpSettings::readGainPin(const struct gpio_dt_spec *gpio)
{
    int ret = 0;
    int level = 0;

    LOG_DBG("Configure %s pin %d\n", gpio->port->name, gpio->pin);

    if (!device_is_ready(gpio->port)) {
        LOG_ERR("Error: GPIO %s is not ready\n", gpio->port->name);
        return 0;
    } else {    
        ret = gpio_pin_configure_dt(gpio, GPIO_INPUT | GPIO_PULL_DOWN | GPIO_ACTIVE_HIGH);
        if (ret != 0) {
            LOG_ERR("Error %d: failed to configure %s pin %d\n",
                ret, gpio->port->name, gpio->pin);
            return 0;
        }

        k_msleep(10);

        level = gpio_pin_get_dt(gpio);
        LOG_DBG("GPIO Level: %d", level);
    }

    return level;
}

int AmpSettings::setGain() 
{
    const struct device *amplifier = DEVICE_DT_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(ti_tas5414c));
    audio_property_value_t gainValue;
    gainValue.vol = this->ampGain;

    LOG_DBG("Setting the amplifier gain");

    if (amplifier == NULL) {
        LOG_ERR("Device TAS5414C not found. Cannot set its gain");
        return 1;
    }

    //sets the amplifier gain
    audio_codec_set_property(amplifier,
        AUDIO_PROPERTY_OUTPUT_VOLUME,
        AUDIO_CHANNEL_ALL,
        gainValue
    );

    return 0;
}

int AmpSettings::start() 
{
    const struct device *amplifier = DEVICE_DT_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(ti_tas5414c));

    LOG_DBG("Starting the amplifier");

    if (amplifier == NULL) {
        LOG_ERR("Device TAS5414C not found. Cannot start it");
        return 1;
    }

    //starts the amplifier through the driver
    audio_codec_start_output(amplifier);

    return 0;
}
