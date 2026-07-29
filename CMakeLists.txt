#
# Copyright (c) 2019 Nordic Semiconductor
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
#

cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(serial_lte_modem_3)

# NORDIC SDK APP START
target_sources(app PRIVATE src/main.c)
target_sources(app PRIVATE src/slm_util.c)
target_sources(app PRIVATE src/slm_settings.c)
target_sources(app PRIVATE src/slm_at_host.c)
target_sources(app PRIVATE src/slm_at_commands.c)
target_sources(app PRIVATE src/slm_at_socket.c)
target_sources(app PRIVATE src/slm_at_tcp_proxy.c)
target_sources(app PRIVATE src/slm_at_udp_proxy.c)
target_sources(app PRIVATE src/slm_at_icmp.c)
target_sources(app PRIVATE src/slm_at_fota.c)
target_sources(app PRIVATE src/slm_uart_handler.c)
target_sources(app PRIVATE src/at/at_command.c)
target_sources(app PRIVATE src/at/tiny_sscanf.c)
target_sources(app PRIVATE src/nbInit/nbInit.c)
target_sources(app PRIVATE src/flash/flash_eraseprogram.c)
target_sources(app PRIVATE src/main.c)
target_sources(app PRIVATE src/sht4x/sht4x.c)
target_sources(app PRIVATE src/I2C_A/I2C_A.c)
target_sources(app PRIVATE src/ndir/ndir.c)
target_sources(app PRIVATE src/spa06/spa06.c)
target_sources(app PRIVATE src/payload.c)
target_sources(app PRIVATE src/timer.c)
target_sources(app PRIVATE src/EPD/Display_EPD_W21.c)
target_sources(app PRIVATE src/EPD/Display_EPD_W21_spi.c)
target_sources(app PRIVATE src/GUI/GUI_Paint.c)
target_sources(app PRIVATE src/Fonts/font8.c)
target_sources(app PRIVATE src/Fonts/font12.c)
target_sources(app PRIVATE src/Fonts/font14.c)
target_sources(app PRIVATE src/Fonts/font16.c)
target_sources(app PRIVATE src/Fonts/font20.c)
target_sources(app PRIVATE src/Fonts/font24.c)
target_sources(app PRIVATE src/Fonts/font36.c)
target_sources(app PRIVATE src/Fonts/font48.c)
target_sources(app PRIVATE src/Fonts/font_picture.c)
target_sources(app PRIVATE src/EPD/Ap_29demo.c)

# NORDIC SDK APP END
target_sources_ifdef(CONFIG_SLM_SMS app PRIVATE src/slm_at_sms.c)
target_sources_ifdef(CONFIG_SLM_PPP app PRIVATE src/slm_ppp.c)
target_sources_ifdef(CONFIG_SLM_CMUX app PRIVATE src/slm_cmux.c)

add_subdirectory_ifdef(CONFIG_SLM_GNSS src/gnss)
add_subdirectory_ifdef(CONFIG_SLM_NRF_CLOUD src/nrfcloud)
add_subdirectory_ifdef(CONFIG_SLM_MQTTC src/mqtt_c)
add_subdirectory_ifdef(CONFIG_SLM_HTTPC src/http_c)
add_subdirectory_ifdef(CONFIG_SLM_TWI src/twi)
add_subdirectory_ifdef(CONFIG_SLM_GPIO src/gpio)
add_subdirectory_ifdef(CONFIG_SLM_CARRIER src/lwm2m_carrier)
add_subdirectory_ifdef(CONFIG_SLM_NATIVE_TLS src/nativetls)
if (CONFIG_SLM_FTPC OR CONFIG_SLM_TFTPC)
        add_subdirectory(src/ftp_c)
endif()

zephyr_include_directories(src)
