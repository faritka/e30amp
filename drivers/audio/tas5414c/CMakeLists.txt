# Copyright (c) 2021 Nordic Semiconductor ASA
# SPDX-License-Identifier: Apache-2.0

zephyr_library()
zephyr_library_sources(tas5414c.c)

zephyr_include_directories(
  ${ZEPHYR_E30AMP_MODULE_DIR}/app/include
)

