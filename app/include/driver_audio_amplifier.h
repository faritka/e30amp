/*
 * Copyright (c) 2024 Farit
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Audio amplifier public API header file.
 */

#ifndef ZEPHYR_INCLUDE_DRIVERS_AUDIO_AMPLIFIER_H_
#define ZEPHYR_INCLUDE_DRIVERS_AUDIO_AMPLIFIER_H_

#include <zephyr/device.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Type definition of the function for starting to play audio
 */
typedef int (*audio_amplifier_api_start)(const struct device *dev);

/*
 * Type definition of the function for stopping to play audio
 */
typedef int (*audio_amplifier_api_stop)(const struct device *dev);

/*
 * Type definition of the function for setting the amplifier gain
 */
typedef int (*audio_amplifier_api_set_gain)(const struct device *dev, const uint8_t gain);


/*
 * Amplifier driver API
 *
 * This is the mandatory API any amplifier driver needs to expose.
 */
__subsystem struct audio_amplifier_driver_api {
    audio_amplifier_api_start start;
    audio_amplifier_api_stop stop;
    audio_amplifier_api_set_gain set_gain;
};

/**
 * @endcond
 */

/**
 * @brief Starts to play audio 
 *
 * @param dev         Pointer to the device structure for the driver instance
 *
 * @retval 0        On success.
 * @retval -EINVAL  If a parameter with an invalid value has been provided.
 */
static inline int audio_amplifier_start(const struct device *dev)
{
    const struct audio_amplifier_driver_api *api = (const struct audio_amplifier_driver_api *)dev->api;

    return api->start(dev);
}

/**
 * @brief Stops to play audio
 *
 * @param dev         Pointer to the device structure for the driver instance.
 *
 * @retval 0        On success.
 * @retval -EINVAL  If a parameter with an invalid value has been provided.
 */
static inline int audio_amplifier_stop(const struct device *dev)
{
    const struct audio_amplifier_driver_api *api = (const struct audio_amplifier_driver_api *)dev->api;

    return api->stop(dev);
}

/**
 * @brief Sets the audio amplifier gain
 *
 * @param dev         Pointer to the device structure for the driver instance.
 *
 * @retval 0        On success.
 * @retval -EINVAL  If a parameter with an invalid value has been provided.
 */
static inline int audio_amplifier_set_gain(const struct device *dev, const uint8_t gain)
{
    const struct audio_amplifier_driver_api *api = (const struct audio_amplifier_driver_api *)dev->api;

    return api->set_gain(dev, gain);
}


/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif  /* ZEPHYR_INCLUDE_DRIVERS_AUDIO_AMPLIFIER_H_ */
