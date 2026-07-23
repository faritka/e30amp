/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(amp, LOG_LEVEL_DBG);

#include <AmpSettings.h>

int main(void)
{
    LOG_INF("In the main thread");

    //sets the amplifier gain reading the switch
    AmpSettings amp;
    amp.setGain();
    amp.start();

    while (1) {
        k_sleep(K_FOREVER);
    }

}
