#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build a bounded 2.2.6.10 hybrid candidate with C boot providers.

The locked stock image remains the baseline. This deliberately nonidentical
source replacement is a simulator candidate, not a source-complete release.
"""
from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

from source_providers import functions, link_function

ROOT = Path(__file__).resolve().parents[2]
SOURCE = Path("g2/src/apollo-main/drivers/x-03-watchdog/watchdog_start.c")
PAYLOAD = "ota_s200_firmware_ota.bin"
STOCK_PAYLOAD_SHA256 = "36c5b0e499a68ac2493a497bdab9740fd3e7027730c26a9094eca47268a27863"
STOCK_BUNDLE_SHA256 = "f4dfb0b49ad3de3c2daf17f8a27a157c3dc98411d6a0d3ab2cfd0918f41b9afa"
ADDRESS = 0x4B29D8
LOAD_ADDRESS = 0x438000
WRAPPER_SIZE = 32
PROVIDER_SIZE = 32
ICACHE_SOURCE = Path("third-party/upstream/ambiqhal-apollo510/mcu/apollo510/hal/mcu/am_hal_cachectrl.c")
ICACHE_ADDRESS = 0x474EB4
ICACHE_PROVIDER_SIZE = 68
DELAY_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_context_children.c")
DELAY_ADDRESS = 0x4910F4
DELAY_PROVIDER_SIZE = 12
RESET_SOURCE = Path("g2/src/apollo-main/drivers/peripherals/ring-rtc/display_ring_rtc_snapshot.c")
RESET_ADDRESS = 0x4D3554
RESET_PROVIDER_SIZE = 96
WDT_SOURCE = Path("third-party/upstream/ambiqhal-apollo510/mcu/apollo510/hal/am_hal_wdt.c")
WDT_CONFIG_ADDRESS = 0x52A2D8
WDT_CONFIG_PROVIDER_SIZE = 80
WDT_START_ADDRESS = 0x52A32C
WDT_START_PROVIDER_SIZE = 72
WDT_STOP_ADDRESS = 0x52A38A
WDT_STOP_PROVIDER_SIZE = 66
WDT_RESTART_ADDRESS = 0x52A3DA
WDT_RESTART_PROVIDER_SIZE = 20
CLOCK_REQUEST_SOURCE = Path("g2/src/apollo-main/system/glue/clock_public_aliases.c")
CLOCK_REQUEST_ADDRESS = 0x4C44BC
CLOCK_REQUEST_PROVIDER_SIZE = 70
CLOCK_REQUEST_BINDINGS = {
    "audio_lfrc_request": 0x4C3BFC,
    "audio_xtal_ls_request": 0x4C3C60,
    "audio_xtal_request": 0x4C3D9E,
    "audio_ext_request": 0x4C3CD4,
    "audio_hfrc_request": 0x4C3F2A,
    "audio_hfrc2_request": 0x4C4086,
    "audio_syspll_request": 0x4C427E,
}
CLOCK_RELEASE_SOURCE = CLOCK_REQUEST_SOURCE
CLOCK_RELEASE_ADDRESS = 0x4C4530
CLOCK_RELEASE_PROVIDER_SIZE = 70
CLOCK_RELEASE_BINDINGS = {
    "audio_lfrc_release": 0x4C3C2E,
    "audio_xtal_ls_release": 0x4C3CA2,
    "audio_xtal_release": 0x4C3E9A,
    "audio_ext_release": 0x4C3D28,
    "audio_hfrc_release": 0x4C4016,
    "audio_hfrc2_release": 0x4C420C,
    "audio_syspll_release": 0x4C43EC,
}
CLOCK_RELEASE_ALL_SOURCE = Path("g2/src/apollo-main/hal/clkmgr-g2c/am_hal_clkmgr_g2.c")
CLOCK_RELEASE_ALL_ADDRESS = 0x4C45A4
CLOCK_RELEASE_ALL_PROVIDER_SIZE = 42
CLOCK_RELEASE_ALL_BINDINGS = {
    "audio_clock_user": 0x4C37A8,
    "audio_clock_release": CLOCK_RELEASE_ADDRESS,
}
CLOCK_USER_SOURCE = Path("g2/src/apollo-main/hal/clock/clock/clock-manager-ownership/ownership.c")
CLOCK_USER_ADDRESS = 0x4C37A8
CLOCK_USER_PROVIDER_SIZE = 32
CLOCK_USER_BINDINGS = {"g2_stock_ram_20073320": 0x20073320}
CLOCK_SET_SOURCE = CLOCK_USER_SOURCE
CLOCK_SET_ADDRESS = 0x4C37FE
CLOCK_SET_PROVIDER_SIZE = 84
CLOCK_SET_BINDINGS = CLOCK_USER_BINDINGS
CLOCK_BIT_COUNT_SOURCE = CLOCK_USER_SOURCE
CLOCK_BIT_COUNT_ADDRESS = 0x4C3750
CLOCK_BIT_COUNT_PROVIDER_SIZE = 40
CLOCK_ANY_SOURCE = CLOCK_USER_SOURCE
CLOCK_ANY_ADDRESS = 0x4C377A
CLOCK_ANY_PROVIDER_SIZE = 34
CLOCK_ANY_BINDINGS = CLOCK_USER_BINDINGS
CLOCK_COUNT_SOURCE = CLOCK_USER_SOURCE
CLOCK_COUNT_ADDRESS = 0x4C37CA
CLOCK_COUNT_PROVIDER_SIZE = 38
CLOCK_COUNT_BINDINGS = {**CLOCK_USER_BINDINGS, "audio_clock_bit_count": CLOCK_BIT_COUNT_ADDRESS}
XTAL_STATUS_SOURCE = CLOCK_USER_SOURCE
XTAL_STATUS_ADDRESS = 0x480C56
XTAL_STATUS_PROVIDER_SIZE = 30
XTAL_RELEASE_SOURCE = CLOCK_USER_SOURCE
XTAL_RELEASE_ADDRESS = 0x4C3E9A
XTAL_RELEASE_PROVIDER_SIZE = 88
XTAL_RELEASE_BINDINGS = {
    "audio_clock_any": CLOCK_ANY_ADDRESS,
    "audio_clock_set": CLOCK_SET_ADDRESS,
    "audio_clock_user": CLOCK_USER_ADDRESS,
    "g2_stock_ram_20074228": 0x20074228,
    "g2_stock_ram_20074f30": 0x20074F30,
    "stock_oscillator": 0x4809C4,
    "stock_save_irq": 0x473940,
}
XTAL_REQUEST_SOURCE = Path("g2/src/apollo-main/hal/clock/xtal-request/request.c")
XTAL_REQUEST_ADDRESS = 0x4C3D9E
XTAL_REQUEST_PROVIDER_SIZE = 246
XTAL_REQUEST_BINDINGS = {
    "audio_clock_set": CLOCK_SET_ADDRESS,
    "audio_clock_user": CLOCK_USER_ADDRESS,
    "audio_xtal_status": XTAL_STATUS_ADDRESS,
    "audio_xtal_wait": 0x4C3D70,
    "g2_stock_ram_200001c8": 0x200001C8,
    "g2_stock_ram_20074228": 0x20074228,
    "g2_stock_ram_20074f30": 0x20074F30,
    "stock_oscillator": 0x4809C4,
    "stock_save_irq": 0x473940,
}
CLOCK_COUNTER_WAIT_SOURCE = XTAL_REQUEST_SOURCE
CLOCK_COUNTER_WAIT_ADDRESS = 0x4C387E
CLOCK_COUNTER_WAIT_PROVIDER_SIZE = 32
CLOCK_COUNTER_WAIT_BINDINGS = {"stock_delay": 0x4807A0}
HFADJ_DISABLE_SOURCE = CLOCK_RELEASE_ALL_SOURCE
HFADJ_DISABLE_ADDRESS = 0x4C465C
HFADJ_DISABLE_PROVIDER_SIZE = 8
HFADJ_DISABLE_BINDINGS = {"audio_hfrc_config": 0x4C38A0}
HF2ADJ_DISABLE_SOURCE = HFADJ_DISABLE_SOURCE
HF2ADJ_DISABLE_ADDRESS = 0x4C46B4
HF2ADJ_DISABLE_PROVIDER_SIZE = 8
HF2ADJ_DISABLE_BINDINGS = {"audio_hfrc2_config": 0x4C399E}
HFADJ_APPLY_SOURCE = HFADJ_DISABLE_SOURCE
HFADJ_APPLY_ADDRESS = 0x4C45FC
HFADJ_APPLY_PROVIDER_SIZE = 84
HFADJ_APPLY_BINDINGS = {"g2_stock_ram_200001c8": 0x200001C8,
                        "audio_hfrc_config": 0x4C38A0}
HF2ADJ_APPLY_SOURCE = HFADJ_APPLY_SOURCE
HF2ADJ_APPLY_ADDRESS = 0x4C4668
HF2ADJ_APPLY_PROVIDER_SIZE = 12
HF2ADJ_APPLY_BINDINGS = {"audio_hfrc2_config": 0x4C399E}
CLOCK_CONFIG_SOURCE = Path("g2/src/apollo-main/hal/clock/clock/clock-driver-config/config.c")
CLOCK_CONFIG_ADDRESS = 0x4C446C
CLOCK_CONFIG_PROVIDER_SIZE = 34
CLOCK_CONFIG_BINDINGS = {"audio_hfrc_config": 0x4C38A0,
                         "audio_hfrc2_config": 0x4C399E,
                         "audio_syspll_config": 0x4C3B44}
LFRC_REQUEST_SOURCE = Path("g2/src/apollo-main/hal/clock/clock/clock-public-dispatch/dispatch.c")
LFRC_REQUEST_ADDRESS = 0x4C3BFC
LFRC_REQUEST_PROVIDER_SIZE = 44
LFRC_REQUEST_BINDINGS = {"audio_clock_user": 0x4C37A8,
                         "stock_save_irq": 0x473940,
                         "audio_clock_set": 0x4C37FE}
LFRC_RELEASE_SOURCE = LFRC_REQUEST_SOURCE
LFRC_RELEASE_ADDRESS = 0x4C3C2E
LFRC_RELEASE_PROVIDER_SIZE = 38
LFRC_RELEASE_BINDINGS = LFRC_REQUEST_BINDINGS
XTAL_LS_REQUEST_SOURCE = LFRC_REQUEST_SOURCE
XTAL_LS_REQUEST_ADDRESS = 0x4C3C60
XTAL_LS_REQUEST_PROVIDER_SIZE = 56
XTAL_LS_REQUEST_BINDINGS = {**LFRC_REQUEST_BINDINGS,
                            "g2_stock_ram_200001c8": 0x200001C8}
XTAL_LS_RELEASE_SOURCE = LFRC_RELEASE_SOURCE
XTAL_LS_RELEASE_ADDRESS = 0x4C3CA2
XTAL_LS_RELEASE_PROVIDER_SIZE = 38
XTAL_LS_RELEASE_BINDINGS = LFRC_RELEASE_BINDINGS
EXT_REQUEST_SOURCE = Path("g2/src/apollo-main/hal/clock/clock/clock-leaf-providers/providers.c")
EXT_REQUEST_ADDRESS = 0x4C3CD4
EXT_REQUEST_PROVIDER_SIZE = 64
EXT_REQUEST_BINDINGS = {"g2_stock_ram_200001c8": 0x200001C8,
                        "audio_clock_user": 0x4C37A8,
                        "stock_save_irq": 0x473940,
                        "audio_gpio_pin_set": 0x480F0C,
                        "audio_clock_set": 0x4C37FE}
EXT_RELEASE_SOURCE = EXT_REQUEST_SOURCE
EXT_RELEASE_ADDRESS = 0x4C3D28
EXT_RELEASE_PROVIDER_SIZE = 64
EXT_RELEASE_BINDINGS = {"audio_clock_user": 0x4C37A8,
                        "stock_save_irq": 0x473940,
                        "audio_clock_set": 0x4C37FE,
                        "audio_clock_any": 0x4C377A,
                        "audio_gpio_pin_set": 0x480F0C}
HFRC_RELEASE_SOURCE = Path("g2/src/apollo-main/hal/clock/hfrc-syspll/clocks.c")
HFRC_RELEASE_ADDRESS = 0x4C4016
HFRC_RELEASE_PROVIDER_SIZE = 56
HFRC_RELEASE_BINDINGS = {"audio_clock_user": 0x4C37A8,
                         "stock_save_irq": 0x473940,
                         "audio_clock_set": 0x4C37FE,
                         "audio_clock_any": 0x4C377A,
                         "stock_hfrc_force": 0x4D391E}
HFRC2_RELEASE_SOURCE = HFRC_RELEASE_SOURCE
HFRC2_RELEASE_ADDRESS = 0x4C420C
HFRC2_RELEASE_PROVIDER_SIZE = 100
HFRC2_RELEASE_BINDINGS = {"audio_clock_user": 0x4C37A8,
                          "stock_save_irq": 0x473940,
                          "audio_clock_set": 0x4C37FE,
                          "audio_clock_any": 0x4C377A,
                          "g2_stock_ram_20074228": 0x20074228,
                          "g2_stock_ram_20074f30": 0x20074F30,
                          "stock_hfrc2_disable": 0x4D39E4,
                          "audio_xtal_release": 0x4C3E9A,
                          "stock_ext_release": 0x4C3D28,
                          "stock_hfrc2_force": 0x4D3952}
SYSPLL_RELEASE_SOURCE = HFRC_RELEASE_SOURCE
SYSPLL_RELEASE_ADDRESS = 0x4C43EC
SYSPLL_RELEASE_PROVIDER_SIZE = 106
SYSPLL_RELEASE_BINDINGS = {"audio_clock_user": 0x4C37A8,
                           "stock_save_irq": 0x473940,
                           "audio_clock_set": 0x4C37FE,
                           "audio_clock_any": 0x4C377A,
                           "g2_stock_ram_20073f30": 0x20073F30,
                           "g2_stock_ram_20074228": 0x20074228,
                           "g2_stock_ram_20074f30": 0x20074F30,
                           "stock_pll_disable": 0x539A10,
                           "stock_pll_deinit": 0x539944,
                           "audio_xtal_release": 0x4C3E9A,
                           "stock_ext_release": 0x4C3D28}
AUDIO_CLOCK_STOP_SOURCE = Path("g2/src/apollo-main/hal/clock/audio-clock-stop/stop.c")
AUDIO_CLOCK_STOP_ADDRESS = 0x4C3138
AUDIO_CLOCK_STOP_PROVIDER_SIZE = 104
AUDIO_CLOCK_STOP_BINDINGS = {"g2_audio_clock_pin_config": 0x78EE48,
                             "g2_codec_pin_function": 0x480F0C}
PDM_CLOCK_ENABLE_SOURCE = Path("g2/src/apollo-main/drivers/codec-host/codec-pdm/codec-pdm-clock/clock.c")
PDM_CLOCK_ENABLE_ADDRESS = 0x4C31D8
PDM_CLOCK_ENABLE_PROVIDER_SIZE = 36
PDM_CLOCK_ENABLE_BINDINGS = {"g2_pdm_clock_pin_50": 0x2007421C,
                             "g2_pdm_clock_pin_51": 0x20074220,
                             "g2_codec_pin_function": 0x480F0C}
I2S_CLOCK_ENABLE_SOURCE = Path("g2/src/apollo-main/drivers/codec-host/codec-i2s/codec-i2s-clock-enable/enable.c")
I2S_CLOCK_ENABLE_ADDRESS = 0x4C3074
I2S_CLOCK_ENABLE_PROVIDER_SIZE = 180
I2S_CLOCK_ENABLE_BINDINGS = {"g2_codec_clock_pin_0a": 0x20000114,
                             "g2_codec_clock_pin_0b": 0x2000011C,
                             "g2_codec_clock_pin_0c": 0x20000120,
                             "g2_codec_clock_pin_0d": 0x20000118,
                             "g2_codec_clock_pin_1a": 0x20000124,
                             "g2_codec_clock_pin_1b": 0x20000130,
                             "g2_codec_clock_pin_1c": 0x20000134,
                             "g2_codec_clock_pin_1d": 0x20000128,
                             "g2_codec_clock_pin_1e": 0x2000012C,
                             "g2_codec_pin_function": 0x480F0C}
PDM_CLOCK_DISABLE_SOURCE = Path("g2/src/apollo-main/drivers/codec-host/C1-bsp-pdm/am_bsp_pdm_pins.c")
PDM_CLOCK_DISABLE_ADDRESS = 0x4C3204
PDM_CLOCK_DISABLE_PROVIDER_SIZE = 32
PDM_CLOCK_DISABLE_BINDINGS = {"g2_audio_clock_pin_config": 0x78EE48,
                              "am_hal_gpio_pinconfig_480f0c": 0x480F0C}
CODEC_PIN_WRITE_SOURCE = Path("g2/src/apollo-main/drivers/codec-host/codec-gpio-selector/gpio.c")
CODEC_PIN_WRITE_ADDRESS = 0x53A5BE
CODEC_PIN_WRITE_PROVIDER_SIZE = 24
CODEC_PIN_WRITE_BINDINGS = {"g2_gpio_hal_write": 0x480FD6}
CODEC_GPIO_SELECTOR_SOURCE = CODEC_PIN_WRITE_SOURCE
CODEC_GPIO_SELECTOR_ADDRESS = 0x509024
CODEC_GPIO_SELECTOR_PROVIDER_SIZE = 150
CODEC_GPIO_SELECTOR_BINDINGS = {"g2_codec_pin_write": 0x53A5BE,
                                "g2_codec_shared_enable_mask": 0x2007436C,
                                "g2_gpio_critical_save": 0x473940}
GPIO_INPUT_SOURCE = Path("g2/src/apollo-main/hal/a-46-hal-gpio/hal_gpio.c")
GPIO_INPUT_ADDRESS = 0x53A590
GPIO_INPUT_PROVIDER_SIZE = 44
GPIO_INPUT_BINDINGS = {"audio_uart_pin_read": 0x480F8A}
NVIC_HELPERS = (("nvic_enable_irq_53a414", 0x53A414, 28),
                ("nvic_set_priority_53a430", 0x53A430, 36))
GPIO_TABLE_ADDRESS = 0x53A454
GPIO_TABLE_PROVIDER_SIZE = 256
GPIO_TABLE_BINDINGS = {"am_hal_gpio_pinconfig_480f0c": 0x480F0C,
                       "g2_gpio_hal_write": 0x480FD6,
                       "audio_uart_lv_memzero_48949c": 0x48949C,
                       "am_hal_gpio_interrupt_status_get_4812f6": 0x4812F6,
                       "am_hal_gpio_interrupt_clear_481468": 0x481468,
                       "audio_ble_hci_radio_register_48162c": 0x48162C,
                       "audio_ble_hci_radio_pin_mask_4810b0": 0x4810B0,
                       "nvic_set_priority_53a430": 0x53A430,
                       "nvic_enable_irq_53a414": 0x53A414,
                       "g2_gpio_pincfg_disabled": 0x78F100,
                       "g2_gpio_bank_irq_78d6cc": 0x78D6CC,
                       "g2_gpio_pincfg_input": 0x78F0FC,
                       "g2_gpio_pincfg_output": 0x78F0F8}
GPIO_BANK_ISRS = (("am_gpio0_001f_isr_53a5e0", 0x53A5E0),
                  ("am_gpio0_203f_isr_53a606", 0x53A606),
                  ("am_gpio0_405f_isr_53a62c", 0x53A62C))
GPIO_BANK_ISR_PROVIDER_SIZE = 32
GPIO_BANK_ISR_BINDINGS = {"am_hal_gpio_interrupt_irq_status_get_481574": 0x481574,
                          "am_hal_gpio_interrupt_irq_clear_4815f2": 0x4815F2,
                          "am_hal_gpio_interrupt_service_4816c6": 0x4816C6}
GPIO_IRQ59_SOURCE = Path("g2/src/apollo-main/runtime/g2c-gnu/g2c_vectors.c")
GPIO_IRQ59_ADDRESS = 0x4B80BE
GPIO_IRQ59_PROVIDER_SIZE = 44
GPIO_IRQ59_BINDINGS = {"am_hal_gpio_interrupt_status_get_4812f6": 0x4812F6,
                       **GPIO_BANK_ISR_BINDINGS}
GPIO_SERVICE_SOURCE = Path("third-party/upstream/ambiqhal-apollo510/mcu/apollo510/hal/am_hal_gpio.c")
GPIO_SERVICE_ADDRESS = 0x4816C6
GPIO_SERVICE_PROVIDER_SIZE = 104
GPIO_SERVICE_BINDINGS = {".bss.gpio_ppfnHandlers": 0x20068228,
                         ".bss.gpio_pppvIrqArgs": 0x20068928}
GPIO_IRQ_CLEAR_ADDRESS = 0x4815F2
GPIO_IRQ_CLEAR_PROVIDER_SIZE = 46
GPIO_IRQ_STATUS_ADDRESS = 0x481574
GPIO_IRQ_STATUS_PROVIDER_SIZE = 76
GPIO_IRQ_STATUS_SOURCE = Path("g2/src/apollo-main/hal/a-46-hal-gpio/gpio_irq_status.c")
GPIO_ALL_STATUS_ADDRESS = 0x4812F6
GPIO_ALL_STATUS_PROVIDER_SIZE = 70
GPIO_ALL_STATUS_SOURCE = Path("g2/src/apollo-main/hal/a-46-hal-gpio/gpio_status.c")
GPIO_ALL_CLEAR_ADDRESS = 0x481468
GPIO_ALL_CLEAR_PROVIDER_SIZE = 108
GPIO_ALL_CLEAR_SOURCE = Path("g2/src/apollo-main/hal/a-46-hal-gpio/gpio_clear.c")
GPIO_REGISTER_ADDRESS = 0x48162C
GPIO_REGISTER_PROVIDER_SIZE = 122
GPIO_STATE_READ_ADDRESS = 0x480F8A
GPIO_STATE_READ_PROVIDER_SIZE = 68
GPIO_STATE_WRITE_ADDRESS = 0x480FD6
GPIO_STATE_WRITE_PROVIDER_SIZE = 108
GPIO_STATE_WRITE_SOURCE = Path("g2/src/apollo-main/hal/a-46-hal-gpio/gpio_state_write.c")
GPIO_PINCONFIG_ADDRESS = 0x480F0C
GPIO_PINCONFIG_PROVIDER_SIZE = 116
GPIO_PINCONFIG_SOURCE = Path("g2/src/apollo-main/hal/a-46-hal-gpio/gpio_pinconfig.c")
GPIO_PINCONFIG_BINDINGS = {"g_gpio_ds_ext": 0x768BA8, "g_gpio_ds_capable": 0x768BC4}
GPIO_INTERRUPT_CONTROL_ADDRESS = 0x4810B0
GPIO_INTERRUPT_CONTROL_PROVIDER_SIZE = 212
GPIO_INTERRUPT_CONTROL_SOURCE = Path("g2/src/apollo-main/hal/a-46-hal-gpio/gpio_interrupt_control.c")
IOM_IRQ_SOURCE = Path("g2/src/apollo-main/hal/iom/am_hal_iom_interrupt.c")
IOM_IRQ_HELPERS = (
    ("am_hal_iom_interrupt_enable_55c498", 0x55C498, 52, 56, 44),
    ("am_hal_iom_interrupt_status_get_55c4d0", 0x55C4D0, 64, 68, 56),
    ("am_hal_iom_interrupt_clear_55c518", 0x55C518, 44, 46, 36),
)
IOM_CQ_INIT_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_stack_start_children.c")
IOM_CQ_OPTION_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_option_children.c")
IOM_CQ_HELPERS = (
    ("audio_ble_vendor_stack_dma_prepare_55c0dc", IOM_CQ_INIT_SOURCE,
     0x55C0DC, 62, 62, "audio_ble_vendor_dma_queue_538d58", 0x538D58),
    ("audio_ble_vendor_option_before_store_55c13a", IOM_CQ_OPTION_SOURCE,
     0x55C13A, 34, 46, "audio_ble_vendor_dma_release_538e3c", 0x538E3C),
    ("audio_ble_vendor_option_after_load_55c168", IOM_CQ_OPTION_SOURCE,
     0x55C168, 8, 12, "audio_ble_vendor_dma_resume_538e8c", 0x538E8C),
)
IOM_PROGRAM_DMA_ADDRESS = 0x55C174
IOM_PROGRAM_DMA_PROVIDER_SIZE = 84
IOM_PROGRAM_DMA_STOCK_SPAN = 108
IOM_PROGRAM_DMA_SYMBOL = "am_hal_iom_program_dma_55c174"
IOM_SERVICE_ADDRESS = 0x55C558
IOM_SERVICE_PROVIDER_SIZE = 544
IOM_SERVICE_STOCK_SPAN = 648
IOM_SERVICE_SYMBOL = "am_hal_iom_interrupt_service_55c558"
IOM_SERVICE_BINDINGS = {
    "audio_ble_vendor_finish_55bd70": 0x55BD70,
    "audio_ble_vendor_recover_55bdac": 0x55BDAC,
    IOM_PROGRAM_DMA_SYMBOL: IOM_PROGRAM_DMA_ADDRESS,
    "display_driver_uled_mspi_queue_snapshot_53901a": 0x53901A,
    "display_driver_uled_mspi_queue_release_5390fc": 0x5390FC,
    "audio_ble_vendor_option_before_store_55c13a": 0x55C13A,
    "audio_ble_vendor_option_after_load_55c168": 0x55C168,
}
IOM_DISABLE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_stack_open_stop.c")
IOM_DISABLE_ADDRESS = 0x55C430
IOM_DISABLE_PROVIDER_SIZE = 96
IOM_DISABLE_STOCK_SPAN = 104
IOM_DISABLE_SYMBOL = "audio_ble_hci_radio_stack_stop_55c430"
IOM_DISABLE_BINDINGS = {"audio_ble_vendor_stack_stop_hal_55c11a": 0x55C11A}
IOM_LIFECYCLE_HELPERS = (
    ("audio_ble_hci_radio_stack_reset_55c286",
     Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_reset_mask.c"),
     0x55C286, 52, 54, "gcc-os",
     {"audio_ble_hci_radio_stack_stop_55c430": 0x55C430}),
    ("audio_ble_radio_stack_open_55c2bc", IOM_DISABLE_SOURCE,
     0x55C2BC, 78, 114, "clang-o2",
     {"audio_ble_vendor_stack_rows_2003b558": 0x2003B558}),
    ("audio_ble_radio_stack_start_55c32e",
     Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_stack_start.c"),
     0x55C32E, 234, 258, "gcc-os",
     {"audio_ble_vendor_stack_start_guard_55bd2e": 0x55BD2E,
      "audio_ble_vendor_stack_dma_prepare_55c0dc": 0x55C0DC,
      "audio_ble_vendor_wait_480826": 0x480826}),
)
IOM_TRANSFER_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_transfer_children.c")
IOM_TRANSFER_HELPERS = (
    ("audio_ble_vendor_transfer_guard_55c1e0", 0x55C1E0, 124, 166, "gcc-os"),
    ("audio_ble_vendor_transfer_encode_55bce8", 0x55BCE8, 64, 70, "clang-o2"),
)
IOM_CONTROL_HELPERS = (
    ("audio_ble_vendor_stack_start_guard_55bd2e",
     Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_stack_start_children.c"),
     0x55BD2E, 46, 66, "gcc-os"),
    ("audio_ble_vendor_finish_55bd70",
     Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_wait_finish.c"),
     0x55BD70, 58, 60, "clang-o2"),
)
IOM_CQ_RESET_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_stop_hal.c")
IOM_CQ_RESET_SYMBOL = "audio_ble_vendor_stack_stop_hal_55c11a"
IOM_CQ_RESET_ADDRESS = 0x55C11A
IOM_CQ_RESET_SIZE = 26
IOM_CQ_RESET_SPAN = 32
IOM_CQ_RESET_BINDINGS = {"audio_ble_vendor_dma_close_53909a": 0x53909A}
IOM_DIVIDER_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_divider.c")
IOM_DIVIDER_FUNCTIONS = (
    ("audio_ble_vendor_divider_frequency_55bf1c", 0x55BF1C, 48, 52, {}),
    ("audio_ble_vendor_divider_is_power2_55bf50", 0x55BF50, 16, 20, {}),
    ("audio_ble_vendor_clock_divider_55bf64", 0x55BF64, 328, 376,
     {"audio_ble_vendor_divider_frequency_55bf1c": 0x55BF1C}),
)
IOM_RECOVER_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_recover.c")
IOM_RECOVER_SYMBOL = "audio_ble_vendor_recover_55bdac"
IOM_RECOVER_ADDRESS = 0x55BDAC
IOM_RECOVER_SIZE = 252
IOM_RECOVER_SPAN = 368
IOM_RECOVER_BINDINGS = {"audio_ble_vendor_yield_4807a0": 0x4807A0}
IOM_RADIO_CONFIG_FUNCTIONS = (
    ("audio_ble_radio_stack_config_55ca94",
     Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_stack_config.c"),
     0x55CA94, 336, 380, 288,
     {"audio_ble_vendor_clock_divider_55bf64": 0x55BF64}),
    ("audio_ble_radio_stack_option_55c7e8",
     Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_stack_option.c"),
     0x55C7E8, 480, 684, 472,
     {"audio_ble_vendor_irq_off_47f5b8": 0x47F5B8,
      "audio_ble_vendor_option_before_store_55c13a": 0x55C13A,
      "audio_ble_vendor_wait_480826": 0x480826,
      "audio_ble_vendor_irq_disable_4c44bc": 0x4C44BC,
      "audio_ble_vendor_option_after_load_55c168": 0x55C168,
      "audio_ble_vendor_irq_on_47f7ae": 0x47F7AE,
      "audio_ble_vendor_irq_enable_4c4530": 0x4C4530}),
)
IOM_TRANSFER_LOOP_FUNCTIONS = (
    ("audio_ble_vendor_receive_55cc1c",
     Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_receive.c"),
     0x55CC1C, 632, 786, 620),
    ("audio_ble_vendor_send_55cf40",
     Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_vendor_send.c"),
     0x55CF40, 600, 774, 588),
)
IOM_TRANSFER_LOOP_BINDINGS = {
    "audio_ble_vendor_transfer_guard_55c1e0": 0x55C1E0,
    "audio_ble_vendor_wait_480826": 0x480826,
    "audio_ble_vendor_transfer_encode_55bce8": 0x55BCE8,
    "audio_ble_vendor_yield_4807a0": 0x4807A0,
    "audio_ble_vendor_finish_55bd70": 0x55BD70,
    "audio_ble_vendor_recover_55bdac": 0x55BDAC,
}
RADIO_PLATFORM_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_context.c")
RADIO_PLATFORM_SYMBOL = "audio_ble_radio_platform_init_52dc40"
RADIO_PLATFORM_ADDRESS = 0x52DC40
RADIO_PLATFORM_SIZE = 88
RADIO_PLATFORM_BINDINGS = {
    "g2_codec_pin_function": 0x480F0D,
    "audio_ble_hci_radio_platform_pin_200001b0": 0x200001B0,
    "g2_gpio_hal_write": 0x480FD7,
}
RADIO_CONTEXT_SYMBOL = "audio_ble_radio_context_init_52e0a2"
RADIO_CONTEXT_ADDRESS = 0x52E0A2
RADIO_CONTEXT_SIZE = 44
RADIO_CONTEXT_SPAN = 48
RADIO_CONTEXT_BINDINGS = {
    "audio_ble_hci_radio_stack_stop_55c430": 0x55C430,
    "audio_ble_radio_stack_option_55c7e8": 0x55C7E8,
}
RADIO_ACQUIRE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_acquire.c")
RADIO_ACQUIRE_SYMBOL = "audio_ble_hci_radio_acquire_52dd94"
RADIO_ACQUIRE_ADDRESS = 0x52DD94
RADIO_ACQUIRE_SIZE = 268
RADIO_ACQUIRE_SPAN = 338
RADIO_ACQUIRE_BINDINGS = {
    "audio_ble_radio_power_config_4c2b68": 0x4C2B68,
    "audio_ble_radio_platform_init_52dc40": 0x52DC40,
    "audio_ble_radio_stack_open_55c2bc": 0x55C2BC,
    "audio_ble_radio_stack_option_55c7e8": 0x55C7E8,
    "audio_ble_radio_stack_config_55ca94": 0x55CA94,
    "audio_ble_radio_stack_start_55c32e": 0x55C32E,
    "audio_ble_radio_context_init_52e0a2": 0x52E0A2,
    "audio_ble_radio_context_check_52e4b4": 0x52E4B4,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "am_devices_em9305_crystal_trim_set": 0x52F0F8,
    "audio_ble_radio_read_revision_52eeea": 0x52EEEA,
    "audio_ble_radio_dispatch_set_52edd8": 0x52EDD8,
    "audio_ble_hci_radio_resource_state_20073dc4": 0x20073DC4,
    "audio_ble_hci_radio_resource_config_200001b4": 0x200001B4,
    "audio_ble_hci_radio_resource_log_768a90": 0x768A90,
    "audio_ble_hci_radio_resource_log5_77d90c": 0x77D90C,
    "audio_ble_hci_radio_revision_word_20074224": 0x20074224,
    "audio_ble_hci_radio_resource_revision_log_768aac": 0x768AAC,
}
RADIO_RESET_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_children.c")
RADIO_RESET_SYMBOL = "audio_ble_hci_radio_reset_52df12"
RADIO_RESET_ADDRESS = 0x52DF12
RADIO_RESET_SIZE = 58
RADIO_RESET_SPAN = 62
RADIO_RESET_BINDINGS = {
    "audio_ble_hci_radio_mask_4c2e30": 0x4C2E30,
    "audio_ble_hci_radio_stack_stop_55c430": 0x55C430,
    "audio_ble_radio_stack_option_55c7e8": 0x55C7E8,
    "audio_ble_hci_radio_stack_reset_55c286": 0x55C286,
}
RADIO_ALT_MODE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_alt_mode.c")
RADIO_ALT_MODE_SYMBOL = "audio_ble_radio_alt_mode_52dd24"
RADIO_ALT_MODE_ADDRESS = 0x52DD24
RADIO_ALT_MODE_SIZE = 52
RADIO_ALT_MODE_BINDINGS = {
    "g2_codec_pin_function": 0x480F0D,
    "g2_gpio_hal_write": 0x480FD6,
}
RADIO_SWITCH_SYMBOL = "audio_ble_hci_radio_switch_52eece"
RADIO_SWITCH_ADDRESS = 0x52EECE
RADIO_SWITCH_SIZE = 12
RADIO_SWITCH_SPAN = 28
RADIO_SWITCH_BINDINGS = {"g2_gpio_hal_write": 0x480FD6}
RADIO_SERIAL_BYTES_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_serial_children.c")
RADIO_SERIAL_BYTE_FUNCTIONS = (
    ("audio_ble_radio_serial_put_52dc98", 0x52DC98, 48, 70,
     [{"start": 0, "end": 44, "kind": "code"},
      {"start": 44, "end": 48, "kind": "data"}], "-Oz", False),
    ("audio_ble_radio_serial_get_52dcde", 0x52DCDE, 42, 62,
     [{"start": 0, "end": 42, "kind": "code"}], "-Os", True),
)
RADIO_SELECT_SYMBOL = "audio_ble_radio_begin_select_52e072"
RADIO_SELECT_ADDRESS = 0x52E072
RADIO_SELECT_SIZE = 42
RADIO_SELECT_SPAN = 48
RADIO_SELECT_BINDINGS = {
    "audio_ble_radio_stack_option_55c7e8": 0x55C7E8,
    "audio_ble_radio_stack_start_55c32e": 0x55C32E,
}
RADIO_TX_SPACE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_tx_space.c")
RADIO_TX_SPACE_SYMBOL = "audio_ble_radio_tx_space_52df50"
RADIO_TX_SPACE_ADDRESS = 0x52DF50
RADIO_TX_SPACE_SIZE = 224
RADIO_TX_SPACE_SPAN = 264
RADIO_TX_SPACE_BINDINGS = {
    "g2_gpio_hal_write": 0x480FD6,
    "audio_ble_hci_boot_delay_491102": 0x491102,
    "audio_ble_radio_io_mode_52dd1c": 0x52DD1C,
    "audio_ble_radio_serial_put_52dc98": 0x52DC98,
    "audio_ble_radio_serial_get_52dcde": 0x52DCDE,
    "audio_ble_vendor_send_55cf40": 0x55CF40,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_hci_radio_dispatch_cell_20074f4f": 0x20074F4F,
    "audio_ble_radio_tx_space_log_6ff930": 0x6FF930,
}
RADIO_EXCHANGE_BEGIN_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_exchange_begin.c")
RADIO_EXCHANGE_BEGIN_SYMBOL = "audio_ble_radio_exchange_begin_52e0d2"
RADIO_EXCHANGE_BEGIN_ADDRESS = 0x52E0D2
RADIO_EXCHANGE_BEGIN_SIZE = 232
RADIO_EXCHANGE_BEGIN_SPAN = 280
RADIO_EXCHANGE_BEGIN_BINDINGS = {
    "audio_ble_radio_begin_select_52e072": 0x52E072,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_tx_space_52df50": 0x52DF50,
    "__aeabi_memcpy": 0x439BE4,
    "audio_ble_radio_io_mode_52dd1c": 0x52DD1C,
    "audio_ble_radio_serial_put_52dc98": 0x52DC98,
    "audio_ble_vendor_send_55cf40": 0x55CF40,
    "audio_ble_radio_tx_release_52e058": 0x52E058,
    "audio_ble_radio_context_init_52e0a2": 0x52E0A2,
    "audio_ble_radio_send_log_71b740": 0x71B740,
    "audio_ble_radio_send_oversize_log_730e54": 0x730E54,
}
RADIO_CONTEXT_CHECK_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_context_check.c")
RADIO_CONTEXT_CHECK_SYMBOL = "audio_ble_radio_context_check_52e4b4"
RADIO_CONTEXT_CHECK_ADDRESS = 0x52E4B4
RADIO_CONTEXT_CHECK_SIZE = 216
RADIO_CONTEXT_CHECK_SPAN = 282
RADIO_CONTEXT_CHECK_BINDINGS = {
    "audio_ble_hci_boot_delay_491102": 0x491102,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_hci_radio_detect_bytes_log_711d58": 0x711D58,
    "audio_ble_hci_radio_detect_log_774b04": 0x774B04,
    "audio_ble_hci_radio_detect_mismatch_log_7515cc": 0x7515CC,
    "audio_ble_hci_radio_detect_word_20074228": 0x20074228,
    "audio_ble_hci_radio_reset_4910f4": 0x4910F4,
    "audio_ble_radio_context_setup_52e49a": 0x52E49A,
    "audio_ble_radio_exchange_receive_52e1ea": 0x52E1EA,
    "g2_gpio_hal_write": 0x480FD6,
}
RADIO_CONTEXT_SETUP_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_context_children.c")
RADIO_CONTEXT_SETUP_SYMBOL = "audio_ble_radio_context_setup_52e49a"
RADIO_CONTEXT_SETUP_ADDRESS = 0x52E49A
RADIO_CONTEXT_SETUP_SIZE = 16
RADIO_CONTEXT_SETUP_SPAN = 26
RADIO_CONTEXT_SETUP_BINDINGS = {"g2_codec_pin_function": 0x480F0D}
RADIO_RESET_WAIT_SOURCE = RADIO_CONTEXT_SETUP_SOURCE
RADIO_RESET_WAIT_SYMBOL = "audio_ble_hci_radio_reset_4910f4"
RADIO_RESET_WAIT_ADDRESS = 0x4910F4
RADIO_RESET_WAIT_SIZE = 10
RADIO_RESET_WAIT_SPAN = 14
RADIO_RESET_WAIT_BINDINGS = {"audio_ble_vendor_yield_4807a0": 0x4807A0}
RADIO_RECOVER_PULSE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_recover_pulse.c")
RADIO_RECOVER_PULSE_SYMBOL = "audio_ble_radio_wait_pulse_52e854"
RADIO_RECOVER_PULSE_ADDRESS = 0x52E854
RADIO_RECOVER_PULSE_SIZE = 70
RADIO_RECOVER_PULSE_SPAN = 80
RADIO_RECOVER_PULSE_BINDINGS = {
    "audio_ble_hci_boot_delay_491102": 0x491102,
    "g2_codec_pin_function": 0x480F0D,
    "g2_gpio_hal_write": 0x480FD6,
}
RADIO_PIN_RESET_SOURCE = RADIO_RECOVER_PULSE_SOURCE
RADIO_PIN_RESET_SYMBOL = "audio_ble_hci_radio_reset_52e8a4"
RADIO_PIN_RESET_ADDRESS = 0x52E8A4
RADIO_PIN_RESET_SIZE = 26
RADIO_PIN_RESET_SPAN = 26
RADIO_PIN_RESET_BINDINGS = {
    "audio_ble_hci_radio_reset_4910f4": 0x4910F4,
    "g2_gpio_hal_write": 0x480FD6,
}
RADIO_EXCHANGE_RECEIVE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_exchange_receive.c")
RADIO_EXCHANGE_RECEIVE_SYMBOL = "audio_ble_radio_exchange_receive_52e1ea"
RADIO_EXCHANGE_RECEIVE_ADDRESS = 0x52E1EA
RADIO_EXCHANGE_RECEIVE_SIZE = 592
RADIO_EXCHANGE_RECEIVE_SPAN = 688
RADIO_EXCHANGE_RECEIVE_BINDINGS = {
    "audio_ble_hci_radio_dispatch_cell_20074f4f": 0x20074F4F,
    "audio_ble_radio_busy_log_768ae4": 0x768AE4,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_begin_select_52e072": 0x52E072,
    "audio_ble_radio_io_mode_52dd1c": 0x52DD1C,
    "g2_gpio_hal_write": 0x480FD6,
    "audio_ble_radio_serial_put_52dc98": 0x52DC98,
    "audio_ble_radio_serial_get_52dcde": 0x52DCDE,
    "audio_ble_vendor_send_55cf40": 0x55CF40,
    "audio_ble_vendor_receive_55cc1c": 0x55CC1C,
    "audio_ble_radio_header_log_6f7d84": 0x6F7D84,
    "audio_ble_radio_length_log_71b778": 0x71B778,
    "audio_ble_radio_bulk_log_71b7b0": 0x71B7B0,
    "audio_ble_radio_context_init_52e0a2": 0x52E0A2,
}
RADIO_COMMAND_EXCHANGE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_exchange.c")
RADIO_COMMAND_EXCHANGE_SYMBOL = "audio_ble_radio_exchange_52e612"
RADIO_COMMAND_EXCHANGE_ADDRESS = 0x52E612
RADIO_COMMAND_EXCHANGE_SIZE = 114
RADIO_COMMAND_EXCHANGE_SPAN = 144
RADIO_COMMAND_EXCHANGE_BINDINGS = {
    "audio_ble_radio_exchange_begin_52e0d2": 0x52E0D2,
    "audio_ble_hci_boot_delay_491102": 0x491102,
    "audio_ble_radio_exchange_receive_52e1ea": 0x52E1EA,
}
RADIO_RECONFIGURE_CELLS_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_reconfigure_cells.c")
RADIO_RECONFIGURE_CELLS = (
    ("audio_ble_radio_configure_52e5ce", 0x52E5CE, 34, 36,
     {"g2_stock_ram_20074228": 0x20074228,
      "g2_stock_ram_20074f30": 0x20074F30}),
    ("audio_ble_radio_tune_52e5f2", 0x52E5F2, 24, 32,
     {"g2_stock_ram_20074228": 0x20074228}),
)
RADIO_ERASE_INFO_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_erase_info.c")
RADIO_ERASE_INFO_SYMBOL = "audio_ble_radio_erase_info_52e948"
RADIO_ERASE_INFO_ADDRESS = 0x52E948
RADIO_ERASE_INFO_SIZE = 98
RADIO_ERASE_INFO_SPAN = 108
RADIO_ERASE_INFO_BINDINGS = {"audio_ble_radio_exchange_52e612": 0x52E612}
RADIO_ERASE_NVM_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_update_erase.c")
RADIO_ERASE_NVM_SYMBOL = "audio_ble_radio_update_erase_52e9b4"
RADIO_ERASE_NVM_ADDRESS = 0x52E9B4
RADIO_ERASE_NVM_SIZE = 88
RADIO_ERASE_NVM_SPAN = 104
RADIO_ERASE_NVM_BINDINGS = {
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_erase_start_768b00": 0x768B00,
    "__aeabi_memclr4": 0x48949C,
    "audio_ble_radio_exchange_52e612": 0x52E612,
}
RADIO_CRC_REMOTE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_crc_remote.c")
RADIO_CRC_REMOTE_SYMBOL = "audio_ble_radio_crc_remote_52e6ac"
RADIO_CRC_REMOTE_ADDRESS = 0x52E6AC
RADIO_CRC_REMOTE_SIZE = 130
RADIO_CRC_REMOTE_SPAN = 214
RADIO_CRC_REMOTE_BINDINGS = {
    "audio_ble_radio_exchange_52e612": 0x52E612,
    "__aeabi_memclr4": 0x48949C,
    "audio_ble_radio_crc_fail_log_7263c8": 0x7263C8,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
}
RADIO_UPDATE_WRITE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_update_write.c")
RADIO_UPDATE_WRITE_SYMBOL = "audio_ble_radio_update_write_52ebca"
RADIO_UPDATE_WRITE_ADDRESS = 0x52EBCA
RADIO_UPDATE_WRITE_SIZE = 152
RADIO_UPDATE_WRITE_SPAN = 180
RADIO_UPDATE_WRITE_BINDINGS = {
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_write_command_52eaf8": 0x52EAF8,
    "audio_ble_radio_write_error_log_77d934": 0x77D934,
    "audio_ble_radio_writing_log_77d920": 0x77D920,
    "audio_ble_radio_progress_52eba8": 0x52EBA8,
    "audio_ble_radio_image_rows_52e788": 0x52E788,
}
RADIO_WRITE_COMMAND_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_write_command.c")
RADIO_WRITE_COMMAND_SYMBOL = "audio_ble_radio_write_command_52eaf8"
RADIO_WRITE_COMMAND_ADDRESS = 0x52EAF8
RADIO_WRITE_COMMAND_SIZE = 142
RADIO_WRITE_COMMAND_SPAN = 166
RADIO_WRITE_COMMAND_BINDINGS = {
    "__aeabi_memcpy": 0x439BE4,
    "__aeabi_memclr4": 0x48949C,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_exchange_52e612": 0x52E612,
    "audio_ble_hci_radio_command_error_75d590": 0x75D590,
}
RADIO_UPDATE_CURRENT_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_update_crc.c")
RADIO_UPDATE_CURRENT_SYMBOL = "audio_ble_radio_update_current_52e7c0"
RADIO_UPDATE_CURRENT_ADDRESS = 0x52E7C0
RADIO_UPDATE_CURRENT_SIZE = 124
RADIO_UPDATE_CURRENT_SPAN = 140
RADIO_UPDATE_CURRENT_BINDINGS = {
    "audio_ble_radio_image_rows_52e788": 0x52E788,
    "audio_ble_radio_crc_remote_52e6ac": 0x52E6AC,
    "audio_ble_radio_crc_local_4d34f8": 0x4D34F8,
    "audio_ble_radio_crc_remote_fail_log_751614": 0x751614,
    "audio_ble_radio_crc_mismatch_log_7263fc": 0x7263FC,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
}
RADIO_UPDATE_CHECK_SOURCE = RADIO_UPDATE_CURRENT_SOURCE
RADIO_UPDATE_CHECK_SYMBOL = "audio_ble_radio_update_check_52ec84"
RADIO_UPDATE_CHECK_ADDRESS = 0x52EC84
RADIO_UPDATE_CHECK_SIZE = 162
RADIO_UPDATE_CHECK_SPAN = 172
RADIO_UPDATE_CHECK_BINDINGS = {
    "audio_ble_radio_image_rows_52e788": 0x52E788,
    "audio_ble_radio_crc_remote_52e6ac": 0x52E6AC,
    "audio_ble_radio_crc_local_4d34f8": 0x4D34F8,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_crc_check_begin_log_774b1c": 0x774B1C,
    "audio_ble_radio_crc_check_fail_log_768b1c": 0x768B1C,
    "audio_ble_radio_crc_check_mismatch_log_708924": 0x708924,
}
RADIO_CRC_LOCAL_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_crc_local.c")
RADIO_CRC_LOCAL_SYMBOL = "audio_ble_radio_crc_local_4d34f8"
RADIO_CRC_LOCAL_ADDRESS = 0x4D34F8
RADIO_CRC_LOCAL_SIZE = 48
RADIO_CRC_LOCAL_SPAN = 52
RADIO_CRC_TABLE_ADDRESS = 0x699FA8
RADIO_CRC_TABLE_SIZE = 1024
RADIO_CRC_LOCAL_BINDINGS = {"audio_ble_radio_crc_table_699fa8": RADIO_CRC_TABLE_ADDRESS}
RADIO_PUMP_PREPARE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_update_prepare.c")
RADIO_PUMP_PREPARE_SYMBOL = "audio_ble_radio_update_prepare_52ed34"
RADIO_PUMP_PREPARE_ADDRESS = 0x52ED34
RADIO_PUMP_PREPARE_SIZE = 164
RADIO_PUMP_PREPARE_BINDINGS = {
    "audio_ble_radio_read_command_52ea28": 0x52EA28,
    "audio_ble_radio_write_command_52eaf8": 0x52EAF8,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_pump_success_log_784bd0": 0x784BD0,
    "audio_ble_radio_pump_write_second_fail_log_73b87c": 0x73B87C,
    "audio_ble_radio_pump_read_second_fail_log_73b8a8": 0x73B8A8,
    "audio_ble_radio_pump_write_first_fail_log_73b8d4": 0x73B8D4,
    "audio_ble_radio_pump_read_first_fail_log_73b900": 0x73B900,
}
RADIO_READ_COMMAND_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_read_revision.c")
RADIO_READ_COMMAND_SYMBOL = "audio_ble_radio_read_command_52ea28"
RADIO_READ_COMMAND_ADDRESS = 0x52EA28
RADIO_READ_COMMAND_SIZE = 152
RADIO_READ_COMMAND_SPAN = 208
RADIO_READ_COMMAND_BINDINGS = {
    "__aeabi_memcpy": 0x439BE4,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_exchange_52e612": 0x52E612,
    "audio_ble_hci_radio_command_error_75d590": 0x75D590,
}
RADIO_READ_REVISION_SOURCE = RADIO_READ_COMMAND_SOURCE
RADIO_READ_REVISION_SYMBOL = "audio_ble_radio_read_revision_52eeea"
RADIO_READ_REVISION_ADDRESS = 0x52EEEA
RADIO_READ_REVISION_SIZE = 16
RADIO_READ_REVISION_BINDINGS = {"audio_ble_radio_read_command_52ea28": 0x52EA28}
RADIO_RECOVER_SPECIAL_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_recover_commands.c")
RADIO_RECOVER_SPECIAL_SYMBOL = "audio_ble_radio_recover_special_52efba"
RADIO_RECOVER_SPECIAL_ADDRESS = 0x52EFBA
RADIO_RECOVER_SPECIAL_SIZE = 50
RADIO_RECOVER_SPECIAL_BINDINGS = {"audio_ble_radio_exchange_52e612": 0x52E612}
RADIO_RECOVER_READ_SOURCE = RADIO_RECOVER_SPECIAL_SOURCE
RADIO_RECOVER_READ_SYMBOL = "audio_ble_radio_recover_read_52f094"
RADIO_RECOVER_READ_ADDRESS = 0x52F094
RADIO_RECOVER_READ_SIZE = 54
RADIO_RECOVER_READ_BINDINGS = {
    "audio_ble_radio_recover_read_command_789fbc": 0x789FBC,
    "audio_ble_radio_exchange_52e612": 0x52E612,
}
RADIO_RECOVER_SET_SOURCE = RADIO_RECOVER_READ_SOURCE
RADIO_RECOVER_SET_SYMBOL = "audio_ble_radio_recover_set_52ef74"
RADIO_RECOVER_SET_ADDRESS = 0x52EF74
RADIO_RECOVER_SET_SIZE = 54
RADIO_RECOVER_SET_BINDINGS = {
    "audio_ble_radio_recover_set_command_789fb0": 0x789FB0,
    "audio_ble_radio_exchange_52e612": 0x52E612,
}
RADIO_RECOVER_COMMIT_SOURCE = RADIO_RECOVER_SET_SOURCE
RADIO_RECOVER_COMMIT_SYMBOL = "audio_ble_radio_recover_commit_52efec"
RADIO_RECOVER_COMMIT_ADDRESS = 0x52EFEC
RADIO_RECOVER_COMMIT_SIZE = 98
RADIO_RECOVER_COMMIT_BINDINGS = {
    "audio_ble_radio_crc_local_4d34f8": 0x4D34F8,
    "audio_ble_radio_exchange_52e612": 0x52E612,
}
RADIO_NVM_COMMIT_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_commit.c")
RADIO_NVM_COMMIT_SYMBOL = "audio_ble_radio_commit_52eefa"
RADIO_NVM_COMMIT_ADDRESS = 0x52EEFA
RADIO_NVM_COMMIT_SIZE = 120
RADIO_NVM_COMMIT_BINDINGS = {
    "audio_uart_buffer_zero": 0x43C0E4,
    "audio_ble_radio_read_command_52ea28": 0x52EA28,
    "audio_ble_radio_erase_info_52e948": 0x52E948,
    "audio_ble_radio_write_command_52eaf8": 0x52EAF8,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_radio_nvm_read_fail": 0x73B9B0,
    "audio_ble_radio_nvm_erase_fail": 0x73B984,
    "audio_ble_radio_nvm_write_fail": 0x73B958,
}
RADIO_UPDATE_ATTEMPT_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_update_attempt.c")
RADIO_UPDATE_ATTEMPT_SYMBOL = "audio_ble_radio_attempt_52edf0"
RADIO_UPDATE_ATTEMPT_ADDRESS = 0x52EDF0
RADIO_UPDATE_ATTEMPT_SIZE = 218
RADIO_UPDATE_ATTEMPT_BINDINGS = {
    "audio_ble_radio_io_mode_52dd1c": 0x52DD1C,
    "g2_stock_ram_20074228": 0x20074228,
    "audio_ble_radio_alt_mode_52dd24": 0x52DD24,
    "audio_ble_radio_recover_stop_52e8be": 0x52E8BE,
    "audio_ble_radio_update_current_52e7c0": 0x52E7C0,
    "audio_ble_radio_update_prepare_52ed34": 0x52ED34,
    "audio_ble_radio_update_erase_52e9b4": 0x52E9B4,
    "audio_ble_radio_update_write_52ebca": 0x52EBCA,
    "audio_ble_radio_update_check_52ec84": 0x52EC84,
    "g2_codec_pin_function": 0x480F0C,
    "audio_ble_hci_boot_log_4733ee": 0x4733EE,
    "audio_ble_hci_radio_dispatch_cell_20074f51": 0x20074F51,
    "audio_ble_radio_attempt_enter_failed": 0x75D5B0,
    "audio_ble_radio_attempt_in_progress": 0x768B38,
    "audio_ble_radio_attempt_erase_failed": 0x746E8C,
    "audio_ble_radio_attempt_written": 0x73B92C,
    "audio_ble_radio_attempt_check_success": 0x774B34,
    "audio_ble_radio_attempt_write_failed": 0x75D5D0,
    "audio_ble_radio_attempt_check_failed": 0x75D5F0,
    "audio_ble_radio_attempt_up_to_date": 0x774B4C,
}
RADIO_HEADER_COPY_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_header_copy.c")
RADIO_HEADER_COPY_SYMBOL = "audio_ble_radio_header_copy_52f86a"
RADIO_HEADER_COPY_ADDRESS = 0x52F86A
RADIO_HEADER_COPY_SIZE = 18
RADIO_HEADER_COPY_BINDINGS = {"__aeabi_memcpy": 0x439BE4}
RADIO_FILE_SIZE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_file_helpers.c")
RADIO_FILE_SIZE_SYMBOL = "audio_ble_radio_file_size_52f3f8"
RADIO_FILE_SIZE_ADDRESS = 0x52F3F8
RADIO_FILE_SIZE_SIZE = 56
RADIO_FILE_SIZE_BINDINGS = {
    "audio_file_tell": 0x474870,
    "audio_file_seek": 0x474814,
}
RADIO_FILE_MODE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_file_helpers.c")
RADIO_FILE_MODE_SYMBOL = "audio_ble_radio_file_mode_52f3a0"
RADIO_FILE_MODE_ADDRESS = 0x52F3A0
RADIO_FILE_MODE_SIZE = 52
RADIO_FILE_MODE_BINDINGS = {
    "audio_ble_radio_file_mode_wplus": 0x52F3E0,
    "audio_ble_radio_file_mode_aplus": 0x52F3E4,
    "audio_ble_radio_file_mode_rplus": 0x52F3E8,
    "audio_ble_radio_file_mode_r": 0x52F3F4,
}
RADIO_STACK_RESET_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_reset_mask.c")
RADIO_STACK_RESET_SYMBOL = "audio_ble_hci_radio_stack_reset_55c286"
RADIO_STACK_RESET_ADDRESS = 0x55C286
RADIO_STACK_RESET_SIZE = 54
RADIO_STACK_RESET_BINDINGS = {"audio_ble_hci_radio_stack_stop_55c430": 0x55C430}
RADIO_MODE_STATE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_mode.c")
RADIO_MODE_STATE_SYMBOL = "audio_ble_hci_radio_mode_state_50938e"
RADIO_MODE_STATE_ADDRESS = 0x50938E
RADIO_MODE_STATE_SIZE = 26
RADIO_MODE_STATE_BINDINGS = {"audio_ble_hci_radio_mode_cells_20074368": 0x20074368}
RADIO_MUX_ON_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_scheduler.c")
RADIO_MUX_ON_SYMBOL = "audio_ble_hci_radio_mux_on_4b4786"
RADIO_MUX_ON_ADDRESS = 0x4B4786
RADIO_MUX_ON_SIZE = 36
RADIO_MUX_ON_BINDINGS = {}
RADIO_IDENTIFIER_CAPS_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_identifier_caps.c")
RADIO_IDENTIFIER_CAPS_SYMBOL = "audio_ble_hci_radio_identifier_caps_480c7c"
RADIO_IDENTIFIER_CAPS_ADDRESS = 0x480C7C
RADIO_IDENTIFIER_CAPS_SIZE = 90
RADIO_IDENTIFIER_CAPS_BINDINGS = {"audio_ble_hci_radio_read_word_4d3f3c": 0x4D3F3C}
RADIO_IDENTIFIER_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_identifier.c")
RADIO_IDENTIFIER_SYMBOL = "audio_ble_hci_radio_identifier_480d72"
RADIO_IDENTIFIER_ADDRESS = 0x480D72
RADIO_IDENTIFIER_SIZE = 122
RADIO_IDENTIFIER_BINDINGS = {
    "audio_ble_hci_radio_identifier_details_480874": 0x480874,
    "audio_ble_hci_radio_identifier_caps_480c7c": 0x480C7C,
}
RADIO_IDENTIFIER_DETAILS_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_identifier_details.c")
RADIO_IDENTIFIER_DETAILS_SYMBOL = "audio_ble_hci_radio_identifier_details_480874"
RADIO_IDENTIFIER_DETAILS_ADDRESS = 0x480874
RADIO_IDENTIFIER_DETAILS_SIZE = 256
RADIO_IDENTIFIER_DETAILS_BINDINGS = {
    "audio_ble_radio_identifier_mode_table_78c97c": 0x78C97C,
    "audio_ble_radio_identifier_triple_table_774bac": 0x774BAC,
    "audio_ble_hci_boot_delay_491102": 0x491103,
}
RADIO_STATE_PREPARE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_mode.c")
RADIO_STATE_PREPARE_SYMBOL = "audio_ble_hci_radio_state_prepare_5118e0"
RADIO_STATE_PREPARE_ADDRESS = 0x5118E0
RADIO_STATE_PREPARE_SIZE = 4
RADIO_STATE_PREPARE_BINDINGS = {"audio_ble_npmx_kick_watchdog_5118e8": 0x5118E8}
BLE_SUBSYSTEM_PRIMARY_SOURCE = Path("g2/src/apollo-main/ble/ble-subsystem/display_ble_subsystem_primary_handler.c")
BLE_SUBSYSTEM_PRIMARY_SYMBOL = "audio_ble_subsystem_primary_handler_4b3bec"
BLE_SUBSYSTEM_PRIMARY_ADDRESS = 0x4B3BEC
BLE_SUBSYSTEM_PRIMARY_SIZE = 6
BLE_SUBSYSTEM_PRIMARY_BINDINGS = {}
BLE_SUBSYSTEM_ROWS_SOURCE = Path("g2/src/apollo-main/ble/ble-subsystem/display_ble_subsystem_children.c")
BLE_SUBSYSTEM_ROWS_SYMBOL = "audio_ble_subsystem_child_532e52"
BLE_SUBSYSTEM_ROWS_ADDRESS = 0x532E52
BLE_SUBSYSTEM_ROWS_SIZE = 30
BLE_SUBSYSTEM_ROWS_BINDINGS = {"audio_ble_subsystem_rows_200733fc": 0x200733FC}
BLE_SUBSYSTEM_LINK_SOURCE = BLE_SUBSYSTEM_ROWS_SOURCE
BLE_SUBSYSTEM_LINK_SYMBOL = "audio_ble_subsystem_child_4b3c02"
BLE_SUBSYSTEM_LINK_ADDRESS = 0x4B3C02
BLE_SUBSYSTEM_LINK_SIZE = 118
BLE_SUBSYSTEM_LINK_BINDINGS = {
    "audio_ble_subsystem_link_state_200719c8": 0x200719C8,
    "audio_ble_subsystem_child_479418": 0x479418,
    "audio_ble_subsystem_primary_callback_slot": 0x200740FC,
    "audio_ble_subsystem_primary_handler_4b3bec": 0x4B3BED,
}
BLE_SUBSYSTEM_INIT_SOURCE = Path("g2/src/apollo-main/ble/ble-subsystem/display_ble_subsystem_init.c")
BLE_SUBSYSTEM_INIT_SYMBOL = "audio_ble_subsystem_init"
BLE_SUBSYSTEM_INIT_ADDRESS = 0x4B7478
BLE_SUBSYSTEM_INIT_SIZE = 20
BLE_SUBSYSTEM_INIT_BINDINGS = {
    "audio_ble_subsystem_child_503b76": 0x503B76,
    "audio_ble_subsystem_child_4b3c02": 0x4B3C02,
    "audio_ble_subsystem_child_534866": 0x534866,
    "audio_ble_subsystem_child_532e52": 0x532E52,
}
BLE_PRIVACY_START_SOURCE = Path("g2/src/apollo-main/ble/ble-privacy/display_ble_privacy_start.c")
BLE_PRIVACY_START_SYMBOL = "audio_ble_other_handler_start"
BLE_PRIVACY_START_ADDRESS = 0x47A85C
BLE_PRIVACY_START_SIZE = 50
BLE_PRIVACY_START_BINDINGS = {
    "audio_ble_privacy_cache_maintenance": 0x475014,
    "audio_ble_privacy_rows": 0x20067A30,
    "audio_ble_privacy_load_rows": 0x4795DC,
    "audio_ble_subsystem_child_479418": 0x479418,
    "audio_ble_privacy_dump_row": 0x4789B0,
}
BLE_HCI_CORE_INIT_SOURCE = Path("g2/src/apollo-main/ble/ble-stack/display_ble_stack_lowers.c")
BLE_HCI_CORE_INIT_SYMBOL = "audio_ble_hci_reset_state"
BLE_HCI_CORE_INIT_ADDRESS = 0x52AC02
BLE_HCI_CORE_INIT_SIZE = 70
BLE_HCI_CORE_INIT_BINDINGS = {
    "audio_ble_hci_controller_state_20071478": 0x20071478,
    "audio_ble_hci_controller_lower_530c00": 0x530C00,
}
BLE_STACK_STATE2_SOURCE = Path("g2/src/apollo-main/ble/ble-stack/display_ble_stack_state2_536608.c")
BLE_STACK_STATE2_SYMBOL = "audio_ble_stack_state2_536608_body"
BLE_STACK_STATE2_ADDRESS = 0x536608
BLE_STACK_STATE2_SIZE = 24
BLE_STACK_STATE2_BINDINGS = {"WsfMsgSend": 0x4BF9BA}
BLE_STACK_STATE0_SOURCE = Path("g2/src/apollo-main/ble/ble-stack/display_ble_stack_state0_5365a6.c")
BLE_STACK_STATE0_SYMBOL = "audio_ble_stack_state0_5365a6_body"
BLE_STACK_STATE0_ADDRESS = 0x5365A6
BLE_STACK_STATE0_SIZE = 88
BLE_STACK_STATE0_BINDINGS = {
    "audio_ble_stack_copy16_542a44": 0x542A44,
    "audio_ble_stack_shift1_53655c": 0x53655C,
    "audio_ble_stack_state1_5364a4": 0x5364A4,
}
BLE_STACK_SHIFT1_SOURCE = Path("g2/src/apollo-main/ble/ble-stack/display_ble_stack_shift1_53655c.c")
BLE_STACK_SHIFT1_SYMBOL = "audio_ble_stack_shift1_53655c"
BLE_STACK_SHIFT1_ADDRESS = 0x53655C
BLE_STACK_SHIFT1_SIZE = 46
BLE_STACK_SHIFT1_BINDINGS = {}
BLE_CALC128_SOURCE = Path("third-party/upstream/cordio/wsf/sources/util/calc128.c")
BLE_CALC128_FUNCTIONS = (
    ("Calc128Cpy", 0x542A44, 10, {"memcpy": 0x439BE4}),
    ("Calc128Cpy64", 0x542A52, 10, {"memcpy": 0x439BE4}),
    ("Calc128Xor", 0x542A60, 26, {}),
)
BLE_WSF_MSG_SOURCE = Path("third-party/upstream/cordio/wsf/sources/targets/baremetal/wsf_msg.c")
BLE_WSF_MSG_GENERATED = "cordio/wsf/sources/port/freertos/wsf_msg.c"
BLE_WSF_MSG_SYMBOL = "WsfMsgSend"
BLE_WSF_MSG_ADDRESS = 0x4BF9BA
BLE_WSF_MSG_SIZE = 28
BLE_WSF_MSG_BINDINGS = {
    "WsfTaskMsgQueue": 0x52B97C,
    "WsfMsgEnq": 0x4BF9DE,
    "WsfTaskSetReady": 0x52B95E,
}
BLE_WSF_MSG_ALLOC_FREE_FUNCTIONS = (
    ("WsfMsgAlloc", 0x4BF99E, 18, {"WsfBufAlloc": 0x530446}),
    ("WsfMsgFree", 0x4BF9B0, 10, {"WsfBufFree": 0x5304D4}),
)
BLE_WSF_MSG_DATA_ALLOC_SYMBOL = "WsfMsgDataAlloc"
BLE_WSF_MSG_DATA_ALLOC_ADDRESS = 0x4BF990
BLE_WSF_MSG_DATA_ALLOC_SIZE = 12
BLE_WSF_MSG_DATA_ALLOC_BINDINGS = {"WsfMsgAlloc": 0x4BF99E}
BLE_WSF_MSG_ENQ_SYMBOL = "WsfMsgEnq"
BLE_WSF_MSG_ENQ_ADDRESS = 0x4BF9DE
BLE_WSF_MSG_ENQ_SIZE = 12
BLE_WSF_MSG_ENQ_BINDINGS = {"WsfQueueEnq": 0x538C24}
BLE_WSF_MSG_DEQ_PEEK_FUNCTIONS = (
    ("WsfMsgDeq", 0x4BF9EC, 18, 20, {"WsfQueueDeq": 0x538C4A}),
    ("WsfMsgPeek", 0x4BFA00, 12, 14, {}),
)
BLE_WSF_QUEUE_SOURCE = Path("third-party/upstream/cordio/wsf/sources/targets/baremetal/wsf_queue.c")
BLE_WSF_QUEUE_GENERATED = "cordio/wsf/sources/port/freertos/wsf_queue.c"
BLE_WSF_QUEUE_ENQ_SYMBOL = "WsfQueueEnq"
BLE_WSF_QUEUE_ENQ_ADDRESS = 0x538C24
BLE_WSF_QUEUE_ENQ_SIZE = 38
BLE_WSF_QUEUE_ENQ_BINDINGS = {"WsfCsEnter": 0x52B8A4,
                              "WsfCsExit": 0x52B8B6}
BLE_WSF_QUEUE_DEQ_SYMBOL = "WsfQueueDeq"
BLE_WSF_QUEUE_DEQ_ADDRESS = 0x538C4A
BLE_WSF_QUEUE_DEQ_SIZE = 30
BLE_WSF_QUEUE_DEQ_BINDINGS = BLE_WSF_QUEUE_ENQ_BINDINGS
BLE_WSF_QUEUE_PUSH_SYMBOL = "WsfQueuePush"
BLE_WSF_QUEUE_PUSH_ADDRESS = 0x538C6E
BLE_WSF_QUEUE_PUSH_SIZE = 28
BLE_WSF_QUEUE_PUSH_BINDINGS = BLE_WSF_QUEUE_ENQ_BINDINGS
BLE_WSF_QUEUE_INSERT_SYMBOL = "WsfQueueInsert"
BLE_WSF_QUEUE_INSERT_ADDRESS = 0x538C8C
BLE_WSF_QUEUE_INSERT_SIZE = 58
BLE_WSF_QUEUE_INSERT_BINDINGS = {
    **BLE_WSF_QUEUE_ENQ_BINDINGS,
    "WsfQueueEnq": BLE_WSF_QUEUE_ENQ_ADDRESS,
    "WsfQueuePush": BLE_WSF_QUEUE_PUSH_ADDRESS,
}
BLE_WSF_QUEUE_REMOVE_SYMBOL = "WsfQueueRemove"
BLE_WSF_QUEUE_REMOVE_ADDRESS = 0x538CC8
BLE_WSF_QUEUE_REMOVE_SIZE = 44
BLE_WSF_QUEUE_REMOVE_BINDINGS = BLE_WSF_QUEUE_ENQ_BINDINGS
BLE_WSF_QUEUE_COUNT_SYMBOL = "WsfQueueCount"
BLE_WSF_QUEUE_COUNT_ADDRESS = 0x538CF6
BLE_WSF_QUEUE_COUNT_SIZE = 28
BLE_WSF_QUEUE_COUNT_BINDINGS = BLE_WSF_QUEUE_ENQ_BINDINGS
BLE_WSF_OS_NEXT_SOURCE = Path("g2/src/apollo-main/ble/wsf-handler/display_wsf_handler_register.c")
BLE_WSF_OS_NEXT_SYMBOL = "WsfOsSetNextHandler"
BLE_WSF_OS_NEXT_ADDRESS = 0x52B980
BLE_WSF_OS_NEXT_SIZE = 30
BLE_WSF_OS_NEXT_BINDINGS = {"audio_wsf_task_state": 0x20073230}
BLE_WSF_OS_READY_SOURCE = Path("g2/src/apollo-main/ble/ble-wsf/wsf_os_dispatcher_52b9d0.c")
BLE_WSF_OS_READY_SYMBOL = "wsfOsReadyToSleep"
BLE_WSF_OS_READY_ADDRESS = 0x52B99E
BLE_WSF_OS_READY_SIZE = 20
BLE_WSF_OS_READY_BINDINGS = BLE_WSF_OS_NEXT_BINDINGS
BLE_WSF_TASK_LOCK_SOURCE = Path("g2/src/apollo-main/ble/wsf-task/display_wsf_task_lock.c")
BLE_WSF_TASK_LOCK_FUNCTIONS = (
    ("WsfTaskLock", 0x52B8C8, 4, 8, {"audio_wsf_cs_enter": 0x52B8A4}),
    ("WsfTaskUnlock", 0x52B8D0, 4, 8, {"audio_wsf_cs_exit": 0x52B8B6}),
)
BLE_WSF_CS_SOURCE = Path("g2/src/apollo-main/ble/ble-wsf/display_ble_wsf_queue_critical.c")
BLE_WSF_CS_FUNCTIONS = (("WsfCsEnter", 0x52B8A4), ("WsfCsExit", 0x52B8B6))
BLE_WSF_CS_DEPTH_POOL = 0x52BAB8
BLE_WSF_CS_DEPTH_ADDRESS = 0x20075045
BLE_WSF_TASK_MSG_QUEUE_SOURCE = Path("g2/src/apollo-main/ble/ble-wsf/display_ble_wsf_queue_ready.c")
BLE_WSF_TASK_MSG_QUEUE_ADDRESS = 0x52B97C
BLE_WSF_TASK_MSG_QUEUE_POOL = 0x52BAC8
BLE_WSF_TASK_MSG_QUEUE_POINTER = 0x20073264
BLE_WSF_TASK_SET_READY_SOURCE = BLE_WSF_TASK_MSG_QUEUE_SOURCE
BLE_WSF_TASK_SET_READY_ADDRESS = 0x52B95E
BLE_WSF_TASK_SET_READY_SIZE = 30
BLE_WSF_TASK_SET_READY_POOL = 0x52BAC4
BLE_WSF_TASK_SET_READY_BINDINGS = {
    "WsfCsEnter": 0x52B8A4,
    "WsfCsExit": 0x52B8B6,
    "WsfSetOsSpecificEvent": 0x52B8D8,
    "audio_wsf_task_state": 0x20073230,
}
BLE_WSF_OS_EVENT_SOURCE = Path("g2/src/apollo-main/ble/ble-wsf/display_ble_wsf_os_signal.c")
BLE_WSF_OS_EVENT_ADDRESS = 0x52B8D8
BLE_WSF_OS_EVENT_CODE_SIZE = 68
BLE_WSF_OS_EVENT_STOCK_SIZE = 70
BLE_WSF_OS_EVENT_GROUP_POOL = 0x52BABC
BLE_WSF_OS_EVENT_NVIC_POOL = 0x52BAC0
BLE_WSF_OS_EVENT_BINDINGS = {
    "xPortIsInsideInterrupt": 0x442228,
    "xEventGroupSetBitsFromISR": 0x47EE4A,
    "xEventGroupSetBits": 0x47ED76,
    "vPortYield": 0x4420BC,
    "audio_wsf_event_group": 0x20074EF0,
    "g2_wsf_nvic_icsr": 0xE000ED04,
}
BLE_WSF_OS_INIT_SOURCE = Path("g2/src/apollo-main/ble/wsf-os/display_wsf_os_init.c")
BLE_WSF_OS_INIT_SYMBOL = "audio_wsf_os_initialize"
BLE_WSF_OS_INIT_ADDRESS = 0x52B9B2
BLE_WSF_OS_INIT_CODE_SIZE = 26
BLE_WSF_OS_INIT_STOCK_SIZE = 30
BLE_WSF_OS_INIT_BINDINGS = {
    "audio_uart_buffer_zero": 0x43C0E4,
    "audio_uart_event_dynamic_create": 0x47EBD8,
    "audio_wsf_event_group": 0x20074EF0,
    "audio_wsf_task_state": 0x20073230,
}
BLE_WSF_SET_EVENT_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_driver_children.c")
BLE_WSF_SET_EVENT_SYMBOL = "audio_ble_wsf_set_event_body"
BLE_WSF_SET_EVENT_ADDRESS = 0x52B91E
BLE_WSF_SET_EVENT_CODE_SIZE = 50
BLE_WSF_SET_EVENT_STOCK_SIZE = 64
BLE_WSF_SET_EVENT_BINDINGS = {
    "audio_wsf_cs_enter": 0x52B8A4,
    "audio_wsf_cs_exit": 0x52B8B6,
    "audio_wsf_set_os_event": 0x52B8D8,
    "audio_wsf_task_state": 0x20073230,
}
BLE_WSF_TIMER_EXPIRED_SOURCE = Path("g2/src/apollo-main/ble/ble-wsf/wsf_os_dispatcher_52b9d0.c")
BLE_WSF_TIMER_EXPIRED_SYMBOL = "WsfTimerServiceExpired"
BLE_WSF_TIMER_EXPIRED_ADDRESS = 0x52A542
BLE_WSF_TIMER_EXPIRED_CODE_SIZE = 42
BLE_WSF_TIMER_EXPIRED_STOCK_SIZE = 50
BLE_WSF_TIMER_EXPIRED_POOL = 0x52A614
BLE_WSF_TIMER_EXPIRED_BINDINGS = {
    "WsfTaskLock": 0x52B8C8,
    "WsfTaskUnlock": 0x52B8D0,
    "WsfQueueRemove": 0x538CC8,
    "audio_wsf_timer_list": 0x200741B0,
}
BLE_WSF_DISPATCHER_SOURCE = BLE_WSF_TIMER_EXPIRED_SOURCE
BLE_WSF_DISPATCHER_SYMBOL = "wsfOsDispatcher"
BLE_WSF_DISPATCHER_ADDRESS = 0x52B9D0
BLE_WSF_DISPATCHER_SIZE = 216
BLE_WSF_DISPATCHER_STOCK_SIZE = 232
BLE_WSF_DISPATCHER_BINDINGS = {
    "WsfTimerUpdateTicks": 0x52A574,
    "xEventGroupWaitBits": 0x47EBF8,
    "WsfCsEnter": 0x52B8A4,
    "WsfCsExit": 0x52B8B6,
    "WsfMsgDeq": 0x4BF9EC,
    "WsfMsgFree": 0x4BF9B0,
    "WsfTimerServiceExpired": 0x52A542,
    "audio_wsf_task_state": 0x20073230,
    "audio_wsf_event_group": 0x20074EF0,
}
BLE_WSF_TIMER_INTERVAL_SOURCE = Path("g2/src/apollo-main/rtos/wsf-timer-gaps/wsf_timer_update.c")
BLE_WSF_TIMER_INTERVAL_POOL = 0x52A614
BLE_WSF_TIMER_INTERVAL_FUNCTIONS = (
    ("WsfTimerUpdate", 0x52A4E6, 50, 52, 10,
     {"WsfTaskLock": 0x52B8C8, "WsfTaskUnlock": 0x52B8D0,
      "WsfTaskSetReady": 0x52B95E, "audio_wsf_timer_list": 0x200741B0}),
    ("WsfTimerNextExpiration", 0x52A51A, 34, 40, 8,
     {"WsfTaskLock": 0x52B8C8, "WsfTaskUnlock": 0x52B8D0,
      "audio_wsf_timer_list": 0x200741B0}),
)
BLE_WSF_TIMER_TICKS_SOURCE = BLE_WSF_TIMER_INTERVAL_SOURCE
BLE_WSF_TIMER_TICKS_SYMBOL = "WsfTimerUpdateTicks"
BLE_WSF_TIMER_TICKS_ADDRESS = 0x52A574
BLE_WSF_TIMER_TICKS_CODE_SIZE = 150
BLE_WSF_TIMER_TICKS_STOCK_SIZE = 160
BLE_WSF_TIMER_TICKS_BINDINGS = {
    "xTaskGetTickCount": 0x454EFE,
    "WsfTimerUpdate": 0x52A4E6,
    "WsfTimerNextExpiration": 0x52A51A,
    "audio_uart_ring_persist_wait_event_47e7b0": 0x47E7B0,
    "audio_log_flags": 0x43D0CE,
    "audio_log_extended": 0x43D574,
    "compress_log_output": 0x43CE9E,
    "ulSetInterruptMask": 0x5FA0A4,
    "audio_wsf_timer_last_tick": 0x20074EF8,
    "audio_wsf_timer_handle": 0x20074EF4,
}
BLE_WSF_TIMER_TICKS_STRINGS = (
    (".rodata.change_failed", ".s1", 0x768250),
    (".rodata.change_failed_short", ".s2", 0x746CF4),
    (".rodata.update_ticks_fn", ".s3", 0x784B6C),
    (".rodata.wsf_file", ".s4", 0x6DF034),
    (".rodata.wsf_tag", ".s5", 0x78C968),
)
BLE_WSF_TIMER_TICKS_LITERAL_LOADS = (
    (0x06, 5, 0x52A624, 0x4D24),
    (0x28, 1, 0x52A618, 0x491C),
    (0x56, 0, 0x52A628, 0x4812),
    (0x58, 1, 0x52A634, 0x4912),
    (0x5A, 2, 0x52A630, 0x4A13),
    (0x5C, 3, 0x52A62C, 0x4B13),
    (0x7C, 1, 0x52A638, 0x490C),
)
BLE_WSF_TIMER_INIT_SOURCE = Path("g2/src/apollo-main/ble/wsf-timer/display_wsf_timer_init.c")
BLE_WSF_TIMER_INIT_ADDRESS = 0x52A474
BLE_WSF_TIMER_INIT_CALLBACK_ADDRESS = 0x52A468
BLE_WSF_TIMER_INIT_BINDINGS = {
    "audio_wsf_timer_list": 0x200741B0,
    "audio_wsf_timer_handle": 0x20074EF4,
    "audio_wsf_timer_last_tick": 0x20074EF8,
    "audio_wsf_task_set_ready": 0x52B95E,
    "audio_freertos_timer_create_dynamic": 0x47E6DC,
    "audio_tick": 0x454EFE,
    "audio_wsf_interrupt_mask_set": 0x5FA0A4,
}
BLE_WSF_TIMER_INIT_LITERAL_LOADS = (
    (0x04, 3, 0x52A614, 0x4B0D, 0x200741B0),
    (0x06, 5, 0x52A618, 0x4D0E, 0x20074EF4),
    (0x10, 2, 0x52A61C, 0x4A0C, 0x52A469),
    (0x16, 0, 0x52A620, 0x480C, 0x78C95C),
    (0x34, 3, 0x52A624, 0x4B06, 0x20074EF8),
    (0x28, 3, 0x52A4B0, 0x4B08, 0xFFFFF000),
)
BLE_WSF_TIMER_START_STOP = (
    ("WsfTimerStartSec", Path("g2/src/apollo-main/ble/ble-smp/display_ble_smp_action_children.c"),
     0x52A4B8, 8, 12, ".sec", False),
    ("WsfTimerStartMs", Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_driver_handler_children.c"),
     0x52A4C4, 10, 14, ".ms", False),
    ("WsfTimerStop", Path("g2/src/apollo-main/ble/ble-conn/display_ble_conn_hci_sc_init.c"),
     0x52A4D2, 20, 20, ".stop", True),
)
BLE_WSF_TIMER_START_STOP_BINDINGS = {
    "audio_ble_wsf_timer_insert": 0x52A424,
    "audio_wsf_timer_remove": 0x52A3FC,
    "WsfTaskLock": 0x52B8C8,
    "WsfTaskUnlock": 0x52B8D0,
}
BLE_WSF_TIMER_REMOVE_SOURCE = Path("g2/src/apollo-main/ble/wsf-timer/display_wsf_timer_remove.c")
BLE_WSF_TIMER_REMOVE_ADDRESS = 0x52A3FC
BLE_WSF_TIMER_REMOVE_CODE_SIZE = 36
BLE_WSF_TIMER_REMOVE_STOCK_SIZE = 40
BLE_WSF_TIMER_INSERT_SOURCE = Path("g2/src/apollo-main/ble/ble-wsf/display_ble_wsf_timer_insert.c")
BLE_WSF_TIMER_INSERT_ADDRESS = 0x52A424
BLE_WSF_TIMER_INSERT_CODE_SIZE = 64
BLE_WSF_TIMER_INSERT_STOCK_SIZE = 68
BLE_HCI_CORE_SETTERS = (
    ("HciSetMaxRxAclLen", Path("g2/src/apollo-main/ble/ble-stack/display_ble_stack_handler_init.c"),
     0x52ACCE, 8, 8, 0x52AE14, 0x20071478, "audio_ble_hci_state", 0x4B01),
    ("HciSetLeSupFeat", Path("g2/src/apollo-main/ble/ble-conn/display_ble_conn_hci_sc_init.c"),
     0x52ACD6, 32, 46, 0x52AE1C, 0x20000028,
     "audio_ble_hci_le_supported_features", 0x4B07),
)
BLE_HCI_RESET_SUITE_SOURCE = Path("g2/src/apollo-main/ble/hci-core-reset/hci_core_reset.c")
BLE_HCI_RESET_SUITE = (
    ("HciResetSequence", 0x52AC6A, 88, 100,
     ((2, 0, 0x4815, 0x52AE18, 0x20073870),
      (0x16, 4, 0x4C11, 0x52AE14, 0x20071478),
      (0x44, 3, 0x4B04, 0x52AE18, 0x20073870)),
     {"audio_ble_hci_stack_state_20073870": 0x20073870,
      "audio_ble_hci_controller_state_20071478": 0x20071478,
      "WsfMsgDeq": 0x4BF9EC, "WsfMsgFree": 0x4BF9B0,
      "audio_ble_hci_tx_ready": 0x52A79E,
      "hciCoreResetStart": 0x569B4A}),
    ("hciClearCmdQueue", 0x52B664, 28, 30,
     ((2, 0, 0x4806, 0x52B6B0, 0x20073AA0),
      (0x0E, 3, 0x4B04, 0x52B6B4, 0x20073A90)),
     {"audio_ble_hci_cmd_state_20073a90": 0x20073A90,
      "WsfMsgDeq": 0x4BF9EC, "WsfMsgFree": 0x4BF9B0}),
    ("HciResetCmd", 0x52B682, 40, 44,
     ((8, 3, 0x4B07, 0x52B6B8, 0x20073870),),
     {"audio_ble_hci_stack_state_20073870": 0x20073870,
      "hciClearCmdQueue": 0x52B664,
      "hciCmdAlloc": 0x52AE38, "hciCmdSend": 0x52AE5E}),
    ("hciCoreResetStart", 0x569B4A, 12, 12, (),
     {"HciResetCmd": 0x52B682, "HciVscUpdateBDAddress": 0x4B4D08}),
)
BLE_HCI_CMD_INIT_SOURCE = Path("g2/src/apollo-main/ble/hci-cmd/hci_cmd_init.c")
BLE_HCI_CMD_INIT_ADDRESS = 0x52AEC6
BLE_HCI_CMD_INIT_CODE_SIZE = 24
BLE_HCI_CMD_INIT_STOCK_SIZE = 32
BLE_HCI_CMD_INIT_STATE_ADDRESS = 0x20073A90
BLE_HCI_CMD_TIMEOUT_ADDRESS = 0x52AEE6
BLE_HCI_CMD_TIMEOUT_STOCK_SIZE = 18
BLE_HCI_CMD_RECV_CMPL_ADDRESS = 0x52AEF8
BLE_HCI_CMD_RECV_CMPL_STOCK_SIZE = 24
BLE_HCI_CMD_RECV_CMPL_POOL = 0x52B6B4
BLE_HCI_CMD_ALLOC_ADDRESS = 0x52AE38
BLE_HCI_CMD_ALLOC_CODE_SIZE = 26
BLE_HCI_CMD_ALLOC_STOCK_SIZE = 38
BLE_HCI_DISCONNECT_ADDRESS = 0x52AF10
BLE_HCI_DISCONNECT_CODE_SIZE = 32
BLE_HCI_DISCONNECT_STOCK_SIZE = 48
BLE_HCI_CMD_SEND_ADDRESS = 0x52AE5E
BLE_HCI_CMD_SEND_LINK_ADDRESS = BLE_HCI_CMD_SEND_ADDRESS + 2
BLE_HCI_CMD_SEND_CODE_SIZE = 102
BLE_HCI_CMD_SEND_STOCK_SIZE = 104
BLE_HCI_READ_P256_ADDRESS = 0x52B1F4
BLE_HCI_READ_P256_CODE_SIZE = 20
BLE_HCI_READ_P256_STOCK_SIZE = 26
BLE_HCI_READ_MAX_DATA_LEN_ADDRESS = 0x52B24C
BLE_HCI_READ_MAX_DATA_LEN_CODE_SIZE = 20
BLE_HCI_READ_MAX_DATA_LEN_STOCK_SIZE = 26
BLE_HCI_LE_ENCRYPT_ADDRESS = 0x52B266
BLE_HCI_LE_ENCRYPT_CODE_SIZE = 50
BLE_HCI_LE_ENCRYPT_STOCK_SIZE = 62
BLE_HCI_NOARG_READS = (
    ("HciLeRandCmd", 0x52B304, 0x2018),
    ("HciLeReadBufSizeCmd", 0x52B31E, 0x2002),
    ("HciLeReadLocalSupFeatCmd", 0x52B338, 0x2003),
    ("HciLeReadSupStatesCmd", 0x52B37C, 0x201C),
    ("HciLeReadWhiteListSizeCmd", 0x52B396, 0x200F),
)
BLE_HCI_LTK_RESPONSES = (
    ("HciLeLtkReqNegReplCmd", 0x52B2A4, 0x201B, 28, 42, 0xB510, 0xBD10),
    ("HciLeLtkReqReplCmd", 0x52B2CE, 0x201A, 44, 54, 0xB570, 0xBD70),
)
BLE_HCI_READ_REMOTE_FEAT_ADDRESS = 0x52B352
BLE_HCI_READ_REMOTE_FEAT_CODE_SIZE = 28
BLE_HCI_READ_REMOTE_FEAT_STOCK_SIZE = 42
BLE_HCI_SET_ADV_ENABLE_ADDRESS = 0x52B3B0
BLE_HCI_SET_ADV_ENABLE_CODE_SIZE = 24
BLE_HCI_SET_ADV_ENABLE_STOCK_SIZE = 34
BLE_HCI_SET_ADV_DATA_ADDRESS = 0x52B3D2
BLE_HCI_SET_ADV_DATA_CODE_SIZE = 72
BLE_HCI_SET_ADV_DATA_STOCK_SIZE = 78
BLE_HCI_SET_ADV_PARAM_ADDRESS = 0x52B420
BLE_HCI_SET_ADV_PARAM_CODE_SIZE = 92
BLE_HCI_SET_ADV_PARAM_STOCK_SIZE = 114
BLE_HCI_SET_EVENT_MASK_ADDRESS = 0x52B492
BLE_HCI_SET_EVENT_MASK_CODE_SIZE = 36
BLE_HCI_SET_EVENT_MASK_STOCK_SIZE = 40
BLE_HCI_RAND_SCAN_PROVIDERS = (
    ("set-rand-addr", "HciLeSetRandAddrCmd", 0x52B4BA, 36, 40, 0xB538, 0xBD38, True),
    ("set-scan-enable", "HciLeSetScanEnableCmd", 0x52B4E2, 28, 40, 0xB538, 0xBD38, False),
)
BLE_HCI_SCAN_DATA_PROVIDERS = (
    ("set-scan-param", "HciLeSetScanParamCmd", 0x52B50A, 56, 74, 0xE92D, 0x81F0, False),
    ("set-scan-resp-data", "HciLeSetScanRespDataCmd", 0x52B554, 72, 78, 0xB5F8, 0xE7F5, True),
)
BLE_HCI_ENCRYPT_CLASSIC_PROVIDERS = (
    ("start-encryption", "HciLeStartEncryptionCmd", 0x52B5A2, 70, 100, 0xE92D, 0x81F0, True),
    ("read-bd-addr", "HciReadBdAddrCmd", 0x52B606, 20, 26, 0xB508, 0xBD08, False),
    ("read-buf-size", "HciReadBufSizeCmd", 0x52B620, 20, 26, 0xB508, 0xBD08, False),
)
BLE_HCI_RSSI_PROVIDERS = (
    ("read-rssi", "HciReadRssiCmd", 0x52B63A, 28, 42, 0xB510, 0xBD10, False),
)
BLE_HCI_EVENT_MASK_PROVIDERS = (
    ("set-event-mask", "HciSetEventMaskCmd", 0x52B6BC, 36, 40, 0xB538, 0xBD38, True),
    ("set-event-mask-page2", "HciSetEventMaskPage2Cmd", 0x52B6E4, 36, 40, 0xB538, 0xBD38, True),
)
BLE_HCI_AUTH_TIMEOUT_PROVIDERS = (
    ("write-auth-timeout", "HciWriteAuthPayloadTimeout", 0x52B70C, 36, 56, 0xB538, 0xBD38, False),
)
BLE_HCI_RESOLVING_LIST_PROVIDERS = (
    ("add-resolving", "HciLeAddDeviceToResolvingListCmd", 0x52B744, 72, 80, 0xE92D, 0x81F0, True),
    ("remove-resolving", "HciLeRemoveDeviceFromResolvingList", 0x52B794, 38, 46, 0xB570, 0xBD70, False),
    ("clear-resolving", "HciLeClearResolvingList", 0x52B7C2, 20, 26, 0xB508, 0xBD08, False),
)
BLE_HCI_RESOLVING_CONTROL_PROVIDERS = (
    ("read-resolving-size", "HciLeReadResolvingListSize", 0x52B7DC, 20, 26, 0xB508, 0xBD08, False),
    ("set-resolution-enable", "HciLeSetAddrResolutionEnable", 0x52B7F6, 24, 34, 0xB510, 0xBD10, False),
    ("set-privacy-mode", "HciLeSetPrivacyModeCmd", 0x52B818, 42, 52, 0xB5F8, 0xBDF8, False),
)
BLE_HCI_VENDOR_CMD_PROVIDERS = (
    ("vendor-specific", "HciVendorSpecificCmd", 0x52B84C, 32, 46, 0xB570, 0xBD70, True),
)
BLE_HCI_PEER_SCA_PROVIDERS = (
    ("req-peer-sca", "audio_ble_hci_req_peer_sca_52b87a", 0x52B87A, 28, 42, 0xB510, 0xBD10, False),
)
BLE_SLAVE_FEATURES_SOURCE = Path("g2/src/apollo-main/ble/ble-slave/display_ble_slave_security.c")
BLE_SLAVE_FEATURES_PROVIDERS = (
    ("slave-set-features", "audio_ble_slave_set_features_52bacc", 0x52BACC, 50, 52, 0xB5F8, 0xBDF8, False),
)
BLE_SLAVE_SEC_REQ_PROVIDERS = (
    ("slave-sec-req", "audio_ble_dm_sec_slave_req_body", 0x52BB00, 32, 32, 0xB538, 0xBD38, False),
)
BLE_SLAVE_LTK_RSP_PROVIDERS = (
    ("slave-ltk-rsp", "audio_ble_dm_sec_resolve_52bb20", 0x52BB20, 68, 68, 0xE92D, 0x2007, False),
)
ATTS_CCC_ACCESSOR_SOURCE = Path("third-party/upstream/cordio/ble-host/sources/stack/att/atts_ccc.c")
ATTS_CCC_ACCESSOR_UNIT = "{gen}/cordio/ble-host/sources/stack/att/atts_ccc.c"
ATTS_CCC_ACCESSOR_PROVIDERS = (
    ("ccc-get", "AttsCccGet", 0x52C5F2, 20, 28, 0xB510, 0xBD10),
    ("ccc-set", "AttsCccSet", 0x52C60E, 20, 26, 0xB5B0, 0xBDB0),
)
ATTS_CCC_ENABLED_PROVIDERS = (
    ("ccc-enabled", "AttsCccEnabled", 0x52C628, 50, 56, 0xB5B0, 0xBFCC),
)
ATTS_SIGN_ACCESSOR_SOURCE = Path("g2/src/apollo-main/ble/ble-atts/display_ble_atts_sign_accessors.c")
ATTS_SIGN_ACCESSOR_PROVIDERS = (
    ("set-csrk", "AttsSetCsrk", 0x52DBB8, 24, 30, 0xB570, 0xBD70),
    ("set-counter", "AttsSetSignCounter", 0x52DBD6, 12, 14, 0xB510, 0xBD10),
    ("get-counter", "AttsGetSignCounter", 0x52DBE4, 10, 12, 0xB508, 0xBD08),
)
ATTS_SIGN_LOOKUP_UNIT = "{gen}/cordio/ble-host/sources/stack/att/atts_sign.c"
ATTS_SIGN_LOOKUP_ADDRESS = 0x52DA58
ATTS_SIGN_LOOKUP_STOCK_SIZE = 314
ATTS_SIGN_LOOKUP_LITERAL_ADDRESSES = {
    0x00: 0x78CCDC,  # WARN
    0x05: 0x52DB94,  # ERR in the stock lookup's literal pool
    0x09: 0x52DB98,  # ATT
    0x0D: 0x6DCAB4,  # stock source path
    0x6B: 0x77E2E4,  # function name
    0x7F: 0x73C6C0,  # invalid connection message
    0xA8: 0x78CCE4,  # INFO
    0xAD: 0x52DB9C,  # HCI
}
EM9305_INTERRUPT_PROVIDERS = (
    ("enable", "g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_simple.c",
     "audio_ble_hci_radio_enable_52dd58", 0x52DD58, 1),
    ("disable", "g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_children.c",
     "audio_ble_hci_radio_disable_52dd6a", 0x52DD6A, 0),
)
EM9305_DISABLE_SOURCE = Path("g2/src/apollo-main/ble/ble-hci/display_ble_hci_radio_children.c")
EM9305_DISABLE_SYMBOL = "audio_ble_hci_radio_pins_52dd7c"
EM9305_DISABLE_ADDRESS = 0x52DD7C
ATTS_CSF_HASH_STATUS_SOURCE = Path("g2/src/apollo-main/ble/ble-atts/display_ble_atts_hash_status_set.c")
ATTS_CSF_HASH_STATUS_ADDRESS = 0x52C6C0
ATTS_CSF_HASH_STATUS_STOCK_SIZE = 596
ATTS_CSF_HASH_STATUS_RODATA = {
    "complete": 0x75246C, "calculating": 0x769D44,
    "info": 0x78CC9C, "error": 0x52C91C, "warn": 0x78CA6C,
    "att": 0x52C920, "path": 0x6DC934, "name": 0x769D28,
    "hci": 0x52C924,
}
ATTS_CCC_INIT_ADDRESS = 0x52C244
ATTS_CCC_INIT_STOCK_SIZE = 384
ATTS_CCC_INIT_LITERAL_ADDRESSES = {
    0x00: 0x78CC9C,  # INFO
    0x05: 0x52C3C8,  # ERR
    0x09: 0x52C3CC,  # ATT
    0x0D: 0x6DC8D4,  # stock source path
    0x6A: 0x77E280,  # function name
    0x7B: 0x769CF0,  # trace message
    0x96: 0x78CA6C,  # WARN
    0x9B: 0x52C3C4,  # HCI
}
ATTS_CCC_CLEAR_ADDRESS = 0x52C3D0
ATTS_CCC_CLEAR_STOCK_SIZE = 546
ATTS_CCC_CLEAR_LITERAL_ADDRESSES = {
    0x00: 0x78CC94,  # INFO
    0x05: 0x52C3C8,  # ERR
    0xB1: 0x769D0C,  # trace message
    0x09: 0x52C3CC,  # ATT
    0x0D: 0x6DC8D4,  # stock source path
    0x9F: 0x77E294,  # function name
    0x96: 0x78CC8C,  # WARN
    0x9B: 0x52C3C4,  # HCI
    0xCD: 0x731C04,  # invalid connection trace
}
ATTS_CCC_FREE_ADDRESS = 0x52BE34
ATTS_CCC_FREE_STOCK_SIZE = 346
ATTS_CCC_FREE_LITERAL_ADDRESSES = {
    0x96: 0x78CC8C,  # WARN
    0x05: 0x52C3C8,  # ERR
    0x177: 0x747D64,  # invalid connection trace
    0x09: 0x52C3CC,  # ATT
    0x0D: 0x6DC8D4,  # stock source path
    0x168: 0x7852A0,  # function name
    0x00: 0x78CC94,  # INFO
    0x9B: 0x52C3C4,  # HCI
}
ATTS_CCC_ALLOC_ADDRESS = 0x52BB8A
ATTS_CCC_ALLOC_STOCK_SIZE = 352
ATTS_CCC_ALLOC_LITERAL_ADDRESSES = {
    0x96: 0x78CC8C,  # WARN
    0x05: 0x52C3C8,  # ERR
    0x142: 0x747D3C,  # invalid connection trace
    0x09: 0x52C3CC,  # ATT
    0x0D: 0x6DC8D4,  # stock source path
    0x132: 0x785280,  # function name
    0x00: 0x78CC94,  # INFO
    0x9B: 0x52C3C4,  # HCI
}
ATTS_CCC_GET_ADDRESS = 0x52BCEA
ATTS_CCC_GET_STOCK_SIZE = 316
ATTS_CCC_GET_LITERAL_ADDRESSES = {
    0x96: 0x78CC8C,  # WARN
    0x05: 0x52C3C8,  # ERR
    0x1AA: 0x752448,  # invalid connection trace
    0x09: 0x52C3CC,  # ATT
    0x0D: 0x6DC8D4,  # stock source path
    0x19C: 0x785290,  # function name
    0x00: 0x78CC94,  # INFO
    0x9B: 0x52C3C4,  # HCI
}
ATTS_CCC_MAIN_ADDRESS = 0x52C0AC
ATTS_CCC_MAIN_STOCK_SIZE = 376
ATTS_CCC_MAIN_LITERAL_ADDRESSES = {
    0x00: 0x78CC94,  # INFO
    0x05: 0x52C3C8,  # ERR
    0x10D: 0x747D8C,  # trace message
    0x09: 0x52C3CC,  # ATT
    0x0D: 0x6DC8D4,  # stock source path
    0xFC: 0x77E26C,  # function name
    0x96: 0x78CC8C,  # WARN
    0x9B: 0x52C3C4,  # HCI
}
ATTS_CCC_READ_ADDRESS = 0x52BF8E
ATTS_CCC_READ_STOCK_SIZE = 98
ATTS_CCC_WRITE_ADDRESS = 0x52BFF0
ATTS_CCC_WRITE_STOCK_SIZE = 174
ATTS_CCC_CBACK_ADDRESS = 0x52BB64
ATTS_CCC_CBACK_STOCK_SIZE = 38
ATTS_CCC_CBACK_BODY_ADDRESS = 0x52C394
ATTS_CCC_CBACK_BODY_SIZE = 40
ATTS_CCC_REGISTER_ADDRESS = 0x52C224
ATTS_CCC_REGISTER_STOCK_SIZE = 24
ATTS_CCC_REGISTER_BODY_ADDRESS = 0x52C5C0
ATTS_CCC_REGISTER_BODY_SIZE = 32
ATTS_CCC_TABLE_LEN_ADDRESS = 0x52C664
ATTS_CCC_TABLE_LEN_STOCK_SIZE = 6
ATTS_CCC_TABLE_LEN_BODY_ADDRESS = 0x52C5E0
ATTS_CCC_TABLE_LEN_BODY_SIZE = 12
ATTS_CSF_GET_STATUS_SOURCE = Path("g2/src/apollo-main/ble/ble-atts/display_ble_atts_hash_status_get.c")
ATTS_CSF_GET_STATUS_ADDRESS = 0x52C914
ATTS_CSF_GET_STATUS_STOCK_SIZE = 8
ATTS_CSF_GET_STATUS_BODY_ADDRESS = 0x52C8A8
ATTS_CSF_GET_STATUS_BODY_SIZE = 12
ATTS_CSF_REGISTER_SOURCE = Path("g2/src/apollo-main/ble/ble-atts/display_ble_atts_csf_register.c")
ATTS_CSF_REGISTER_ADDRESS = 0x52D4E0
ATTS_CSF_REGISTER_STOCK_SIZE = 8
ATTS_CSF_REGISTER_BODY_ADDRESS = 0x52C8B4
ATTS_CSF_REGISTER_BODY_SIZE = 12
SVC_CORE_GATT_CBACK_SOURCE = Path("g2/src/apollo-main/ble/svc-g2c/svc_core_g2.c")
SVC_CORE_GATT_CBACK_ADDRESS = 0x52DC1C
SVC_CORE_GATT_CBACK_STOCK_SIZE = 8
SVC_CORE_GATT_CBACK_BODY_ADDRESS = 0x52C8C0
SVC_CORE_GATT_CBACK_BODY_SIZE = 12
SVC_CORE_CAR_UPDATE_ADDRESS = 0x52DC24
SVC_CORE_CAR_UPDATE_STOCK_SIZE = 6
SVC_CORE_CAR_UPDATE_BODY_ADDRESS = 0x52C8CC
SVC_CORE_CAR_UPDATE_BODY_SIZE = 12
SVC_CORE_ADD_GROUP_ADDRESS = 0x52DBF0
SVC_CORE_ADD_GROUP_STOCK_SIZE = 44
SVC_CORE_ADD_GROUP_BODY_ADDRESS = 0x52C1D8
SVC_CORE_ADD_GROUP_BODY_SIZE = 64
SVC_DIS_ADD_GROUP_SOURCE = Path("g2/src/apollo-main/ble/svc-g2c/svc_dis_g2.c")
SVC_DIS_ADD_GROUP_ADDRESS = 0x53618C
SVC_DIS_ADD_GROUP_STOCK_SIZE = 48
SVC_DIS_ADD_GROUP_BODY_ADDRESS = 0x52C8D8
SVC_DIS_ADD_GROUP_BODY_SIZE = 48
EVEN_SERVICE_GROUPS_SOURCE = Path("g2/src/apollo-main/ble/C2-even-services/svc_even_groups.c")
EVEN_SERVICE_NAMES = ("ota", "eus", "ess", "efs", "nus")
EVEN_SERVICE_ADD_ADDRESSES = (0x5361BC, 0x5361D4, 0x5361EC, 0x536204, 0x53621C)
EVEN_SERVICE_CBACK_ADDRESSES = (0x5361C6, 0x5361DE, 0x5361F6, 0x53620E, 0x536226)
EVEN_SERVICE_GROUP_ADDRESSES = (0x20003BB8, 0x20003B4C, 0x20003B38,
                                0x20003B24, 0x20003BA4)
EVEN_SERVICE_BODY_ADDRESS = 0x55BEA8
SEC_INIT_SOURCE = Path("g2/src/apollo-main/ble/ble-sec/display_ble_sec_cb_storage.c")
SEC_INIT_ADDRESS = 0x536324
SEC_INIT_STOCK_SIZE = 42
SEC_INIT_SOURCE_SIZE = 36
SEC_CALLBACK_INIT_LAYOUT = (
    ("aes_entry", 0x53648E, 4, ".text.audio_sec_aes_init_53648e"),
    ("aes_body", 0x536494, 16, ".text.audio_sec_aes_init_53648e_body"),
    ("cmac", 0x5366CC, 16, ".text.audio_sec_cmac_init_5366cc"),
    ("ecc_entry", 0x5367CA, 4, ".text.audio_sec_ecc_init_5367ca"),
    ("ecc_body", 0x5367D0, 16, ".text.audio_sec_ecc_init_5367ca_body"),
)
HCI_HANDLER_INIT_SOURCE = "{gen}/cordio/ble-host/sources/stack/hci/hci_main.c"
HCI_HANDLER_INIT_ADDRESS = 0x5367F8
HCI_HANDLER_INIT_STOCK_SIZE = 28
HCI_HANDLER_INIT_SOURCE_SIZE = 22
HCI_REGISTER_ENTRY_SOURCE = Path("g2/src/apollo-main/ble/hci-core-reset/hci_core_reset.c")
HCI_REGISTER_LAYOUT = (
    ("evt_entry", 0x5367E4, 4, ".text.g2_hci_evt_register_entry"),
    ("sec_entry", 0x5367EA, 4, ".text.g2_hci_sec_register_entry"),
    ("acl_entry", 0x5367F0, 4, ".text.g2_hci_acl_register_entry"),
    ("evt_body", 0x55C778, 12, ".text.HciEvtRegister"),
    ("sec_body", 0x55C784, 12, ".text.HciSecRegister"),
    ("acl_body", 0x55C790, 14, ".text.HciAclRegister"),
)
HCI_CORE_PS_INIT_SOURCE = "{gen}/cordio/ble-host/sources/hci/ambiq/hci_core_ps.c"
HCI_CORE_PS_INIT_ADDRESS = 0x530C00
HCI_CORE_PS_INIT_STOCK_SIZE = 8
HCI_CORE_PS_INIT_SOURCE_SIZE = 4
HCI_NUM_CMPL_PKTS_ADDRESS = 0x530C08
HCI_NUM_CMPL_PKTS_STOCK_SIZE = 128
HCI_NUM_CMPL_PKTS_SOURCE_SIZE = 126
HCI_CORE_RECV_ADDRESS = 0x530C88
HCI_CORE_RECV_STOCK_SIZE = 42
HCI_CORE_RECV_SOURCE_SIZE = 34
HCI_CORE_HANDLER_ADDRESS = 0x530CB2
HCI_CORE_HANDLER_STOCK_SIZE = 126
HCI_CORE_HANDLER_SOURCE_SIZE = 118
HCI_HANDLER_ADDRESS = 0x536814
HCI_HANDLER_STOCK_SIZE = 12
HCI_HANDLER_SOURCE_SIZE = 6
BINDINGS = {
    "am_hal_wdt_stop_52a38a": 0x52A38A,
    "am_hal_wdt_config_52a2d8": 0x52A2D8,
    "am_hal_wdt_start_52a32c": 0x52A32C,
    "g2_wdt_config_20000950": 0x20000950,
}


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def load_packager():
    path = ROOT / "g2/tools/open_cfw.py"
    spec = importlib.util.spec_from_file_location("g2_watchdog_packager", path)
    assert spec and spec.loader
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def build(baseline: Path, output: Path, with_icache: bool = False,
          with_boot_delay: bool = False, with_reset_status: bool = False,
          with_wdt_config: bool = False, with_wdt_start: bool = False,
          with_wdt_stop: bool = False, with_wdt_restart: bool = False,
          with_clock_request: bool = False, with_clock_release: bool = False,
          with_clock_release_all: bool = False, with_clock_user: bool = False,
          with_clock_set: bool = False, with_clock_bit_count: bool = False,
          with_clock_any: bool = False, with_clock_count: bool = False,
          with_xtal_status: bool = False, with_xtal_release: bool = False,
          with_xtal_request: bool = False,
          with_clock_counter_wait: bool = False,
          with_hfadj_disable: bool = False,
          with_hf2adj_disable: bool = False,
          with_hfadj_apply: bool = False,
          with_hf2adj_apply: bool = False,
          with_clock_config: bool = False,
          with_lfrc_request: bool = False,
          with_lfrc_release: bool = False,
          with_xtal_ls_request: bool = False,
          with_xtal_ls_release: bool = False,
          with_ext_request: bool = False,
          with_ext_release: bool = False,
          with_hfrc_release: bool = False,
          with_hfrc2_release: bool = False,
          with_syspll_release: bool = False,
          with_audio_clock_stop: bool = False,
          with_pdm_clock_enable: bool = False,
          with_i2s_clock_enable: bool = False,
          with_pdm_clock_disable: bool = False,
          with_codec_pin_write: bool = False,
          with_codec_gpio_selector: bool = False,
          with_gpio_input: bool = False,
          with_nvic_helpers: bool = False,
          with_gpio_table: bool = False,
          with_gpio_bank_isrs: bool = False,
          with_gpio_irq59: bool = False,
          with_gpio_service: bool = False,
          with_gpio_irq_clear: bool = False,
          with_gpio_irq_status: bool = False,
          with_gpio_interrupt_suite: bool = False,
          with_gpio_state_write: bool = False,
          with_gpio_pinconfig: bool = False,
          with_gpio_interrupt_control: bool = False,
          with_iom_irq_helpers: bool = False,
          with_iom_cq_helpers: bool = False,
          with_iom_program_dma: bool = False,
          with_iom_interrupt_service: bool = False,
          with_iom_disable: bool = False,
          with_iom_lifecycle: bool = False,
          with_iom_transfer_helpers: bool = False,
          with_iom_control_helpers: bool = False,
          with_iom_cq_reset: bool = False,
          with_iom_divider: bool = False,
          with_iom_recover: bool = False,
          with_iom_radio_config: bool = False,
          with_iom_transfer_loops: bool = False,
          with_radio_platform_pins: bool = False,
          with_radio_context_init: bool = False,
          with_radio_acquire: bool = False,
          with_radio_reset: bool = False,
          with_radio_alt_mode: bool = False,
          with_radio_switch: bool = False,
          with_radio_serial_bytes: bool = False,
          with_radio_bus_select: bool = False,
          with_radio_tx_space: bool = False,
          with_radio_exchange_begin: bool = False,
          with_radio_context_check: bool = False,
          with_radio_context_setup: bool = False,
          with_radio_reset_wait: bool = False,
          with_radio_recover_pulse: bool = False,
          with_radio_pin_reset: bool = False,
          with_radio_exchange_receive: bool = False,
          with_radio_command_exchange: bool = False,
          with_radio_reconfigure_cells: bool = False,
          with_radio_erase_info: bool = False,
          with_radio_erase_nvm: bool = False,
          with_radio_crc_remote: bool = False,
          with_radio_update_write: bool = False,
          with_radio_write_command: bool = False,
          with_radio_update_current: bool = False,
          with_radio_update_check: bool = False,
          with_radio_crc_local: bool = False,
          with_radio_pump_prepare: bool = False,
          with_radio_read_command: bool = False,
          with_radio_read_revision: bool = False,
          with_radio_recover_special: bool = False,
          with_radio_recover_read: bool = False,
          with_radio_recover_set: bool = False,
          with_radio_recover_commit: bool = False,
          with_radio_nvm_commit: bool = False,
          with_radio_update_attempt: bool = False,
          with_radio_header_copy: bool = False,
          with_radio_file_size: bool = False,
          with_radio_file_mode: bool = False,
          with_radio_stack_reset: bool = False,
          with_radio_mode_state: bool = False,
          with_radio_mux_on: bool = False,
          with_radio_identifier_caps: bool = False,
          with_radio_identifier: bool = False,
          with_radio_identifier_details: bool = False,
          with_radio_state_prepare: bool = False,
          with_ble_subsystem_primary: bool = False,
          with_ble_subsystem_rows: bool = False,
          with_ble_subsystem_link: bool = False,
          with_ble_subsystem_init: bool = False,
          with_ble_privacy_start: bool = False,
          with_ble_hci_core_init: bool = False,
          with_ble_stack_state2: bool = False,
          with_ble_stack_state0: bool = False,
          with_ble_stack_shift1: bool = False,
          with_ble_calc128_trio: bool = False,
          with_ble_wsf_msg_send: bool = False,
          with_ble_wsf_msg_alloc_free: bool = False,
          with_ble_wsf_msg_data_alloc: bool = False,
          with_ble_wsf_msg_enq: bool = False,
          with_ble_wsf_queue_enq: bool = False,
          with_ble_wsf_queue_deq: bool = False,
          with_ble_wsf_queue_push: bool = False,
          with_ble_wsf_queue_insert: bool = False,
          with_ble_wsf_queue_remove: bool = False,
          with_ble_wsf_queue_count: bool = False,
          with_ble_wsf_os_next: bool = False,
          with_ble_wsf_msg_deq_peek: bool = False,
          with_ble_wsf_os_ready: bool = False,
          with_ble_wsf_task_lock: bool = False,
          with_ble_wsf_cs: bool = False,
          with_ble_wsf_task_msg_queue: bool = False,
          with_ble_wsf_task_set_ready: bool = False,
          with_ble_wsf_os_event: bool = False,
          with_ble_wsf_os_init: bool = False,
          with_ble_wsf_set_event: bool = False,
          with_ble_wsf_timer_expired: bool = False,
          with_ble_wsf_dispatcher: bool = False,
          with_ble_wsf_timer_interval: bool = False,
          with_ble_wsf_timer_ticks: bool = False,
          with_ble_wsf_timer_init: bool = False,
          with_ble_wsf_timer_start_stop: bool = False,
          with_ble_wsf_timer_remove: bool = False,
          with_ble_wsf_timer_insert: bool = False,
          with_ble_hci_core_setters: bool = False,
          with_ble_hci_reset_suite: bool = False,
          with_ble_hci_cmd_init: bool = False,
          with_ble_hci_cmd_recv_cmpl: bool = False,
          with_ble_hci_cmd_alloc: bool = False,
          with_ble_hci_disconnect: bool = False,
          with_ble_hci_cmd_send: bool = False,
          with_ble_hci_read_p256: bool = False,
          with_ble_hci_read_max_data_len: bool = False,
          with_ble_hci_le_encrypt: bool = False,
          with_ble_hci_noarg_reads: bool = False,
          with_ble_hci_ltk_responses: bool = False,
          with_ble_hci_read_remote_feat: bool = False,
          with_ble_hci_set_adv_enable: bool = False,
          with_ble_hci_set_adv_data: bool = False,
          with_ble_hci_set_adv_param: bool = False,
          with_ble_hci_set_event_mask: bool = False,
          with_ble_hci_rand_scan: bool = False,
          with_ble_hci_scan_data: bool = False,
          with_ble_hci_encrypt_classic: bool = False,
          with_ble_hci_rssi: bool = False,
          with_ble_hci_event_masks: bool = False,
          with_ble_hci_auth_timeout: bool = False,
          with_ble_hci_resolving_list: bool = False,
          with_ble_hci_resolving_controls: bool = False,
          with_ble_hci_vendor_cmd: bool = False,
          with_ble_hci_peer_sca: bool = False,
          with_ble_slave_features: bool = False,
          with_ble_slave_sec_req: bool = False,
          with_ble_slave_ltk_rsp: bool = False,
          with_atts_ccc_accessors: bool = False,
          with_atts_ccc_enabled: bool = False,
          with_atts_sign_accessors: bool = False,
          with_atts_sign_lookup: bool = False,
          with_em9305_interrupts: bool = False,
          with_em9305_disable: bool = False,
          with_atts_csf_hash_status: bool = False,
          with_atts_ccc_init: bool = False,
          with_atts_ccc_clear: bool = False,
          with_atts_ccc_free: bool = False,
          with_atts_ccc_alloc: bool = False,
          with_atts_ccc_get: bool = False,
          with_atts_ccc_main: bool = False,
          with_atts_ccc_read: bool = False,
          with_atts_ccc_write: bool = False,
          with_atts_ccc_cback: bool = False,
          with_atts_ccc_register: bool = False,
          with_atts_ccc_table_len: bool = False,
          with_atts_csf_get_status: bool = False,
          with_atts_csf_register: bool = False,
          with_svc_core_gatt_cback: bool = False,
          with_svc_core_car_update: bool = False,
          with_svc_core_add_group: bool = False,
          with_svc_dis_add_group: bool = False,
          with_even_service_groups: bool = False,
          with_sec_init: bool = False,
          with_sec_callback_inits: bool = False,
          with_hci_handler_init: bool = False,
          with_hci_registers: bool = False,
          with_hci_core_ps_init: bool = False,
          with_hci_num_cmpl_pkts: bool = False,
          with_hci_core_recv: bool = False,
          with_hci_core_handler: bool = False,
          with_hci_handler: bool = False) -> None:
    if with_boot_delay and not with_icache:
        raise ValueError("boot delay overlay requires the preceding instruction-cache overlay")
    if with_reset_status and not with_boot_delay:
        raise ValueError("reset status overlay requires the preceding boot delay overlay")
    if with_wdt_config and not with_reset_status:
        raise ValueError("watchdog configuration overlay requires the preceding reset status overlay")
    if with_wdt_start and not with_wdt_config:
        raise ValueError("watchdog start overlay requires the preceding configuration overlay")
    if with_wdt_stop and not with_wdt_start:
        raise ValueError("watchdog stop overlay requires the preceding start overlay")
    if with_wdt_restart and not with_wdt_stop:
        raise ValueError("watchdog restart overlay requires the preceding stop overlay")
    if with_clock_request and not with_wdt_restart:
        raise ValueError("clock request overlay requires the preceding watchdog restart overlay")
    if with_clock_release and not with_clock_request:
        raise ValueError("clock release overlay requires the preceding clock request overlay")
    if with_clock_release_all and not with_clock_release:
        raise ValueError("clock release-all overlay requires the preceding clock release overlay")
    if with_clock_user and not with_clock_release_all:
        raise ValueError("clock user overlay requires the preceding release-all overlay")
    if with_clock_set and not with_clock_user:
        raise ValueError("clock setter overlay requires the preceding user lookup overlay")
    if with_clock_bit_count and not with_clock_set:
        raise ValueError("clock bit-count overlay requires the preceding setter overlay")
    if with_clock_any and not with_clock_bit_count:
        raise ValueError("clock any overlay requires the preceding bit-count overlay")
    if with_clock_count and not with_clock_any:
        raise ValueError("clock count overlay requires the preceding any-request overlay")
    if with_xtal_status and not with_clock_count:
        raise ValueError("XTAL status overlay requires the preceding count overlay")
    if with_xtal_release and not with_xtal_status:
        raise ValueError("XTAL release overlay requires the preceding status overlay")
    if with_xtal_request and not with_xtal_release:
        raise ValueError("XTAL request overlay requires the preceding release overlay")
    if with_clock_counter_wait and not with_xtal_request:
        raise ValueError("clock counter wait overlay requires the preceding XTAL request overlay")
    if with_hfadj_disable and not with_clock_counter_wait:
        raise ValueError("HFADJ disable overlay requires the preceding counter wait overlay")
    if with_hf2adj_disable and not with_hfadj_disable:
        raise ValueError("HF2ADJ disable overlay requires the preceding HFADJ disable overlay")
    if with_hfadj_apply and not with_hf2adj_disable:
        raise ValueError("HFADJ apply overlay requires the preceding HF2ADJ disable overlay")
    if with_hf2adj_apply and not with_hfadj_apply:
        raise ValueError("HF2ADJ apply overlay requires the preceding HFADJ apply overlay")
    if with_clock_config and not with_hf2adj_apply:
        raise ValueError("clock configuration overlay requires the preceding HF2ADJ apply overlay")
    if with_lfrc_request and not with_clock_config:
        raise ValueError("LFRC request overlay requires the preceding clock configuration overlay")
    if with_lfrc_release and not with_lfrc_request:
        raise ValueError("LFRC release overlay requires the preceding LFRC request overlay")
    if with_xtal_ls_request and not with_lfrc_release:
        raise ValueError("XTAL LS request overlay requires the preceding LFRC release overlay")
    if with_xtal_ls_release and not with_xtal_ls_request:
        raise ValueError("XTAL LS release overlay requires the preceding XTAL LS request overlay")
    if with_ext_request and not with_xtal_ls_release:
        raise ValueError("external clock request overlay requires the preceding XTAL LS release overlay")
    if with_ext_release and not with_ext_request:
        raise ValueError("external clock release overlay requires the preceding request overlay")
    if with_hfrc_release and not with_ext_release:
        raise ValueError("HFRC release overlay requires the preceding external clock release overlay")
    if with_hfrc2_release and not with_hfrc_release:
        raise ValueError("HFRC2 release overlay requires the preceding HFRC release overlay")
    if with_syspll_release and not with_hfrc2_release:
        raise ValueError("SYSPLL release overlay requires the preceding HFRC2 release overlay")
    if with_audio_clock_stop and not with_syspll_release:
        raise ValueError("audio clock stop overlay requires the preceding SYSPLL release overlay")
    if with_pdm_clock_enable and not with_audio_clock_stop:
        raise ValueError("PDM clock enable overlay requires the preceding audio clock stop overlay")
    if with_i2s_clock_enable and not with_pdm_clock_enable:
        raise ValueError("I2S clock enable overlay requires the preceding PDM clock enable overlay")
    if with_pdm_clock_disable and not with_i2s_clock_enable:
        raise ValueError("PDM clock disable overlay requires the preceding I2S clock enable overlay")
    if with_codec_pin_write and not with_pdm_clock_disable:
        raise ValueError("codec pin write overlay requires the preceding PDM clock disable overlay")
    if with_codec_gpio_selector and not with_codec_pin_write:
        raise ValueError("codec GPIO selector overlay requires the preceding pin write overlay")
    if with_gpio_input and not with_codec_gpio_selector:
        raise ValueError("GPIO input overlay requires the preceding selector overlay")
    if with_nvic_helpers and not with_gpio_input:
        raise ValueError("NVIC helper overlay requires the preceding GPIO input overlay")
    if with_gpio_table and not with_nvic_helpers:
        raise ValueError("GPIO table overlay requires the preceding NVIC helper overlay")
    if with_gpio_bank_isrs and not with_gpio_table:
        raise ValueError("GPIO bank ISR overlay requires the preceding table overlay")
    if with_gpio_irq59 and not with_gpio_bank_isrs:
        raise ValueError("GPIO IRQ59 overlay requires the preceding bank ISR overlay")
    if with_gpio_service and not with_gpio_irq59:
        raise ValueError("GPIO interrupt service overlay requires the preceding IRQ59 overlay")
    if with_gpio_irq_clear and not with_gpio_service:
        raise ValueError("GPIO IRQ clear overlay requires the preceding service overlay")
    if with_gpio_irq_status and not with_gpio_irq_clear:
        raise ValueError("GPIO IRQ status overlay requires the preceding clear overlay")
    if with_gpio_interrupt_suite and not with_gpio_irq_status:
        raise ValueError("GPIO interrupt suite requires the preceding IRQ status overlay")
    if with_gpio_state_write and not with_gpio_interrupt_suite:
        raise ValueError("GPIO state write requires the preceding interrupt suite overlay")
    if with_gpio_pinconfig and not with_gpio_state_write:
        raise ValueError("GPIO pin configuration requires the preceding state write overlay")
    if with_gpio_interrupt_control and not with_gpio_pinconfig:
        raise ValueError("GPIO interrupt control requires the preceding pin configuration overlay")
    if with_iom_irq_helpers and not with_gpio_interrupt_control:
        raise ValueError("IOM IRQ helpers require the preceding GPIO interrupt control overlay")
    if with_iom_cq_helpers and not with_iom_irq_helpers:
        raise ValueError("IOM command queue helpers require the preceding IRQ helpers overlay")
    if with_iom_program_dma and not with_iom_cq_helpers:
        raise ValueError("IOM DMA programming requires the preceding command queue overlay")
    if with_iom_interrupt_service and not with_iom_program_dma:
        raise ValueError("IOM interrupt service requires the preceding DMA programming overlay")
    if with_iom_disable and not with_iom_interrupt_service:
        raise ValueError("IOM disable requires the preceding interrupt service overlay")
    if with_iom_lifecycle and not with_iom_disable:
        raise ValueError("IOM lifecycle requires the preceding disable overlay")
    if with_iom_transfer_helpers and not with_iom_lifecycle:
        raise ValueError("IOM transfer helpers require the preceding lifecycle overlay")
    if with_iom_control_helpers and not with_iom_transfer_helpers:
        raise ValueError("IOM control helpers require the preceding transfer overlay")
    if with_iom_cq_reset and not with_iom_control_helpers:
        raise ValueError("IOM command queue reset requires the preceding control overlay")
    if with_iom_divider and not with_iom_cq_reset:
        raise ValueError("IOM divider requires the preceding command queue reset overlay")
    if with_iom_recover and not with_iom_divider:
        raise ValueError("IOM recovery requires the preceding divider overlay")
    if with_iom_radio_config and not with_iom_recover:
        raise ValueError("IOM radio configuration requires the preceding recovery overlay")
    if with_iom_transfer_loops and not with_iom_radio_config:
        raise ValueError("IOM transfer loops require the preceding radio configuration overlay")
    if with_radio_platform_pins and not with_iom_transfer_loops:
        raise ValueError("Radio platform pins require the preceding IOM transfer loops")
    if with_radio_context_init and not with_radio_platform_pins:
        raise ValueError("Radio context init requires the preceding platform pin overlay")
    if with_radio_acquire and not with_radio_context_init:
        raise ValueError("Radio acquire requires the preceding context init overlay")
    if with_radio_reset and not with_radio_acquire:
        raise ValueError("Radio reset requires the preceding acquire overlay")
    if with_radio_alt_mode and not with_radio_reset:
        raise ValueError("Radio alternate pin mode requires the preceding reset overlay")
    if with_radio_switch and not with_radio_alt_mode:
        raise ValueError("Radio switch requires the preceding alternate pin overlay")
    if with_radio_serial_bytes and not with_radio_switch:
        raise ValueError("Radio serial bytes require the preceding switch overlay")
    if with_radio_bus_select and not with_radio_serial_bytes:
        raise ValueError("Radio bus select requires the preceding serial byte overlay")
    if with_radio_tx_space and not with_radio_bus_select:
        raise ValueError("Radio transmit space requires the preceding bus select overlay")
    if with_radio_exchange_begin and not with_radio_tx_space:
        raise ValueError("Radio exchange begin requires the preceding transmit-space overlay")
    if with_radio_context_check and not with_radio_exchange_begin:
        raise ValueError("Radio context check requires the preceding exchange overlay")
    if with_radio_context_setup and not with_radio_context_check:
        raise ValueError("Radio context setup requires the preceding check overlay")
    if with_radio_reset_wait and not with_radio_context_setup:
        raise ValueError("Radio reset wait requires the preceding context setup overlay")
    if with_radio_recover_pulse and not with_radio_reset_wait:
        raise ValueError("Radio recovery pulse requires the preceding reset wait overlay")
    if with_radio_pin_reset and not with_radio_recover_pulse:
        raise ValueError("Radio pin reset requires the preceding recovery pulse overlay")
    if with_radio_exchange_receive and not with_radio_pin_reset:
        raise ValueError("Radio exchange receive requires the preceding pin reset overlay")
    if with_radio_command_exchange and not with_radio_exchange_receive:
        raise ValueError("Radio command exchange requires the preceding receive overlay")
    if with_radio_reconfigure_cells and not with_radio_command_exchange:
        raise ValueError("Radio reconfiguration cells require the preceding command overlay")
    if with_radio_erase_info and not with_radio_reconfigure_cells:
        raise ValueError("Radio info erase requires the preceding configuration cells overlay")
    if with_radio_erase_nvm and not with_radio_erase_info:
        raise ValueError("Radio NVM erase requires the preceding info erase overlay")
    if with_radio_crc_remote and not with_radio_erase_nvm:
        raise ValueError("Radio remote CRC requires the preceding NVM erase overlay")
    if with_radio_update_write and not with_radio_crc_remote:
        raise ValueError("Radio update write requires the preceding CRC overlay")
    if with_radio_write_command and not with_radio_update_write:
        raise ValueError("Radio write command requires the preceding data-write overlay")
    if with_radio_update_current and not with_radio_write_command:
        raise ValueError("Radio current CRC requires the preceding write-command overlay")
    if with_radio_update_check and not with_radio_update_current:
        raise ValueError("Radio check CRC requires the preceding current CRC overlay")
    if with_radio_crc_local and not with_radio_update_check:
        raise ValueError("Radio local CRC requires the preceding check CRC overlay")
    if with_radio_pump_prepare and not with_radio_crc_local:
        raise ValueError("Radio pump setup requires the preceding local CRC overlay")
    if with_radio_read_command and not with_radio_pump_prepare:
        raise ValueError("Radio read command requires the preceding pump overlay")
    if with_radio_read_revision and not with_radio_read_command:
        raise ValueError("Radio revision wrapper requires the preceding read command overlay")
    if with_radio_recover_special and not with_radio_read_revision:
        raise ValueError("Radio recovery special command requires the preceding revision overlay")
    if with_radio_recover_read and not with_radio_recover_special:
        raise ValueError("Radio recovery read requires the preceding special command overlay")
    if with_radio_recover_set and not with_radio_recover_read:
        raise ValueError("Radio recovery set requires the preceding read command overlay")
    if with_radio_recover_commit and not with_radio_recover_set:
        raise ValueError("Radio recovery commit requires the preceding set command overlay")
    if with_radio_nvm_commit and not with_radio_recover_commit:
        raise ValueError("Radio NVM commit requires the preceding recovery commit overlay")
    if with_radio_update_attempt and not with_radio_nvm_commit:
        raise ValueError("Radio update attempt requires the preceding NVM commit overlay")
    if with_radio_header_copy and not with_radio_update_attempt:
        raise ValueError("Radio header copy requires the preceding update attempt overlay")
    if with_radio_file_size and not with_radio_header_copy:
        raise ValueError("Radio file size requires the preceding header copy overlay")
    if with_radio_file_mode and not with_radio_file_size:
        raise ValueError("Radio file mode requires the preceding file size overlay")
    if with_radio_stack_reset and not with_radio_file_mode:
        raise ValueError("Radio stack reset requires the preceding file mode overlay")
    if with_radio_mode_state and not with_radio_stack_reset:
        raise ValueError("Radio mode state requires the preceding stack reset overlay")
    if with_radio_mux_on and not with_radio_mode_state:
        raise ValueError("Radio mux on requires the preceding mode state overlay")
    if with_radio_identifier_caps and not with_radio_mux_on:
        raise ValueError("Radio identifier caps requires the preceding mux overlay")
    if with_radio_identifier and not with_radio_identifier_caps:
        raise ValueError("Radio identifier requires the preceding caps overlay")
    if with_radio_identifier_details and not with_radio_identifier:
        raise ValueError("Radio identifier details requires the preceding dispatcher overlay")
    if with_radio_state_prepare and not with_radio_identifier_details:
        raise ValueError("Radio state prepare requires the preceding identifier details overlay")
    if with_ble_subsystem_primary and not with_radio_state_prepare:
        raise ValueError("BLE subsystem callback requires the preceding radio state overlay")
    if with_ble_subsystem_rows and not with_ble_subsystem_primary:
        raise ValueError("BLE subsystem rows require the preceding callback overlay")
    if with_ble_subsystem_link and not with_ble_subsystem_rows:
        raise ValueError("BLE subsystem link requires the preceding rows overlay")
    if with_ble_subsystem_init and not with_ble_subsystem_link:
        raise ValueError("BLE subsystem init requires the preceding link overlay")
    if with_ble_privacy_start and not with_ble_subsystem_init:
        raise ValueError("BLE privacy start requires the preceding subsystem overlay")
    if with_ble_hci_core_init and not with_ble_privacy_start:
        raise ValueError("BLE HCI core init requires the preceding privacy overlay")
    if with_ble_stack_state2 and not with_ble_hci_core_init:
        raise ValueError("BLE stack state two requires the preceding HCI core overlay")
    if with_ble_stack_state0 and not with_ble_stack_state2:
        raise ValueError("BLE stack state zero requires the preceding state-two overlay")
    if with_ble_stack_shift1 and not with_ble_stack_state0:
        raise ValueError("BLE stack key shift requires the preceding state-zero overlay")
    if with_ble_calc128_trio and not with_ble_stack_shift1:
        raise ValueError("BLE Calc128 helpers require the preceding key shift overlay")
    if with_ble_wsf_msg_send and not with_ble_calc128_trio:
        raise ValueError("BLE WSF message send requires the preceding Calc128 overlay")
    if with_ble_wsf_msg_alloc_free and not with_ble_wsf_msg_send:
        raise ValueError("BLE WSF message allocation requires the preceding send overlay")
    if with_ble_wsf_msg_data_alloc and not with_ble_wsf_msg_alloc_free:
        raise ValueError("BLE WSF data allocation requires the preceding alloc/free overlay")
    if with_ble_wsf_msg_enq and not with_ble_wsf_msg_data_alloc:
        raise ValueError("BLE WSF enqueue requires the preceding data allocation overlay")
    if with_ble_wsf_queue_enq and not with_ble_wsf_msg_enq:
        raise ValueError("BLE WSF queue enqueue requires the preceding message enqueue overlay")
    if with_ble_wsf_queue_deq and not with_ble_wsf_queue_enq:
        raise ValueError("BLE WSF queue dequeue requires the preceding queue enqueue overlay")
    if with_ble_wsf_queue_push and not with_ble_wsf_queue_deq:
        raise ValueError("BLE WSF queue push requires the preceding queue dequeue overlay")
    if with_ble_wsf_queue_insert and not with_ble_wsf_queue_push:
        raise ValueError("BLE WSF queue insert requires the preceding queue push overlay")
    if with_ble_wsf_queue_remove and not with_ble_wsf_queue_insert:
        raise ValueError("BLE WSF queue remove requires the preceding queue insert overlay")
    if with_ble_wsf_queue_count and not with_ble_wsf_queue_remove:
        raise ValueError("BLE WSF queue count requires the preceding queue remove overlay")
    if with_ble_wsf_os_next and not with_ble_wsf_queue_count:
        raise ValueError("BLE WSF OS next handler requires the preceding queue count overlay")
    if with_ble_wsf_msg_deq_peek and not with_ble_wsf_os_next:
        raise ValueError("BLE WSF message dequeue and peek require the preceding OS handler overlay")
    if with_ble_wsf_os_ready and not with_ble_wsf_msg_deq_peek:
        raise ValueError("BLE WSF ready to sleep requires the preceding message overlay")
    if with_ble_wsf_task_lock and not with_ble_wsf_os_ready:
        raise ValueError("BLE WSF task lock requires the preceding ready overlay")
    if with_ble_wsf_cs and not with_ble_wsf_task_lock:
        raise ValueError("BLE WSF critical section requires the preceding task lock overlay")
    if with_ble_wsf_task_msg_queue and not with_ble_wsf_cs:
        raise ValueError("BLE WSF task message queue requires the preceding critical section overlay")
    if with_ble_wsf_task_set_ready and not with_ble_wsf_task_msg_queue:
        raise ValueError("BLE WSF task ready requires the preceding message queue overlay")
    if with_ble_wsf_os_event and not with_ble_wsf_task_set_ready:
        raise ValueError("BLE WSF OS event requires the preceding task ready overlay")
    if with_ble_wsf_os_init and not with_ble_wsf_os_event:
        raise ValueError("BLE WSF OS init requires the preceding event overlay")
    if with_ble_wsf_set_event and not with_ble_wsf_os_init:
        raise ValueError("BLE WSF set event requires the preceding OS init overlay")
    if with_ble_wsf_timer_expired and not with_ble_wsf_set_event:
        raise ValueError("BLE WSF expired timer requires the preceding set event overlay")
    if with_ble_wsf_dispatcher and not with_ble_wsf_timer_expired:
        raise ValueError("BLE WSF dispatcher requires the preceding expired timer overlay")
    if with_ble_wsf_timer_interval and not with_ble_wsf_dispatcher:
        raise ValueError("BLE WSF timer interval requires the preceding dispatcher overlay")
    if with_ble_wsf_timer_ticks and not with_ble_wsf_timer_interval:
        raise ValueError("BLE WSF timer ticks requires the preceding interval overlay")
    if with_ble_wsf_timer_init and not with_ble_wsf_timer_ticks:
        raise ValueError("BLE WSF timer init requires the preceding tick overlay")
    if with_ble_wsf_timer_start_stop and not with_ble_wsf_timer_init:
        raise ValueError("BLE WSF timer start/stop requires the preceding init overlay")
    if with_ble_wsf_timer_remove and not with_ble_wsf_timer_start_stop:
        raise ValueError("BLE WSF timer remove requires the preceding start/stop overlay")
    if with_ble_wsf_timer_insert and not with_ble_wsf_timer_remove:
        raise ValueError("BLE WSF timer insert requires the preceding remove overlay")
    if with_ble_hci_core_setters and not with_ble_wsf_timer_insert:
        raise ValueError("BLE HCI core setters require the preceding timer insert overlay")
    if with_ble_hci_reset_suite and not with_ble_hci_core_setters:
        raise ValueError("BLE HCI reset suite requires the preceding core setter overlay")
    if with_ble_hci_cmd_init and not with_ble_hci_reset_suite:
        raise ValueError("BLE HCI command init requires the preceding reset suite overlay")
    if with_ble_hci_cmd_recv_cmpl and not with_ble_hci_cmd_init:
        raise ValueError("BLE HCI command completion requires the preceding command init overlay")
    if with_ble_hci_cmd_alloc and not with_ble_hci_cmd_recv_cmpl:
        raise ValueError("BLE HCI command allocation requires the preceding completion overlay")
    if with_ble_hci_disconnect and not with_ble_hci_cmd_alloc:
        raise ValueError("BLE HCI disconnect requires the preceding command allocator overlay")
    if with_ble_hci_cmd_send and not with_ble_hci_disconnect:
        raise ValueError("BLE HCI command send requires the preceding disconnect overlay")
    if with_ble_hci_read_p256 and not with_ble_hci_cmd_send:
        raise ValueError("BLE HCI P256 read requires the preceding command send overlay")
    if with_ble_hci_read_max_data_len and not with_ble_hci_read_p256:
        raise ValueError("BLE HCI maximum data length read requires the preceding P256 read overlay")
    if with_ble_hci_le_encrypt and not with_ble_hci_read_max_data_len:
        raise ValueError("BLE HCI encrypt requires the preceding maximum data length read overlay")
    if with_ble_hci_noarg_reads and not with_ble_hci_le_encrypt:
        raise ValueError("BLE HCI no-argument reads require the preceding encrypt overlay")
    if with_ble_hci_ltk_responses and not with_ble_hci_noarg_reads:
        raise ValueError("BLE HCI LTK responses require the preceding no-argument read overlay")
    if with_ble_hci_read_remote_feat and not with_ble_hci_ltk_responses:
        raise ValueError("BLE HCI remote feature read requires the preceding LTK response overlay")
    if with_ble_hci_set_adv_enable and not with_ble_hci_read_remote_feat:
        raise ValueError("BLE HCI advertising enable requires the preceding remote feature overlay")
    if with_ble_hci_set_adv_data and not with_ble_hci_set_adv_enable:
        raise ValueError("BLE HCI advertising data requires the preceding advertising enable overlay")
    if with_ble_hci_set_adv_param and not with_ble_hci_set_adv_data:
        raise ValueError("BLE HCI advertising parameters require the preceding advertising data overlay")
    if with_ble_hci_set_event_mask and not with_ble_hci_set_adv_param:
        raise ValueError("BLE HCI event mask requires the preceding advertising parameters overlay")
    if with_ble_hci_rand_scan and not with_ble_hci_set_event_mask:
        raise ValueError("BLE HCI random address and scan enable require the preceding event mask overlay")
    if with_ble_hci_scan_data and not with_ble_hci_rand_scan:
        raise ValueError("BLE HCI scan parameters and response data require the preceding random address and scan enable overlay")
    if with_ble_hci_encrypt_classic and not with_ble_hci_scan_data:
        raise ValueError("BLE HCI encryption and classic reads require the preceding scan data overlay")
    if with_ble_hci_rssi and not with_ble_hci_encrypt_classic:
        raise ValueError("BLE HCI RSSI requires the preceding encryption and classic read overlay")
    if with_ble_hci_event_masks and not with_ble_hci_rssi:
        raise ValueError("BLE HCI event masks require the preceding RSSI overlay")
    if with_ble_hci_auth_timeout and not with_ble_hci_event_masks:
        raise ValueError("BLE HCI authenticated payload timeout requires the preceding event masks overlay")
    if with_ble_hci_resolving_list and not with_ble_hci_auth_timeout:
        raise ValueError("BLE HCI resolving list requires the preceding authenticated timeout overlay")
    if with_ble_hci_resolving_controls and not with_ble_hci_resolving_list:
        raise ValueError("BLE HCI resolving controls require the preceding resolving list overlay")
    if with_ble_hci_vendor_cmd and not with_ble_hci_resolving_controls:
        raise ValueError("BLE HCI vendor command requires the preceding resolving controls overlay")
    if with_ble_hci_peer_sca and not with_ble_hci_vendor_cmd:
        raise ValueError("BLE HCI peer SCA request requires the preceding vendor command overlay")
    if with_ble_slave_features and not with_ble_hci_peer_sca:
        raise ValueError("BLE slave features require the preceding peer SCA overlay")
    if with_ble_slave_sec_req and not with_ble_slave_features:
        raise ValueError("BLE slave security request requires the preceding feature overlay")
    if with_ble_slave_ltk_rsp and not with_ble_slave_sec_req:
        raise ValueError("BLE slave LTK response requires the preceding security request overlay")
    if with_atts_ccc_accessors and not with_ble_slave_ltk_rsp:
        raise ValueError("ATT CCC accessors require the preceding BLE LTK response overlay")
    if with_atts_ccc_enabled and not with_atts_ccc_accessors:
        raise ValueError("ATT CCC enabled requires the preceding accessor overlay")
    if with_atts_sign_accessors and not with_atts_ccc_enabled:
        raise ValueError("ATT sign accessors require the preceding CCC security overlay")
    if with_atts_sign_lookup and not with_atts_sign_accessors:
        raise ValueError("ATT sign lookup requires the preceding sign accessor overlay")
    if with_em9305_interrupts and not with_atts_sign_lookup:
        raise ValueError("EM9305 interrupts require the preceding ATT sign lookup overlay")
    if with_em9305_disable and not with_em9305_interrupts:
        raise ValueError("EM9305 disable requires the preceding interrupt overlay")
    if with_atts_csf_hash_status and not with_em9305_disable:
        raise ValueError("ATT CSF hash status requires the preceding EM9305 disable overlay")
    if with_atts_ccc_init and not with_atts_csf_hash_status:
        raise ValueError("ATT CCC init requires the preceding CSF hash status overlay")
    if with_atts_ccc_clear and not with_atts_ccc_init:
        raise ValueError("ATT CCC clear requires the preceding CCC init overlay")
    if with_atts_ccc_free and not with_atts_ccc_clear:
        raise ValueError("ATT CCC free requires the preceding CCC clear overlay")
    if with_atts_ccc_alloc and not with_atts_ccc_free:
        raise ValueError("ATT CCC alloc requires the preceding CCC free overlay")
    if with_atts_ccc_get and not with_atts_ccc_alloc:
        raise ValueError("ATT CCC get requires the preceding CCC alloc overlay")
    if with_atts_ccc_main and not with_atts_ccc_get:
        raise ValueError("ATT CCC main callback requires the preceding CCC get overlay")
    if with_atts_ccc_read and not with_atts_ccc_main:
        raise ValueError("ATT CCC read value requires the preceding CCC main callback overlay")
    if with_atts_ccc_write and not with_atts_ccc_read:
        raise ValueError("ATT CCC write value requires the preceding CCC read value overlay")
    if with_atts_ccc_cback and not with_atts_ccc_write:
        raise ValueError("ATT CCC event callback requires the preceding CCC write value overlay")
    if with_atts_ccc_register and not with_atts_ccc_cback:
        raise ValueError("ATT CCC register requires the preceding CCC event callback overlay")
    if with_atts_ccc_table_len and not with_atts_ccc_register:
        raise ValueError("ATT CCC table length requires the preceding CCC registration overlay")
    if with_atts_csf_get_status and not with_atts_ccc_table_len:
        raise ValueError("ATT CSF status getter requires the preceding CCC table length overlay")
    if with_atts_csf_register and not with_atts_csf_get_status:
        raise ValueError("ATT CSF register requires the preceding status getter overlay")
    if with_svc_core_gatt_cback and not with_atts_csf_register:
        raise ValueError("core GATT callback requires the preceding CSF registration overlay")
    if with_svc_core_car_update and not with_svc_core_gatt_cback:
        raise ValueError("core central-address update requires the preceding GATT callback overlay")
    if with_svc_core_add_group and not with_svc_core_car_update:
        raise ValueError("core service group requires the preceding central-address update overlay")
    if with_svc_dis_add_group and not with_svc_core_add_group:
        raise ValueError("device information group requires the preceding core service group overlay")
    if with_even_service_groups and not with_svc_dis_add_group:
        raise ValueError("product service groups require the preceding device information group overlay")
    if with_sec_init and not with_even_service_groups:
        raise ValueError("security initializer requires the preceding product service group overlay")
    if with_sec_callback_inits and not with_sec_init:
        raise ValueError("security callback initializers require the preceding security initializer overlay")
    if with_hci_handler_init and not with_sec_callback_inits:
        raise ValueError("HCI handler initialization requires the preceding security callback overlay")
    if with_hci_registers and not with_hci_handler_init:
        raise ValueError("HCI callback registration requires the preceding handler overlay")
    if with_hci_core_ps_init and not with_hci_registers:
        raise ValueError("HCI core packet service initialization requires the preceding registrations")
    if with_hci_num_cmpl_pkts and not with_hci_core_ps_init:
        raise ValueError("HCI completed packets requires the preceding core packet initializer")
    if with_hci_core_recv and not with_hci_num_cmpl_pkts:
        raise ValueError("HCI core receive requires the preceding completed-packets overlay")
    if with_hci_core_handler and not with_hci_core_recv:
        raise ValueError("HCI core handler requires the preceding receive overlay")
    if with_hci_handler and not with_hci_core_handler:
        raise ValueError("HCI dispatch handler requires the preceding core handler overlay")
    baseline = baseline.resolve()
    output = output.resolve()
    if output.exists():
        raise ValueError(f"output already exists: {output}")
    report = json.loads((baseline / "build-report.json").read_text())
    if report.get("compiler_mode", {}).get("mode") != "license-free" or report.get("source_completeness_proven") is not False:
        raise ValueError("baseline must be a license-free hybrid build")
    stock_bundle = (baseline / "g2-openCFW-s200_v2.2.6.10.evenota.bin").read_bytes()
    if digest(stock_bundle) != STOCK_BUNDLE_SHA256:
        raise ValueError("baseline bundle differs from locked stock")
    stock = (baseline / "payloads" / PAYLOAD).read_bytes()
    if digest(stock) != STOCK_PAYLOAD_SHA256:
        raise ValueError("baseline main payload differs from locked stock")
    offset = WRAPPER_SIZE + ADDRESS - LOAD_ADDRESS
    if not WRAPPER_SIZE <= offset < len(stock) - PROVIDER_SIZE:
        raise ValueError("provider address falls outside application")
    main_accounting = next(entry for entry in report["payloads"]
                           if entry["payload"] == "g2-apollo-main")
    owner = next((region for region in main_accounting["regions"]
                  if region["start"] <= offset and offset + PROVIDER_SIZE <= region["end"]), None)
    if owner is None or owner["owner"] != "binary-pull-through":
        raise ValueError("watchdog region is not fully stock-backed in baseline")

    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".g2-watchdog-overlay-", dir=output.parent) as temporary:
        stage = Path(temporary)
        qualification = stage / "qualification"
        command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                   "--out", str(qualification), "--source", str(SOURCE),
                   "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                   "--link-functions", "--match-functions"]
        with (stage / "compile.log").open("w") as log:
            subprocess.run(command, cwd=ROOT, check=True, stdout=log, stderr=subprocess.STDOUT)
        qualification_report = json.loads((qualification / "qualification.json").read_text())
        if qualification_report.get("candidate_units") != 1 or qualification_report.get("compiled_units") != 1:
            raise ValueError("watchdog source did not compile as one unit")
        obj = qualification / "compilation/0000/unit.o"
        matches = [item for item in functions(obj) if item["symbol"] == "watchdog_start_4b29d8"]
        if len(matches) != 1 or matches[0]["size"] != PROVIDER_SIZE:
            raise ValueError("watchdog provider is not one bounded 32-byte function")
        if {item["symbol"] for item in matches[0]["relocation_records"]} != set(BINDINGS):
            raise ValueError("watchdog relocation set changed")
        provider, link_command = link_function(obj, matches[0], ADDRESS, BINDINGS, stage / "linked")
        if len(provider) != PROVIDER_SIZE or provider == stock[offset:offset + PROVIDER_SIZE]:
            raise ValueError("watchdog source candidate has an unexpected body")

        image = bytearray(stock)
        image[offset:offset + PROVIDER_SIZE] = provider
        providers = [(offset, PROVIDER_SIZE)]
        icache_receipt = None
        if with_icache:
            icache_offset = WRAPPER_SIZE + ICACHE_ADDRESS - LOAD_ADDRESS
            icache_owner = next((region for region in main_accounting["regions"]
                                 if region["start"] <= icache_offset and
                                 icache_offset + ICACHE_PROVIDER_SIZE <= region["end"]), None)
            if icache_owner is None or icache_owner["owner"] != "binary-pull-through":
                raise ValueError("instruction cache region is not stock-backed in baseline")
            icache_qualification = stage / "icache-qualification"
            icache_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                              "--out", str(icache_qualification), "--source", str(ICACHE_SOURCE),
                              "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                              "--link-functions", "--match-functions"]
            with (stage / "icache-compile.log").open("w") as log:
                subprocess.run(icache_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            icache_report = json.loads((icache_qualification / "qualification.json").read_text())
            if icache_report.get("candidate_units") != 1 or icache_report.get("compiled_units") != 1:
                raise ValueError("instruction cache source did not compile as one unit")
            icache_obj = icache_qualification / "compilation/0000/unit.o"
            icache_matches = [item for item in functions(icache_obj)
                              if item["symbol"] == "am_hal_cachectrl_icache_enable"]
            if len(icache_matches) != 1 or icache_matches[0]["size"] != ICACHE_PROVIDER_SIZE:
                raise ValueError("instruction cache provider is not a bounded 68-byte function")
            if icache_matches[0]["relocation_records"]:
                raise ValueError("instruction cache function unexpectedly needs relocations")
            icache_provider, icache_link = link_function(icache_obj, icache_matches[0],
                                                         ICACHE_ADDRESS, {}, stage / "icache-linked")
            if len(icache_provider) != ICACHE_PROVIDER_SIZE:
                raise ValueError("instruction cache linked body changed size")
            image[icache_offset:icache_offset + ICACHE_PROVIDER_SIZE] = icache_provider
            providers.append((icache_offset, ICACHE_PROVIDER_SIZE))
            (stage / "icache-provider.bin").write_bytes(icache_provider)
            icache_receipt = {"source": str(ICACHE_SOURCE),
                              "source_sha256": digest((ROOT / ICACHE_SOURCE).read_bytes()),
                              "address": hex(ICACHE_ADDRESS), "bytes": ICACHE_PROVIDER_SIZE,
                              "stock_sha256": digest(stock[icache_offset:icache_offset + ICACHE_PROVIDER_SIZE]),
                              "source_region_sha256": digest(icache_provider),
                              "link_command": icache_link}
        delay_receipt = None
        if with_boot_delay:
            delay_offset = WRAPPER_SIZE + DELAY_ADDRESS - LOAD_ADDRESS
            delay_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= delay_offset and
                                delay_offset + DELAY_PROVIDER_SIZE <= region["end"]), None)
            if delay_owner is None or delay_owner["owner"] != "binary-pull-through":
                raise ValueError("boot delay region is not stock-backed in baseline")
            delay_qualification = stage / "delay-qualification"
            delay_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                             "--out", str(delay_qualification), "--source", str(DELAY_SOURCE),
                             "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                             "--link-functions", "--match-functions"]
            with (stage / "delay-compile.log").open("w") as log:
                subprocess.run(delay_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            delay_report = json.loads((delay_qualification / "qualification.json").read_text())
            if delay_report.get("candidate_units") != 1 or delay_report.get("compiled_units") != 1:
                raise ValueError("boot delay source did not compile as one unit")
            delay_obj = delay_qualification / "compilation/0000/unit.o"
            delay_matches = [item for item in functions(delay_obj)
                             if item["symbol"] == "audio_ble_hci_radio_reset_4910f4"]
            if len(delay_matches) != 1 or delay_matches[0]["size"] != DELAY_PROVIDER_SIZE:
                raise ValueError("boot delay provider is not a bounded 12-byte function")
            if {item["symbol"] for item in delay_matches[0]["relocation_records"]} != {
                    "audio_ble_vendor_yield_4807a0"}:
                raise ValueError("boot delay callee binding changed")
            delay_provider, delay_link = link_function(delay_obj, delay_matches[0],
                                                       DELAY_ADDRESS,
                                                       {"audio_ble_vendor_yield_4807a0": 0x4807A0},
                                                       stage / "delay-linked")
            if len(delay_provider) != DELAY_PROVIDER_SIZE:
                raise ValueError("boot delay linked body changed size")
            image[delay_offset:delay_offset + DELAY_PROVIDER_SIZE] = delay_provider
            providers.append((delay_offset, DELAY_PROVIDER_SIZE))
            (stage / "delay-provider.bin").write_bytes(delay_provider)
            delay_receipt = {"source": str(DELAY_SOURCE),
                             "source_sha256": digest((ROOT / DELAY_SOURCE).read_bytes()),
                             "address": hex(DELAY_ADDRESS), "bytes": DELAY_PROVIDER_SIZE,
                             "stock_sha256": digest(stock[delay_offset:delay_offset + DELAY_PROVIDER_SIZE]),
                             "source_region_sha256": digest(delay_provider),
                             "link_command": delay_link}
        reset_receipt = None
        if with_reset_status:
            reset_offset = WRAPPER_SIZE + RESET_ADDRESS - LOAD_ADDRESS
            reset_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= reset_offset and
                                reset_offset + RESET_PROVIDER_SIZE <= region["end"]), None)
            if reset_owner is None or reset_owner["owner"] != "binary-pull-through":
                raise ValueError("reset status region is not stock-backed in baseline")
            reset_qualification = stage / "reset-qualification"
            reset_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                             "--out", str(reset_qualification), "--source", str(RESET_SOURCE),
                             "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                             "--link-functions", "--match-functions"]
            with (stage / "reset-compile.log").open("w") as log:
                subprocess.run(reset_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            reset_report = json.loads((reset_qualification / "qualification.json").read_text())
            if reset_report.get("candidate_units") != 1 or reset_report.get("compiled_units") != 1:
                raise ValueError("reset status source did not compile as one unit")
            reset_obj = reset_qualification / "compilation/0000/unit.o"
            reset_matches = [item for item in functions(reset_obj)
                             if item["symbol"] == "audio_uart_ring_rtc_snapshot_4d3554"]
            if len(reset_matches) != 1 or reset_matches[0]["size"] != RESET_PROVIDER_SIZE:
                raise ValueError("reset status provider is not a bounded 96-byte function")
            if {item["symbol"] for item in reset_matches[0]["relocation_records"]} != {
                    "audio_uart_ring_rtc_shadow_200742ac"}:
                raise ValueError("reset status RAM binding changed")
            reset_provider, reset_link = link_function(reset_obj, reset_matches[0],
                                                       RESET_ADDRESS,
                                                       {"audio_uart_ring_rtc_shadow_200742ac": 0x200742AC},
                                                       stage / "reset-linked")
            if len(reset_provider) != RESET_PROVIDER_SIZE:
                raise ValueError("reset status linked body changed size")
            image[reset_offset:reset_offset + RESET_PROVIDER_SIZE] = reset_provider
            providers.append((reset_offset, RESET_PROVIDER_SIZE))
            (stage / "reset-provider.bin").write_bytes(reset_provider)
            reset_receipt = {"source": str(RESET_SOURCE),
                             "source_sha256": digest((ROOT / RESET_SOURCE).read_bytes()),
                             "address": hex(RESET_ADDRESS), "bytes": RESET_PROVIDER_SIZE,
                             "stock_sha256": digest(stock[reset_offset:reset_offset + RESET_PROVIDER_SIZE]),
                             "source_region_sha256": digest(reset_provider),
                             "link_command": reset_link}
        wdt_config_receipt = None
        if with_wdt_config:
            config_offset = WRAPPER_SIZE + WDT_CONFIG_ADDRESS - LOAD_ADDRESS
            config_owner = next((region for region in main_accounting["regions"]
                                 if region["start"] <= config_offset and
                                 config_offset + WDT_CONFIG_PROVIDER_SIZE <= region["end"]), None)
            if config_owner is None or config_owner["owner"] != "binary-pull-through":
                raise ValueError("watchdog configuration region is not stock-backed in baseline")
            wdt_qualification = stage / "wdt-qualification"
            wdt_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                           "--out", str(wdt_qualification), "--source", str(WDT_SOURCE),
                           "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                           "--link-functions", "--match-functions"]
            with (stage / "wdt-compile.log").open("w") as log:
                subprocess.run(wdt_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            wdt_report = json.loads((wdt_qualification / "qualification.json").read_text())
            if wdt_report.get("candidate_units") != 1 or wdt_report.get("compiled_units") != 1:
                raise ValueError("watchdog HAL source did not compile as one unit")
            wdt_obj = wdt_qualification / "compilation/0000/unit.o"
            config_matches = [item for item in functions(wdt_obj)
                              if item["symbol"] == "am_hal_wdt_config"]
            if len(config_matches) != 1 or config_matches[0]["size"] != WDT_CONFIG_PROVIDER_SIZE:
                raise ValueError("watchdog configuration provider is not a bounded 80-byte function")
            if config_matches[0]["relocation_records"]:
                raise ValueError("watchdog configuration function unexpectedly needs relocations")
            config_provider, config_link = link_function(wdt_obj, config_matches[0],
                                                         WDT_CONFIG_ADDRESS, {}, stage / "wdt-config-linked")
            if len(config_provider) != WDT_CONFIG_PROVIDER_SIZE:
                raise ValueError("watchdog configuration linked body changed size")
            image[config_offset:config_offset + WDT_CONFIG_PROVIDER_SIZE] = config_provider
            providers.append((config_offset, WDT_CONFIG_PROVIDER_SIZE))
            (stage / "wdt-config-provider.bin").write_bytes(config_provider)
            wdt_config_receipt = {"source": str(WDT_SOURCE),
                                  "source_sha256": digest((ROOT / WDT_SOURCE).read_bytes()),
                                  "address": hex(WDT_CONFIG_ADDRESS), "bytes": WDT_CONFIG_PROVIDER_SIZE,
                                  "stock_sha256": digest(stock[config_offset:config_offset + WDT_CONFIG_PROVIDER_SIZE]),
                                  "source_region_sha256": digest(config_provider),
                                  "link_command": config_link}
        wdt_start_receipt = None
        if with_wdt_start:
            start_offset = WRAPPER_SIZE + WDT_START_ADDRESS - LOAD_ADDRESS
            start_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= start_offset and
                                start_offset + WDT_START_PROVIDER_SIZE <= region["end"]), None)
            if start_owner is None or start_owner["owner"] != "binary-pull-through":
                raise ValueError("watchdog HAL start region is not stock-backed in baseline")
            start_matches = [item for item in functions(wdt_obj)
                             if item["symbol"] == "am_hal_wdt_start"]
            if len(start_matches) != 1 or start_matches[0]["size"] != WDT_START_PROVIDER_SIZE:
                raise ValueError("watchdog HAL start provider is not a bounded 72-byte function")
            if {item["symbol"] for item in start_matches[0]["relocation_records"]} != {
                    "am_hal_clkmgr_clock_request"}:
                raise ValueError("watchdog HAL start clock binding changed")
            start_provider, start_link = link_function(wdt_obj, start_matches[0],
                                                       WDT_START_ADDRESS,
                                                       {"am_hal_clkmgr_clock_request": 0x4C44BC},
                                                       stage / "wdt-start-linked")
            if len(start_provider) != WDT_START_PROVIDER_SIZE:
                raise ValueError("watchdog HAL start linked body changed size")
            image[start_offset:start_offset + WDT_START_PROVIDER_SIZE] = start_provider
            providers.append((start_offset, WDT_START_PROVIDER_SIZE))
            (stage / "wdt-start-provider.bin").write_bytes(start_provider)
            wdt_start_receipt = {"source": str(WDT_SOURCE),
                                 "source_sha256": digest((ROOT / WDT_SOURCE).read_bytes()),
                                 "address": hex(WDT_START_ADDRESS), "bytes": WDT_START_PROVIDER_SIZE,
                                 "stock_sha256": digest(stock[start_offset:start_offset + WDT_START_PROVIDER_SIZE]),
                                 "source_region_sha256": digest(start_provider),
                                 "link_command": start_link}
        wdt_stop_receipt = None
        if with_wdt_stop:
            stop_offset = WRAPPER_SIZE + WDT_STOP_ADDRESS - LOAD_ADDRESS
            stop_owner = next((region for region in main_accounting["regions"]
                               if region["start"] <= stop_offset and
                               stop_offset + WDT_STOP_PROVIDER_SIZE <= region["end"]), None)
            if stop_owner is None or stop_owner["owner"] != "binary-pull-through":
                raise ValueError("watchdog HAL stop region is not stock-backed in baseline")
            receipt = json.loads((wdt_qualification / "compilation/0000/receipt.json").read_text())
            pure_obj = stage / "wdt-stop-pure.o"
            dependency_file = stage / "wdt-stop-pure.d"
            pure_command = receipt["argv"].copy()
            pure_command.insert(pure_command.index("--") + 1, "-mpure-code")
            pure_command[pure_command.index("-MF") + 1] = str(dependency_file)
            pure_command[pure_command.index("-o") + 1] = str(pure_obj)
            with (stage / "wdt-stop-compile.log").open("w") as log:
                subprocess.run(pure_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            stop_matches = [item for item in functions(pure_obj)
                            if item["symbol"] == "am_hal_wdt_stop"]
            if len(stop_matches) != 1 or stop_matches[0]["size"] != WDT_STOP_PROVIDER_SIZE:
                raise ValueError("watchdog HAL pure-code stop is not a bounded 66-byte function")
            if {item["symbol"] for item in stop_matches[0]["relocation_records"]} != {
                    "am_hal_clkmgr_clock_release"}:
                raise ValueError("watchdog HAL stop clock binding changed")
            disassembly = subprocess.run(["arm-none-eabi-objdump", "-d",
                                          "--section=.text.am_hal_wdt_stop", str(pure_obj)],
                                         check=True, capture_output=True, text=True).stdout
            if "[pc," in disassembly or "\tadr" in disassembly:
                raise ValueError("watchdog HAL stop contains a PC-relative literal")
            stop_link_dir = stage / "wdt-stop-linked"
            stop_link_dir.mkdir()
            stop_script = stop_link_dir / "layout.ld"
            stop_script.write_text(f"SECTIONS {{ .provider 0x{WDT_STOP_ADDRESS:x} : SUBALIGN(2) "
                                   "{ *(.text.am_hal_wdt_stop) }\n/DISCARD/ : { *(*) } }\n")
            stop_elf = stop_link_dir / "provider.elf"
            stop_link = ["arm-none-eabi-ld", "-T", str(stop_script), "-o", str(stop_elf),
                         str(pure_obj), "--defsym=am_hal_clkmgr_clock_release=0x4c4530"]
            linked = subprocess.run(stop_link, capture_output=True, text=True)
            (stop_link_dir / "link.log").write_text(linked.stdout + linked.stderr)
            if linked.returncode:
                raise ValueError("watchdog HAL stop pure-code link failed")
            linked_matches = [item for item in functions(stop_elf)
                              if item["symbol"] == "am_hal_wdt_stop"]
            if (len(linked_matches) != 1 or
                    linked_matches[0]["address"] != WDT_STOP_ADDRESS or
                    linked_matches[0]["size"] != WDT_STOP_PROVIDER_SIZE or
                    linked_matches[0]["relocations"]):
                raise ValueError("watchdog HAL stop linked shape changed")
            stop_provider = linked_matches[0]["data"]
            image[stop_offset:stop_offset + WDT_STOP_PROVIDER_SIZE] = stop_provider
            providers.append((stop_offset, WDT_STOP_PROVIDER_SIZE))
            (stage / "wdt-stop-provider.bin").write_bytes(stop_provider)
            wdt_stop_receipt = {"source": str(WDT_SOURCE),
                                "source_sha256": digest((ROOT / WDT_SOURCE).read_bytes()),
                                "address": hex(WDT_STOP_ADDRESS), "bytes": WDT_STOP_PROVIDER_SIZE,
                                "stock_sha256": digest(stock[stop_offset:stop_offset + WDT_STOP_PROVIDER_SIZE]),
                                "source_region_sha256": digest(stop_provider),
                                "compile_command": pure_command, "link_command": stop_link}
        wdt_restart_receipt = None
        if with_wdt_restart:
            restart_offset = WRAPPER_SIZE + WDT_RESTART_ADDRESS - LOAD_ADDRESS
            restart_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= restart_offset and
                                  restart_offset + WDT_RESTART_PROVIDER_SIZE <= region["end"]), None)
            if restart_owner is None or restart_owner["owner"] != "binary-pull-through":
                raise ValueError("watchdog HAL restart region is not stock-backed in baseline")
            restart_matches = [item for item in functions(pure_obj)
                               if item["symbol"] == "am_hal_wdt_restart"]
            if (len(restart_matches) != 1 or
                    restart_matches[0]["size"] != WDT_RESTART_PROVIDER_SIZE or
                    restart_matches[0]["relocation_records"]):
                raise ValueError("watchdog HAL restart is not a bounded relocation-free 20-byte function")
            restart_disassembly = subprocess.run(["arm-none-eabi-objdump", "-d",
                                                 "--section=.text.am_hal_wdt_restart", str(pure_obj)],
                                                check=True, capture_output=True, text=True).stdout
            if "[pc," in restart_disassembly or "\tadr" in restart_disassembly:
                raise ValueError("watchdog HAL restart contains a PC-relative literal")
            restart_link_dir = stage / "wdt-restart-linked"
            restart_link_dir.mkdir()
            restart_script = restart_link_dir / "layout.ld"
            restart_script.write_text(f"SECTIONS {{ .provider 0x{WDT_RESTART_ADDRESS:x} : SUBALIGN(2) "
                                      "{ *(.text.am_hal_wdt_restart) }\n/DISCARD/ : { *(*) } }\n")
            restart_elf = restart_link_dir / "provider.elf"
            restart_link = ["arm-none-eabi-ld", "-T", str(restart_script), "-o", str(restart_elf),
                            str(pure_obj)]
            linked = subprocess.run(restart_link, capture_output=True, text=True)
            (restart_link_dir / "link.log").write_text(linked.stdout + linked.stderr)
            if linked.returncode:
                raise ValueError("watchdog HAL restart pure-code link failed")
            linked_matches = [item for item in functions(restart_elf)
                              if item["symbol"] == "am_hal_wdt_restart"]
            if (len(linked_matches) != 1 or
                    linked_matches[0]["address"] != WDT_RESTART_ADDRESS or
                    linked_matches[0]["size"] != WDT_RESTART_PROVIDER_SIZE or
                    linked_matches[0]["relocations"]):
                raise ValueError("watchdog HAL restart linked shape changed")
            restart_provider = linked_matches[0]["data"]
            image[restart_offset:restart_offset + WDT_RESTART_PROVIDER_SIZE] = restart_provider
            providers.append((restart_offset, WDT_RESTART_PROVIDER_SIZE))
            (stage / "wdt-restart-provider.bin").write_bytes(restart_provider)
            wdt_restart_receipt = {"source": str(WDT_SOURCE),
                                   "source_sha256": digest((ROOT / WDT_SOURCE).read_bytes()),
                                   "address": hex(WDT_RESTART_ADDRESS), "bytes": WDT_RESTART_PROVIDER_SIZE,
                                   "stock_sha256": digest(stock[restart_offset:restart_offset + WDT_RESTART_PROVIDER_SIZE]),
                                   "source_region_sha256": digest(restart_provider),
                                   "compile_command": pure_command, "link_command": restart_link}
        clock_request_receipt = None
        if with_clock_request:
            clock_offset = WRAPPER_SIZE + CLOCK_REQUEST_ADDRESS - LOAD_ADDRESS
            clock_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= clock_offset and
                                clock_offset + CLOCK_REQUEST_PROVIDER_SIZE <= region["end"]), None)
            if clock_owner is None or clock_owner["owner"] != "binary-pull-through":
                raise ValueError("clock request region is not stock-backed in baseline")
            clock_qualification = stage / "clock-qualification"
            clock_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                             "--out", str(clock_qualification), "--source", str(CLOCK_REQUEST_SOURCE),
                             "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                             "--link-functions", "--match-functions"]
            with (stage / "clock-compile.log").open("w") as log:
                subprocess.run(clock_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            clock_report = json.loads((clock_qualification / "qualification.json").read_text())
            if clock_report.get("candidate_units") != 1 or clock_report.get("compiled_units") != 1:
                raise ValueError("clock request source did not compile as one unit")
            clock_obj = clock_qualification / "compilation/0000/unit.o"
            clock_matches = [item for item in functions(clock_obj)
                             if item["symbol"] == "am_hal_clkmgr_clock_request"]
            if len(clock_matches) != 1 or clock_matches[0]["size"] != CLOCK_REQUEST_PROVIDER_SIZE:
                raise ValueError("clock request provider is not a bounded 70-byte function")
            if {item["symbol"] for item in clock_matches[0]["relocation_records"]} != set(CLOCK_REQUEST_BINDINGS):
                raise ValueError("clock request stock callee binding set changed")
            clock_provider, clock_link = link_function(clock_obj, clock_matches[0],
                                                       CLOCK_REQUEST_ADDRESS, CLOCK_REQUEST_BINDINGS,
                                                       stage / "clock-linked")
            if len(clock_provider) != CLOCK_REQUEST_PROVIDER_SIZE:
                raise ValueError("clock request linked body changed size")
            image[clock_offset:clock_offset + CLOCK_REQUEST_PROVIDER_SIZE] = clock_provider
            providers.append((clock_offset, CLOCK_REQUEST_PROVIDER_SIZE))
            (stage / "clock-provider.bin").write_bytes(clock_provider)
            clock_request_receipt = {"source": str(CLOCK_REQUEST_SOURCE),
                                     "source_sha256": digest((ROOT / CLOCK_REQUEST_SOURCE).read_bytes()),
                                     "address": hex(CLOCK_REQUEST_ADDRESS), "bytes": CLOCK_REQUEST_PROVIDER_SIZE,
                                     "stock_sha256": digest(stock[clock_offset:clock_offset + CLOCK_REQUEST_PROVIDER_SIZE]),
                                     "source_region_sha256": digest(clock_provider),
                                     "bindings": {name: hex(value) for name, value in CLOCK_REQUEST_BINDINGS.items()},
                                     "link_command": clock_link}
        clock_release_receipt = None
        if with_clock_release:
            release_offset = WRAPPER_SIZE + CLOCK_RELEASE_ADDRESS - LOAD_ADDRESS
            release_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= release_offset and
                                  release_offset + CLOCK_RELEASE_PROVIDER_SIZE <= region["end"]), None)
            if release_owner is None or release_owner["owner"] != "binary-pull-through":
                raise ValueError("clock release region is not stock-backed in baseline")
            release_obj = clock_qualification / "compilation/0000/unit.o"
            release_matches = [item for item in functions(release_obj)
                               if item["symbol"] == "am_hal_clkmgr_clock_release"]
            if len(release_matches) != 1 or release_matches[0]["size"] != CLOCK_RELEASE_PROVIDER_SIZE:
                raise ValueError("clock release provider is not a bounded 70-byte function")
            if {item["symbol"] for item in release_matches[0]["relocation_records"]} != set(CLOCK_RELEASE_BINDINGS):
                raise ValueError("clock release stock callee binding set changed")
            release_provider, release_link = link_function(release_obj, release_matches[0],
                                                           CLOCK_RELEASE_ADDRESS, CLOCK_RELEASE_BINDINGS,
                                                           stage / "clock-release-linked")
            if len(release_provider) != CLOCK_RELEASE_PROVIDER_SIZE:
                raise ValueError("clock release linked body changed size")
            image[release_offset:release_offset + CLOCK_RELEASE_PROVIDER_SIZE] = release_provider
            providers.append((release_offset, CLOCK_RELEASE_PROVIDER_SIZE))
            (stage / "clock-release-provider.bin").write_bytes(release_provider)
            clock_release_receipt = {"source": str(CLOCK_RELEASE_SOURCE),
                                     "source_sha256": digest((ROOT / CLOCK_RELEASE_SOURCE).read_bytes()),
                                     "address": hex(CLOCK_RELEASE_ADDRESS), "bytes": CLOCK_RELEASE_PROVIDER_SIZE,
                                     "stock_sha256": digest(stock[release_offset:release_offset + CLOCK_RELEASE_PROVIDER_SIZE]),
                                     "source_region_sha256": digest(release_provider),
                                     "bindings": {name: hex(value) for name, value in CLOCK_RELEASE_BINDINGS.items()},
                                     "link_command": release_link}
        clock_release_all_receipt = None
        if with_clock_release_all:
            release_all_offset = WRAPPER_SIZE + CLOCK_RELEASE_ALL_ADDRESS - LOAD_ADDRESS
            release_all_owner = next((region for region in main_accounting["regions"]
                                      if region["start"] <= release_all_offset and
                                      release_all_offset + CLOCK_RELEASE_ALL_PROVIDER_SIZE <= region["end"]), None)
            if release_all_owner is None or release_all_owner["owner"] != "binary-pull-through":
                raise ValueError("clock release-all region is not stock-backed in baseline")
            release_all_qualification = stage / "clock-release-all-qualification"
            release_all_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                                   "--out", str(release_all_qualification), "--source", str(CLOCK_RELEASE_ALL_SOURCE),
                                   "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                                   "--link-functions", "--match-functions"]
            with (stage / "clock-release-all-compile.log").open("w") as log:
                subprocess.run(release_all_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            release_all_report = json.loads((release_all_qualification / "qualification.json").read_text())
            if release_all_report.get("candidate_units") != 1 or release_all_report.get("compiled_units") != 1:
                raise ValueError("clock release-all source did not compile as one unit")
            release_all_obj = release_all_qualification / "compilation/0000/unit.o"
            release_all_matches = [item for item in functions(release_all_obj)
                                   if item["symbol"] == "am_hal_clkmgr_clock_release_all"]
            if len(release_all_matches) != 1 or release_all_matches[0]["size"] != CLOCK_RELEASE_ALL_PROVIDER_SIZE:
                raise ValueError("clock release-all provider is not a bounded 42-byte function")
            if {item["symbol"] for item in release_all_matches[0]["relocation_records"]} != set(CLOCK_RELEASE_ALL_BINDINGS):
                raise ValueError("clock release-all stock callee binding set changed")
            release_all_provider, release_all_link = link_function(release_all_obj, release_all_matches[0],
                                                                   CLOCK_RELEASE_ALL_ADDRESS, CLOCK_RELEASE_ALL_BINDINGS,
                                                                   stage / "clock-release-all-linked")
            if len(release_all_provider) != CLOCK_RELEASE_ALL_PROVIDER_SIZE:
                raise ValueError("clock release-all linked body changed size")
            image[release_all_offset:release_all_offset + CLOCK_RELEASE_ALL_PROVIDER_SIZE] = release_all_provider
            providers.append((release_all_offset, CLOCK_RELEASE_ALL_PROVIDER_SIZE))
            (stage / "clock-release-all-provider.bin").write_bytes(release_all_provider)
            clock_release_all_receipt = {"source": str(CLOCK_RELEASE_ALL_SOURCE),
                                         "source_sha256": digest((ROOT / CLOCK_RELEASE_ALL_SOURCE).read_bytes()),
                                         "address": hex(CLOCK_RELEASE_ALL_ADDRESS), "bytes": CLOCK_RELEASE_ALL_PROVIDER_SIZE,
                                         "stock_sha256": digest(stock[release_all_offset:release_all_offset + CLOCK_RELEASE_ALL_PROVIDER_SIZE]),
                                         "source_region_sha256": digest(release_all_provider),
                                         "bindings": {name: hex(value) for name, value in CLOCK_RELEASE_ALL_BINDINGS.items()},
                                         "link_command": release_all_link}
        clock_user_receipt = None
        if with_clock_user:
            user_offset = WRAPPER_SIZE + CLOCK_USER_ADDRESS - LOAD_ADDRESS
            user_owner = next((region for region in main_accounting["regions"]
                               if region["start"] <= user_offset and
                               user_offset + CLOCK_USER_PROVIDER_SIZE <= region["end"]), None)
            if user_owner is None or user_owner["owner"] != "binary-pull-through":
                raise ValueError("clock user region is not stock-backed in baseline")
            user_qualification = stage / "clock-user-qualification"
            user_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                            "--out", str(user_qualification), "--source", str(CLOCK_USER_SOURCE),
                            "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                            "--link-functions", "--match-functions"]
            with (stage / "clock-user-compile.log").open("w") as log:
                subprocess.run(user_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            user_report = json.loads((user_qualification / "qualification.json").read_text())
            if user_report.get("candidate_units") != 1 or user_report.get("compiled_units") != 1:
                raise ValueError("clock user source did not compile as one unit")
            user_obj = user_qualification / "compilation/0000/unit.o"
            user_matches = [item for item in functions(user_obj) if item["symbol"] == "audio_clock_user"]
            if len(user_matches) != 1 or user_matches[0]["size"] != CLOCK_USER_PROVIDER_SIZE:
                raise ValueError("clock user provider is not a bounded 32-byte function")
            if {item["symbol"] for item in user_matches[0]["relocation_records"]} != set(CLOCK_USER_BINDINGS):
                raise ValueError("clock user stock RAM binding set changed")
            user_provider, user_link = link_function(user_obj, user_matches[0], CLOCK_USER_ADDRESS,
                                                     CLOCK_USER_BINDINGS, stage / "clock-user-linked")
            if len(user_provider) != CLOCK_USER_PROVIDER_SIZE:
                raise ValueError("clock user linked body changed size")
            image[user_offset:user_offset + CLOCK_USER_PROVIDER_SIZE] = user_provider
            providers.append((user_offset, CLOCK_USER_PROVIDER_SIZE))
            (stage / "clock-user-provider.bin").write_bytes(user_provider)
            clock_user_receipt = {"source": str(CLOCK_USER_SOURCE),
                                  "source_sha256": digest((ROOT / CLOCK_USER_SOURCE).read_bytes()),
                                  "address": hex(CLOCK_USER_ADDRESS), "bytes": CLOCK_USER_PROVIDER_SIZE,
                                  "stock_sha256": digest(stock[user_offset:user_offset + CLOCK_USER_PROVIDER_SIZE]),
                                  "source_region_sha256": digest(user_provider),
                                  "bindings": {name: hex(value) for name, value in CLOCK_USER_BINDINGS.items()},
                                  "link_command": user_link}
        clock_set_receipt = None
        if with_clock_set:
            set_offset = WRAPPER_SIZE + CLOCK_SET_ADDRESS - LOAD_ADDRESS
            set_owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= set_offset and
                              set_offset + CLOCK_SET_PROVIDER_SIZE <= region["end"]), None)
            if set_owner is None or set_owner["owner"] != "binary-pull-through":
                raise ValueError("clock setter region is not stock-backed in baseline")
            user_compile = json.loads((user_qualification / "compilation/0000/receipt.json").read_text())
            set_obj = stage / "clock-set-pure.o"
            set_dep = stage / "clock-set-pure.d"
            set_command = user_compile["argv"].copy()
            set_command[set_command.index("--") + 1:set_command.index("--") + 1] = [
                "-mpure-code", "-falign-functions=2"]
            set_command[set_command.index("-MF") + 1] = str(set_dep)
            set_command[set_command.index("-o") + 1] = str(set_obj)
            with (stage / "clock-set-compile.log").open("w") as log:
                subprocess.run(set_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            set_matches = [item for item in functions(set_obj) if item["symbol"] == "audio_clock_set"]
            if len(set_matches) != 1 or set_matches[0]["size"] != CLOCK_SET_PROVIDER_SIZE:
                raise ValueError("clock setter is not a bounded 84-byte function")
            if any(item["kind"] != "code" for item in set_matches[0]["content_ranges"]):
                raise ValueError("clock setter pure-code body contains embedded data")
            if {item["symbol"] for item in set_matches[0]["relocation_records"]} != set(CLOCK_SET_BINDINGS):
                raise ValueError("clock setter stock RAM binding changed")
            set_provider, set_link = link_function(set_obj, set_matches[0], CLOCK_SET_ADDRESS,
                                                   CLOCK_SET_BINDINGS, stage / "clock-set-linked")
            if len(set_provider) != CLOCK_SET_PROVIDER_SIZE:
                raise ValueError("clock setter linked body changed size")
            image[set_offset:set_offset + CLOCK_SET_PROVIDER_SIZE] = set_provider
            providers.append((set_offset, CLOCK_SET_PROVIDER_SIZE))
            (stage / "clock-set-provider.bin").write_bytes(set_provider)
            clock_set_receipt = {"source": str(CLOCK_SET_SOURCE),
                                 "source_sha256": digest((ROOT / CLOCK_SET_SOURCE).read_bytes()),
                                 "address": hex(CLOCK_SET_ADDRESS), "bytes": CLOCK_SET_PROVIDER_SIZE,
                                 "stock_sha256": digest(stock[set_offset:set_offset + CLOCK_SET_PROVIDER_SIZE]),
                                 "source_region_sha256": digest(set_provider),
                                 "bindings": {name: hex(value) for name, value in CLOCK_SET_BINDINGS.items()},
                                 "compile_command": set_command, "link_command": set_link}
        clock_bit_count_receipt = None
        if with_clock_bit_count:
            bit_count_offset = WRAPPER_SIZE + CLOCK_BIT_COUNT_ADDRESS - LOAD_ADDRESS
            bit_count_owner = next((region for region in main_accounting["regions"]
                                    if region["start"] <= bit_count_offset and
                                    bit_count_offset + CLOCK_BIT_COUNT_PROVIDER_SIZE <= region["end"]), None)
            if bit_count_owner is None or bit_count_owner["owner"] != "binary-pull-through":
                raise ValueError("clock bit-count region is not stock-backed in baseline")
            bit_count_matches = [item for item in functions(user_obj)
                                 if item["symbol"] == "audio_clock_bit_count"]
            if len(bit_count_matches) != 1 or bit_count_matches[0]["size"] != CLOCK_BIT_COUNT_PROVIDER_SIZE:
                raise ValueError("clock bit-count provider is not a bounded 40-byte function")
            if bit_count_matches[0]["relocation_records"] or any(
                    item["kind"] != "code" for item in bit_count_matches[0]["content_ranges"]):
                raise ValueError("clock bit-count provider is not standalone C code")
            bit_count_provider, bit_count_link = link_function(user_obj, bit_count_matches[0],
                                                               CLOCK_BIT_COUNT_ADDRESS, {},
                                                               stage / "clock-bit-count-linked")
            if len(bit_count_provider) != CLOCK_BIT_COUNT_PROVIDER_SIZE:
                raise ValueError("clock bit-count linked body changed size")
            image[bit_count_offset:bit_count_offset + CLOCK_BIT_COUNT_PROVIDER_SIZE] = bit_count_provider
            providers.append((bit_count_offset, CLOCK_BIT_COUNT_PROVIDER_SIZE))
            (stage / "clock-bit-count-provider.bin").write_bytes(bit_count_provider)
            clock_bit_count_receipt = {"source": str(CLOCK_BIT_COUNT_SOURCE),
                                       "source_sha256": digest((ROOT / CLOCK_BIT_COUNT_SOURCE).read_bytes()),
                                       "address": hex(CLOCK_BIT_COUNT_ADDRESS), "bytes": CLOCK_BIT_COUNT_PROVIDER_SIZE,
                                       "stock_sha256": digest(stock[bit_count_offset:bit_count_offset + CLOCK_BIT_COUNT_PROVIDER_SIZE]),
                                       "source_region_sha256": digest(bit_count_provider),
                                       "link_command": bit_count_link}
        clock_any_receipt = None
        if with_clock_any:
            any_offset = WRAPPER_SIZE + CLOCK_ANY_ADDRESS - LOAD_ADDRESS
            any_owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= any_offset and
                              any_offset + CLOCK_ANY_PROVIDER_SIZE <= region["end"]), None)
            if any_owner is None or any_owner["owner"] != "binary-pull-through":
                raise ValueError("clock any region is not stock-backed in baseline")
            any_matches = [item for item in functions(set_obj) if item["symbol"] == "audio_clock_any"]
            if len(any_matches) != 1 or any_matches[0]["size"] != CLOCK_ANY_PROVIDER_SIZE:
                raise ValueError("clock any is not a bounded 34-byte function")
            if any(item["kind"] != "code" for item in any_matches[0]["content_ranges"]):
                raise ValueError("clock any pure-code body contains embedded data")
            if {item["symbol"] for item in any_matches[0]["relocation_records"]} != set(CLOCK_ANY_BINDINGS):
                raise ValueError("clock any stock RAM binding changed")
            any_provider, any_link = link_function(set_obj, any_matches[0], CLOCK_ANY_ADDRESS,
                                                   CLOCK_ANY_BINDINGS, stage / "clock-any-linked")
            if len(any_provider) != CLOCK_ANY_PROVIDER_SIZE:
                raise ValueError("clock any linked body changed size")
            image[any_offset:any_offset + CLOCK_ANY_PROVIDER_SIZE] = any_provider
            providers.append((any_offset, CLOCK_ANY_PROVIDER_SIZE))
            (stage / "clock-any-provider.bin").write_bytes(any_provider)
            clock_any_receipt = {"source": str(CLOCK_ANY_SOURCE),
                                 "source_sha256": digest((ROOT / CLOCK_ANY_SOURCE).read_bytes()),
                                 "address": hex(CLOCK_ANY_ADDRESS), "bytes": CLOCK_ANY_PROVIDER_SIZE,
                                 "stock_sha256": digest(stock[any_offset:any_offset + CLOCK_ANY_PROVIDER_SIZE]),
                                 "source_region_sha256": digest(any_provider),
                                 "bindings": {name: hex(value) for name, value in CLOCK_ANY_BINDINGS.items()},
                                 "compile_command": set_command, "link_command": any_link}
        clock_count_receipt = None
        if with_clock_count:
            count_offset = WRAPPER_SIZE + CLOCK_COUNT_ADDRESS - LOAD_ADDRESS
            count_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= count_offset and
                                count_offset + CLOCK_COUNT_PROVIDER_SIZE <= region["end"]), None)
            if count_owner is None or count_owner["owner"] != "binary-pull-through":
                raise ValueError("clock count region is not stock-backed in baseline")
            count_matches = [item for item in functions(set_obj) if item["symbol"] == "audio_clock_count"]
            if len(count_matches) != 1 or count_matches[0]["size"] != CLOCK_COUNT_PROVIDER_SIZE:
                raise ValueError("clock count is not a bounded 38-byte function")
            if any(item["kind"] != "code" for item in count_matches[0]["content_ranges"]):
                raise ValueError("clock count pure-code body contains embedded data")
            if {item["symbol"] for item in count_matches[0]["relocation_records"]} != set(CLOCK_COUNT_BINDINGS):
                raise ValueError("clock count stock binding set changed")
            count_provider, count_link = link_function(set_obj, count_matches[0], CLOCK_COUNT_ADDRESS,
                                                       CLOCK_COUNT_BINDINGS, stage / "clock-count-linked")
            if len(count_provider) != CLOCK_COUNT_PROVIDER_SIZE:
                raise ValueError("clock count linked body changed size")
            image[count_offset:count_offset + CLOCK_COUNT_PROVIDER_SIZE] = count_provider
            providers.append((count_offset, CLOCK_COUNT_PROVIDER_SIZE))
            (stage / "clock-count-provider.bin").write_bytes(count_provider)
            clock_count_receipt = {"source": str(CLOCK_COUNT_SOURCE),
                                   "source_sha256": digest((ROOT / CLOCK_COUNT_SOURCE).read_bytes()),
                                   "address": hex(CLOCK_COUNT_ADDRESS), "bytes": CLOCK_COUNT_PROVIDER_SIZE,
                                   "stock_sha256": digest(stock[count_offset:count_offset + CLOCK_COUNT_PROVIDER_SIZE]),
                                   "source_region_sha256": digest(count_provider),
                                   "bindings": {name: hex(value) for name, value in CLOCK_COUNT_BINDINGS.items()},
                                   "compile_command": set_command, "link_command": count_link}
        xtal_status_receipt = None
        if with_xtal_status:
            xtal_offset = WRAPPER_SIZE + XTAL_STATUS_ADDRESS - LOAD_ADDRESS
            xtal_owner = next((region for region in main_accounting["regions"]
                               if region["start"] <= xtal_offset and
                               xtal_offset + XTAL_STATUS_PROVIDER_SIZE <= region["end"]), None)
            if xtal_owner is None or xtal_owner["owner"] != "binary-pull-through":
                raise ValueError("XTAL status region is not stock-backed in baseline")
            xtal_matches = [item for item in functions(set_obj) if item["symbol"] == "audio_xtal_status"]
            if len(xtal_matches) != 1 or xtal_matches[0]["size"] != XTAL_STATUS_PROVIDER_SIZE:
                raise ValueError("XTAL status is not a bounded 30-byte function")
            if xtal_matches[0]["relocation_records"] or any(
                    item["kind"] != "code" for item in xtal_matches[0]["content_ranges"]):
                raise ValueError("XTAL status provider is not standalone C code")
            xtal_provider, xtal_link = link_function(set_obj, xtal_matches[0], XTAL_STATUS_ADDRESS, {},
                                                     stage / "xtal-status-linked")
            if len(xtal_provider) != XTAL_STATUS_PROVIDER_SIZE:
                raise ValueError("XTAL status linked body changed size")
            image[xtal_offset:xtal_offset + XTAL_STATUS_PROVIDER_SIZE] = xtal_provider
            providers.append((xtal_offset, XTAL_STATUS_PROVIDER_SIZE))
            (stage / "xtal-status-provider.bin").write_bytes(xtal_provider)
            xtal_status_receipt = {"source": str(XTAL_STATUS_SOURCE),
                                   "source_sha256": digest((ROOT / XTAL_STATUS_SOURCE).read_bytes()),
                                   "address": hex(XTAL_STATUS_ADDRESS), "bytes": XTAL_STATUS_PROVIDER_SIZE,
                                   "stock_sha256": digest(stock[xtal_offset:xtal_offset + XTAL_STATUS_PROVIDER_SIZE]),
                                   "source_region_sha256": digest(xtal_provider),
                                   "compile_command": set_command, "link_command": xtal_link}
        xtal_release_receipt = None
        if with_xtal_release:
            release_offset = WRAPPER_SIZE + XTAL_RELEASE_ADDRESS - LOAD_ADDRESS
            release_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= release_offset and
                                  release_offset + XTAL_RELEASE_PROVIDER_SIZE <= region["end"]), None)
            if release_owner is None or release_owner["owner"] != "binary-pull-through":
                raise ValueError("XTAL release region is not stock-backed in baseline")
            release_obj = stage / "xtal-release-size.o"
            release_dep = stage / "xtal-release-size.d"
            release_command = set_command.copy()
            release_command[release_command.index("-O2")] = "-Os"
            release_command[release_command.index("-MF") + 1] = str(release_dep)
            release_command[release_command.index("-o") + 1] = str(release_obj)
            with (stage / "xtal-release-compile.log").open("w") as log:
                subprocess.run(release_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            release_matches = [item for item in functions(release_obj) if item["symbol"] == "audio_xtal_release"]
            if len(release_matches) != 1 or release_matches[0]["size"] != XTAL_RELEASE_PROVIDER_SIZE:
                raise ValueError("XTAL release is not a bounded 88-byte function")
            if any(item["kind"] != "code" for item in release_matches[0]["content_ranges"]):
                raise ValueError("XTAL release pure-code body contains embedded data")
            if {item["symbol"] for item in release_matches[0]["relocation_records"]} != set(XTAL_RELEASE_BINDINGS):
                raise ValueError("XTAL release stock binding set changed")
            release_provider, release_link = link_function(release_obj, release_matches[0],
                                                           XTAL_RELEASE_ADDRESS, XTAL_RELEASE_BINDINGS,
                                                           stage / "xtal-release-linked")
            if len(release_provider) != XTAL_RELEASE_PROVIDER_SIZE:
                raise ValueError("XTAL release linked body changed size")
            image[release_offset:release_offset + XTAL_RELEASE_PROVIDER_SIZE] = release_provider
            providers.append((release_offset, XTAL_RELEASE_PROVIDER_SIZE))
            (stage / "xtal-release-provider.bin").write_bytes(release_provider)
            xtal_release_receipt = {"source": str(XTAL_RELEASE_SOURCE),
                                    "source_sha256": digest((ROOT / XTAL_RELEASE_SOURCE).read_bytes()),
                                    "address": hex(XTAL_RELEASE_ADDRESS), "bytes": XTAL_RELEASE_PROVIDER_SIZE,
                                    "stock_sha256": digest(stock[release_offset:release_offset + XTAL_RELEASE_PROVIDER_SIZE]),
                                    "source_region_sha256": digest(release_provider),
                                    "bindings": {name: hex(value) for name, value in XTAL_RELEASE_BINDINGS.items()},
                                    "compile_command": release_command, "link_command": release_link}
        xtal_request_receipt = None
        if with_xtal_request:
            request_offset = WRAPPER_SIZE + XTAL_REQUEST_ADDRESS - LOAD_ADDRESS
            request_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= request_offset and
                                  request_offset + XTAL_REQUEST_PROVIDER_SIZE <= region["end"]), None)
            if request_owner is None or request_owner["owner"] != "binary-pull-through":
                raise ValueError("XTAL request region is not stock-backed in baseline")
            request_qualification = stage / "xtal-request-qualification"
            request_qualification_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                                             "--out", str(request_qualification),
                                             "--source", str(XTAL_REQUEST_SOURCE),
                                             "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                                             "--link-functions", "--match-functions"]
            with (stage / "xtal-request-qualification.log").open("w") as log:
                subprocess.run(request_qualification_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            request_report = json.loads((request_qualification / "qualification.json").read_text())
            if request_report.get("candidate_units") != 1 or request_report.get("compiled_units") != 1:
                raise ValueError("XTAL request source did not compile as one unit")
            request_compile = json.loads((request_qualification / "compilation/0000/receipt.json").read_text())
            request_obj = stage / "xtal-request-size.o"
            request_dep = stage / "xtal-request-size.d"
            request_command = request_compile["argv"].copy()
            request_command[request_command.index("--") + 1:request_command.index("--") + 1] = [
                "-mpure-code", "-falign-functions=2"]
            request_command[request_command.index("-O2")] = "-Os"
            request_command[request_command.index("-MF") + 1] = str(request_dep)
            request_command[request_command.index("-o") + 1] = str(request_obj)
            with (stage / "xtal-request-compile.log").open("w") as log:
                subprocess.run(request_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            request_matches = [item for item in functions(request_obj) if item["symbol"] == "audio_xtal_request"]
            if len(request_matches) != 1 or request_matches[0]["size"] != XTAL_REQUEST_PROVIDER_SIZE:
                raise ValueError("XTAL request is not a bounded 246-byte function")
            if any(item["kind"] != "code" for item in request_matches[0]["content_ranges"]):
                raise ValueError("XTAL request pure-code body contains embedded data")
            if {item["symbol"] for item in request_matches[0]["relocation_records"]} != set(XTAL_REQUEST_BINDINGS):
                raise ValueError("XTAL request stock binding set changed")
            request_provider, request_link = link_function(request_obj, request_matches[0],
                                                           XTAL_REQUEST_ADDRESS, XTAL_REQUEST_BINDINGS,
                                                           stage / "xtal-request-linked")
            if len(request_provider) != XTAL_REQUEST_PROVIDER_SIZE:
                raise ValueError("XTAL request linked body changed size")
            image[request_offset:request_offset + XTAL_REQUEST_PROVIDER_SIZE] = request_provider
            providers.append((request_offset, XTAL_REQUEST_PROVIDER_SIZE))
            (stage / "xtal-request-provider.bin").write_bytes(request_provider)
            xtal_request_receipt = {"source": str(XTAL_REQUEST_SOURCE),
                                    "source_sha256": digest((ROOT / XTAL_REQUEST_SOURCE).read_bytes()),
                                    "address": hex(XTAL_REQUEST_ADDRESS), "bytes": XTAL_REQUEST_PROVIDER_SIZE,
                                    "stock_sha256": digest(stock[request_offset:request_offset + XTAL_REQUEST_PROVIDER_SIZE]),
                                    "source_region_sha256": digest(request_provider),
                                    "bindings": {name: hex(value) for name, value in XTAL_REQUEST_BINDINGS.items()},
                                    "compile_command": request_command, "link_command": request_link}
        clock_counter_wait_receipt = None
        if with_clock_counter_wait:
            counter_offset = WRAPPER_SIZE + CLOCK_COUNTER_WAIT_ADDRESS - LOAD_ADDRESS
            counter_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= counter_offset and
                                  counter_offset + CLOCK_COUNTER_WAIT_PROVIDER_SIZE <= region["end"]), None)
            if counter_owner is None or counter_owner["owner"] != "binary-pull-through":
                raise ValueError("clock counter wait region is not stock-backed in baseline")
            counter_matches = [item for item in functions(request_obj)
                               if item["symbol"] == "audio_clock_counter_wait"]
            if len(counter_matches) != 1 or counter_matches[0]["size"] != CLOCK_COUNTER_WAIT_PROVIDER_SIZE:
                raise ValueError("clock counter wait is not a bounded 32-byte function")
            if any(item["kind"] != "code" for item in counter_matches[0]["content_ranges"]):
                raise ValueError("clock counter wait pure-code body contains embedded data")
            if {item["symbol"] for item in counter_matches[0]["relocation_records"]} != set(CLOCK_COUNTER_WAIT_BINDINGS):
                raise ValueError("clock counter wait stock binding set changed")
            counter_provider, counter_link = link_function(request_obj, counter_matches[0],
                                                           CLOCK_COUNTER_WAIT_ADDRESS, CLOCK_COUNTER_WAIT_BINDINGS,
                                                           stage / "clock-counter-wait-linked")
            if len(counter_provider) != CLOCK_COUNTER_WAIT_PROVIDER_SIZE:
                raise ValueError("clock counter wait linked body changed size")
            image[counter_offset:counter_offset + CLOCK_COUNTER_WAIT_PROVIDER_SIZE] = counter_provider
            providers.append((counter_offset, CLOCK_COUNTER_WAIT_PROVIDER_SIZE))
            (stage / "clock-counter-wait-provider.bin").write_bytes(counter_provider)
            clock_counter_wait_receipt = {"source": str(CLOCK_COUNTER_WAIT_SOURCE),
                                          "source_sha256": digest((ROOT / CLOCK_COUNTER_WAIT_SOURCE).read_bytes()),
                                          "address": hex(CLOCK_COUNTER_WAIT_ADDRESS),
                                          "bytes": CLOCK_COUNTER_WAIT_PROVIDER_SIZE,
                                          "stock_sha256": digest(stock[counter_offset:counter_offset + CLOCK_COUNTER_WAIT_PROVIDER_SIZE]),
                                          "source_region_sha256": digest(counter_provider),
                                          "bindings": {name: hex(value) for name, value in CLOCK_COUNTER_WAIT_BINDINGS.items()},
                                          "compile_command": request_command, "link_command": counter_link}
        hfadj_disable_receipt = None
        if with_hfadj_disable:
            hfadj_offset = WRAPPER_SIZE + HFADJ_DISABLE_ADDRESS - LOAD_ADDRESS
            hfadj_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= hfadj_offset and
                                hfadj_offset + HFADJ_DISABLE_PROVIDER_SIZE <= region["end"]), None)
            if hfadj_owner is None or hfadj_owner["owner"] != "binary-pull-through":
                raise ValueError("HFADJ disable region is not stock-backed in baseline")
            hfadj_matches = [item for item in functions(release_all_obj)
                             if item["symbol"] == "am_hal_clkmgr_private_clkgen_hfadj_disable"]
            if len(hfadj_matches) != 1 or hfadj_matches[0]["size"] != HFADJ_DISABLE_PROVIDER_SIZE:
                raise ValueError("HFADJ disable is not a bounded 8-byte function")
            if any(item["kind"] != "code" for item in hfadj_matches[0]["content_ranges"]):
                raise ValueError("HFADJ disable body contains embedded data")
            if {item["symbol"] for item in hfadj_matches[0]["relocation_records"]} != set(HFADJ_DISABLE_BINDINGS):
                raise ValueError("HFADJ disable stock binding set changed")
            hfadj_provider, hfadj_link = link_function(release_all_obj, hfadj_matches[0],
                                                      HFADJ_DISABLE_ADDRESS, HFADJ_DISABLE_BINDINGS,
                                                      stage / "hfadj-disable-linked")
            if len(hfadj_provider) != HFADJ_DISABLE_PROVIDER_SIZE:
                raise ValueError("HFADJ disable linked body changed size")
            image[hfadj_offset:hfadj_offset + HFADJ_DISABLE_PROVIDER_SIZE] = hfadj_provider
            providers.append((hfadj_offset, HFADJ_DISABLE_PROVIDER_SIZE))
            (stage / "hfadj-disable-provider.bin").write_bytes(hfadj_provider)
            hfadj_disable_receipt = {"source": str(HFADJ_DISABLE_SOURCE),
                                     "source_sha256": digest((ROOT / HFADJ_DISABLE_SOURCE).read_bytes()),
                                     "address": hex(HFADJ_DISABLE_ADDRESS), "bytes": HFADJ_DISABLE_PROVIDER_SIZE,
                                     "stock_sha256": digest(stock[hfadj_offset:hfadj_offset + HFADJ_DISABLE_PROVIDER_SIZE]),
                                     "source_region_sha256": digest(hfadj_provider),
                                     "bindings": {name: hex(value) for name, value in HFADJ_DISABLE_BINDINGS.items()},
                                     "link_command": hfadj_link}
        hf2adj_disable_receipt = None
        if with_hf2adj_disable:
            hf2adj_offset = WRAPPER_SIZE + HF2ADJ_DISABLE_ADDRESS - LOAD_ADDRESS
            hf2adj_owner = next((region for region in main_accounting["regions"]
                                 if region["start"] <= hf2adj_offset and
                                 hf2adj_offset + HF2ADJ_DISABLE_PROVIDER_SIZE <= region["end"]), None)
            if hf2adj_owner is None or hf2adj_owner["owner"] != "binary-pull-through":
                raise ValueError("HF2ADJ disable region is not stock-backed in baseline")
            hf2adj_matches = [item for item in functions(release_all_obj)
                              if item["symbol"] == "am_hal_clkmgr_private_clkgen_hf2adj_disable"]
            if len(hf2adj_matches) != 1 or hf2adj_matches[0]["size"] != HF2ADJ_DISABLE_PROVIDER_SIZE:
                raise ValueError("HF2ADJ disable is not a bounded 8-byte function")
            if any(item["kind"] != "code" for item in hf2adj_matches[0]["content_ranges"]):
                raise ValueError("HF2ADJ disable body contains embedded data")
            if {item["symbol"] for item in hf2adj_matches[0]["relocation_records"]} != set(HF2ADJ_DISABLE_BINDINGS):
                raise ValueError("HF2ADJ disable stock binding set changed")
            hf2adj_provider, hf2adj_link = link_function(release_all_obj, hf2adj_matches[0],
                                                         HF2ADJ_DISABLE_ADDRESS, HF2ADJ_DISABLE_BINDINGS,
                                                         stage / "hf2adj-disable-linked")
            if len(hf2adj_provider) != HF2ADJ_DISABLE_PROVIDER_SIZE:
                raise ValueError("HF2ADJ disable linked body changed size")
            image[hf2adj_offset:hf2adj_offset + HF2ADJ_DISABLE_PROVIDER_SIZE] = hf2adj_provider
            providers.append((hf2adj_offset, HF2ADJ_DISABLE_PROVIDER_SIZE))
            (stage / "hf2adj-disable-provider.bin").write_bytes(hf2adj_provider)
            hf2adj_disable_receipt = {"source": str(HF2ADJ_DISABLE_SOURCE),
                                      "source_sha256": digest((ROOT / HF2ADJ_DISABLE_SOURCE).read_bytes()),
                                      "address": hex(HF2ADJ_DISABLE_ADDRESS), "bytes": HF2ADJ_DISABLE_PROVIDER_SIZE,
                                      "stock_sha256": digest(stock[hf2adj_offset:hf2adj_offset + HF2ADJ_DISABLE_PROVIDER_SIZE]),
                                      "source_region_sha256": digest(hf2adj_provider),
                                      "bindings": {name: hex(value) for name, value in HF2ADJ_DISABLE_BINDINGS.items()},
                                      "link_command": hf2adj_link}
        hfadj_apply_receipt = None
        if with_hfadj_apply:
            hfadj_apply_offset = WRAPPER_SIZE + HFADJ_APPLY_ADDRESS - LOAD_ADDRESS
            hfadj_apply_owner = next((region for region in main_accounting["regions"]
                                      if region["start"] <= hfadj_apply_offset and
                                      hfadj_apply_offset + HFADJ_APPLY_PROVIDER_SIZE <= region["end"]), None)
            if hfadj_apply_owner is None or hfadj_apply_owner["owner"] != "binary-pull-through":
                raise ValueError("HFADJ apply region is not stock-backed in baseline")
            hfadj_apply_matches = [item for item in functions(release_all_obj)
                                   if item["symbol"] == "am_hal_clkmgr_private_clkgen_hfadj_apply"]
            if len(hfadj_apply_matches) != 1 or hfadj_apply_matches[0]["size"] != HFADJ_APPLY_PROVIDER_SIZE:
                raise ValueError("HFADJ apply is not a bounded 84-byte function")
            if hfadj_apply_matches[0]["content_ranges"] != [
                    {"start": 0, "end": 76, "kind": "code"},
                    {"start": 76, "end": 84, "kind": "data"}]:
                raise ValueError("HFADJ apply code/data layout changed")
            if {item["symbol"] for item in hfadj_apply_matches[0]["relocation_records"]} != set(HFADJ_APPLY_BINDINGS):
                raise ValueError("HFADJ apply stock binding set changed")
            hfadj_apply_provider, hfadj_apply_link = link_function(
                release_all_obj, hfadj_apply_matches[0], HFADJ_APPLY_ADDRESS,
                HFADJ_APPLY_BINDINGS, stage / "hfadj-apply-linked")
            if len(hfadj_apply_provider) != HFADJ_APPLY_PROVIDER_SIZE:
                raise ValueError("HFADJ apply linked body changed size")
            image[hfadj_apply_offset:hfadj_apply_offset + HFADJ_APPLY_PROVIDER_SIZE] = hfadj_apply_provider
            providers.append((hfadj_apply_offset, HFADJ_APPLY_PROVIDER_SIZE))
            (stage / "hfadj-apply-provider.bin").write_bytes(hfadj_apply_provider)
            hfadj_apply_receipt = {"source": str(HFADJ_APPLY_SOURCE),
                                   "source_sha256": digest((ROOT / HFADJ_APPLY_SOURCE).read_bytes()),
                                   "address": hex(HFADJ_APPLY_ADDRESS), "bytes": HFADJ_APPLY_PROVIDER_SIZE,
                                   "stock_sha256": digest(stock[hfadj_apply_offset:hfadj_apply_offset + HFADJ_APPLY_PROVIDER_SIZE]),
                                   "source_region_sha256": digest(hfadj_apply_provider),
                                   "bindings": {name: hex(value) for name, value in HFADJ_APPLY_BINDINGS.items()},
                                   "link_command": hfadj_apply_link}
        hf2adj_apply_receipt = None
        if with_hf2adj_apply:
            hf2adj_apply_offset = WRAPPER_SIZE + HF2ADJ_APPLY_ADDRESS - LOAD_ADDRESS
            hf2adj_apply_owner = next((region for region in main_accounting["regions"]
                                       if region["start"] <= hf2adj_apply_offset and
                                       hf2adj_apply_offset + HF2ADJ_APPLY_PROVIDER_SIZE <= region["end"]), None)
            if hf2adj_apply_owner is None or hf2adj_apply_owner["owner"] != "binary-pull-through":
                raise ValueError("HF2ADJ apply region is not stock-backed in baseline")
            hf2adj_apply_matches = [item for item in functions(release_all_obj)
                                    if item["symbol"] == "am_hal_clkmgr_private_clkgen_hf2adj_apply"]
            if len(hf2adj_apply_matches) != 1 or hf2adj_apply_matches[0]["size"] != HF2ADJ_APPLY_PROVIDER_SIZE:
                raise ValueError("HF2ADJ apply is not a bounded 12-byte function")
            if hf2adj_apply_matches[0]["content_ranges"] != [
                    {"start": 0, "end": 8, "kind": "code"},
                    {"start": 8, "end": 12, "kind": "data"}]:
                raise ValueError("HF2ADJ apply code/data layout changed")
            if {item["symbol"] for item in hf2adj_apply_matches[0]["relocation_records"]} != set(HF2ADJ_APPLY_BINDINGS):
                raise ValueError("HF2ADJ apply stock binding set changed")
            hf2adj_apply_provider, hf2adj_apply_link = link_function(
                release_all_obj, hf2adj_apply_matches[0], HF2ADJ_APPLY_ADDRESS,
                HF2ADJ_APPLY_BINDINGS, stage / "hf2adj-apply-linked")
            if len(hf2adj_apply_provider) != HF2ADJ_APPLY_PROVIDER_SIZE:
                raise ValueError("HF2ADJ apply linked body changed size")
            image[hf2adj_apply_offset:hf2adj_apply_offset + HF2ADJ_APPLY_PROVIDER_SIZE] = hf2adj_apply_provider
            providers.append((hf2adj_apply_offset, HF2ADJ_APPLY_PROVIDER_SIZE))
            (stage / "hf2adj-apply-provider.bin").write_bytes(hf2adj_apply_provider)
            hf2adj_apply_receipt = {"source": str(HF2ADJ_APPLY_SOURCE),
                                    "source_sha256": digest((ROOT / HF2ADJ_APPLY_SOURCE).read_bytes()),
                                    "address": hex(HF2ADJ_APPLY_ADDRESS), "bytes": HF2ADJ_APPLY_PROVIDER_SIZE,
                                    "stock_sha256": digest(stock[hf2adj_apply_offset:hf2adj_apply_offset + HF2ADJ_APPLY_PROVIDER_SIZE]),
                                    "source_region_sha256": digest(hf2adj_apply_provider),
                                    "bindings": {name: hex(value) for name, value in HF2ADJ_APPLY_BINDINGS.items()},
                                    "link_command": hf2adj_apply_link}
        clock_config_receipt = None
        if with_clock_config:
            clock_config_offset = WRAPPER_SIZE + CLOCK_CONFIG_ADDRESS - LOAD_ADDRESS
            clock_config_owner = next((region for region in main_accounting["regions"]
                                       if region["start"] <= clock_config_offset and
                                       clock_config_offset + CLOCK_CONFIG_PROVIDER_SIZE <= region["end"]), None)
            if clock_config_owner is None or clock_config_owner["owner"] != "binary-pull-through":
                raise ValueError("clock configuration region is not stock-backed in baseline")
            clock_config_qualification = stage / "clock-config-qualification"
            clock_config_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                                    "--out", str(clock_config_qualification),
                                    "--source", str(CLOCK_CONFIG_SOURCE),
                                    "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                                    "--link-functions", "--match-functions"]
            with (stage / "clock-config-compile.log").open("w") as log:
                subprocess.run(clock_config_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            clock_config_report = json.loads((clock_config_qualification / "qualification.json").read_text())
            if clock_config_report.get("candidate_units") != 1 or clock_config_report.get("compiled_units") != 1:
                raise ValueError("clock configuration source did not compile as one unit")
            clock_config_obj = clock_config_qualification / "compilation/0000/unit.o"
            clock_config_matches = [item for item in functions(clock_config_obj)
                                    if item["symbol"] == "audio_clock_config"]
            if len(clock_config_matches) != 1 or clock_config_matches[0]["size"] != CLOCK_CONFIG_PROVIDER_SIZE:
                raise ValueError("clock configuration is not a bounded 34-byte function")
            if any(item["kind"] != "code" for item in clock_config_matches[0]["content_ranges"]):
                raise ValueError("clock configuration contains embedded data")
            if {item["symbol"] for item in clock_config_matches[0]["relocation_records"]} != set(CLOCK_CONFIG_BINDINGS):
                raise ValueError("clock configuration stock binding set changed")
            clock_config_provider, clock_config_link = link_function(
                clock_config_obj, clock_config_matches[0], CLOCK_CONFIG_ADDRESS,
                CLOCK_CONFIG_BINDINGS, stage / "clock-config-linked")
            if len(clock_config_provider) != CLOCK_CONFIG_PROVIDER_SIZE:
                raise ValueError("clock configuration linked body changed size")
            image[clock_config_offset:clock_config_offset + CLOCK_CONFIG_PROVIDER_SIZE] = clock_config_provider
            providers.append((clock_config_offset, CLOCK_CONFIG_PROVIDER_SIZE))
            (stage / "clock-config-provider.bin").write_bytes(clock_config_provider)
            clock_config_receipt = {"source": str(CLOCK_CONFIG_SOURCE),
                                    "source_sha256": digest((ROOT / CLOCK_CONFIG_SOURCE).read_bytes()),
                                    "address": hex(CLOCK_CONFIG_ADDRESS), "bytes": CLOCK_CONFIG_PROVIDER_SIZE,
                                    "stock_sha256": digest(stock[clock_config_offset:clock_config_offset + CLOCK_CONFIG_PROVIDER_SIZE]),
                                    "source_region_sha256": digest(clock_config_provider),
                                    "bindings": {name: hex(value) for name, value in CLOCK_CONFIG_BINDINGS.items()},
                                    "compile_command": clock_config_command,
                                    "link_command": clock_config_link}
        lfrc_request_receipt = None
        if with_lfrc_request:
            lfrc_request_offset = WRAPPER_SIZE + LFRC_REQUEST_ADDRESS - LOAD_ADDRESS
            lfrc_request_owner = next((region for region in main_accounting["regions"]
                                       if region["start"] <= lfrc_request_offset and
                                       lfrc_request_offset + LFRC_REQUEST_PROVIDER_SIZE <= region["end"]), None)
            if lfrc_request_owner is None or lfrc_request_owner["owner"] != "binary-pull-through":
                raise ValueError("LFRC request region is not stock-backed in baseline")
            lfrc_qualification = stage / "lfrc-dispatch-qualification"
            lfrc_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                            "--out", str(lfrc_qualification),
                            "--source", str(LFRC_REQUEST_SOURCE),
                            "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                            "--link-functions", "--match-functions"]
            with (stage / "lfrc-dispatch-compile.log").open("w") as log:
                subprocess.run(lfrc_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            lfrc_report = json.loads((lfrc_qualification / "qualification.json").read_text())
            if lfrc_report.get("candidate_units") != 1 or lfrc_report.get("compiled_units") != 1:
                raise ValueError("LFRC dispatch source did not compile as one unit")
            lfrc_obj = lfrc_qualification / "compilation/0000/unit.o"
            lfrc_matches = [item for item in functions(lfrc_obj)
                            if item["symbol"] == "audio_lfrc_request"]
            if len(lfrc_matches) != 1 or lfrc_matches[0]["size"] != LFRC_REQUEST_PROVIDER_SIZE:
                raise ValueError("LFRC request is not a bounded 44-byte function")
            if any(item["kind"] != "code" for item in lfrc_matches[0]["content_ranges"]):
                raise ValueError("LFRC request contains embedded data")
            if {item["symbol"] for item in lfrc_matches[0]["relocation_records"]} != set(LFRC_REQUEST_BINDINGS):
                raise ValueError("LFRC request stock binding set changed")
            lfrc_provider, lfrc_link = link_function(lfrc_obj, lfrc_matches[0],
                                                    LFRC_REQUEST_ADDRESS, LFRC_REQUEST_BINDINGS,
                                                    stage / "lfrc-request-linked")
            if len(lfrc_provider) != LFRC_REQUEST_PROVIDER_SIZE:
                raise ValueError("LFRC request linked body changed size")
            image[lfrc_request_offset:lfrc_request_offset + LFRC_REQUEST_PROVIDER_SIZE] = lfrc_provider
            providers.append((lfrc_request_offset, LFRC_REQUEST_PROVIDER_SIZE))
            (stage / "lfrc-request-provider.bin").write_bytes(lfrc_provider)
            lfrc_request_receipt = {"source": str(LFRC_REQUEST_SOURCE),
                                    "source_sha256": digest((ROOT / LFRC_REQUEST_SOURCE).read_bytes()),
                                    "address": hex(LFRC_REQUEST_ADDRESS), "bytes": LFRC_REQUEST_PROVIDER_SIZE,
                                    "stock_sha256": digest(stock[lfrc_request_offset:lfrc_request_offset + LFRC_REQUEST_PROVIDER_SIZE]),
                                    "source_region_sha256": digest(lfrc_provider),
                                    "bindings": {name: hex(value) for name, value in LFRC_REQUEST_BINDINGS.items()},
                                    "compile_command": lfrc_command,
                                    "link_command": lfrc_link}
        lfrc_release_receipt = None
        if with_lfrc_release:
            lfrc_release_offset = WRAPPER_SIZE + LFRC_RELEASE_ADDRESS - LOAD_ADDRESS
            lfrc_release_owner = next((region for region in main_accounting["regions"]
                                       if region["start"] <= lfrc_release_offset and
                                       lfrc_release_offset + LFRC_RELEASE_PROVIDER_SIZE <= region["end"]), None)
            if lfrc_release_owner is None or lfrc_release_owner["owner"] != "binary-pull-through":
                raise ValueError("LFRC release region is not stock-backed in baseline")
            lfrc_release_obj = stage / "lfrc-release-align2.o"
            lfrc_release_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                    "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                    "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                    "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                    "-fwrapv", "-fno-builtin", "-O2", "-ffunction-sections",
                                    "-fdata-sections", "-fshort-enums", "-falign-functions=2",
                                    f"-I{ROOT / 'g2/src/apollo-main/include'}", "-c",
                                    str(ROOT / LFRC_RELEASE_SOURCE), "-o", str(lfrc_release_obj)]
            with (stage / "lfrc-release-compile.log").open("w") as log:
                subprocess.run(lfrc_release_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            lfrc_release_matches = [item for item in functions(lfrc_release_obj)
                                    if item["symbol"] == "audio_lfrc_release"]
            if len(lfrc_release_matches) != 1 or lfrc_release_matches[0]["size"] != LFRC_RELEASE_PROVIDER_SIZE:
                raise ValueError("LFRC release is not a bounded 38-byte function")
            if any(item["kind"] != "code" for item in lfrc_release_matches[0]["content_ranges"]):
                raise ValueError("LFRC release contains embedded data")
            if {item["symbol"] for item in lfrc_release_matches[0]["relocation_records"]} != set(LFRC_RELEASE_BINDINGS):
                raise ValueError("LFRC release stock binding set changed")
            lfrc_release_provider, lfrc_release_link = link_function(
                lfrc_release_obj, lfrc_release_matches[0], LFRC_RELEASE_ADDRESS,
                LFRC_RELEASE_BINDINGS, stage / "lfrc-release-linked")
            if len(lfrc_release_provider) != LFRC_RELEASE_PROVIDER_SIZE:
                raise ValueError("LFRC release linked body changed size")
            image[lfrc_release_offset:lfrc_release_offset + LFRC_RELEASE_PROVIDER_SIZE] = lfrc_release_provider
            providers.append((lfrc_release_offset, LFRC_RELEASE_PROVIDER_SIZE))
            (stage / "lfrc-release-provider.bin").write_bytes(lfrc_release_provider)
            lfrc_release_receipt = {"source": str(LFRC_RELEASE_SOURCE),
                                    "source_sha256": digest((ROOT / LFRC_RELEASE_SOURCE).read_bytes()),
                                    "address": hex(LFRC_RELEASE_ADDRESS), "bytes": LFRC_RELEASE_PROVIDER_SIZE,
                                    "stock_sha256": digest(stock[lfrc_release_offset:lfrc_release_offset + LFRC_RELEASE_PROVIDER_SIZE]),
                                    "source_region_sha256": digest(lfrc_release_provider),
                                    "bindings": {name: hex(value) for name, value in LFRC_RELEASE_BINDINGS.items()},
                                    "compile_command": lfrc_release_command,
                                    "link_command": lfrc_release_link}
        xtal_ls_request_receipt = None
        if with_xtal_ls_request:
            xtal_ls_offset = WRAPPER_SIZE + XTAL_LS_REQUEST_ADDRESS - LOAD_ADDRESS
            xtal_ls_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= xtal_ls_offset and
                                  xtal_ls_offset + XTAL_LS_REQUEST_PROVIDER_SIZE <= region["end"]), None)
            if xtal_ls_owner is None or xtal_ls_owner["owner"] != "binary-pull-through":
                raise ValueError("XTAL LS request region is not stock-backed in baseline")
            xtal_ls_matches = [item for item in functions(lfrc_obj)
                               if item["symbol"] == "audio_xtal_ls_request"]
            if len(xtal_ls_matches) != 1 or xtal_ls_matches[0]["size"] != XTAL_LS_REQUEST_PROVIDER_SIZE:
                raise ValueError("XTAL LS request is not a bounded 56-byte function")
            if xtal_ls_matches[0]["content_ranges"] != [
                    {"start": 0, "end": 52, "kind": "code"},
                    {"start": 52, "end": 56, "kind": "data"}]:
                raise ValueError("XTAL LS request code/data layout changed")
            if {item["symbol"] for item in xtal_ls_matches[0]["relocation_records"]} != set(XTAL_LS_REQUEST_BINDINGS):
                raise ValueError("XTAL LS request stock binding set changed")
            xtal_ls_provider, xtal_ls_link = link_function(
                lfrc_obj, xtal_ls_matches[0], XTAL_LS_REQUEST_ADDRESS,
                XTAL_LS_REQUEST_BINDINGS, stage / "xtal-ls-request-linked")
            if len(xtal_ls_provider) != XTAL_LS_REQUEST_PROVIDER_SIZE:
                raise ValueError("XTAL LS request linked body changed size")
            image[xtal_ls_offset:xtal_ls_offset + XTAL_LS_REQUEST_PROVIDER_SIZE] = xtal_ls_provider
            providers.append((xtal_ls_offset, XTAL_LS_REQUEST_PROVIDER_SIZE))
            (stage / "xtal-ls-request-provider.bin").write_bytes(xtal_ls_provider)
            xtal_ls_request_receipt = {"source": str(XTAL_LS_REQUEST_SOURCE),
                                       "source_sha256": digest((ROOT / XTAL_LS_REQUEST_SOURCE).read_bytes()),
                                       "address": hex(XTAL_LS_REQUEST_ADDRESS), "bytes": XTAL_LS_REQUEST_PROVIDER_SIZE,
                                       "stock_sha256": digest(stock[xtal_ls_offset:xtal_ls_offset + XTAL_LS_REQUEST_PROVIDER_SIZE]),
                                       "source_region_sha256": digest(xtal_ls_provider),
                                       "bindings": {name: hex(value) for name, value in XTAL_LS_REQUEST_BINDINGS.items()},
                                       "link_command": xtal_ls_link}
        xtal_ls_release_receipt = None
        if with_xtal_ls_release:
            xtal_ls_release_offset = WRAPPER_SIZE + XTAL_LS_RELEASE_ADDRESS - LOAD_ADDRESS
            xtal_ls_release_owner = next((region for region in main_accounting["regions"]
                                          if region["start"] <= xtal_ls_release_offset and
                                          xtal_ls_release_offset + XTAL_LS_RELEASE_PROVIDER_SIZE <= region["end"]), None)
            if xtal_ls_release_owner is None or xtal_ls_release_owner["owner"] != "binary-pull-through":
                raise ValueError("XTAL LS release region is not stock-backed in baseline")
            xtal_ls_release_matches = [item for item in functions(lfrc_release_obj)
                                       if item["symbol"] == "audio_xtal_ls_release"]
            if len(xtal_ls_release_matches) != 1 or xtal_ls_release_matches[0]["size"] != XTAL_LS_RELEASE_PROVIDER_SIZE:
                raise ValueError("XTAL LS release is not a bounded 38-byte function")
            if any(item["kind"] != "code" for item in xtal_ls_release_matches[0]["content_ranges"]):
                raise ValueError("XTAL LS release contains embedded data")
            if {item["symbol"] for item in xtal_ls_release_matches[0]["relocation_records"]} != set(XTAL_LS_RELEASE_BINDINGS):
                raise ValueError("XTAL LS release stock binding set changed")
            xtal_ls_release_provider, xtal_ls_release_link = link_function(
                lfrc_release_obj, xtal_ls_release_matches[0], XTAL_LS_RELEASE_ADDRESS,
                XTAL_LS_RELEASE_BINDINGS, stage / "xtal-ls-release-linked")
            if len(xtal_ls_release_provider) != XTAL_LS_RELEASE_PROVIDER_SIZE:
                raise ValueError("XTAL LS release linked body changed size")
            image[xtal_ls_release_offset:xtal_ls_release_offset + XTAL_LS_RELEASE_PROVIDER_SIZE] = xtal_ls_release_provider
            providers.append((xtal_ls_release_offset, XTAL_LS_RELEASE_PROVIDER_SIZE))
            (stage / "xtal-ls-release-provider.bin").write_bytes(xtal_ls_release_provider)
            xtal_ls_release_receipt = {"source": str(XTAL_LS_RELEASE_SOURCE),
                                       "source_sha256": digest((ROOT / XTAL_LS_RELEASE_SOURCE).read_bytes()),
                                       "address": hex(XTAL_LS_RELEASE_ADDRESS), "bytes": XTAL_LS_RELEASE_PROVIDER_SIZE,
                                       "stock_sha256": digest(stock[xtal_ls_release_offset:xtal_ls_release_offset + XTAL_LS_RELEASE_PROVIDER_SIZE]),
                                       "source_region_sha256": digest(xtal_ls_release_provider),
                                       "bindings": {name: hex(value) for name, value in XTAL_LS_RELEASE_BINDINGS.items()},
                                       "compile_command": lfrc_release_command,
                                       "link_command": xtal_ls_release_link}
        ext_request_receipt = None
        if with_ext_request:
            ext_offset = WRAPPER_SIZE + EXT_REQUEST_ADDRESS - LOAD_ADDRESS
            ext_owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= ext_offset and
                              ext_offset + EXT_REQUEST_PROVIDER_SIZE <= region["end"]), None)
            if ext_owner is None or ext_owner["owner"] != "binary-pull-through":
                raise ValueError("external clock request region is not stock-backed in baseline")
            ext_qualification = stage / "ext-provider-qualification"
            ext_command = [sys.executable, str(ROOT / "tools/build/qualify_sources.py"),
                           "--out", str(ext_qualification), "--source", str(EXT_REQUEST_SOURCE),
                           "--payload", "g2-apollo-main", "--profile", "g2-gcc",
                           "--link-functions", "--match-functions"]
            with (stage / "ext-provider-compile.log").open("w") as log:
                subprocess.run(ext_command, cwd=ROOT, check=True, stdout=log,
                               stderr=subprocess.STDOUT)
            ext_report = json.loads((ext_qualification / "qualification.json").read_text())
            if ext_report.get("candidate_units") != 1 or ext_report.get("compiled_units") != 1:
                raise ValueError("external clock source did not compile as one unit")
            ext_obj = ext_qualification / "compilation/0000/unit.o"
            ext_matches = [item for item in functions(ext_obj)
                           if item["symbol"] == "audio_ext_request"]
            if len(ext_matches) != 1 or ext_matches[0]["size"] != EXT_REQUEST_PROVIDER_SIZE:
                raise ValueError("external clock request is not a bounded 64-byte function")
            if ext_matches[0]["content_ranges"] != [
                    {"start": 0, "end": 60, "kind": "code"},
                    {"start": 60, "end": 64, "kind": "data"}]:
                raise ValueError("external clock request code/data layout changed")
            if {item["symbol"] for item in ext_matches[0]["relocation_records"]} != set(EXT_REQUEST_BINDINGS):
                raise ValueError("external clock request stock binding set changed")
            ext_provider, ext_link = link_function(ext_obj, ext_matches[0], EXT_REQUEST_ADDRESS,
                                                    EXT_REQUEST_BINDINGS, stage / "ext-request-linked")
            if len(ext_provider) != EXT_REQUEST_PROVIDER_SIZE:
                raise ValueError("external clock request linked body changed size")
            image[ext_offset:ext_offset + EXT_REQUEST_PROVIDER_SIZE] = ext_provider
            providers.append((ext_offset, EXT_REQUEST_PROVIDER_SIZE))
            (stage / "ext-request-provider.bin").write_bytes(ext_provider)
            ext_request_receipt = {"source": str(EXT_REQUEST_SOURCE),
                                   "source_sha256": digest((ROOT / EXT_REQUEST_SOURCE).read_bytes()),
                                   "address": hex(EXT_REQUEST_ADDRESS), "bytes": EXT_REQUEST_PROVIDER_SIZE,
                                   "stock_sha256": digest(stock[ext_offset:ext_offset + EXT_REQUEST_PROVIDER_SIZE]),
                                   "source_region_sha256": digest(ext_provider),
                                   "bindings": {name: hex(value) for name, value in EXT_REQUEST_BINDINGS.items()},
                                   "compile_command": ext_command, "link_command": ext_link}
        ext_release_receipt = None
        if with_ext_release:
            ext_release_offset = WRAPPER_SIZE + EXT_RELEASE_ADDRESS - LOAD_ADDRESS
            ext_release_owner = next((region for region in main_accounting["regions"]
                                      if region["start"] <= ext_release_offset and
                                      ext_release_offset + EXT_RELEASE_PROVIDER_SIZE <= region["end"]), None)
            if ext_release_owner is None or ext_release_owner["owner"] != "binary-pull-through":
                raise ValueError("external clock release region is not stock-backed in baseline")
            ext_release_matches = [item for item in functions(ext_obj)
                                   if item["symbol"] == "audio_ext_release"]
            if len(ext_release_matches) != 1 or ext_release_matches[0]["size"] != EXT_RELEASE_PROVIDER_SIZE:
                raise ValueError("external clock release is not a bounded 64-byte function")
            if any(item["kind"] != "code" for item in ext_release_matches[0]["content_ranges"]):
                raise ValueError("external clock release contains embedded data")
            if {item["symbol"] for item in ext_release_matches[0]["relocation_records"]} != set(EXT_RELEASE_BINDINGS):
                raise ValueError("external clock release stock binding set changed")
            ext_release_provider, ext_release_link = link_function(
                ext_obj, ext_release_matches[0], EXT_RELEASE_ADDRESS,
                EXT_RELEASE_BINDINGS, stage / "ext-release-linked")
            if len(ext_release_provider) != EXT_RELEASE_PROVIDER_SIZE:
                raise ValueError("external clock release linked body changed size")
            image[ext_release_offset:ext_release_offset + EXT_RELEASE_PROVIDER_SIZE] = ext_release_provider
            providers.append((ext_release_offset, EXT_RELEASE_PROVIDER_SIZE))
            (stage / "ext-release-provider.bin").write_bytes(ext_release_provider)
            ext_release_receipt = {"source": str(EXT_RELEASE_SOURCE),
                                   "source_sha256": digest((ROOT / EXT_RELEASE_SOURCE).read_bytes()),
                                   "address": hex(EXT_RELEASE_ADDRESS), "bytes": EXT_RELEASE_PROVIDER_SIZE,
                                   "stock_sha256": digest(stock[ext_release_offset:ext_release_offset + EXT_RELEASE_PROVIDER_SIZE]),
                                   "source_region_sha256": digest(ext_release_provider),
                                   "bindings": {name: hex(value) for name, value in EXT_RELEASE_BINDINGS.items()},
                                   "link_command": ext_release_link}
        hfrc_release_receipt = None
        if with_hfrc_release:
            hfrc_release_offset = WRAPPER_SIZE + HFRC_RELEASE_ADDRESS - LOAD_ADDRESS
            hfrc_release_owner = next((region for region in main_accounting["regions"]
                                       if region["start"] <= hfrc_release_offset and
                                       hfrc_release_offset + HFRC_RELEASE_PROVIDER_SIZE <= region["end"]), None)
            if hfrc_release_owner is None or hfrc_release_owner["owner"] != "binary-pull-through":
                raise ValueError("HFRC release region is not stock-backed in baseline")
            hfrc_release_obj = stage / "hfrc-release-pure.o"
            hfrc_release_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                    "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                    "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                    "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                    "-fwrapv", "-fno-builtin", "-O2", "-ffunction-sections",
                                    "-fdata-sections", "-fshort-enums", "-mpure-code",
                                    "-falign-functions=2", f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                    "-c", str(ROOT / HFRC_RELEASE_SOURCE), "-o", str(hfrc_release_obj)]
            with (stage / "hfrc-release-compile.log").open("w") as log:
                subprocess.run(hfrc_release_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            hfrc_release_matches = [item for item in functions(hfrc_release_obj)
                                    if item["symbol"] == "audio_hfrc_release"]
            if len(hfrc_release_matches) != 1 or hfrc_release_matches[0]["size"] != HFRC_RELEASE_PROVIDER_SIZE:
                raise ValueError("HFRC release is not a bounded 56-byte function")
            if any(item["kind"] != "code" for item in hfrc_release_matches[0]["content_ranges"]):
                raise ValueError("HFRC release contains embedded data")
            if {item["symbol"] for item in hfrc_release_matches[0]["relocation_records"]} != set(HFRC_RELEASE_BINDINGS):
                raise ValueError("HFRC release stock binding set changed")
            hfrc_release_provider, hfrc_release_link = link_function(
                hfrc_release_obj, hfrc_release_matches[0], HFRC_RELEASE_ADDRESS,
                HFRC_RELEASE_BINDINGS, stage / "hfrc-release-linked")
            if len(hfrc_release_provider) != HFRC_RELEASE_PROVIDER_SIZE:
                raise ValueError("HFRC release linked body changed size")
            image[hfrc_release_offset:hfrc_release_offset + HFRC_RELEASE_PROVIDER_SIZE] = hfrc_release_provider
            providers.append((hfrc_release_offset, HFRC_RELEASE_PROVIDER_SIZE))
            (stage / "hfrc-release-provider.bin").write_bytes(hfrc_release_provider)
            hfrc_release_receipt = {"source": str(HFRC_RELEASE_SOURCE),
                                    "source_sha256": digest((ROOT / HFRC_RELEASE_SOURCE).read_bytes()),
                                    "address": hex(HFRC_RELEASE_ADDRESS), "bytes": HFRC_RELEASE_PROVIDER_SIZE,
                                    "stock_sha256": digest(stock[hfrc_release_offset:hfrc_release_offset + HFRC_RELEASE_PROVIDER_SIZE]),
                                    "source_region_sha256": digest(hfrc_release_provider),
                                    "bindings": {name: hex(value) for name, value in HFRC_RELEASE_BINDINGS.items()},
                                    "compile_command": hfrc_release_command,
                                    "link_command": hfrc_release_link}
        hfrc2_release_receipt = None
        if with_hfrc2_release:
            hfrc2_release_offset = WRAPPER_SIZE + HFRC2_RELEASE_ADDRESS - LOAD_ADDRESS
            hfrc2_release_owner = next((region for region in main_accounting["regions"]
                                        if region["start"] <= hfrc2_release_offset and
                                        hfrc2_release_offset + HFRC2_RELEASE_PROVIDER_SIZE <= region["end"]), None)
            if hfrc2_release_owner is None or hfrc2_release_owner["owner"] != "binary-pull-through":
                raise ValueError("HFRC2 release region is not stock-backed in baseline")
            hfrc2_release_obj = stage / "hfrc2-release-pure-os.o"
            hfrc2_release_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                     "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                     "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                     "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                     "-fwrapv", "-fno-builtin", "-Os", "-ffunction-sections",
                                     "-fdata-sections", "-fshort-enums", "-mpure-code",
                                     "-falign-functions=2", f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                     "-c", str(ROOT / HFRC2_RELEASE_SOURCE), "-o", str(hfrc2_release_obj)]
            with (stage / "hfrc2-release-compile.log").open("w") as log:
                subprocess.run(hfrc2_release_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            hfrc2_release_matches = [item for item in functions(hfrc2_release_obj)
                                     if item["symbol"] == "audio_hfrc2_release"]
            if len(hfrc2_release_matches) != 1 or hfrc2_release_matches[0]["size"] != HFRC2_RELEASE_PROVIDER_SIZE:
                raise ValueError("HFRC2 release is not a bounded 100-byte function")
            if any(item["kind"] != "code" for item in hfrc2_release_matches[0]["content_ranges"]):
                raise ValueError("HFRC2 release contains embedded data")
            if {item["symbol"] for item in hfrc2_release_matches[0]["relocation_records"]} != set(HFRC2_RELEASE_BINDINGS):
                raise ValueError("HFRC2 release stock binding set changed")
            hfrc2_release_provider, hfrc2_release_link = link_function(
                hfrc2_release_obj, hfrc2_release_matches[0], HFRC2_RELEASE_ADDRESS,
                HFRC2_RELEASE_BINDINGS, stage / "hfrc2-release-linked")
            if len(hfrc2_release_provider) != HFRC2_RELEASE_PROVIDER_SIZE:
                raise ValueError("HFRC2 release linked body changed size")
            image[hfrc2_release_offset:hfrc2_release_offset + HFRC2_RELEASE_PROVIDER_SIZE] = hfrc2_release_provider
            providers.append((hfrc2_release_offset, HFRC2_RELEASE_PROVIDER_SIZE))
            (stage / "hfrc2-release-provider.bin").write_bytes(hfrc2_release_provider)
            hfrc2_release_receipt = {"source": str(HFRC2_RELEASE_SOURCE),
                                     "source_sha256": digest((ROOT / HFRC2_RELEASE_SOURCE).read_bytes()),
                                     "address": hex(HFRC2_RELEASE_ADDRESS), "bytes": HFRC2_RELEASE_PROVIDER_SIZE,
                                     "stock_sha256": digest(stock[hfrc2_release_offset:hfrc2_release_offset + HFRC2_RELEASE_PROVIDER_SIZE]),
                                     "source_region_sha256": digest(hfrc2_release_provider),
                                     "bindings": {name: hex(value) for name, value in HFRC2_RELEASE_BINDINGS.items()},
                                     "compile_command": hfrc2_release_command,
                                     "link_command": hfrc2_release_link}
        syspll_release_receipt = None
        if with_syspll_release:
            syspll_release_offset = WRAPPER_SIZE + SYSPLL_RELEASE_ADDRESS - LOAD_ADDRESS
            syspll_release_owner = next((region for region in main_accounting["regions"]
                                         if region["start"] <= syspll_release_offset and
                                         syspll_release_offset + SYSPLL_RELEASE_PROVIDER_SIZE <= region["end"]), None)
            if syspll_release_owner is None or syspll_release_owner["owner"] != "binary-pull-through":
                raise ValueError("SYSPLL release region is not stock-backed in baseline")
            syspll_release_obj = stage / "syspll-release-pure-os.o"
            syspll_release_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                      "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                      "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                      "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                      "-fwrapv", "-fno-builtin", "-Os", "-ffunction-sections",
                                      "-fdata-sections", "-fshort-enums", "-mpure-code",
                                      "-falign-functions=2", f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                      "-c", str(ROOT / SYSPLL_RELEASE_SOURCE), "-o", str(syspll_release_obj)]
            with (stage / "syspll-release-compile.log").open("w") as log:
                subprocess.run(syspll_release_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            syspll_release_matches = [item for item in functions(syspll_release_obj)
                                      if item["symbol"] == "audio_syspll_release"]
            if len(syspll_release_matches) != 1 or syspll_release_matches[0]["size"] != SYSPLL_RELEASE_PROVIDER_SIZE:
                raise ValueError("SYSPLL release is not a bounded 106-byte function")
            if any(item["kind"] != "code" for item in syspll_release_matches[0]["content_ranges"]):
                raise ValueError("SYSPLL release contains embedded data")
            if {item["symbol"] for item in syspll_release_matches[0]["relocation_records"]} != set(SYSPLL_RELEASE_BINDINGS):
                raise ValueError("SYSPLL release stock binding set changed")
            syspll_release_provider, syspll_release_link = link_function(
                syspll_release_obj, syspll_release_matches[0], SYSPLL_RELEASE_ADDRESS,
                SYSPLL_RELEASE_BINDINGS, stage / "syspll-release-linked")
            if len(syspll_release_provider) != SYSPLL_RELEASE_PROVIDER_SIZE:
                raise ValueError("SYSPLL release linked body changed size")
            image[syspll_release_offset:syspll_release_offset + SYSPLL_RELEASE_PROVIDER_SIZE] = syspll_release_provider
            providers.append((syspll_release_offset, SYSPLL_RELEASE_PROVIDER_SIZE))
            (stage / "syspll-release-provider.bin").write_bytes(syspll_release_provider)
            syspll_release_receipt = {"source": str(SYSPLL_RELEASE_SOURCE),
                                      "source_sha256": digest((ROOT / SYSPLL_RELEASE_SOURCE).read_bytes()),
                                      "address": hex(SYSPLL_RELEASE_ADDRESS), "bytes": SYSPLL_RELEASE_PROVIDER_SIZE,
                                      "stock_sha256": digest(stock[syspll_release_offset:syspll_release_offset + SYSPLL_RELEASE_PROVIDER_SIZE]),
                                      "source_region_sha256": digest(syspll_release_provider),
                                      "bindings": {name: hex(value) for name, value in SYSPLL_RELEASE_BINDINGS.items()},
                                      "compile_command": syspll_release_command,
                                      "link_command": syspll_release_link}
        audio_clock_stop_receipt = None
        if with_audio_clock_stop:
            audio_clock_stop_offset = WRAPPER_SIZE + AUDIO_CLOCK_STOP_ADDRESS - LOAD_ADDRESS
            audio_clock_stop_owner = next((region for region in main_accounting["regions"]
                                           if region["start"] <= audio_clock_stop_offset and
                                           audio_clock_stop_offset + AUDIO_CLOCK_STOP_PROVIDER_SIZE <= region["end"]), None)
            if audio_clock_stop_owner is None or audio_clock_stop_owner["owner"] != "binary-pull-through":
                raise ValueError("audio clock stop region is not stock-backed in baseline")
            audio_clock_stop_obj = stage / "audio-clock-stop-pure-os.o"
            audio_clock_stop_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                        "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                        "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                        "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                        "-fwrapv", "-fno-builtin", "-Os", "-ffunction-sections",
                                        "-fdata-sections", "-fshort-enums", "-mpure-code",
                                        "-falign-functions=2", f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                        "-c", str(ROOT / AUDIO_CLOCK_STOP_SOURCE), "-o", str(audio_clock_stop_obj)]
            with (stage / "audio-clock-stop-compile.log").open("w") as log:
                subprocess.run(audio_clock_stop_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            audio_clock_stop_matches = [item for item in functions(audio_clock_stop_obj)
                                        if item["symbol"] == "audio_clock_stop"]
            if len(audio_clock_stop_matches) != 1 or audio_clock_stop_matches[0]["size"] != AUDIO_CLOCK_STOP_PROVIDER_SIZE:
                raise ValueError("audio clock stop is not a bounded 104-byte function")
            if any(item["kind"] != "code" for item in audio_clock_stop_matches[0]["content_ranges"]):
                raise ValueError("audio clock stop contains embedded data")
            if {item["symbol"] for item in audio_clock_stop_matches[0]["relocation_records"]} != set(AUDIO_CLOCK_STOP_BINDINGS):
                raise ValueError("audio clock stop stock binding set changed")
            audio_clock_stop_provider, audio_clock_stop_link = link_function(
                audio_clock_stop_obj, audio_clock_stop_matches[0], AUDIO_CLOCK_STOP_ADDRESS,
                AUDIO_CLOCK_STOP_BINDINGS, stage / "audio-clock-stop-linked")
            if len(audio_clock_stop_provider) != AUDIO_CLOCK_STOP_PROVIDER_SIZE:
                raise ValueError("audio clock stop linked body changed size")
            image[audio_clock_stop_offset:audio_clock_stop_offset + AUDIO_CLOCK_STOP_PROVIDER_SIZE] = audio_clock_stop_provider
            providers.append((audio_clock_stop_offset, AUDIO_CLOCK_STOP_PROVIDER_SIZE))
            (stage / "audio-clock-stop-provider.bin").write_bytes(audio_clock_stop_provider)
            audio_clock_stop_receipt = {"source": str(AUDIO_CLOCK_STOP_SOURCE),
                                        "source_sha256": digest((ROOT / AUDIO_CLOCK_STOP_SOURCE).read_bytes()),
                                        "address": hex(AUDIO_CLOCK_STOP_ADDRESS), "bytes": AUDIO_CLOCK_STOP_PROVIDER_SIZE,
                                        "stock_sha256": digest(stock[audio_clock_stop_offset:audio_clock_stop_offset + AUDIO_CLOCK_STOP_PROVIDER_SIZE]),
                                        "source_region_sha256": digest(audio_clock_stop_provider),
                                        "bindings": {name: hex(value) for name, value in AUDIO_CLOCK_STOP_BINDINGS.items()},
                                        "compile_command": audio_clock_stop_command,
                                        "link_command": audio_clock_stop_link}
        pdm_clock_enable_receipt = None
        if with_pdm_clock_enable:
            pdm_clock_enable_offset = WRAPPER_SIZE + PDM_CLOCK_ENABLE_ADDRESS - LOAD_ADDRESS
            pdm_clock_enable_owner = next((region for region in main_accounting["regions"]
                                           if region["start"] <= pdm_clock_enable_offset and
                                           pdm_clock_enable_offset + PDM_CLOCK_ENABLE_PROVIDER_SIZE <= region["end"]), None)
            if pdm_clock_enable_owner is None or pdm_clock_enable_owner["owner"] != "binary-pull-through":
                raise ValueError("PDM clock enable region is not stock-backed in baseline")
            pdm_clock_enable_obj = stage / "pdm-clock-enable-o1.o"
            pdm_clock_enable_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                        "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                        "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                        "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                        "-fwrapv", "-fno-builtin", "-O1", "-ffunction-sections",
                                        "-fdata-sections", "-falign-functions=2",
                                        f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                        "-c", str(ROOT / PDM_CLOCK_ENABLE_SOURCE), "-o", str(pdm_clock_enable_obj)]
            with (stage / "pdm-clock-enable-compile.log").open("w") as log:
                subprocess.run(pdm_clock_enable_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            pdm_clock_enable_matches = [item for item in functions(pdm_clock_enable_obj)
                                        if item["symbol"] == "g2_pdm_clock_enable"]
            if len(pdm_clock_enable_matches) != 1 or pdm_clock_enable_matches[0]["size"] != PDM_CLOCK_ENABLE_PROVIDER_SIZE:
                raise ValueError("PDM clock enable is not a bounded 36-byte function")
            if pdm_clock_enable_matches[0]["content_ranges"] != [
                {"start": 0, "end": 28, "kind": "code"},
                {"start": 28, "end": 36, "kind": "data"}]:
                raise ValueError("PDM clock enable code/data layout changed")
            if {item["symbol"] for item in pdm_clock_enable_matches[0]["relocation_records"]} != set(PDM_CLOCK_ENABLE_BINDINGS):
                raise ValueError("PDM clock enable stock binding set changed")
            pdm_clock_enable_provider, pdm_clock_enable_link = link_function(
                pdm_clock_enable_obj, pdm_clock_enable_matches[0], PDM_CLOCK_ENABLE_ADDRESS,
                PDM_CLOCK_ENABLE_BINDINGS, stage / "pdm-clock-enable-linked")
            if len(pdm_clock_enable_provider) != PDM_CLOCK_ENABLE_PROVIDER_SIZE:
                raise ValueError("PDM clock enable linked body changed size")
            image[pdm_clock_enable_offset:pdm_clock_enable_offset + PDM_CLOCK_ENABLE_PROVIDER_SIZE] = pdm_clock_enable_provider
            providers.append((pdm_clock_enable_offset, PDM_CLOCK_ENABLE_PROVIDER_SIZE))
            (stage / "pdm-clock-enable-provider.bin").write_bytes(pdm_clock_enable_provider)
            pdm_clock_enable_receipt = {"source": str(PDM_CLOCK_ENABLE_SOURCE),
                                        "source_sha256": digest((ROOT / PDM_CLOCK_ENABLE_SOURCE).read_bytes()),
                                        "address": hex(PDM_CLOCK_ENABLE_ADDRESS), "bytes": PDM_CLOCK_ENABLE_PROVIDER_SIZE,
                                        "stock_sha256": digest(stock[pdm_clock_enable_offset:pdm_clock_enable_offset + PDM_CLOCK_ENABLE_PROVIDER_SIZE]),
                                        "source_region_sha256": digest(pdm_clock_enable_provider),
                                        "bindings": {name: hex(value) for name, value in PDM_CLOCK_ENABLE_BINDINGS.items()},
                                        "compile_command": pdm_clock_enable_command,
                                        "link_command": pdm_clock_enable_link}
        i2s_clock_enable_receipt = None
        if with_i2s_clock_enable:
            i2s_clock_enable_offset = WRAPPER_SIZE + I2S_CLOCK_ENABLE_ADDRESS - LOAD_ADDRESS
            i2s_clock_enable_owner = next((region for region in main_accounting["regions"]
                                           if region["start"] <= i2s_clock_enable_offset and
                                           i2s_clock_enable_offset + I2S_CLOCK_ENABLE_PROVIDER_SIZE <= region["end"]), None)
            if i2s_clock_enable_owner is None or i2s_clock_enable_owner["owner"] != "binary-pull-through":
                raise ValueError("I2S clock enable region is not stock-backed in baseline")
            i2s_clock_enable_obj = stage / "i2s-clock-enable-os.o"
            i2s_clock_enable_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                        "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                        "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                        "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                        "-fwrapv", "-fno-builtin", "-Os", "-ffunction-sections",
                                        "-fdata-sections", "-falign-functions=2",
                                        f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                        "-c", str(ROOT / I2S_CLOCK_ENABLE_SOURCE), "-o", str(i2s_clock_enable_obj)]
            with (stage / "i2s-clock-enable-compile.log").open("w") as log:
                subprocess.run(i2s_clock_enable_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            i2s_clock_enable_matches = [item for item in functions(i2s_clock_enable_obj)
                                        if item["symbol"] == "g2_codec_clock_enable"]
            if len(i2s_clock_enable_matches) != 1 or i2s_clock_enable_matches[0]["size"] != I2S_CLOCK_ENABLE_PROVIDER_SIZE:
                raise ValueError("I2S clock enable is not a bounded 180-byte function")
            if i2s_clock_enable_matches[0]["content_ranges"] != [
                {"start": 0, "end": 144, "kind": "code"},
                {"start": 144, "end": 180, "kind": "data"}]:
                raise ValueError("I2S clock enable code/data layout changed")
            if {item["symbol"] for item in i2s_clock_enable_matches[0]["relocation_records"]} != set(I2S_CLOCK_ENABLE_BINDINGS):
                raise ValueError("I2S clock enable stock binding set changed")
            i2s_clock_enable_provider, i2s_clock_enable_link = link_function(
                i2s_clock_enable_obj, i2s_clock_enable_matches[0], I2S_CLOCK_ENABLE_ADDRESS,
                I2S_CLOCK_ENABLE_BINDINGS, stage / "i2s-clock-enable-linked")
            if len(i2s_clock_enable_provider) != I2S_CLOCK_ENABLE_PROVIDER_SIZE:
                raise ValueError("I2S clock enable linked body changed size")
            image[i2s_clock_enable_offset:i2s_clock_enable_offset + I2S_CLOCK_ENABLE_PROVIDER_SIZE] = i2s_clock_enable_provider
            providers.append((i2s_clock_enable_offset, I2S_CLOCK_ENABLE_PROVIDER_SIZE))
            (stage / "i2s-clock-enable-provider.bin").write_bytes(i2s_clock_enable_provider)
            i2s_clock_enable_receipt = {"source": str(I2S_CLOCK_ENABLE_SOURCE),
                                        "source_sha256": digest((ROOT / I2S_CLOCK_ENABLE_SOURCE).read_bytes()),
                                        "address": hex(I2S_CLOCK_ENABLE_ADDRESS), "bytes": I2S_CLOCK_ENABLE_PROVIDER_SIZE,
                                        "stock_sha256": digest(stock[i2s_clock_enable_offset:i2s_clock_enable_offset + I2S_CLOCK_ENABLE_PROVIDER_SIZE]),
                                        "source_region_sha256": digest(i2s_clock_enable_provider),
                                        "bindings": {name: hex(value) for name, value in I2S_CLOCK_ENABLE_BINDINGS.items()},
                                        "compile_command": i2s_clock_enable_command,
                                        "link_command": i2s_clock_enable_link}
        pdm_clock_disable_receipt = None
        if with_pdm_clock_disable:
            pdm_clock_disable_offset = WRAPPER_SIZE + PDM_CLOCK_DISABLE_ADDRESS - LOAD_ADDRESS
            pdm_clock_disable_owner = next((region for region in main_accounting["regions"]
                                            if region["start"] <= pdm_clock_disable_offset and
                                            pdm_clock_disable_offset + PDM_CLOCK_DISABLE_PROVIDER_SIZE <= region["end"]), None)
            if pdm_clock_disable_owner is None or pdm_clock_disable_owner["owner"] != "binary-pull-through":
                raise ValueError("PDM clock disable region is not stock-backed in baseline")
            pdm_clock_disable_obj = stage / "pdm-clock-disable-notail.o"
            pdm_clock_disable_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                         "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                         "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                         "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                         "-fwrapv", "-fno-builtin", "-Os", "-fno-optimize-sibling-calls",
                                         "-ffunction-sections", "-fdata-sections", "-falign-functions=2",
                                         f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                         "-c", str(ROOT / PDM_CLOCK_DISABLE_SOURCE), "-o", str(pdm_clock_disable_obj)]
            with (stage / "pdm-clock-disable-compile.log").open("w") as log:
                subprocess.run(pdm_clock_disable_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            pdm_clock_disable_matches = [item for item in functions(pdm_clock_disable_obj)
                                         if item["symbol"] == "am_bsp_pdm_pins_disable_4c3204"]
            if len(pdm_clock_disable_matches) != 1 or pdm_clock_disable_matches[0]["size"] != PDM_CLOCK_DISABLE_PROVIDER_SIZE:
                raise ValueError("PDM clock disable is not a bounded 32-byte function")
            if pdm_clock_disable_matches[0]["content_ranges"] != [
                {"start": 0, "end": 28, "kind": "code"},
                {"start": 28, "end": 32, "kind": "data"}]:
                raise ValueError("PDM clock disable code/data layout changed")
            if {item["symbol"] for item in pdm_clock_disable_matches[0]["relocation_records"]} != set(PDM_CLOCK_DISABLE_BINDINGS):
                raise ValueError("PDM clock disable stock binding set changed")
            pdm_clock_disable_provider, pdm_clock_disable_link = link_function(
                pdm_clock_disable_obj, pdm_clock_disable_matches[0], PDM_CLOCK_DISABLE_ADDRESS,
                PDM_CLOCK_DISABLE_BINDINGS, stage / "pdm-clock-disable-linked")
            if len(pdm_clock_disable_provider) != PDM_CLOCK_DISABLE_PROVIDER_SIZE:
                raise ValueError("PDM clock disable linked body changed size")
            image[pdm_clock_disable_offset:pdm_clock_disable_offset + PDM_CLOCK_DISABLE_PROVIDER_SIZE] = pdm_clock_disable_provider
            providers.append((pdm_clock_disable_offset, PDM_CLOCK_DISABLE_PROVIDER_SIZE))
            (stage / "pdm-clock-disable-provider.bin").write_bytes(pdm_clock_disable_provider)
            pdm_clock_disable_receipt = {"source": str(PDM_CLOCK_DISABLE_SOURCE),
                                         "source_sha256": digest((ROOT / PDM_CLOCK_DISABLE_SOURCE).read_bytes()),
                                         "address": hex(PDM_CLOCK_DISABLE_ADDRESS), "bytes": PDM_CLOCK_DISABLE_PROVIDER_SIZE,
                                         "stock_sha256": digest(stock[pdm_clock_disable_offset:pdm_clock_disable_offset + PDM_CLOCK_DISABLE_PROVIDER_SIZE]),
                                         "source_region_sha256": digest(pdm_clock_disable_provider),
                                         "bindings": {name: hex(value) for name, value in PDM_CLOCK_DISABLE_BINDINGS.items()},
                                         "compile_command": pdm_clock_disable_command,
                                         "link_command": pdm_clock_disable_link}
        codec_pin_write_receipt = None
        if with_codec_pin_write:
            codec_pin_write_offset = WRAPPER_SIZE + CODEC_PIN_WRITE_ADDRESS - LOAD_ADDRESS
            codec_pin_write_owner = next((region for region in main_accounting["regions"]
                                          if region["start"] <= codec_pin_write_offset and
                                          codec_pin_write_offset + CODEC_PIN_WRITE_PROVIDER_SIZE <= region["end"]), None)
            if codec_pin_write_owner is None or codec_pin_write_owner["owner"] != "binary-pull-through":
                raise ValueError("codec pin write region is not stock-backed in baseline")
            codec_pin_write_obj = stage / "codec-pin-write-pure-os.o"
            codec_pin_write_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                       "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                       "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                       "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                       "-fwrapv", "-fno-builtin", "-Os", "-ffunction-sections",
                                       "-fdata-sections", "-mpure-code", "-falign-functions=2",
                                       f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                       "-c", str(ROOT / CODEC_PIN_WRITE_SOURCE), "-o", str(codec_pin_write_obj)]
            with (stage / "codec-pin-write-compile.log").open("w") as log:
                subprocess.run(codec_pin_write_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            codec_pin_write_matches = [item for item in functions(codec_pin_write_obj)
                                       if item["symbol"] == "g2_codec_pin_write"]
            if len(codec_pin_write_matches) != 1 or codec_pin_write_matches[0]["size"] != CODEC_PIN_WRITE_PROVIDER_SIZE:
                raise ValueError("codec pin write is not a bounded 24-byte function")
            if any(item["kind"] != "code" for item in codec_pin_write_matches[0]["content_ranges"]):
                raise ValueError("codec pin write contains embedded data")
            if {item["symbol"] for item in codec_pin_write_matches[0]["relocation_records"]} != set(CODEC_PIN_WRITE_BINDINGS):
                raise ValueError("codec pin write stock binding set changed")
            codec_pin_write_provider, codec_pin_write_link = link_function(
                codec_pin_write_obj, codec_pin_write_matches[0], CODEC_PIN_WRITE_ADDRESS,
                CODEC_PIN_WRITE_BINDINGS, stage / "codec-pin-write-linked")
            if len(codec_pin_write_provider) != CODEC_PIN_WRITE_PROVIDER_SIZE:
                raise ValueError("codec pin write linked body changed size")
            image[codec_pin_write_offset:codec_pin_write_offset + CODEC_PIN_WRITE_PROVIDER_SIZE] = codec_pin_write_provider
            providers.append((codec_pin_write_offset, CODEC_PIN_WRITE_PROVIDER_SIZE))
            (stage / "codec-pin-write-provider.bin").write_bytes(codec_pin_write_provider)
            codec_pin_write_receipt = {"source": str(CODEC_PIN_WRITE_SOURCE),
                                       "source_sha256": digest((ROOT / CODEC_PIN_WRITE_SOURCE).read_bytes()),
                                       "address": hex(CODEC_PIN_WRITE_ADDRESS), "bytes": CODEC_PIN_WRITE_PROVIDER_SIZE,
                                       "stock_sha256": digest(stock[codec_pin_write_offset:codec_pin_write_offset + CODEC_PIN_WRITE_PROVIDER_SIZE]),
                                       "source_region_sha256": digest(codec_pin_write_provider),
                                       "bindings": {name: hex(value) for name, value in CODEC_PIN_WRITE_BINDINGS.items()},
                                       "compile_command": codec_pin_write_command,
                                       "link_command": codec_pin_write_link}
        codec_gpio_selector_receipt = None
        if with_codec_gpio_selector:
            codec_gpio_selector_offset = WRAPPER_SIZE + CODEC_GPIO_SELECTOR_ADDRESS - LOAD_ADDRESS
            codec_gpio_selector_owner = next((region for region in main_accounting["regions"]
                                              if region["start"] <= codec_gpio_selector_offset and
                                              codec_gpio_selector_offset + CODEC_GPIO_SELECTOR_PROVIDER_SIZE <= region["end"]), None)
            if codec_gpio_selector_owner is None or codec_gpio_selector_owner["owner"] != "binary-pull-through":
                raise ValueError("codec GPIO selector region is not stock-backed in baseline")
            codec_gpio_selector_obj = stage / "codec-gpio-selector-pure-os.o"
            codec_gpio_selector_command = ["arm-none-eabi-gcc", "-DG2_STOCK_PWRCTRL_ORDER",
                                           "-DG2_STOCK_TF_TIMEOUT_ARG", "-mcpu=cortex-m55+nomve",
                                           "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                           "-ffp-contract=off", "-std=c11", "-ffreestanding",
                                           "-fwrapv", "-fno-builtin", "-Os", "-ffunction-sections",
                                           "-fdata-sections", "-mpure-code", "-falign-functions=2",
                                           f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                           "-c", str(ROOT / CODEC_GPIO_SELECTOR_SOURCE), "-o", str(codec_gpio_selector_obj)]
            with (stage / "codec-gpio-selector-compile.log").open("w") as log:
                subprocess.run(codec_gpio_selector_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            codec_gpio_selector_matches = [item for item in functions(codec_gpio_selector_obj)
                                           if item["symbol"] == "g2_codec_gpio_write"]
            if len(codec_gpio_selector_matches) != 1 or codec_gpio_selector_matches[0]["size"] != CODEC_GPIO_SELECTOR_PROVIDER_SIZE:
                raise ValueError("codec GPIO selector is not a bounded 150-byte function")
            if any(item["kind"] != "code" for item in codec_gpio_selector_matches[0]["content_ranges"]):
                raise ValueError("codec GPIO selector contains embedded data")
            if {item["symbol"] for item in codec_gpio_selector_matches[0]["relocation_records"]} != set(CODEC_GPIO_SELECTOR_BINDINGS):
                raise ValueError("codec GPIO selector stock binding set changed")
            codec_gpio_selector_provider, codec_gpio_selector_link = link_function(
                codec_gpio_selector_obj, codec_gpio_selector_matches[0], CODEC_GPIO_SELECTOR_ADDRESS,
                CODEC_GPIO_SELECTOR_BINDINGS, stage / "codec-gpio-selector-linked")
            if len(codec_gpio_selector_provider) != CODEC_GPIO_SELECTOR_PROVIDER_SIZE:
                raise ValueError("codec GPIO selector linked body changed size")
            image[codec_gpio_selector_offset:codec_gpio_selector_offset + CODEC_GPIO_SELECTOR_PROVIDER_SIZE] = codec_gpio_selector_provider
            providers.append((codec_gpio_selector_offset, CODEC_GPIO_SELECTOR_PROVIDER_SIZE))
            (stage / "codec-gpio-selector-provider.bin").write_bytes(codec_gpio_selector_provider)
            codec_gpio_selector_receipt = {"source": str(CODEC_GPIO_SELECTOR_SOURCE),
                                           "source_sha256": digest((ROOT / CODEC_GPIO_SELECTOR_SOURCE).read_bytes()),
                                           "address": hex(CODEC_GPIO_SELECTOR_ADDRESS), "bytes": CODEC_GPIO_SELECTOR_PROVIDER_SIZE,
                                           "stock_sha256": digest(stock[codec_gpio_selector_offset:codec_gpio_selector_offset + CODEC_GPIO_SELECTOR_PROVIDER_SIZE]),
                                           "source_region_sha256": digest(codec_gpio_selector_provider),
                                           "bindings": {name: hex(value) for name, value in CODEC_GPIO_SELECTOR_BINDINGS.items()},
                                           "compile_command": codec_gpio_selector_command,
                                           "link_command": codec_gpio_selector_link}
        gpio_input_receipt = None
        if with_gpio_input:
            gpio_input_offset = WRAPPER_SIZE + GPIO_INPUT_ADDRESS - LOAD_ADDRESS
            gpio_input_owner = next((region for region in main_accounting["regions"]
                                     if region["start"] <= gpio_input_offset and
                                     gpio_input_offset + GPIO_INPUT_PROVIDER_SIZE <= region["end"]), None)
            if gpio_input_owner is None or gpio_input_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO input region is not stock-backed in baseline")
            gpio_input_obj = stage / "gpio-input-pure-o2.o"
            gpio_input_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                                  "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                  "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                                  "-O2", "-ffunction-sections", "-fdata-sections", "-mpure-code",
                                  f"-I{ROOT / 'g2/src/apollo-main/include'}",
                                  "-c", str(ROOT / GPIO_INPUT_SOURCE), "-o", str(gpio_input_obj)]
            with (stage / "gpio-input-compile.log").open("w") as log:
                subprocess.run(gpio_input_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            gpio_input_matches = [item for item in functions(gpio_input_obj)
                                  if item["symbol"] == "hal_gpio_input_get_53a590"]
            if len(gpio_input_matches) != 1 or gpio_input_matches[0]["size"] != GPIO_INPUT_PROVIDER_SIZE:
                raise ValueError("GPIO input getter is not a bounded 44-byte function")
            if any(item["kind"] != "code" for item in gpio_input_matches[0]["content_ranges"]):
                raise ValueError("GPIO input getter contains embedded data")
            if {item["symbol"] for item in gpio_input_matches[0]["relocation_records"]} != set(GPIO_INPUT_BINDINGS):
                raise ValueError("GPIO input getter stock binding set changed")
            gpio_input_provider, gpio_input_link = link_function(
                gpio_input_obj, gpio_input_matches[0], GPIO_INPUT_ADDRESS,
                GPIO_INPUT_BINDINGS, stage / "gpio-input-linked")
            if len(gpio_input_provider) != GPIO_INPUT_PROVIDER_SIZE:
                raise ValueError("GPIO input getter linked body changed size")
            image[gpio_input_offset:gpio_input_offset + GPIO_INPUT_PROVIDER_SIZE] = gpio_input_provider
            providers.append((gpio_input_offset, GPIO_INPUT_PROVIDER_SIZE))
            (stage / "gpio-input-provider.bin").write_bytes(gpio_input_provider)
            gpio_input_receipt = {"source": str(GPIO_INPUT_SOURCE),
                                  "source_sha256": digest((ROOT / GPIO_INPUT_SOURCE).read_bytes()),
                                  "address": hex(GPIO_INPUT_ADDRESS), "bytes": GPIO_INPUT_PROVIDER_SIZE,
                                  "stock_sha256": digest(stock[gpio_input_offset:gpio_input_offset + GPIO_INPUT_PROVIDER_SIZE]),
                                  "source_region_sha256": digest(gpio_input_provider),
                                  "bindings": {name: hex(value) for name, value in GPIO_INPUT_BINDINGS.items()},
                                  "compile_command": gpio_input_command,
                                  "link_command": gpio_input_link}
        nvic_helper_receipts = []
        if with_nvic_helpers:
            nvic_obj = stage / "nvic-helpers-o2.o"
            nvic_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                            "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                            "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                            "-O2", "-ffunction-sections", "-fdata-sections",
                            f"-I{ROOT / 'g2/src/apollo-main/include'}",
                            "-c", str(ROOT / GPIO_INPUT_SOURCE), "-o", str(nvic_obj)]
            with (stage / "nvic-helpers-compile.log").open("w") as log:
                subprocess.run(nvic_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            nvic_functions = functions(nvic_obj)
            for symbol, address, size in NVIC_HELPERS:
                nvic_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                nvic_owner = next((region for region in main_accounting["regions"]
                                   if region["start"] <= nvic_offset and
                                   nvic_offset + size <= region["end"]), None)
                if nvic_owner is None or nvic_owner["owner"] != "binary-pull-through":
                    raise ValueError(f"NVIC helper {symbol} is not stock-backed in baseline")
                matches = [item for item in nvic_functions if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"NVIC helper {symbol} is not bounded to {size} bytes")
                expected_ranges = ([{"start": 0, "end": 28, "kind": "code"}]
                                   if symbol == "nvic_enable_irq_53a414" else
                                   [{"start": 0, "end": 32, "kind": "code"},
                                    {"start": 32, "end": 36, "kind": "data"}])
                if matches[0]["content_ranges"] != expected_ranges:
                    raise ValueError(f"NVIC helper {symbol} content layout changed")
                if matches[0]["relocation_records"]:
                    raise ValueError(f"NVIC helper {symbol} has unexpected stock bindings")
                body, link_command = link_function(nvic_obj, matches[0], address, {},
                                                   stage / f"{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"NVIC helper {symbol} linked body changed size")
                image[nvic_offset:nvic_offset + size] = body
                providers.append((nvic_offset, size))
                (stage / f"{symbol}-provider.bin").write_bytes(body)
                nvic_helper_receipts.append({"source": str(GPIO_INPUT_SOURCE),
                                             "source_sha256": digest((ROOT / GPIO_INPUT_SOURCE).read_bytes()),
                                             "symbol": symbol, "address": hex(address), "bytes": size,
                                             "stock_sha256": digest(stock[nvic_offset:nvic_offset + size]),
                                             "source_region_sha256": digest(body),
                                             "content_ranges": expected_ranges,
                                             "compile_command": nvic_command,
                                             "link_command": link_command})
        gpio_table_receipt = None
        if with_gpio_table:
            table_offset = WRAPPER_SIZE + GPIO_TABLE_ADDRESS - LOAD_ADDRESS
            table_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= table_offset and
                                table_offset + GPIO_TABLE_PROVIDER_SIZE <= region["end"]), None)
            if table_owner is None or table_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO table initializer is not stock-backed in baseline")
            table_obj = stage / "gpio-table-os.o"
            table_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                             "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                             "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                             "-Os", "-ffunction-sections", "-fdata-sections",
                             f"-I{ROOT / 'g2/src/apollo-main/include'}",
                             "-c", str(ROOT / GPIO_INPUT_SOURCE), "-o", str(table_obj)]
            with (stage / "gpio-table-compile.log").open("w") as log:
                subprocess.run(table_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            table_matches = [item for item in functions(table_obj)
                             if item["symbol"] == "board_gpio_table_init_53a454"]
            if len(table_matches) != 1 or table_matches[0]["size"] != GPIO_TABLE_PROVIDER_SIZE:
                raise ValueError("GPIO table initializer is not a bounded 256-byte function")
            if table_matches[0]["content_ranges"] != [
                {"start": 0, "end": 240, "kind": "code"},
                {"start": 240, "end": 256, "kind": "data"}]:
                raise ValueError("GPIO table initializer content layout changed")
            if {item["symbol"] for item in table_matches[0]["relocation_records"]} != set(GPIO_TABLE_BINDINGS):
                raise ValueError("GPIO table initializer stock binding set changed")
            table_provider, table_link = link_function(
                table_obj, table_matches[0], GPIO_TABLE_ADDRESS,
                GPIO_TABLE_BINDINGS, stage / "gpio-table-linked")
            if len(table_provider) != GPIO_TABLE_PROVIDER_SIZE:
                raise ValueError("GPIO table initializer linked body changed size")
            image[table_offset:table_offset + GPIO_TABLE_PROVIDER_SIZE] = table_provider
            providers.append((table_offset, GPIO_TABLE_PROVIDER_SIZE))
            (stage / "gpio-table-provider.bin").write_bytes(table_provider)
            gpio_table_receipt = {"source": str(GPIO_INPUT_SOURCE),
                                  "source_sha256": digest((ROOT / GPIO_INPUT_SOURCE).read_bytes()),
                                  "address": hex(GPIO_TABLE_ADDRESS), "bytes": GPIO_TABLE_PROVIDER_SIZE,
                                  "stock_sha256": digest(stock[table_offset:table_offset + GPIO_TABLE_PROVIDER_SIZE]),
                                  "source_region_sha256": digest(table_provider),
                                  "bindings": {name: hex(value) for name, value in GPIO_TABLE_BINDINGS.items()},
                                  "compile_command": table_command,
                                  "link_command": table_link}
        gpio_bank_isr_receipts = []
        if with_gpio_bank_isrs:
            isr_obj = stage / "gpio-bank-isrs-os.o"
            isr_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                           "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                           "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                           "-Os", "-ffunction-sections", "-fdata-sections",
                           f"-I{ROOT / 'g2/src/apollo-main/include'}",
                           "-c", str(ROOT / GPIO_INPUT_SOURCE), "-o", str(isr_obj)]
            with (stage / "gpio-bank-isrs-compile.log").open("w") as log:
                subprocess.run(isr_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            isr_functions = functions(isr_obj)
            for symbol, address in GPIO_BANK_ISRS:
                isr_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                isr_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= isr_offset and
                                  isr_offset + GPIO_BANK_ISR_PROVIDER_SIZE <= region["end"]), None)
                if isr_owner is None or isr_owner["owner"] != "binary-pull-through":
                    raise ValueError(f"GPIO bank ISR {symbol} is not stock-backed in baseline")
                matches = [item for item in isr_functions if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != GPIO_BANK_ISR_PROVIDER_SIZE:
                    raise ValueError(f"GPIO bank ISR {symbol} is not bounded to 32 bytes")
                if matches[0]["content_ranges"] != [{"start": 0, "end": 32, "kind": "code"}]:
                    raise ValueError(f"GPIO bank ISR {symbol} content layout changed")
                if {item["symbol"] for item in matches[0]["relocation_records"]} != set(GPIO_BANK_ISR_BINDINGS):
                    raise ValueError(f"GPIO bank ISR {symbol} stock binding set changed")
                body, link_command = link_function(isr_obj, matches[0], address,
                                                   GPIO_BANK_ISR_BINDINGS,
                                                   stage / f"{symbol}-linked")
                if len(body) != GPIO_BANK_ISR_PROVIDER_SIZE:
                    raise ValueError(f"GPIO bank ISR {symbol} linked body changed size")
                image[isr_offset:isr_offset + GPIO_BANK_ISR_PROVIDER_SIZE] = body
                providers.append((isr_offset, GPIO_BANK_ISR_PROVIDER_SIZE))
                (stage / f"{symbol}-provider.bin").write_bytes(body)
                gpio_bank_isr_receipts.append({"source": str(GPIO_INPUT_SOURCE),
                                               "source_sha256": digest((ROOT / GPIO_INPUT_SOURCE).read_bytes()),
                                               "symbol": symbol, "address": hex(address),
                                               "bytes": GPIO_BANK_ISR_PROVIDER_SIZE,
                                               "stock_sha256": digest(stock[isr_offset:isr_offset + GPIO_BANK_ISR_PROVIDER_SIZE]),
                                               "source_region_sha256": digest(body),
                                               "bindings": {name: hex(value) for name, value in GPIO_BANK_ISR_BINDINGS.items()},
                                               "compile_command": isr_command,
                                               "link_command": link_command})
        gpio_irq59_receipt = None
        if with_gpio_irq59:
            irq59_offset = WRAPPER_SIZE + GPIO_IRQ59_ADDRESS - LOAD_ADDRESS
            irq59_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= irq59_offset and
                                irq59_offset + GPIO_IRQ59_PROVIDER_SIZE <= region["end"]), None)
            if irq59_owner is None or irq59_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO IRQ59 handler is not stock-backed in baseline")
            irq59_obj = stage / "gpio-irq59-os.o"
            irq59_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                             "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                             "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                             "-Os", "-ffunction-sections", "-fdata-sections",
                             f"-I{ROOT / 'g2/src/apollo-main/include'}",
                             "-c", str(ROOT / GPIO_IRQ59_SOURCE), "-o", str(irq59_obj)]
            with (stage / "gpio-irq59-compile.log").open("w") as log:
                subprocess.run(irq59_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            irq59_matches = [item for item in functions(irq59_obj)
                             if item["symbol"] == "am_gpio0_607f_isr_4b80be"]
            if len(irq59_matches) != 1 or irq59_matches[0]["size"] != GPIO_IRQ59_PROVIDER_SIZE:
                raise ValueError("GPIO IRQ59 handler is not a bounded 44-byte function")
            if irq59_matches[0]["content_ranges"] != [{"start": 0, "end": 44, "kind": "code"}]:
                raise ValueError("GPIO IRQ59 handler content layout changed")
            if {item["symbol"] for item in irq59_matches[0]["relocation_records"]} != set(GPIO_IRQ59_BINDINGS):
                raise ValueError("GPIO IRQ59 handler stock binding set changed")
            irq59_provider, irq59_link = link_function(
                irq59_obj, irq59_matches[0], GPIO_IRQ59_ADDRESS,
                GPIO_IRQ59_BINDINGS, stage / "gpio-irq59-linked")
            if len(irq59_provider) != GPIO_IRQ59_PROVIDER_SIZE:
                raise ValueError("GPIO IRQ59 handler linked body changed size")
            image[irq59_offset:irq59_offset + GPIO_IRQ59_PROVIDER_SIZE] = irq59_provider
            providers.append((irq59_offset, GPIO_IRQ59_PROVIDER_SIZE))
            (stage / "gpio-irq59-provider.bin").write_bytes(irq59_provider)
            gpio_irq59_receipt = {"source": str(GPIO_IRQ59_SOURCE),
                                   "source_sha256": digest((ROOT / GPIO_IRQ59_SOURCE).read_bytes()),
                                   "address": hex(GPIO_IRQ59_ADDRESS), "bytes": GPIO_IRQ59_PROVIDER_SIZE,
                                   "stock_sha256": digest(stock[irq59_offset:irq59_offset + GPIO_IRQ59_PROVIDER_SIZE]),
                                   "source_region_sha256": digest(irq59_provider),
                                   "bindings": {name: hex(value) for name, value in GPIO_IRQ59_BINDINGS.items()},
                                   "compile_command": irq59_command,
                                   "link_command": irq59_link}
        gpio_service_receipt = None
        if with_gpio_service:
            service_offset = WRAPPER_SIZE + GPIO_SERVICE_ADDRESS - LOAD_ADDRESS
            service_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= service_offset and
                                  service_offset + GPIO_SERVICE_PROVIDER_SIZE <= region["end"]), None)
            if service_owner is None or service_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO interrupt service is not stock-backed in baseline")
            service_obj = stage / "gpio-service-pure-os.o"
            service_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-Os", "-ffunction-sections", "-fdata-sections",
                               "-mpure-code", "-falign-functions=2",
                               f"-I{ROOT / 'third-party/upstream/ambiqhal-apollo510/mcu/apollo510'}",
                               f"-I{ROOT / 'third-party/upstream/ambiqhal-apollo510-slice/ambiqhal/CMSIS/AmbiqMicro/Include'}",
                               f"-I{ROOT / 'third-party/upstream/ambiqhal-apollo510-slice/cmsis-5-590/CMSIS/Core/Include'}",
                               "-c", str(ROOT / GPIO_SERVICE_SOURCE), "-o", str(service_obj)]
            with (stage / "gpio-service-compile.log").open("w") as log:
                subprocess.run(service_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            service_matches = [item for item in functions(service_obj)
                               if item["symbol"] == "am_hal_gpio_interrupt_service"]
            if len(service_matches) != 1 or service_matches[0]["size"] != GPIO_SERVICE_PROVIDER_SIZE:
                raise ValueError("GPIO interrupt service is not a bounded 104-byte function")
            if service_matches[0]["content_ranges"] != [{"start": 0, "end": 104, "kind": "code"}]:
                raise ValueError("GPIO interrupt service content layout changed")
            if {item["symbol"] for item in service_matches[0]["relocation_records"]} != {
                    "gpio_ppfnHandlers", "gpio_pppvIrqArgs"}:
                raise ValueError("GPIO interrupt service handler table references changed")
            service_provider, service_link = link_function(
                service_obj, service_matches[0], GPIO_SERVICE_ADDRESS,
                GPIO_SERVICE_BINDINGS, stage / "gpio-service-linked")
            if len(service_provider) != GPIO_SERVICE_PROVIDER_SIZE:
                raise ValueError("GPIO interrupt service linked body changed size")
            image[service_offset:service_offset + GPIO_SERVICE_PROVIDER_SIZE] = service_provider
            providers.append((service_offset, GPIO_SERVICE_PROVIDER_SIZE))
            (stage / "gpio-service-provider.bin").write_bytes(service_provider)
            gpio_service_receipt = {"source": str(GPIO_SERVICE_SOURCE),
                                    "source_sha256": digest((ROOT / GPIO_SERVICE_SOURCE).read_bytes()),
                                    "address": hex(GPIO_SERVICE_ADDRESS), "bytes": GPIO_SERVICE_PROVIDER_SIZE,
                                    "stock_sha256": digest(stock[service_offset:service_offset + GPIO_SERVICE_PROVIDER_SIZE]),
                                    "source_region_sha256": digest(service_provider),
                                    "bindings": {name: hex(value) for name, value in GPIO_SERVICE_BINDINGS.items()},
                                    "compile_command": service_command,
                                    "link_command": service_link}
        gpio_irq_clear_receipt = None
        if with_gpio_irq_clear:
            clear_offset = WRAPPER_SIZE + GPIO_IRQ_CLEAR_ADDRESS - LOAD_ADDRESS
            clear_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= clear_offset and
                                clear_offset + GPIO_IRQ_CLEAR_PROVIDER_SIZE <= region["end"]), None)
            if clear_owner is None or clear_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO IRQ clear is not stock-backed in baseline")
            clear_matches = [item for item in functions(service_obj)
                             if item["symbol"] == "am_hal_gpio_interrupt_irq_clear"]
            if len(clear_matches) != 1 or clear_matches[0]["size"] != GPIO_IRQ_CLEAR_PROVIDER_SIZE:
                raise ValueError("GPIO IRQ clear is not a bounded 46-byte function")
            if clear_matches[0]["content_ranges"] != [{"start": 0, "end": 46, "kind": "code"}]:
                raise ValueError("GPIO IRQ clear content layout changed")
            if clear_matches[0]["relocation_records"]:
                raise ValueError("GPIO IRQ clear has unexpected stock bindings")
            clear_provider, clear_link = link_function(
                service_obj, clear_matches[0], GPIO_IRQ_CLEAR_ADDRESS, {},
                stage / "gpio-irq-clear-linked")
            if len(clear_provider) != GPIO_IRQ_CLEAR_PROVIDER_SIZE:
                raise ValueError("GPIO IRQ clear linked body changed size")
            image[clear_offset:clear_offset + GPIO_IRQ_CLEAR_PROVIDER_SIZE] = clear_provider
            providers.append((clear_offset, GPIO_IRQ_CLEAR_PROVIDER_SIZE))
            (stage / "gpio-irq-clear-provider.bin").write_bytes(clear_provider)
            gpio_irq_clear_receipt = {"source": str(GPIO_SERVICE_SOURCE),
                                      "source_sha256": digest((ROOT / GPIO_SERVICE_SOURCE).read_bytes()),
                                      "address": hex(GPIO_IRQ_CLEAR_ADDRESS),
                                      "bytes": GPIO_IRQ_CLEAR_PROVIDER_SIZE,
                                      "stock_sha256": digest(stock[clear_offset:clear_offset + GPIO_IRQ_CLEAR_PROVIDER_SIZE]),
                                      "source_region_sha256": digest(clear_provider),
                                      "compile_command": service_command,
                                      "link_command": clear_link}
        gpio_irq_status_receipt = None
        if with_gpio_irq_status:
            status_offset = WRAPPER_SIZE + GPIO_IRQ_STATUS_ADDRESS - LOAD_ADDRESS
            status_owner = next((region for region in main_accounting["regions"]
                                 if region["start"] <= status_offset and
                                 status_offset + GPIO_IRQ_STATUS_PROVIDER_SIZE <= region["end"]), None)
            if status_owner is None or status_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO IRQ status is not stock-backed in baseline")
            status_obj = stage / "gpio-irq-status-pure-os.o"
            status_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                              "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                              "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                              "-Os", "-ffunction-sections", "-fdata-sections",
                              "-mpure-code", "-falign-functions=2",
                              f"-I{ROOT / 'g2/src/apollo-main/include'}",
                              "-c", str(ROOT / GPIO_IRQ_STATUS_SOURCE), "-o", str(status_obj)]
            with (stage / "gpio-irq-status-compile.log").open("w") as log:
                subprocess.run(status_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(status_obj)
                       if item["symbol"] == "am_hal_gpio_interrupt_irq_status_get_481574"]
            if len(matches) != 1 or matches[0]["size"] != GPIO_IRQ_STATUS_PROVIDER_SIZE:
                raise ValueError("GPIO IRQ status is not a bounded 76-byte function")
            if matches[0]["content_ranges"] != [{"start": 0, "end": 76, "kind": "code"}]:
                raise ValueError("GPIO IRQ status content layout changed")
            if matches[0]["relocation_records"]:
                raise ValueError("GPIO IRQ status has unexpected stock bindings")
            status_provider, status_link = link_function(
                status_obj, matches[0], GPIO_IRQ_STATUS_ADDRESS, {},
                stage / "gpio-irq-status-linked")
            if len(status_provider) != GPIO_IRQ_STATUS_PROVIDER_SIZE:
                raise ValueError("GPIO IRQ status linked body changed size")
            image[status_offset:status_offset + GPIO_IRQ_STATUS_PROVIDER_SIZE] = status_provider
            providers.append((status_offset, GPIO_IRQ_STATUS_PROVIDER_SIZE))
            (stage / "gpio-irq-status-provider.bin").write_bytes(status_provider)
            gpio_irq_status_receipt = {"source": str(GPIO_IRQ_STATUS_SOURCE),
                                       "source_sha256": digest((ROOT / GPIO_IRQ_STATUS_SOURCE).read_bytes()),
                                       "address": hex(GPIO_IRQ_STATUS_ADDRESS),
                                       "bytes": GPIO_IRQ_STATUS_PROVIDER_SIZE,
                                       "stock_sha256": digest(stock[status_offset:status_offset + GPIO_IRQ_STATUS_PROVIDER_SIZE]),
                                       "source_region_sha256": digest(status_provider),
                                       "compile_command": status_command,
                                       "link_command": status_link}
        gpio_interrupt_suite_receipts = []
        if with_gpio_interrupt_suite:
            suite = (
                ("gpio-all-status", GPIO_ALL_STATUS_SOURCE, "am_hal_gpio_interrupt_status_get_4812f6",
                 GPIO_ALL_STATUS_ADDRESS, GPIO_ALL_STATUS_PROVIDER_SIZE, {}),
                ("gpio-all-clear", GPIO_ALL_CLEAR_SOURCE, "am_hal_gpio_interrupt_clear_481468",
                 GPIO_ALL_CLEAR_ADDRESS, GPIO_ALL_CLEAR_PROVIDER_SIZE, {}),
                ("gpio-register", GPIO_SERVICE_SOURCE, "am_hal_gpio_interrupt_register",
                 GPIO_REGISTER_ADDRESS, GPIO_REGISTER_PROVIDER_SIZE, GPIO_SERVICE_BINDINGS),
                ("gpio-state-read", GPIO_SERVICE_SOURCE, "am_hal_gpio_state_read",
                 GPIO_STATE_READ_ADDRESS, GPIO_STATE_READ_PROVIDER_SIZE, {}),
            )
            for label, source, symbol, address, size, bindings in suite:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"{label} is not stock-backed in baseline")
                if source == GPIO_SERVICE_SOURCE:
                    obj, command = service_obj, service_command
                else:
                    obj = stage / f"{label}-pure-os.o"
                    command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-Os", "-ffunction-sections", "-fdata-sections",
                               "-mpure-code", "-falign-functions=2",
                               f"-I{ROOT / 'g2/src/apollo-main/include'}",
                               "-c", str(ROOT / source), "-o", str(obj)]
                    with (stage / f"{label}-compile.log").open("w") as log:
                        subprocess.run(command, cwd=ROOT, check=True,
                                       stdout=log, stderr=subprocess.STDOUT)
                matches = [item for item in functions(obj) if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"{label} is not a bounded {size}-byte function")
                if matches[0]["content_ranges"] != [{"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"{label} content layout changed")
                actual = {item["symbol"] for item in matches[0]["relocation_records"]}
                expected = {"gpio_ppfnHandlers", "gpio_pppvIrqArgs"} if label == "gpio-register" else set()
                if actual != expected:
                    raise ValueError(f"{label} stock binding set changed")
                body, link_command = link_function(
                    obj, matches[0], address, bindings, stage / f"{label}-linked")
                if len(body) != size:
                    raise ValueError(f"{label} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"{label}-provider.bin").write_bytes(body)
                gpio_interrupt_suite_receipts.append({
                    "name": label, "source": str(source),
                    "source_sha256": digest((ROOT / source).read_bytes()),
                    "address": hex(address), "bytes": size,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": command, "link_command": link_command,
                })
        gpio_state_write_receipt = None
        if with_gpio_state_write:
            write_offset = WRAPPER_SIZE + GPIO_STATE_WRITE_ADDRESS - LOAD_ADDRESS
            write_owner = next((region for region in main_accounting["regions"]
                                if region["start"] <= write_offset and
                                write_offset + GPIO_STATE_WRITE_PROVIDER_SIZE <= region["end"]), None)
            if write_owner is None or write_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO state write is not stock-backed in baseline")
            write_obj = stage / "gpio-state-write-pure-os.o"
            write_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                             "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                             "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                             "-Os", "-ffunction-sections", "-fdata-sections",
                             "-mpure-code", "-falign-functions=2",
                             "-c", str(ROOT / GPIO_STATE_WRITE_SOURCE), "-o", str(write_obj)]
            with (stage / "gpio-state-write-compile.log").open("w") as log:
                subprocess.run(write_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(write_obj)
                       if item["symbol"] == "am_hal_gpio_state_write_480fd6"]
            if len(matches) != 1 or matches[0]["size"] != GPIO_STATE_WRITE_PROVIDER_SIZE:
                raise ValueError("GPIO state write is not a bounded 108-byte function")
            if matches[0]["content_ranges"] != [{"start": 0, "end": 108, "kind": "code"}]:
                raise ValueError("GPIO state write content layout changed")
            if matches[0]["relocation_records"]:
                raise ValueError("GPIO state write has unexpected stock bindings")
            write_provider, write_link = link_function(
                write_obj, matches[0], GPIO_STATE_WRITE_ADDRESS, {},
                stage / "gpio-state-write-linked")
            if len(write_provider) != GPIO_STATE_WRITE_PROVIDER_SIZE:
                raise ValueError("GPIO state write linked body changed size")
            image[write_offset:write_offset + GPIO_STATE_WRITE_PROVIDER_SIZE] = write_provider
            providers.append((write_offset, GPIO_STATE_WRITE_PROVIDER_SIZE))
            (stage / "gpio-state-write-provider.bin").write_bytes(write_provider)
            gpio_state_write_receipt = {
                "source": str(GPIO_STATE_WRITE_SOURCE),
                "source_sha256": digest((ROOT / GPIO_STATE_WRITE_SOURCE).read_bytes()),
                "address": hex(GPIO_STATE_WRITE_ADDRESS), "bytes": GPIO_STATE_WRITE_PROVIDER_SIZE,
                "stock_sha256": digest(stock[write_offset:write_offset + GPIO_STATE_WRITE_PROVIDER_SIZE]),
                "source_region_sha256": digest(write_provider),
                "compile_command": write_command, "link_command": write_link,
            }
        gpio_pinconfig_receipt = None
        if with_gpio_pinconfig:
            config_offset = WRAPPER_SIZE + GPIO_PINCONFIG_ADDRESS - LOAD_ADDRESS
            config_owner = next((region for region in main_accounting["regions"]
                                 if region["start"] <= config_offset and
                                 config_offset + GPIO_PINCONFIG_PROVIDER_SIZE <= region["end"]), None)
            if config_owner is None or config_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO pin configuration is not stock-backed in baseline")
            config_obj = stage / "gpio-pinconfig-pure-os.o"
            config_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                              "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                              "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                              "-Os", "-ffunction-sections", "-fdata-sections",
                              "-mpure-code", "-falign-functions=2",
                              "-c", str(ROOT / GPIO_PINCONFIG_SOURCE), "-o", str(config_obj)]
            with (stage / "gpio-pinconfig-compile.log").open("w") as log:
                subprocess.run(config_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(config_obj)
                       if item["symbol"] == "am_hal_gpio_pinconfig_480f0c"]
            if len(matches) != 1 or matches[0]["size"] != GPIO_PINCONFIG_PROVIDER_SIZE:
                raise ValueError("GPIO pin configuration is not a bounded 116-byte function")
            if matches[0]["content_ranges"] != [{"start": 0, "end": 116, "kind": "code"}]:
                raise ValueError("GPIO pin configuration content layout changed")
            relocations = {(item["symbol"], item["type"])
                           for item in matches[0]["relocation_records"]}
            if relocations != {(name, kind)
                               for name in GPIO_PINCONFIG_BINDINGS for kind in (47, 48)}:
                raise ValueError("GPIO pin configuration has unexpected stock bindings")
            config_provider, config_link = link_function(
                config_obj, matches[0], GPIO_PINCONFIG_ADDRESS,
                GPIO_PINCONFIG_BINDINGS, stage / "gpio-pinconfig-linked")
            if len(config_provider) != GPIO_PINCONFIG_PROVIDER_SIZE:
                raise ValueError("GPIO pin configuration linked body changed size")
            image[config_offset:config_offset + GPIO_PINCONFIG_PROVIDER_SIZE] = config_provider
            providers.append((config_offset, GPIO_PINCONFIG_PROVIDER_SIZE))
            (stage / "gpio-pinconfig-provider.bin").write_bytes(config_provider)
            gpio_pinconfig_receipt = {
                "source": str(GPIO_PINCONFIG_SOURCE),
                "source_sha256": digest((ROOT / GPIO_PINCONFIG_SOURCE).read_bytes()),
                "address": hex(GPIO_PINCONFIG_ADDRESS), "bytes": GPIO_PINCONFIG_PROVIDER_SIZE,
                "stock_sha256": digest(stock[config_offset:config_offset + GPIO_PINCONFIG_PROVIDER_SIZE]),
                "source_region_sha256": digest(config_provider),
                "bindings": {name: hex(address) for name, address in GPIO_PINCONFIG_BINDINGS.items()},
                "compile_command": config_command, "link_command": config_link,
            }
        gpio_interrupt_control_receipt = None
        if with_gpio_interrupt_control:
            control_offset = WRAPPER_SIZE + GPIO_INTERRUPT_CONTROL_ADDRESS - LOAD_ADDRESS
            control_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= control_offset and
                                  control_offset + GPIO_INTERRUPT_CONTROL_PROVIDER_SIZE <= region["end"]), None)
            if control_owner is None or control_owner["owner"] != "binary-pull-through":
                raise ValueError("GPIO interrupt control is not stock-backed in baseline")
            control_obj = stage / "gpio-interrupt-control-pure-os.o"
            control_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-std=c11", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-Os", "-ffunction-sections", "-fdata-sections",
                               "-mpure-code", "-falign-functions=2",
                               "-c", str(ROOT / GPIO_INTERRUPT_CONTROL_SOURCE),
                               "-o", str(control_obj)]
            with (stage / "gpio-interrupt-control-compile.log").open("w") as log:
                subprocess.run(control_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(control_obj)
                       if item["symbol"] == "am_hal_gpio_interrupt_control_4810b0"]
            if len(matches) != 1 or matches[0]["size"] != GPIO_INTERRUPT_CONTROL_PROVIDER_SIZE:
                raise ValueError("GPIO interrupt control is not a bounded 212-byte function")
            if matches[0]["content_ranges"] != [{"start": 0, "end": 212, "kind": "code"}]:
                raise ValueError("GPIO interrupt control content layout changed")
            if matches[0]["relocation_records"]:
                raise ValueError("GPIO interrupt control has unexpected stock bindings")
            control_provider, control_link = link_function(
                control_obj, matches[0], GPIO_INTERRUPT_CONTROL_ADDRESS, {},
                stage / "gpio-interrupt-control-linked")
            if len(control_provider) != GPIO_INTERRUPT_CONTROL_PROVIDER_SIZE:
                raise ValueError("GPIO interrupt control linked body changed size")
            image[control_offset:control_offset + GPIO_INTERRUPT_CONTROL_PROVIDER_SIZE] = control_provider
            providers.append((control_offset, GPIO_INTERRUPT_CONTROL_PROVIDER_SIZE))
            (stage / "gpio-interrupt-control-provider.bin").write_bytes(control_provider)
            gpio_interrupt_control_receipt = {
                "source": str(GPIO_INTERRUPT_CONTROL_SOURCE),
                "source_sha256": digest((ROOT / GPIO_INTERRUPT_CONTROL_SOURCE).read_bytes()),
                "address": hex(GPIO_INTERRUPT_CONTROL_ADDRESS), "bytes": GPIO_INTERRUPT_CONTROL_PROVIDER_SIZE,
                "stock_sha256": digest(stock[control_offset:control_offset + GPIO_INTERRUPT_CONTROL_PROVIDER_SIZE]),
                "source_region_sha256": digest(control_provider),
                "compile_command": control_command, "link_command": control_link,
            }
        iom_irq_receipts = []
        if with_iom_irq_helpers:
            iom_obj = stage / "iom-irq-helpers-oz.o"
            iom_command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                           "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                           "-ffp-contract=off", "-std=c11", "-Oz", "-ffreestanding",
                           "-fwrapv", "-fno-builtin", "-ffunction-sections", "-fdata-sections",
                           "-fshort-enums", "-I", str(ROOT / "g2/src/apollo-main/include"),
                           "-c", str(ROOT / IOM_IRQ_SOURCE), "-o", str(iom_obj)]
            with (stage / "iom-irq-helpers-compile.log").open("w") as log:
                subprocess.run(iom_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            iom_functions = functions(iom_obj)
            for symbol, address, size, span, code_size in IOM_IRQ_HELPERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"IOM IRQ helper {symbol} is not stock-backed in baseline")
                matches = [item for item in iom_functions if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"IOM IRQ helper {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": code_size, "kind": "code"},
                        {"start": code_size, "end": size, "kind": "data"}]:
                    raise ValueError(f"IOM IRQ helper {symbol} content layout changed")
                if matches[0]["relocation_records"]:
                    raise ValueError(f"IOM IRQ helper {symbol} has unexpected stock bindings")
                body, link_command = link_function(
                    iom_obj, matches[0], address, {}, stage / f"iom-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"IOM IRQ helper {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"iom-{symbol}-provider.bin").write_bytes(body)
                iom_irq_receipts.append({
                    "symbol": symbol, "source": str(IOM_IRQ_SOURCE),
                    "source_sha256": digest((ROOT / IOM_IRQ_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "compile_command": iom_command, "link_command": link_command,
                })
        iom_cq_receipts = []
        if with_iom_cq_helpers:
            cq_objects = {}
            cq_commands = {
                IOM_CQ_INIT_SOURCE: [
                    "clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                    "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                    "-ffp-contract=off", "-std=c11", "-O2", "-ffreestanding",
                    "-fwrapv", "-fno-builtin", "-ffunction-sections", "-fdata-sections",
                    "-fshort-enums", "-I", str(ROOT / "g2/src/apollo-main/include")],
                IOM_CQ_OPTION_SOURCE: [
                    "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                    "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                    "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                    "-ffunction-sections", "-fdata-sections", "-mpure-code",
                    "-falign-functions=2"],
            }
            for source, command in cq_commands.items():
                obj = stage / f"iom-cq-{source.stem}.o"
                compile_command = [*command, "-c", str(ROOT / source), "-o", str(obj)]
                with (stage / f"iom-cq-{source.stem}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                cq_objects[source] = (obj, functions(obj), compile_command)
            for symbol, source, address, size, span, callee, callee_address in IOM_CQ_HELPERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"IOM command queue helper {symbol} is not stock-backed")
                obj, compiled, compile_command = cq_objects[source]
                matches = [item for item in compiled if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"IOM command queue helper {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"IOM command queue helper {symbol} layout changed")
                relocations = matches[0]["relocation_records"]
                if len(relocations) != 1 or relocations[0]["symbol"] != callee:
                    raise ValueError(f"IOM command queue helper {symbol} bindings changed")
                body, link_command = link_function(
                    obj, matches[0], address, {callee: callee_address},
                    stage / f"iom-cq-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"IOM command queue helper {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"iom-cq-{symbol}-provider.bin").write_bytes(body)
                iom_cq_receipts.append({
                    "symbol": symbol, "source": str(source),
                    "source_sha256": digest((ROOT / source).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "stock_binding": {callee: hex(callee_address)},
                    "compile_command": compile_command, "link_command": link_command,
                })
        iom_program_dma_receipt = None
        if with_iom_program_dma:
            address = IOM_PROGRAM_DMA_ADDRESS
            size = IOM_PROGRAM_DMA_PROVIDER_SIZE
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + size <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("IOM DMA programming is not stock-backed")
            dma_obj = stage / "iom-program-dma-o2.o"
            dma_command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                           "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                           "-ffp-contract=off", "-std=c11", "-Oz", "-ffreestanding",
                           "-fwrapv", "-fno-builtin", "-ffunction-sections", "-fdata-sections",
                           "-fshort-enums", "-I", str(ROOT / "g2/src/apollo-main/include"),
                           "-c", str(ROOT / IOM_IRQ_SOURCE), "-o", str(dma_obj)]
            with (stage / "iom-program-dma-compile.log").open("w") as log:
                subprocess.run(dma_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(dma_obj)
                       if item["symbol"] == IOM_PROGRAM_DMA_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != size:
                raise ValueError("IOM DMA programming function is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 80, "kind": "code"},
                    {"start": 80, "end": size, "kind": "data"}]:
                raise ValueError("IOM DMA programming layout changed")
            if matches[0]["relocation_records"]:
                raise ValueError("IOM DMA programming has unexpected stock bindings")
            body, link_command = link_function(
                dma_obj, matches[0], address, {}, stage / "iom-program-dma-linked")
            if len(body) != size:
                raise ValueError("IOM DMA programming linked body changed size")
            image[offset:offset + size] = body
            providers.append((offset, size))
            (stage / "iom-program-dma-provider.bin").write_bytes(body)
            iom_program_dma_receipt = {
                "symbol": IOM_PROGRAM_DMA_SYMBOL, "source": str(IOM_IRQ_SOURCE),
                "source_sha256": digest((ROOT / IOM_IRQ_SOURCE).read_bytes()),
                "address": hex(address), "bytes": size,
                "stock_span_bytes": IOM_PROGRAM_DMA_STOCK_SPAN,
                "stock_sha256": digest(stock[offset:offset + size]),
                "source_region_sha256": digest(body),
                "compile_command": dma_command, "link_command": link_command,
            }
        iom_service_receipt = None
        if with_iom_interrupt_service:
            address = IOM_SERVICE_ADDRESS
            size = IOM_SERVICE_PROVIDER_SIZE
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + size <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("IOM interrupt service is not stock-backed")
            service_obj = stage / "iom-interrupt-service-oz.o"
            service_command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-ffp-contract=off", "-std=c11", "-Oz", "-ffreestanding",
                               "-fwrapv", "-fno-builtin", "-ffunction-sections", "-fdata-sections",
                               "-fshort-enums", "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / IOM_IRQ_SOURCE), "-o", str(service_obj)]
            with (stage / "iom-interrupt-service-compile.log").open("w") as log:
                subprocess.run(service_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(service_obj)
                       if item["symbol"] == IOM_SERVICE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != size:
                raise ValueError("IOM interrupt service function is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 536, "kind": "code"},
                    {"start": 536, "end": size, "kind": "data"}]:
                raise ValueError("IOM interrupt service layout changed")
            relocations = matches[0]["relocation_records"]
            if len(relocations) != 9 or {item["symbol"] for item in relocations} != set(IOM_SERVICE_BINDINGS):
                raise ValueError("IOM interrupt service stock bindings changed")
            body, link_command = link_function(
                service_obj, matches[0], address, IOM_SERVICE_BINDINGS,
                stage / "iom-interrupt-service-linked")
            if len(body) != size:
                raise ValueError("IOM interrupt service linked body changed size")
            image[offset:offset + size] = body
            providers.append((offset, size))
            (stage / "iom-interrupt-service-provider.bin").write_bytes(body)
            iom_service_receipt = {
                "symbol": IOM_SERVICE_SYMBOL, "source": str(IOM_IRQ_SOURCE),
                "source_sha256": digest((ROOT / IOM_IRQ_SOURCE).read_bytes()),
                "address": hex(address), "bytes": size,
                "stock_span_bytes": IOM_SERVICE_STOCK_SPAN,
                "stock_sha256": digest(stock[offset:offset + size]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value) for key, value in IOM_SERVICE_BINDINGS.items()},
                "compile_command": service_command, "link_command": link_command,
            }
        iom_disable_receipt = None
        if with_iom_disable:
            address = IOM_DISABLE_ADDRESS
            size = IOM_DISABLE_PROVIDER_SIZE
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + size <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("IOM disable is not stock-backed")
            disable_obj = stage / "iom-disable-o2.o"
            disable_command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-ffp-contract=off", "-std=c11", "-O2", "-ffreestanding",
                               "-fwrapv", "-fno-builtin", "-ffunction-sections", "-fdata-sections",
                               "-fshort-enums", "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / IOM_DISABLE_SOURCE), "-o", str(disable_obj)]
            with (stage / "iom-disable-compile.log").open("w") as log:
                subprocess.run(disable_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(disable_obj)
                       if item["symbol"] == IOM_DISABLE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != size:
                raise ValueError("IOM disable function is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": size, "kind": "code"}]:
                raise ValueError("IOM disable layout changed")
            relocations = matches[0]["relocation_records"]
            if len(relocations) != 1 or relocations[0]["symbol"] not in IOM_DISABLE_BINDINGS:
                raise ValueError("IOM disable stock bindings changed")
            body, link_command = link_function(
                disable_obj, matches[0], address, IOM_DISABLE_BINDINGS,
                stage / "iom-disable-linked")
            if len(body) != size:
                raise ValueError("IOM disable linked body changed size")
            image[offset:offset + size] = body
            providers.append((offset, size))
            (stage / "iom-disable-provider.bin").write_bytes(body)
            iom_disable_receipt = {
                "symbol": IOM_DISABLE_SYMBOL, "source": str(IOM_DISABLE_SOURCE),
                "source_sha256": digest((ROOT / IOM_DISABLE_SOURCE).read_bytes()),
                "address": hex(address), "bytes": size,
                "stock_span_bytes": IOM_DISABLE_STOCK_SPAN,
                "stock_sha256": digest(stock[offset:offset + size]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value) for key, value in IOM_DISABLE_BINDINGS.items()},
                "compile_command": disable_command, "link_command": link_command,
            }
        iom_lifecycle_receipts = []
        if with_iom_lifecycle:
            for symbol, source, address, size, span, profile, bindings in IOM_LIFECYCLE_HELPERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"IOM lifecycle function {symbol} is not stock-backed")
                obj = stage / f"iom-lifecycle-{symbol}.o"
                if profile == "gcc-os":
                    command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                               "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11", "-Os",
                               "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mpure-code", "-falign-functions=2"]
                else:
                    command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-ffp-contract=off", "-std=c11", "-O2", "-ffreestanding",
                               "-fwrapv", "-fno-builtin", "-ffunction-sections",
                               "-fdata-sections", "-fshort-enums"]
                compile_command = [*command, "-I", str(ROOT / "g2/src/apollo-main/include"),
                                   "-c", str(ROOT / source), "-o", str(obj)]
                with (stage / f"iom-lifecycle-{symbol}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                matches = [item for item in functions(obj) if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"IOM lifecycle function {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"IOM lifecycle function {symbol} layout changed")
                relocations = matches[0]["relocation_records"]
                if len(relocations) != (2 if symbol == "audio_ble_radio_stack_open_55c2bc" else len(bindings)) or \
                        {item["symbol"] for item in relocations} != set(bindings):
                    raise ValueError(f"IOM lifecycle function {symbol} bindings changed")
                body, link_command = link_function(
                    obj, matches[0], address, bindings,
                    stage / f"iom-lifecycle-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"IOM lifecycle function {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"iom-lifecycle-{symbol}-provider.bin").write_bytes(body)
                iom_lifecycle_receipts.append({
                    "symbol": symbol, "source": str(source),
                    "source_sha256": digest((ROOT / source).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": compile_command, "link_command": link_command,
                })
        iom_transfer_receipts = []
        if with_iom_transfer_helpers:
            for symbol, address, size, span, profile in IOM_TRANSFER_HELPERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"IOM transfer function {symbol} is not stock-backed")
                obj = stage / f"iom-transfer-{symbol}.o"
                if profile == "gcc-os":
                    command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                               "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11", "-Os",
                               "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mpure-code", "-falign-functions=2"]
                else:
                    command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-ffp-contract=off", "-std=c11", "-O2", "-ffreestanding",
                               "-fwrapv", "-fno-builtin", "-ffunction-sections",
                               "-fdata-sections", "-fshort-enums"]
                compile_command = [*command, "-I", str(ROOT / "g2/src/apollo-main/include"),
                                   "-c", str(ROOT / IOM_TRANSFER_SOURCE), "-o", str(obj)]
                with (stage / f"iom-transfer-{symbol}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                matches = [item for item in functions(obj) if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"IOM transfer function {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"IOM transfer function {symbol} layout changed")
                if matches[0]["relocation_records"]:
                    raise ValueError(f"IOM transfer function {symbol} has unexpected bindings")
                body, link_command = link_function(
                    obj, matches[0], address, {}, stage / f"iom-transfer-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"IOM transfer function {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"iom-transfer-{symbol}-provider.bin").write_bytes(body)
                iom_transfer_receipts.append({
                    "symbol": symbol, "source": str(IOM_TRANSFER_SOURCE),
                    "source_sha256": digest((ROOT / IOM_TRANSFER_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "compile_command": compile_command, "link_command": link_command,
                })
        iom_control_receipts = []
        if with_iom_control_helpers:
            for symbol, source, address, size, span, profile in IOM_CONTROL_HELPERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"IOM control function {symbol} is not stock-backed")
                obj = stage / f"iom-control-{symbol}.o"
                if profile == "gcc-os":
                    command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                               "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11", "-Os",
                               "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mpure-code", "-falign-functions=2"]
                else:
                    command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-ffp-contract=off", "-std=c11", "-O2", "-ffreestanding",
                               "-fwrapv", "-fno-builtin", "-ffunction-sections",
                               "-fdata-sections", "-fshort-enums"]
                compile_command = [*command, "-I", str(ROOT / "g2/src/apollo-main/include"),
                                   "-c", str(ROOT / source), "-o", str(obj)]
                with (stage / f"iom-control-{symbol}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                matches = [item for item in functions(obj) if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"IOM control function {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"IOM control function {symbol} layout changed")
                if matches[0]["relocation_records"]:
                    raise ValueError(f"IOM control function {symbol} has unexpected bindings")
                body, link_command = link_function(
                    obj, matches[0], address, {}, stage / f"iom-control-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"IOM control function {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"iom-control-{symbol}-provider.bin").write_bytes(body)
                iom_control_receipts.append({
                    "symbol": symbol, "source": str(source),
                    "source_sha256": digest((ROOT / source).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "compile_command": compile_command, "link_command": link_command,
                })
        iom_cq_reset_receipt = None
        if with_iom_cq_reset:
            offset = WRAPPER_SIZE + IOM_CQ_RESET_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + IOM_CQ_RESET_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("IOM command queue reset is not stock-backed")
            obj = stage / "iom-cq-reset.o"
            compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                               "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11", "-Os",
                               "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mpure-code", "-falign-functions=2", "-I",
                               str(ROOT / "g2/src/apollo-main/include"), "-c",
                               str(ROOT / IOM_CQ_RESET_SOURCE), "-o", str(obj)]
            with (stage / "iom-cq-reset-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == IOM_CQ_RESET_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != IOM_CQ_RESET_SIZE:
                raise ValueError("IOM command queue reset is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": IOM_CQ_RESET_SIZE, "kind": "code"}]:
                raise ValueError("IOM command queue reset layout changed")
            if matches[0]["relocation_symbols"] != list(IOM_CQ_RESET_BINDINGS):
                raise ValueError("IOM command queue reset bindings changed")
            body, link_command = link_function(
                obj, matches[0], IOM_CQ_RESET_ADDRESS, IOM_CQ_RESET_BINDINGS,
                stage / "iom-cq-reset-linked")
            if len(body) != IOM_CQ_RESET_SIZE:
                raise ValueError("IOM command queue reset linked body changed size")
            image[offset:offset + IOM_CQ_RESET_SIZE] = body
            providers.append((offset, IOM_CQ_RESET_SIZE))
            (stage / "iom-cq-reset-provider.bin").write_bytes(body)
            iom_cq_reset_receipt = {
                "symbol": IOM_CQ_RESET_SYMBOL, "source": str(IOM_CQ_RESET_SOURCE),
                "source_sha256": digest((ROOT / IOM_CQ_RESET_SOURCE).read_bytes()),
                "address": hex(IOM_CQ_RESET_ADDRESS), "bytes": IOM_CQ_RESET_SIZE,
                "stock_span_bytes": IOM_CQ_RESET_SPAN,
                "stock_sha256": digest(stock[offset:offset + IOM_CQ_RESET_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in IOM_CQ_RESET_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        iom_divider_receipts = []
        if with_iom_divider:
            obj = stage / "iom-divider.o"
            compile_command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-ffp-contract=off", "-std=c11", "-Oz", "-ffreestanding",
                               "-fwrapv", "-fno-builtin", "-ffunction-sections",
                               "-fdata-sections", "-fshort-enums", "-I",
                               str(ROOT / "g2/src/apollo-main/include"), "-c",
                               str(ROOT / IOM_DIVIDER_SOURCE), "-o", str(obj)]
            with (stage / "iom-divider-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            compiled = functions(obj)
            for symbol, address, size, span, bindings in IOM_DIVIDER_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"IOM divider function {symbol} is not stock-backed")
                matches = [item for item in compiled if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"IOM divider function {symbol} is not bounded")
                expected_ranges = ([{"start": 0, "end": 308, "kind": "code"},
                                    {"start": 308, "end": 328, "kind": "data"}]
                                   if symbol == "audio_ble_vendor_clock_divider_55bf64"
                                   else [{"start": 0, "end": size, "kind": "code"}])
                if matches[0]["content_ranges"] != expected_ranges:
                    raise ValueError(f"IOM divider function {symbol} layout changed")
                if set(matches[0]["relocation_symbols"]) != set(bindings):
                    raise ValueError(f"IOM divider function {symbol} bindings changed")
                body, link_command = link_function(
                    obj, matches[0], address, bindings,
                    stage / f"iom-divider-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"IOM divider function {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"iom-divider-{symbol}-provider.bin").write_bytes(body)
                iom_divider_receipts.append({
                    "symbol": symbol, "source": str(IOM_DIVIDER_SOURCE),
                    "source_sha256": digest((ROOT / IOM_DIVIDER_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": compile_command, "link_command": link_command,
                })
        iom_recover_receipt = None
        if with_iom_recover:
            offset = WRAPPER_SIZE + IOM_RECOVER_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + IOM_RECOVER_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("IOM recovery function is not stock-backed")
            obj = stage / "iom-recover.o"
            compile_command = ["clang", "--target=arm-none-eabi", "-mcpu=cortex-m55+nomve",
                               "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                               "-ffp-contract=off", "-std=c11", "-Oz", "-ffreestanding",
                               "-fwrapv", "-fno-builtin", "-ffunction-sections",
                               "-fdata-sections", "-fshort-enums", "-I",
                               str(ROOT / "g2/src/apollo-main/include"), "-c",
                               str(ROOT / IOM_RECOVER_SOURCE), "-o", str(obj)]
            with (stage / "iom-recover-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == IOM_RECOVER_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != IOM_RECOVER_SIZE:
                raise ValueError("IOM recovery function is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 244, "kind": "code"},
                    {"start": 244, "end": 252, "kind": "data"}]:
                raise ValueError("IOM recovery function layout changed")
            if matches[0]["relocation_symbols"] != list(IOM_RECOVER_BINDINGS):
                raise ValueError("IOM recovery function bindings changed")
            body, link_command = link_function(
                obj, matches[0], IOM_RECOVER_ADDRESS, IOM_RECOVER_BINDINGS,
                stage / "iom-recover-linked")
            if len(body) != IOM_RECOVER_SIZE:
                raise ValueError("IOM recovery linked body changed size")
            image[offset:offset + IOM_RECOVER_SIZE] = body
            providers.append((offset, IOM_RECOVER_SIZE))
            (stage / "iom-recover-provider.bin").write_bytes(body)
            iom_recover_receipt = {
                "symbol": IOM_RECOVER_SYMBOL, "source": str(IOM_RECOVER_SOURCE),
                "source_sha256": digest((ROOT / IOM_RECOVER_SOURCE).read_bytes()),
                "address": hex(IOM_RECOVER_ADDRESS), "bytes": IOM_RECOVER_SIZE,
                "stock_span_bytes": IOM_RECOVER_SPAN,
                "stock_sha256": digest(stock[offset:offset + IOM_RECOVER_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in IOM_RECOVER_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        iom_radio_config_receipts = []
        if with_iom_radio_config:
            for symbol, source, address, size, span, code_end, bindings in IOM_RADIO_CONFIG_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"IOM radio config function {symbol} is not stock-backed")
                obj = stage / f"iom-radio-config-{symbol}.o"
                compile_command = ["clang", "--target=arm-none-eabi",
                                   "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                                   "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                                   "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                                   "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                                   "-I", str(ROOT / "g2/src/apollo-main/include"),
                                   "-c", str(ROOT / source), "-o", str(obj)]
                with (stage / f"iom-radio-config-{symbol}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                matches = [item for item in functions(obj) if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"IOM radio config function {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": code_end, "kind": "code"},
                        {"start": code_end, "end": size, "kind": "data"}]:
                    raise ValueError(f"IOM radio config function {symbol} layout changed")
                if set(matches[0]["relocation_symbols"]) != set(bindings):
                    raise ValueError(f"IOM radio config function {symbol} bindings changed")
                body, link_command = link_function(
                    obj, matches[0], address, bindings,
                    stage / f"iom-radio-config-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"IOM radio config function {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"iom-radio-config-{symbol}-provider.bin").write_bytes(body)
                iom_radio_config_receipts.append({
                    "symbol": symbol, "source": str(source),
                    "source_sha256": digest((ROOT / source).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": compile_command, "link_command": link_command,
                })
        iom_transfer_loop_receipts = []
        if with_iom_transfer_loops:
            for symbol, source, address, size, span, code_end in IOM_TRANSFER_LOOP_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"IOM transfer loop {symbol} is not stock-backed")
                obj = stage / f"iom-transfer-loop-{symbol}.o"
                compile_command = ["clang", "--target=arm-none-eabi",
                                   "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                                   "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                                   "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                                   "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                                   "-I", str(ROOT / "g2/src/apollo-main/include"),
                                   "-c", str(ROOT / source), "-o", str(obj)]
                with (stage / f"iom-transfer-loop-{symbol}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                matches = [item for item in functions(obj) if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"IOM transfer loop {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": code_end, "kind": "code"},
                        {"start": code_end, "end": size, "kind": "data"}]:
                    raise ValueError(f"IOM transfer loop {symbol} layout changed")
                if set(matches[0]["relocation_symbols"]) != set(IOM_TRANSFER_LOOP_BINDINGS):
                    raise ValueError(f"IOM transfer loop {symbol} bindings changed")
                body, link_command = link_function(
                    obj, matches[0], address, IOM_TRANSFER_LOOP_BINDINGS,
                    stage / f"iom-transfer-loop-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"IOM transfer loop {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"iom-transfer-loop-{symbol}-provider.bin").write_bytes(body)
                iom_transfer_loop_receipts.append({
                    "symbol": symbol, "source": str(source),
                    "source_sha256": digest((ROOT / source).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value)
                                       for key, value in IOM_TRANSFER_LOOP_BINDINGS.items()},
                    "compile_command": compile_command, "link_command": link_command,
                })
        radio_platform_receipt = None
        if with_radio_platform_pins:
            offset = WRAPPER_SIZE + RADIO_PLATFORM_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_PLATFORM_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio platform pin setup is not stock-backed")
            obj = stage / "radio-platform-pins.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_PLATFORM_SOURCE), "-o", str(obj)]
            with (stage / "radio-platform-pins-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_PLATFORM_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_PLATFORM_SIZE:
                raise ValueError("Radio platform pin setup is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 76, "kind": "code"},
                    {"start": 76, "end": 88, "kind": "data"}]:
                raise ValueError("Radio platform pin setup layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_PLATFORM_BINDINGS):
                raise ValueError("Radio platform pin setup bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_PLATFORM_ADDRESS, RADIO_PLATFORM_BINDINGS,
                stage / "radio-platform-pins-linked")
            if len(body) != RADIO_PLATFORM_SIZE:
                raise ValueError("Radio platform pin setup linked body changed size")
            image[offset:offset + RADIO_PLATFORM_SIZE] = body
            providers.append((offset, RADIO_PLATFORM_SIZE))
            (stage / "radio-platform-pins-provider.bin").write_bytes(body)
            radio_platform_receipt = {
                "symbol": RADIO_PLATFORM_SYMBOL, "source": str(RADIO_PLATFORM_SOURCE),
                "source_sha256": digest((ROOT / RADIO_PLATFORM_SOURCE).read_bytes()),
                "address": hex(RADIO_PLATFORM_ADDRESS), "bytes": RADIO_PLATFORM_SIZE,
                "stock_span_bytes": RADIO_PLATFORM_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_PLATFORM_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_PLATFORM_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_context_receipt = None
        if with_radio_context_init:
            offset = WRAPPER_SIZE + RADIO_CONTEXT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_CONTEXT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio context init is not stock-backed")
            obj = stage / "radio-context-init.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_PLATFORM_SOURCE), "-o", str(obj)]
            with (stage / "radio-context-init-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_CONTEXT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_CONTEXT_SIZE:
                raise ValueError("Radio context init is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_CONTEXT_SIZE, "kind": "code"}]:
                raise ValueError("Radio context init layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_CONTEXT_BINDINGS):
                raise ValueError("Radio context init bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_CONTEXT_ADDRESS, RADIO_CONTEXT_BINDINGS,
                stage / "radio-context-init-linked")
            if len(body) != RADIO_CONTEXT_SIZE:
                raise ValueError("Radio context init linked body changed size")
            image[offset:offset + RADIO_CONTEXT_SIZE] = body
            providers.append((offset, RADIO_CONTEXT_SIZE))
            (stage / "radio-context-init-provider.bin").write_bytes(body)
            radio_context_receipt = {
                "symbol": RADIO_CONTEXT_SYMBOL, "source": str(RADIO_PLATFORM_SOURCE),
                "source_sha256": digest((ROOT / RADIO_PLATFORM_SOURCE).read_bytes()),
                "address": hex(RADIO_CONTEXT_ADDRESS), "bytes": RADIO_CONTEXT_SIZE,
                "stock_span_bytes": RADIO_CONTEXT_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_CONTEXT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_CONTEXT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_acquire_receipt = None
        if with_radio_acquire:
            offset = WRAPPER_SIZE + RADIO_ACQUIRE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_ACQUIRE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio acquire is not stock-backed")
            obj = stage / "radio-acquire.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_ACQUIRE_SOURCE), "-o", str(obj)]
            with (stage / "radio-acquire-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_ACQUIRE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_ACQUIRE_SIZE:
                raise ValueError("Radio acquire is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 244, "kind": "code"},
                    {"start": 244, "end": 268, "kind": "data"}]:
                raise ValueError("Radio acquire layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_ACQUIRE_BINDINGS):
                raise ValueError("Radio acquire bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_ACQUIRE_ADDRESS, RADIO_ACQUIRE_BINDINGS,
                stage / "radio-acquire-linked")
            if len(body) != RADIO_ACQUIRE_SIZE:
                raise ValueError("Radio acquire linked body changed size")
            image[offset:offset + RADIO_ACQUIRE_SIZE] = body
            providers.append((offset, RADIO_ACQUIRE_SIZE))
            (stage / "radio-acquire-provider.bin").write_bytes(body)
            radio_acquire_receipt = {
                "symbol": RADIO_ACQUIRE_SYMBOL, "source": str(RADIO_ACQUIRE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_ACQUIRE_SOURCE).read_bytes()),
                "address": hex(RADIO_ACQUIRE_ADDRESS), "bytes": RADIO_ACQUIRE_SIZE,
                "stock_span_bytes": RADIO_ACQUIRE_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_ACQUIRE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_ACQUIRE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_reset_receipt = None
        if with_radio_reset:
            offset = WRAPPER_SIZE + RADIO_RESET_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_RESET_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio reset is not stock-backed")
            obj = stage / "radio-reset.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RESET_SOURCE), "-o", str(obj)]
            with (stage / "radio-reset-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_RESET_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_RESET_SIZE:
                raise ValueError("Radio reset is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_RESET_SIZE, "kind": "code"}]:
                raise ValueError("Radio reset layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_RESET_BINDINGS):
                raise ValueError("Radio reset bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_RESET_ADDRESS, RADIO_RESET_BINDINGS,
                stage / "radio-reset-linked")
            if len(body) != RADIO_RESET_SIZE:
                raise ValueError("Radio reset linked body changed size")
            image[offset:offset + RADIO_RESET_SIZE] = body
            providers.append((offset, RADIO_RESET_SIZE))
            (stage / "radio-reset-provider.bin").write_bytes(body)
            radio_reset_receipt = {
                "symbol": RADIO_RESET_SYMBOL, "source": str(RADIO_RESET_SOURCE),
                "source_sha256": digest((ROOT / RADIO_RESET_SOURCE).read_bytes()),
                "address": hex(RADIO_RESET_ADDRESS), "bytes": RADIO_RESET_SIZE,
                "stock_span_bytes": RADIO_RESET_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_RESET_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_RESET_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_alt_mode_receipt = None
        if with_radio_alt_mode:
            offset = WRAPPER_SIZE + RADIO_ALT_MODE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_ALT_MODE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio alternate pin mode is not stock-backed")
            obj = stage / "radio-alt-mode.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_ALT_MODE_SOURCE), "-o", str(obj)]
            with (stage / "radio-alt-mode-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_ALT_MODE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_ALT_MODE_SIZE:
                raise ValueError("Radio alternate pin mode is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 48, "kind": "code"},
                    {"start": 48, "end": 52, "kind": "data"}]:
                raise ValueError("Radio alternate pin mode layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_ALT_MODE_BINDINGS):
                raise ValueError("Radio alternate pin mode bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_ALT_MODE_ADDRESS, RADIO_ALT_MODE_BINDINGS,
                stage / "radio-alt-mode-linked")
            if len(body) != RADIO_ALT_MODE_SIZE:
                raise ValueError("Radio alternate pin mode linked body changed size")
            image[offset:offset + RADIO_ALT_MODE_SIZE] = body
            providers.append((offset, RADIO_ALT_MODE_SIZE))
            (stage / "radio-alt-mode-provider.bin").write_bytes(body)
            radio_alt_mode_receipt = {
                "symbol": RADIO_ALT_MODE_SYMBOL, "source": str(RADIO_ALT_MODE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_ALT_MODE_SOURCE).read_bytes()),
                "address": hex(RADIO_ALT_MODE_ADDRESS), "bytes": RADIO_ALT_MODE_SIZE,
                "stock_span_bytes": RADIO_ALT_MODE_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_ALT_MODE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_ALT_MODE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_switch_receipt = None
        if with_radio_switch:
            offset = WRAPPER_SIZE + RADIO_SWITCH_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_SWITCH_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio switch is not stock-backed")
            obj = stage / "radio-switch.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RESET_SOURCE), "-o", str(obj)]
            with (stage / "radio-switch-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_SWITCH_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_SWITCH_SIZE:
                raise ValueError("Radio switch is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_SWITCH_SIZE, "kind": "code"}]:
                raise ValueError("Radio switch layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_SWITCH_BINDINGS):
                raise ValueError("Radio switch bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_SWITCH_ADDRESS, RADIO_SWITCH_BINDINGS,
                stage / "radio-switch-linked")
            if len(body) != RADIO_SWITCH_SIZE:
                raise ValueError("Radio switch linked body changed size")
            image[offset:offset + RADIO_SWITCH_SIZE] = body
            providers.append((offset, RADIO_SWITCH_SIZE))
            (stage / "radio-switch-provider.bin").write_bytes(body)
            radio_switch_receipt = {
                "symbol": RADIO_SWITCH_SYMBOL, "source": str(RADIO_RESET_SOURCE),
                "source_sha256": digest((ROOT / RADIO_RESET_SOURCE).read_bytes()),
                "address": hex(RADIO_SWITCH_ADDRESS), "bytes": RADIO_SWITCH_SIZE,
                "stock_span_bytes": RADIO_SWITCH_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_SWITCH_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_SWITCH_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_serial_byte_receipts = []
        if with_radio_serial_bytes:
            for symbol, address, size, span, layout, optimize, align_two in RADIO_SERIAL_BYTE_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"Radio serial byte function {symbol} is not stock-backed")
                obj = stage / f"radio-serial-{symbol}.o"
                compile_command = ["clang", "--target=arm-none-eabi",
                                   "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                                   "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                                   optimize, "-ffreestanding", "-fwrapv", "-fno-builtin",
                                   "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                                   "-I", str(ROOT / "g2/src/apollo-main/include"),
                                   "-c", str(ROOT / RADIO_SERIAL_BYTES_SOURCE), "-o", str(obj)]
                with (stage / f"radio-serial-{symbol}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                alignment_command = None
                linked_obj = obj
                if align_two:
                    linked_obj = stage / f"radio-serial-{symbol}-align2.o"
                    alignment_command = [
                        "arm-none-eabi-objcopy", "--set-section-alignment",
                        f".text.{symbol}=2", str(obj), str(linked_obj)]
                    subprocess.run(alignment_command, cwd=ROOT, check=True,
                                   capture_output=True, text=True)
                matches = [item for item in functions(linked_obj)
                           if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"Radio serial byte function {symbol} is not bounded")
                if matches[0]["content_ranges"] != layout:
                    raise ValueError(f"Radio serial byte function {symbol} layout changed")
                if matches[0]["relocation_symbols"]:
                    raise ValueError(f"Radio serial byte function {symbol} gained bindings")
                body, link_command = link_function(
                    linked_obj, matches[0], address, {},
                    stage / f"radio-serial-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"Radio serial byte function {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"radio-serial-{symbol}-provider.bin").write_bytes(body)
                radio_serial_byte_receipts.append({
                    "symbol": symbol, "source": str(RADIO_SERIAL_BYTES_SOURCE),
                    "source_sha256": digest((ROOT / RADIO_SERIAL_BYTES_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": size, "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "compile_command": compile_command,
                    "alignment_command": alignment_command,
                    "link_command": link_command,
                })
        radio_bus_select_receipt = None
        if with_radio_bus_select:
            offset = WRAPPER_SIZE + RADIO_SELECT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_SELECT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio bus select is not stock-backed")
            obj = stage / "radio-bus-select.o"
            compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55", "-mthumb",
                               "-mfloat-abi=hard", "-mfpu=fpv5-d16", "-Os",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-ffreestanding", "-fno-builtin",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_SERIAL_BYTES_SOURCE), "-o", str(obj)]
            with (stage / "radio-bus-select-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_SELECT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_SELECT_SIZE:
                raise ValueError("Radio bus select is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_SELECT_SIZE, "kind": "code"}]:
                raise ValueError("Radio bus select layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_SELECT_BINDINGS):
                raise ValueError("Radio bus select bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_SELECT_ADDRESS, RADIO_SELECT_BINDINGS,
                stage / "radio-bus-select-linked")
            if len(body) != RADIO_SELECT_SIZE:
                raise ValueError("Radio bus select linked body changed size")
            image[offset:offset + RADIO_SELECT_SIZE] = body
            providers.append((offset, RADIO_SELECT_SIZE))
            (stage / "radio-bus-select-provider.bin").write_bytes(body)
            radio_bus_select_receipt = {
                "symbol": RADIO_SELECT_SYMBOL, "source": str(RADIO_SERIAL_BYTES_SOURCE),
                "source_sha256": digest((ROOT / RADIO_SERIAL_BYTES_SOURCE).read_bytes()),
                "address": hex(RADIO_SELECT_ADDRESS), "bytes": RADIO_SELECT_SIZE,
                "stock_span_bytes": RADIO_SELECT_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_SELECT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_SELECT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_tx_space_receipt = None
        if with_radio_tx_space:
            offset = WRAPPER_SIZE + RADIO_TX_SPACE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_TX_SPACE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio transmit space is not stock-backed")
            obj = stage / "radio-tx-space.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_TX_SPACE_SOURCE), "-o", str(obj)]
            with (stage / "radio-tx-space-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_TX_SPACE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_TX_SPACE_SIZE:
                raise ValueError("Radio transmit space is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 212, "kind": "code"},
                    {"start": 212, "end": 224, "kind": "data"}]:
                raise ValueError("Radio transmit space layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_TX_SPACE_BINDINGS):
                raise ValueError("Radio transmit space bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_TX_SPACE_ADDRESS, RADIO_TX_SPACE_BINDINGS,
                stage / "radio-tx-space-linked")
            if len(body) != RADIO_TX_SPACE_SIZE:
                raise ValueError("Radio transmit space linked body changed size")
            image[offset:offset + RADIO_TX_SPACE_SIZE] = body
            providers.append((offset, RADIO_TX_SPACE_SIZE))
            (stage / "radio-tx-space-provider.bin").write_bytes(body)
            radio_tx_space_receipt = {
                "symbol": RADIO_TX_SPACE_SYMBOL, "source": str(RADIO_TX_SPACE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_TX_SPACE_SOURCE).read_bytes()),
                "address": hex(RADIO_TX_SPACE_ADDRESS), "bytes": RADIO_TX_SPACE_SIZE,
                "stock_span_bytes": RADIO_TX_SPACE_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_TX_SPACE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_TX_SPACE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_exchange_begin_receipt = None
        if with_radio_exchange_begin:
            offset = WRAPPER_SIZE + RADIO_EXCHANGE_BEGIN_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_EXCHANGE_BEGIN_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio exchange begin is not stock-backed")
            obj = stage / "radio-exchange-begin.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_EXCHANGE_BEGIN_SOURCE), "-o", str(obj)]
            with (stage / "radio-exchange-begin-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_EXCHANGE_BEGIN_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_EXCHANGE_BEGIN_SIZE:
                raise ValueError("Radio exchange begin is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 224, "kind": "code"},
                    {"start": 224, "end": 232, "kind": "data"}]:
                raise ValueError("Radio exchange begin layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_EXCHANGE_BEGIN_BINDINGS):
                raise ValueError("Radio exchange begin bindings changed")
            aligned_obj = stage / "radio-exchange-begin-aligned.o"
            align_command = ["arm-none-eabi-objcopy", "--set-section-alignment",
                             ".text." + RADIO_EXCHANGE_BEGIN_SYMBOL + "=2",
                             str(obj), str(aligned_obj)]
            subprocess.run(align_command, cwd=ROOT, check=True)
            aligned = [item for item in functions(aligned_obj)
                       if item["symbol"] == RADIO_EXCHANGE_BEGIN_SYMBOL]
            if len(aligned) != 1 or aligned[0]["size"] != RADIO_EXCHANGE_BEGIN_SIZE:
                raise ValueError("Radio exchange begin alignment changed")
            body, link_command = link_function(
                aligned_obj, aligned[0], RADIO_EXCHANGE_BEGIN_ADDRESS,
                RADIO_EXCHANGE_BEGIN_BINDINGS, stage / "radio-exchange-begin-linked")
            if len(body) != RADIO_EXCHANGE_BEGIN_SIZE:
                raise ValueError("Radio exchange begin linked body changed size")
            image[offset:offset + RADIO_EXCHANGE_BEGIN_SIZE] = body
            providers.append((offset, RADIO_EXCHANGE_BEGIN_SIZE))
            (stage / "radio-exchange-begin-provider.bin").write_bytes(body)
            radio_exchange_begin_receipt = {
                "symbol": RADIO_EXCHANGE_BEGIN_SYMBOL,
                "source": str(RADIO_EXCHANGE_BEGIN_SOURCE),
                "source_sha256": digest((ROOT / RADIO_EXCHANGE_BEGIN_SOURCE).read_bytes()),
                "address": hex(RADIO_EXCHANGE_BEGIN_ADDRESS),
                "bytes": RADIO_EXCHANGE_BEGIN_SIZE,
                "stock_span_bytes": RADIO_EXCHANGE_BEGIN_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_EXCHANGE_BEGIN_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_EXCHANGE_BEGIN_BINDINGS.items()},
                "compile_command": compile_command,
                "alignment_command": align_command,
                "link_command": link_command,
            }
        radio_context_check_receipt = None
        if with_radio_context_check:
            offset = WRAPPER_SIZE + RADIO_CONTEXT_CHECK_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_CONTEXT_CHECK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio context check is not stock-backed")
            obj = stage / "radio-context-check.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_CONTEXT_CHECK_SOURCE), "-o", str(obj)]
            with (stage / "radio-context-check-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_CONTEXT_CHECK_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_CONTEXT_CHECK_SIZE:
                raise ValueError("Radio context check is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": 192, "kind": "code"},
                    {"start": 192, "end": 216, "kind": "data"}]:
                raise ValueError("Radio context check layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_CONTEXT_CHECK_BINDINGS):
                raise ValueError("Radio context check bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_CONTEXT_CHECK_ADDRESS,
                RADIO_CONTEXT_CHECK_BINDINGS, stage / "radio-context-check-linked")
            if len(body) != RADIO_CONTEXT_CHECK_SIZE:
                raise ValueError("Radio context check linked body changed size")
            image[offset:offset + RADIO_CONTEXT_CHECK_SIZE] = body
            providers.append((offset, RADIO_CONTEXT_CHECK_SIZE))
            (stage / "radio-context-check-provider.bin").write_bytes(body)
            radio_context_check_receipt = {
                "symbol": RADIO_CONTEXT_CHECK_SYMBOL,
                "source": str(RADIO_CONTEXT_CHECK_SOURCE),
                "source_sha256": digest((ROOT / RADIO_CONTEXT_CHECK_SOURCE).read_bytes()),
                "address": hex(RADIO_CONTEXT_CHECK_ADDRESS),
                "bytes": RADIO_CONTEXT_CHECK_SIZE,
                "stock_span_bytes": RADIO_CONTEXT_CHECK_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_CONTEXT_CHECK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_CONTEXT_CHECK_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_context_setup_receipt = None
        if with_radio_context_setup:
            offset = WRAPPER_SIZE + RADIO_CONTEXT_SETUP_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_CONTEXT_SETUP_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio context setup is not stock-backed")
            obj = stage / "radio-context-setup.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_CONTEXT_SETUP_SOURCE), "-o", str(obj)]
            with (stage / "radio-context-setup-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_CONTEXT_SETUP_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_CONTEXT_SETUP_SIZE:
                raise ValueError("Radio context setup is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_CONTEXT_SETUP_SIZE, "kind": "code"}]:
                raise ValueError("Radio context setup layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_CONTEXT_SETUP_BINDINGS):
                raise ValueError("Radio context setup bindings changed")
            aligned_obj = stage / "radio-context-setup-aligned.o"
            align_command = ["arm-none-eabi-objcopy", "--set-section-alignment",
                             ".text." + RADIO_CONTEXT_SETUP_SYMBOL + "=2",
                             str(obj), str(aligned_obj)]
            subprocess.run(align_command, cwd=ROOT, check=True)
            aligned = [item for item in functions(aligned_obj)
                       if item["symbol"] == RADIO_CONTEXT_SETUP_SYMBOL]
            if len(aligned) != 1 or aligned[0]["size"] != RADIO_CONTEXT_SETUP_SIZE:
                raise ValueError("Radio context setup alignment changed")
            body, link_command = link_function(
                aligned_obj, aligned[0], RADIO_CONTEXT_SETUP_ADDRESS,
                RADIO_CONTEXT_SETUP_BINDINGS, stage / "radio-context-setup-linked")
            if len(body) != RADIO_CONTEXT_SETUP_SIZE:
                raise ValueError("Radio context setup linked body changed size")
            image[offset:offset + RADIO_CONTEXT_SETUP_SIZE] = body
            providers.append((offset, RADIO_CONTEXT_SETUP_SIZE))
            (stage / "radio-context-setup-provider.bin").write_bytes(body)
            radio_context_setup_receipt = {
                "symbol": RADIO_CONTEXT_SETUP_SYMBOL,
                "source": str(RADIO_CONTEXT_SETUP_SOURCE),
                "source_sha256": digest((ROOT / RADIO_CONTEXT_SETUP_SOURCE).read_bytes()),
                "address": hex(RADIO_CONTEXT_SETUP_ADDRESS),
                "bytes": RADIO_CONTEXT_SETUP_SIZE,
                "stock_span_bytes": RADIO_CONTEXT_SETUP_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_CONTEXT_SETUP_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_CONTEXT_SETUP_BINDINGS.items()},
                "compile_command": compile_command,
                "alignment_command": align_command,
                "link_command": link_command,
            }
        radio_reset_wait_receipt = None
        if with_radio_reset_wait:
            offset = WRAPPER_SIZE + RADIO_RESET_WAIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_RESET_WAIT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio reset wait is not stock-backed")
            obj = stage / "radio-reset-wait.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RESET_WAIT_SOURCE), "-o", str(obj)]
            with (stage / "radio-reset-wait-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_RESET_WAIT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_RESET_WAIT_SIZE:
                raise ValueError("Radio reset wait is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_RESET_WAIT_SIZE, "kind": "code"}]:
                raise ValueError("Radio reset wait layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_RESET_WAIT_BINDINGS):
                raise ValueError("Radio reset wait bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_RESET_WAIT_ADDRESS,
                RADIO_RESET_WAIT_BINDINGS, stage / "radio-reset-wait-linked")
            if len(body) != RADIO_RESET_WAIT_SIZE:
                raise ValueError("Radio reset wait linked body changed size")
            image[offset:offset + RADIO_RESET_WAIT_SIZE] = body
            providers.append((offset, RADIO_RESET_WAIT_SIZE))
            (stage / "radio-reset-wait-provider.bin").write_bytes(body)
            radio_reset_wait_receipt = {
                "symbol": RADIO_RESET_WAIT_SYMBOL,
                "source": str(RADIO_RESET_WAIT_SOURCE),
                "source_sha256": digest((ROOT / RADIO_RESET_WAIT_SOURCE).read_bytes()),
                "address": hex(RADIO_RESET_WAIT_ADDRESS),
                "bytes": RADIO_RESET_WAIT_SIZE,
                "stock_span_bytes": RADIO_RESET_WAIT_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_RESET_WAIT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_RESET_WAIT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_recover_pulse_receipt = None
        if with_radio_recover_pulse:
            offset = WRAPPER_SIZE + RADIO_RECOVER_PULSE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_RECOVER_PULSE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio recovery pulse is not stock-backed")
            obj = stage / "radio-recover-pulse.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RECOVER_PULSE_SOURCE), "-o", str(obj)]
            with (stage / "radio-recover-pulse-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_RECOVER_PULSE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_RECOVER_PULSE_SIZE:
                raise ValueError("Radio recovery pulse is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_RECOVER_PULSE_SIZE, "kind": "code"}]:
                raise ValueError("Radio recovery pulse layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_RECOVER_PULSE_BINDINGS):
                raise ValueError("Radio recovery pulse bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_RECOVER_PULSE_ADDRESS,
                RADIO_RECOVER_PULSE_BINDINGS, stage / "radio-recover-pulse-linked")
            if len(body) != RADIO_RECOVER_PULSE_SIZE:
                raise ValueError("Radio recovery pulse linked body changed size")
            image[offset:offset + RADIO_RECOVER_PULSE_SIZE] = body
            providers.append((offset, RADIO_RECOVER_PULSE_SIZE))
            (stage / "radio-recover-pulse-provider.bin").write_bytes(body)
            radio_recover_pulse_receipt = {
                "symbol": RADIO_RECOVER_PULSE_SYMBOL,
                "source": str(RADIO_RECOVER_PULSE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_RECOVER_PULSE_SOURCE).read_bytes()),
                "address": hex(RADIO_RECOVER_PULSE_ADDRESS),
                "bytes": RADIO_RECOVER_PULSE_SIZE,
                "stock_span_bytes": RADIO_RECOVER_PULSE_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_RECOVER_PULSE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_RECOVER_PULSE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_pin_reset_receipt = None
        if with_radio_pin_reset:
            offset = WRAPPER_SIZE + RADIO_PIN_RESET_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_PIN_RESET_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio pin reset is not stock-backed")
            obj = stage / "radio-pin-reset.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-fno-optimize-sibling-calls", "-ffreestanding",
                               "-fwrapv", "-fno-builtin", "-ffunction-sections",
                               "-fdata-sections", "-fshort-enums",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_PIN_RESET_SOURCE), "-o", str(obj)]
            with (stage / "radio-pin-reset-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_PIN_RESET_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_PIN_RESET_SIZE:
                raise ValueError("Radio pin reset is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_PIN_RESET_SIZE, "kind": "code"}]:
                raise ValueError("Radio pin reset layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_PIN_RESET_BINDINGS):
                raise ValueError("Radio pin reset bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_PIN_RESET_ADDRESS,
                RADIO_PIN_RESET_BINDINGS, stage / "radio-pin-reset-linked")
            if len(body) != RADIO_PIN_RESET_SIZE:
                raise ValueError("Radio pin reset linked body changed size")
            image[offset:offset + RADIO_PIN_RESET_SIZE] = body
            providers.append((offset, RADIO_PIN_RESET_SIZE))
            (stage / "radio-pin-reset-provider.bin").write_bytes(body)
            radio_pin_reset_receipt = {
                "symbol": RADIO_PIN_RESET_SYMBOL,
                "source": str(RADIO_PIN_RESET_SOURCE),
                "source_sha256": digest((ROOT / RADIO_PIN_RESET_SOURCE).read_bytes()),
                "address": hex(RADIO_PIN_RESET_ADDRESS),
                "bytes": RADIO_PIN_RESET_SIZE,
                "stock_span_bytes": RADIO_PIN_RESET_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_PIN_RESET_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_PIN_RESET_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_exchange_receive_receipt = None
        if with_radio_exchange_receive:
            offset = WRAPPER_SIZE + RADIO_EXCHANGE_RECEIVE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_EXCHANGE_RECEIVE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio exchange receive is not stock-backed")
            obj = stage / "radio-exchange-receive.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_EXCHANGE_RECEIVE_SOURCE), "-o", str(obj)]
            with (stage / "radio-exchange-receive-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_EXCHANGE_RECEIVE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_EXCHANGE_RECEIVE_SIZE:
                raise ValueError("Radio exchange receive is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_EXCHANGE_RECEIVE_SIZE, "kind": "code"}]:
                raise ValueError("Radio exchange receive layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_EXCHANGE_RECEIVE_BINDINGS):
                raise ValueError("Radio exchange receive bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_EXCHANGE_RECEIVE_ADDRESS,
                RADIO_EXCHANGE_RECEIVE_BINDINGS, stage / "radio-exchange-receive-linked")
            if len(body) != RADIO_EXCHANGE_RECEIVE_SIZE:
                raise ValueError("Radio exchange receive linked body changed size")
            image[offset:offset + RADIO_EXCHANGE_RECEIVE_SIZE] = body
            providers.append((offset, RADIO_EXCHANGE_RECEIVE_SIZE))
            (stage / "radio-exchange-receive-provider.bin").write_bytes(body)
            radio_exchange_receive_receipt = {
                "symbol": RADIO_EXCHANGE_RECEIVE_SYMBOL,
                "source": str(RADIO_EXCHANGE_RECEIVE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_EXCHANGE_RECEIVE_SOURCE).read_bytes()),
                "address": hex(RADIO_EXCHANGE_RECEIVE_ADDRESS),
                "bytes": RADIO_EXCHANGE_RECEIVE_SIZE,
                "stock_span_bytes": RADIO_EXCHANGE_RECEIVE_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_EXCHANGE_RECEIVE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_EXCHANGE_RECEIVE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_command_exchange_receipt = None
        if with_radio_command_exchange:
            offset = WRAPPER_SIZE + RADIO_COMMAND_EXCHANGE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_COMMAND_EXCHANGE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio command exchange is not stock-backed")
            obj = stage / "radio-command-exchange.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_COMMAND_EXCHANGE_SOURCE), "-o", str(obj)]
            with (stage / "radio-command-exchange-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_COMMAND_EXCHANGE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_COMMAND_EXCHANGE_SIZE:
                raise ValueError("Radio command exchange is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_COMMAND_EXCHANGE_SIZE, "kind": "code"}]:
                raise ValueError("Radio command exchange layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_COMMAND_EXCHANGE_BINDINGS):
                raise ValueError("Radio command exchange bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_COMMAND_EXCHANGE_ADDRESS,
                RADIO_COMMAND_EXCHANGE_BINDINGS, stage / "radio-command-exchange-linked")
            if len(body) != RADIO_COMMAND_EXCHANGE_SIZE:
                raise ValueError("Radio command exchange linked body changed size")
            image[offset:offset + RADIO_COMMAND_EXCHANGE_SIZE] = body
            providers.append((offset, RADIO_COMMAND_EXCHANGE_SIZE))
            (stage / "radio-command-exchange-provider.bin").write_bytes(body)
            radio_command_exchange_receipt = {
                "symbol": RADIO_COMMAND_EXCHANGE_SYMBOL,
                "source": str(RADIO_COMMAND_EXCHANGE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_COMMAND_EXCHANGE_SOURCE).read_bytes()),
                "address": hex(RADIO_COMMAND_EXCHANGE_ADDRESS),
                "bytes": RADIO_COMMAND_EXCHANGE_SIZE,
                "stock_span_bytes": RADIO_COMMAND_EXCHANGE_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_COMMAND_EXCHANGE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_COMMAND_EXCHANGE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_reconfigure_cells_receipts = []
        if with_radio_reconfigure_cells:
            obj = stage / "radio-reconfigure-cells.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RECONFIGURE_CELLS_SOURCE), "-o", str(obj)]
            with (stage / "radio-reconfigure-cells-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            compiled = functions(obj)
            for symbol, address, size, span, bindings in RADIO_RECONFIGURE_CELLS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"Radio cell {symbol} is not stock-backed")
                matches = [item for item in compiled if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"Radio cell {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"Radio cell {symbol} layout changed")
                if set(matches[0]["relocation_symbols"]) != set(bindings):
                    raise ValueError(f"Radio cell {symbol} bindings changed")
                body, link_command = link_function(
                    obj, matches[0], address, bindings,
                    stage / f"radio-cell-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"Radio cell {symbol} linked body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"radio-cell-{symbol}-provider.bin").write_bytes(body)
                radio_reconfigure_cells_receipts.append({
                    "symbol": symbol,
                    "source": str(RADIO_RECONFIGURE_CELLS_SOURCE),
                    "source_sha256": digest((ROOT / RADIO_RECONFIGURE_CELLS_SOURCE).read_bytes()),
                    "address": hex(address),
                    "bytes": size,
                    "stock_span_bytes": span,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value)
                                       for key, value in bindings.items()},
                    "compile_command": compile_command, "link_command": link_command,
                })
        radio_erase_info_receipt = None
        if with_radio_erase_info:
            offset = WRAPPER_SIZE + RADIO_ERASE_INFO_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_ERASE_INFO_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio info erase is not stock-backed")
            obj = stage / "radio-erase-info.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_ERASE_INFO_SOURCE), "-o", str(obj)]
            with (stage / "radio-erase-info-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_ERASE_INFO_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_ERASE_INFO_SIZE:
                raise ValueError("Radio info erase is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_ERASE_INFO_SIZE, "kind": "code"}]:
                raise ValueError("Radio info erase layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_ERASE_INFO_BINDINGS):
                raise ValueError("Radio info erase bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_ERASE_INFO_ADDRESS,
                RADIO_ERASE_INFO_BINDINGS, stage / "radio-erase-info-linked")
            if len(body) != RADIO_ERASE_INFO_SIZE:
                raise ValueError("Radio info erase linked body changed size")
            image[offset:offset + RADIO_ERASE_INFO_SIZE] = body
            providers.append((offset, RADIO_ERASE_INFO_SIZE))
            (stage / "radio-erase-info-provider.bin").write_bytes(body)
            radio_erase_info_receipt = {
                "symbol": RADIO_ERASE_INFO_SYMBOL,
                "source": str(RADIO_ERASE_INFO_SOURCE),
                "source_sha256": digest((ROOT / RADIO_ERASE_INFO_SOURCE).read_bytes()),
                "address": hex(RADIO_ERASE_INFO_ADDRESS),
                "bytes": RADIO_ERASE_INFO_SIZE,
                "stock_span_bytes": RADIO_ERASE_INFO_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_ERASE_INFO_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_ERASE_INFO_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_erase_nvm_receipt = None
        if with_radio_erase_nvm:
            offset = WRAPPER_SIZE + RADIO_ERASE_NVM_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_ERASE_NVM_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio NVM erase is not stock-backed")
            obj = stage / "radio-erase-nvm.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_ERASE_NVM_SOURCE), "-o", str(obj)]
            with (stage / "radio-erase-nvm-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_ERASE_NVM_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_ERASE_NVM_SIZE:
                raise ValueError("Radio NVM erase is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_ERASE_NVM_SIZE, "kind": "code"}]:
                raise ValueError("Radio NVM erase layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_ERASE_NVM_BINDINGS):
                raise ValueError("Radio NVM erase bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_ERASE_NVM_ADDRESS,
                RADIO_ERASE_NVM_BINDINGS, stage / "radio-erase-nvm-linked")
            if len(body) != RADIO_ERASE_NVM_SIZE:
                raise ValueError("Radio NVM erase linked body changed size")
            image[offset:offset + RADIO_ERASE_NVM_SIZE] = body
            providers.append((offset, RADIO_ERASE_NVM_SIZE))
            (stage / "radio-erase-nvm-provider.bin").write_bytes(body)
            radio_erase_nvm_receipt = {
                "symbol": RADIO_ERASE_NVM_SYMBOL,
                "source": str(RADIO_ERASE_NVM_SOURCE),
                "source_sha256": digest((ROOT / RADIO_ERASE_NVM_SOURCE).read_bytes()),
                "address": hex(RADIO_ERASE_NVM_ADDRESS),
                "bytes": RADIO_ERASE_NVM_SIZE,
                "stock_span_bytes": RADIO_ERASE_NVM_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_ERASE_NVM_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_ERASE_NVM_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_crc_remote_receipt = None
        if with_radio_crc_remote:
            offset = WRAPPER_SIZE + RADIO_CRC_REMOTE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_CRC_REMOTE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio remote CRC is not stock-backed")
            obj = stage / "radio-crc-remote.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_CRC_REMOTE_SOURCE), "-o", str(obj)]
            with (stage / "radio-crc-remote-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_CRC_REMOTE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_CRC_REMOTE_SIZE:
                raise ValueError("Radio remote CRC is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_CRC_REMOTE_SIZE, "kind": "code"}]:
                raise ValueError("Radio remote CRC layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_CRC_REMOTE_BINDINGS):
                raise ValueError("Radio remote CRC bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_CRC_REMOTE_ADDRESS,
                RADIO_CRC_REMOTE_BINDINGS, stage / "radio-crc-remote-linked")
            if len(body) != RADIO_CRC_REMOTE_SIZE:
                raise ValueError("Radio remote CRC linked body changed size")
            image[offset:offset + RADIO_CRC_REMOTE_SIZE] = body
            providers.append((offset, RADIO_CRC_REMOTE_SIZE))
            (stage / "radio-crc-remote-provider.bin").write_bytes(body)
            radio_crc_remote_receipt = {
                "symbol": RADIO_CRC_REMOTE_SYMBOL,
                "source": str(RADIO_CRC_REMOTE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_CRC_REMOTE_SOURCE).read_bytes()),
                "address": hex(RADIO_CRC_REMOTE_ADDRESS),
                "bytes": RADIO_CRC_REMOTE_SIZE,
                "stock_span_bytes": RADIO_CRC_REMOTE_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_CRC_REMOTE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_CRC_REMOTE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_update_write_receipt = None
        if with_radio_update_write:
            offset = WRAPPER_SIZE + RADIO_UPDATE_WRITE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_UPDATE_WRITE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio update write is not stock-backed")
            obj = stage / "radio-update-write.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_UPDATE_WRITE_SOURCE), "-o", str(obj)]
            with (stage / "radio-update-write-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_UPDATE_WRITE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_UPDATE_WRITE_SIZE:
                raise ValueError("Radio update write is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_UPDATE_WRITE_SIZE, "kind": "code"}]:
                raise ValueError("Radio update write layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_UPDATE_WRITE_BINDINGS):
                raise ValueError("Radio update write bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_UPDATE_WRITE_ADDRESS,
                RADIO_UPDATE_WRITE_BINDINGS, stage / "radio-update-write-linked")
            if len(body) != RADIO_UPDATE_WRITE_SIZE:
                raise ValueError("Radio update write linked body changed size")
            image[offset:offset + RADIO_UPDATE_WRITE_SIZE] = body
            providers.append((offset, RADIO_UPDATE_WRITE_SIZE))
            (stage / "radio-update-write-provider.bin").write_bytes(body)
            radio_update_write_receipt = {
                "symbol": RADIO_UPDATE_WRITE_SYMBOL,
                "source": str(RADIO_UPDATE_WRITE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_UPDATE_WRITE_SOURCE).read_bytes()),
                "address": hex(RADIO_UPDATE_WRITE_ADDRESS),
                "bytes": RADIO_UPDATE_WRITE_SIZE,
                "stock_span_bytes": RADIO_UPDATE_WRITE_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_UPDATE_WRITE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_UPDATE_WRITE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_write_command_receipt = None
        if with_radio_write_command:
            offset = WRAPPER_SIZE + RADIO_WRITE_COMMAND_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_WRITE_COMMAND_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio write command is not stock-backed")
            obj = stage / "radio-write-command.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_WRITE_COMMAND_SOURCE), "-o", str(obj)]
            with (stage / "radio-write-command-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_WRITE_COMMAND_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_WRITE_COMMAND_SIZE:
                raise ValueError("Radio write command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_WRITE_COMMAND_SIZE, "kind": "code"}]:
                raise ValueError("Radio write command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_WRITE_COMMAND_BINDINGS):
                raise ValueError("Radio write command bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_WRITE_COMMAND_ADDRESS,
                RADIO_WRITE_COMMAND_BINDINGS, stage / "radio-write-command-linked")
            if len(body) != RADIO_WRITE_COMMAND_SIZE:
                raise ValueError("Radio write command linked body changed size")
            image[offset:offset + RADIO_WRITE_COMMAND_SIZE] = body
            providers.append((offset, RADIO_WRITE_COMMAND_SIZE))
            (stage / "radio-write-command-provider.bin").write_bytes(body)
            radio_write_command_receipt = {
                "symbol": RADIO_WRITE_COMMAND_SYMBOL,
                "source": str(RADIO_WRITE_COMMAND_SOURCE),
                "source_sha256": digest((ROOT / RADIO_WRITE_COMMAND_SOURCE).read_bytes()),
                "address": hex(RADIO_WRITE_COMMAND_ADDRESS),
                "bytes": RADIO_WRITE_COMMAND_SIZE,
                "stock_span_bytes": RADIO_WRITE_COMMAND_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_WRITE_COMMAND_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_WRITE_COMMAND_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_update_current_receipt = None
        if with_radio_update_current:
            offset = WRAPPER_SIZE + RADIO_UPDATE_CURRENT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_UPDATE_CURRENT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio current CRC is not stock-backed")
            obj = stage / "radio-update-current.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_UPDATE_CURRENT_SOURCE), "-o", str(obj)]
            with (stage / "radio-update-current-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_UPDATE_CURRENT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_UPDATE_CURRENT_SIZE:
                raise ValueError("Radio current CRC is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_UPDATE_CURRENT_SIZE, "kind": "code"}]:
                raise ValueError("Radio current CRC layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_UPDATE_CURRENT_BINDINGS):
                raise ValueError("Radio current CRC bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_UPDATE_CURRENT_ADDRESS,
                RADIO_UPDATE_CURRENT_BINDINGS, stage / "radio-update-current-linked")
            if len(body) != RADIO_UPDATE_CURRENT_SIZE:
                raise ValueError("Radio current CRC linked body changed size")
            image[offset:offset + RADIO_UPDATE_CURRENT_SIZE] = body
            providers.append((offset, RADIO_UPDATE_CURRENT_SIZE))
            (stage / "radio-update-current-provider.bin").write_bytes(body)
            radio_update_current_receipt = {
                "symbol": RADIO_UPDATE_CURRENT_SYMBOL,
                "source": str(RADIO_UPDATE_CURRENT_SOURCE),
                "source_sha256": digest((ROOT / RADIO_UPDATE_CURRENT_SOURCE).read_bytes()),
                "address": hex(RADIO_UPDATE_CURRENT_ADDRESS),
                "bytes": RADIO_UPDATE_CURRENT_SIZE,
                "stock_span_bytes": RADIO_UPDATE_CURRENT_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_UPDATE_CURRENT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_UPDATE_CURRENT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_update_check_receipt = None
        if with_radio_update_check:
            offset = WRAPPER_SIZE + RADIO_UPDATE_CHECK_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_UPDATE_CHECK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio check CRC is not stock-backed")
            obj = stage / "radio-update-check.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_UPDATE_CHECK_SOURCE), "-o", str(obj)]
            with (stage / "radio-update-check-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_UPDATE_CHECK_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_UPDATE_CHECK_SIZE:
                raise ValueError("Radio check CRC is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_UPDATE_CHECK_SIZE, "kind": "code"}]:
                raise ValueError("Radio check CRC layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_UPDATE_CHECK_BINDINGS):
                raise ValueError("Radio check CRC bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_UPDATE_CHECK_ADDRESS,
                RADIO_UPDATE_CHECK_BINDINGS, stage / "radio-update-check-linked")
            if len(body) != RADIO_UPDATE_CHECK_SIZE:
                raise ValueError("Radio check CRC linked body changed size")
            image[offset:offset + RADIO_UPDATE_CHECK_SIZE] = body
            providers.append((offset, RADIO_UPDATE_CHECK_SIZE))
            (stage / "radio-update-check-provider.bin").write_bytes(body)
            radio_update_check_receipt = {
                "symbol": RADIO_UPDATE_CHECK_SYMBOL,
                "source": str(RADIO_UPDATE_CHECK_SOURCE),
                "source_sha256": digest((ROOT / RADIO_UPDATE_CHECK_SOURCE).read_bytes()),
                "address": hex(RADIO_UPDATE_CHECK_ADDRESS),
                "bytes": RADIO_UPDATE_CHECK_SIZE,
                "stock_span_bytes": RADIO_UPDATE_CHECK_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_UPDATE_CHECK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_UPDATE_CHECK_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_crc_local_receipt = None
        if with_radio_crc_local:
            code_offset = WRAPPER_SIZE + RADIO_CRC_LOCAL_ADDRESS - LOAD_ADDRESS
            table_offset = WRAPPER_SIZE + RADIO_CRC_TABLE_ADDRESS - LOAD_ADDRESS
            for label, start, size in (("code", code_offset, RADIO_CRC_LOCAL_SIZE),
                                       ("table", table_offset, RADIO_CRC_TABLE_SIZE)):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= start and
                              start + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"Radio local CRC {label} is not stock-backed")
            obj = stage / "radio-crc-local.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_CRC_LOCAL_SOURCE), "-o", str(obj)]
            with (stage / "radio-crc-local-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_CRC_LOCAL_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_CRC_LOCAL_SIZE:
                raise ValueError("Radio local CRC code is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_CRC_LOCAL_SIZE, "kind": "code"}]:
                raise ValueError("Radio local CRC layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_CRC_LOCAL_BINDINGS):
                raise ValueError("Radio local CRC bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_CRC_LOCAL_ADDRESS,
                RADIO_CRC_LOCAL_BINDINGS, stage / "radio-crc-local-linked")
            if len(body) != RADIO_CRC_LOCAL_SIZE:
                raise ValueError("Radio local CRC linked body changed size")
            table_path = stage / "radio-crc-table-provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".rodata.audio_ble_radio_crc_table_699fa8={table_path}",
                            str(obj)], cwd=ROOT, check=True)
            table = table_path.read_bytes()
            if len(table) != RADIO_CRC_TABLE_SIZE:
                raise ValueError("Radio local CRC table changed size")
            if table != stock[table_offset:table_offset + RADIO_CRC_TABLE_SIZE]:
                raise ValueError("Radio local CRC C table differs from authenticated stock")
            image[code_offset:code_offset + RADIO_CRC_LOCAL_SIZE] = body
            image[table_offset:table_offset + RADIO_CRC_TABLE_SIZE] = table
            providers.extend(((code_offset, RADIO_CRC_LOCAL_SIZE),
                              (table_offset, RADIO_CRC_TABLE_SIZE)))
            (stage / "radio-crc-local-provider.bin").write_bytes(body)
            radio_crc_local_receipt = {
                "symbol": RADIO_CRC_LOCAL_SYMBOL,
                "source": str(RADIO_CRC_LOCAL_SOURCE),
                "source_sha256": digest((ROOT / RADIO_CRC_LOCAL_SOURCE).read_bytes()),
                "address": hex(RADIO_CRC_LOCAL_ADDRESS),
                "bytes": RADIO_CRC_LOCAL_SIZE,
                "stock_span_bytes": RADIO_CRC_LOCAL_SPAN,
                "stock_sha256": digest(stock[code_offset:code_offset + RADIO_CRC_LOCAL_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_CRC_LOCAL_BINDINGS.items()},
                "table_address": hex(RADIO_CRC_TABLE_ADDRESS),
                "table_bytes": RADIO_CRC_TABLE_SIZE,
                "table_source_sha256": digest(table),
                "table_stock_byte_identical": True,
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_pump_prepare_receipt = None
        if with_radio_pump_prepare:
            offset = WRAPPER_SIZE + RADIO_PUMP_PREPARE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_PUMP_PREPARE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio pump setup is not stock-backed")
            obj = stage / "radio-pump-prepare.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_PUMP_PREPARE_SOURCE), "-o", str(obj)]
            with (stage / "radio-pump-prepare-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_PUMP_PREPARE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_PUMP_PREPARE_SIZE:
                raise ValueError("Radio pump setup is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_PUMP_PREPARE_SIZE, "kind": "code"}]:
                raise ValueError("Radio pump setup layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_PUMP_PREPARE_BINDINGS):
                raise ValueError("Radio pump setup bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_PUMP_PREPARE_ADDRESS,
                RADIO_PUMP_PREPARE_BINDINGS, stage / "radio-pump-prepare-linked")
            if len(body) != RADIO_PUMP_PREPARE_SIZE:
                raise ValueError("Radio pump setup linked body changed size")
            image[offset:offset + RADIO_PUMP_PREPARE_SIZE] = body
            providers.append((offset, RADIO_PUMP_PREPARE_SIZE))
            (stage / "radio-pump-prepare-provider.bin").write_bytes(body)
            radio_pump_prepare_receipt = {
                "symbol": RADIO_PUMP_PREPARE_SYMBOL,
                "source": str(RADIO_PUMP_PREPARE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_PUMP_PREPARE_SOURCE).read_bytes()),
                "address": hex(RADIO_PUMP_PREPARE_ADDRESS),
                "bytes": RADIO_PUMP_PREPARE_SIZE,
                "stock_span_bytes": RADIO_PUMP_PREPARE_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_PUMP_PREPARE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_PUMP_PREPARE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_read_command_receipt = None
        if with_radio_read_command:
            offset = WRAPPER_SIZE + RADIO_READ_COMMAND_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_READ_COMMAND_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio read command is not stock-backed")
            obj = stage / "radio-read-command.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_READ_COMMAND_SOURCE), "-o", str(obj)]
            with (stage / "radio-read-command-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_READ_COMMAND_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_READ_COMMAND_SIZE:
                raise ValueError("Radio read command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_READ_COMMAND_SIZE, "kind": "code"}]:
                raise ValueError("Radio read command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_READ_COMMAND_BINDINGS):
                raise ValueError("Radio read command bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_READ_COMMAND_ADDRESS,
                RADIO_READ_COMMAND_BINDINGS, stage / "radio-read-command-linked")
            if len(body) != RADIO_READ_COMMAND_SIZE:
                raise ValueError("Radio read command linked body changed size")
            image[offset:offset + RADIO_READ_COMMAND_SIZE] = body
            providers.append((offset, RADIO_READ_COMMAND_SIZE))
            (stage / "radio-read-command-provider.bin").write_bytes(body)
            radio_read_command_receipt = {
                "symbol": RADIO_READ_COMMAND_SYMBOL,
                "source": str(RADIO_READ_COMMAND_SOURCE),
                "source_sha256": digest((ROOT / RADIO_READ_COMMAND_SOURCE).read_bytes()),
                "address": hex(RADIO_READ_COMMAND_ADDRESS),
                "bytes": RADIO_READ_COMMAND_SIZE,
                "stock_span_bytes": RADIO_READ_COMMAND_SPAN,
                "stock_sha256": digest(stock[offset:offset + RADIO_READ_COMMAND_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_READ_COMMAND_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_read_revision_receipt = None
        if with_radio_read_revision:
            offset = WRAPPER_SIZE + RADIO_READ_REVISION_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_READ_REVISION_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio revision wrapper is not stock-backed")
            obj = stage / "radio-read-revision.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_READ_REVISION_SOURCE), "-o", str(obj)]
            with (stage / "radio-read-revision-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_READ_REVISION_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_READ_REVISION_SIZE:
                raise ValueError("Radio revision wrapper is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_READ_REVISION_SIZE, "kind": "code"}]:
                raise ValueError("Radio revision wrapper layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_READ_REVISION_BINDINGS):
                raise ValueError("Radio revision wrapper bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_READ_REVISION_ADDRESS,
                RADIO_READ_REVISION_BINDINGS, stage / "radio-read-revision-linked")
            if len(body) != RADIO_READ_REVISION_SIZE:
                raise ValueError("Radio revision wrapper linked body changed size")
            image[offset:offset + RADIO_READ_REVISION_SIZE] = body
            providers.append((offset, RADIO_READ_REVISION_SIZE))
            (stage / "radio-read-revision-provider.bin").write_bytes(body)
            radio_read_revision_receipt = {
                "symbol": RADIO_READ_REVISION_SYMBOL,
                "source": str(RADIO_READ_REVISION_SOURCE),
                "source_sha256": digest((ROOT / RADIO_READ_REVISION_SOURCE).read_bytes()),
                "address": hex(RADIO_READ_REVISION_ADDRESS),
                "bytes": RADIO_READ_REVISION_SIZE,
                "stock_span_bytes": RADIO_READ_REVISION_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_READ_REVISION_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_READ_REVISION_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_recover_special_receipt = None
        if with_radio_recover_special:
            offset = WRAPPER_SIZE + RADIO_RECOVER_SPECIAL_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_RECOVER_SPECIAL_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio recovery special command is not stock-backed")
            obj = stage / "radio-recover-special.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RECOVER_SPECIAL_SOURCE), "-o", str(obj)]
            with (stage / "radio-recover-special-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_RECOVER_SPECIAL_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_RECOVER_SPECIAL_SIZE:
                raise ValueError("Radio recovery special command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_RECOVER_SPECIAL_SIZE, "kind": "code"}]:
                raise ValueError("Radio recovery special command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_RECOVER_SPECIAL_BINDINGS):
                raise ValueError("Radio recovery special bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_RECOVER_SPECIAL_ADDRESS,
                RADIO_RECOVER_SPECIAL_BINDINGS, stage / "radio-recover-special-linked")
            if len(body) != RADIO_RECOVER_SPECIAL_SIZE:
                raise ValueError("Radio recovery special body changed size")
            image[offset:offset + RADIO_RECOVER_SPECIAL_SIZE] = body
            providers.append((offset, RADIO_RECOVER_SPECIAL_SIZE))
            (stage / "radio-recover-special-provider.bin").write_bytes(body)
            radio_recover_special_receipt = {
                "symbol": RADIO_RECOVER_SPECIAL_SYMBOL,
                "source": str(RADIO_RECOVER_SPECIAL_SOURCE),
                "source_sha256": digest((ROOT / RADIO_RECOVER_SPECIAL_SOURCE).read_bytes()),
                "address": hex(RADIO_RECOVER_SPECIAL_ADDRESS),
                "bytes": RADIO_RECOVER_SPECIAL_SIZE,
                "stock_span_bytes": RADIO_RECOVER_SPECIAL_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_RECOVER_SPECIAL_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_RECOVER_SPECIAL_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_recover_read_receipt = None
        if with_radio_recover_read:
            offset = WRAPPER_SIZE + RADIO_RECOVER_READ_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_RECOVER_READ_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio recovery read command is not stock-backed")
            obj = stage / "radio-recover-read.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RECOVER_READ_SOURCE), "-o", str(obj)]
            with (stage / "radio-recover-read-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_RECOVER_READ_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_RECOVER_READ_SIZE:
                raise ValueError("Radio recovery read command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_RECOVER_READ_SIZE, "kind": "code"}]:
                raise ValueError("Radio recovery read command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_RECOVER_READ_BINDINGS):
                raise ValueError("Radio recovery read bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_RECOVER_READ_ADDRESS,
                RADIO_RECOVER_READ_BINDINGS, stage / "radio-recover-read-linked")
            if len(body) != RADIO_RECOVER_READ_SIZE:
                raise ValueError("Radio recovery read body changed size")
            image[offset:offset + RADIO_RECOVER_READ_SIZE] = body
            providers.append((offset, RADIO_RECOVER_READ_SIZE))
            (stage / "radio-recover-read-provider.bin").write_bytes(body)
            radio_recover_read_receipt = {
                "symbol": RADIO_RECOVER_READ_SYMBOL,
                "source": str(RADIO_RECOVER_READ_SOURCE),
                "source_sha256": digest((ROOT / RADIO_RECOVER_READ_SOURCE).read_bytes()),
                "address": hex(RADIO_RECOVER_READ_ADDRESS),
                "bytes": RADIO_RECOVER_READ_SIZE,
                "stock_span_bytes": RADIO_RECOVER_READ_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_RECOVER_READ_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_RECOVER_READ_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_recover_set_receipt = None
        if with_radio_recover_set:
            offset = WRAPPER_SIZE + RADIO_RECOVER_SET_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_RECOVER_SET_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio recovery set command is not stock-backed")
            obj = stage / "radio-recover-set.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RECOVER_SET_SOURCE), "-o", str(obj)]
            with (stage / "radio-recover-set-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_RECOVER_SET_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_RECOVER_SET_SIZE:
                raise ValueError("Radio recovery set command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_RECOVER_SET_SIZE, "kind": "code"}]:
                raise ValueError("Radio recovery set command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_RECOVER_SET_BINDINGS):
                raise ValueError("Radio recovery set bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_RECOVER_SET_ADDRESS,
                RADIO_RECOVER_SET_BINDINGS, stage / "radio-recover-set-linked")
            if len(body) != RADIO_RECOVER_SET_SIZE:
                raise ValueError("Radio recovery set body changed size")
            image[offset:offset + RADIO_RECOVER_SET_SIZE] = body
            providers.append((offset, RADIO_RECOVER_SET_SIZE))
            (stage / "radio-recover-set-provider.bin").write_bytes(body)
            radio_recover_set_receipt = {
                "symbol": RADIO_RECOVER_SET_SYMBOL,
                "source": str(RADIO_RECOVER_SET_SOURCE),
                "source_sha256": digest((ROOT / RADIO_RECOVER_SET_SOURCE).read_bytes()),
                "address": hex(RADIO_RECOVER_SET_ADDRESS),
                "bytes": RADIO_RECOVER_SET_SIZE,
                "stock_span_bytes": RADIO_RECOVER_SET_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_RECOVER_SET_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_RECOVER_SET_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_recover_commit_receipt = None
        if with_radio_recover_commit:
            offset = WRAPPER_SIZE + RADIO_RECOVER_COMMIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_RECOVER_COMMIT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio recovery commit command is not stock-backed")
            obj = stage / "radio-recover-commit.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_RECOVER_COMMIT_SOURCE), "-o", str(obj)]
            with (stage / "radio-recover-commit-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_RECOVER_COMMIT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_RECOVER_COMMIT_SIZE:
                raise ValueError("Radio recovery commit command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_RECOVER_COMMIT_SIZE, "kind": "code"}]:
                raise ValueError("Radio recovery commit command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_RECOVER_COMMIT_BINDINGS):
                raise ValueError("Radio recovery commit bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_RECOVER_COMMIT_ADDRESS,
                RADIO_RECOVER_COMMIT_BINDINGS, stage / "radio-recover-commit-linked")
            if len(body) != RADIO_RECOVER_COMMIT_SIZE:
                raise ValueError("Radio recovery commit body changed size")
            image[offset:offset + RADIO_RECOVER_COMMIT_SIZE] = body
            providers.append((offset, RADIO_RECOVER_COMMIT_SIZE))
            (stage / "radio-recover-commit-provider.bin").write_bytes(body)
            radio_recover_commit_receipt = {
                "symbol": RADIO_RECOVER_COMMIT_SYMBOL,
                "source": str(RADIO_RECOVER_COMMIT_SOURCE),
                "source_sha256": digest((ROOT / RADIO_RECOVER_COMMIT_SOURCE).read_bytes()),
                "address": hex(RADIO_RECOVER_COMMIT_ADDRESS),
                "bytes": RADIO_RECOVER_COMMIT_SIZE,
                "stock_span_bytes": RADIO_RECOVER_COMMIT_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_RECOVER_COMMIT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_RECOVER_COMMIT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_nvm_commit_receipt = None
        if with_radio_nvm_commit:
            offset = WRAPPER_SIZE + RADIO_NVM_COMMIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_NVM_COMMIT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio NVM commit command is not stock-backed")
            obj = stage / "radio-nvm-commit.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_NVM_COMMIT_SOURCE), "-o", str(obj)]
            with (stage / "radio-nvm-commit-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_NVM_COMMIT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_NVM_COMMIT_SIZE:
                raise ValueError("Radio NVM commit command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_NVM_COMMIT_SIZE, "kind": "code"}]:
                raise ValueError("Radio NVM commit command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_NVM_COMMIT_BINDINGS):
                raise ValueError("Radio NVM commit bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_NVM_COMMIT_ADDRESS,
                RADIO_NVM_COMMIT_BINDINGS, stage / "radio-nvm-commit-linked")
            if len(body) != RADIO_NVM_COMMIT_SIZE:
                raise ValueError("Radio NVM commit body changed size")
            image[offset:offset + RADIO_NVM_COMMIT_SIZE] = body
            providers.append((offset, RADIO_NVM_COMMIT_SIZE))
            (stage / "radio-nvm-commit-provider.bin").write_bytes(body)
            radio_nvm_commit_receipt = {
                "symbol": RADIO_NVM_COMMIT_SYMBOL,
                "source": str(RADIO_NVM_COMMIT_SOURCE),
                "source_sha256": digest((ROOT / RADIO_NVM_COMMIT_SOURCE).read_bytes()),
                "address": hex(RADIO_NVM_COMMIT_ADDRESS),
                "bytes": RADIO_NVM_COMMIT_SIZE,
                "stock_span_bytes": RADIO_NVM_COMMIT_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_NVM_COMMIT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_NVM_COMMIT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_update_attempt_receipt = None
        if with_radio_update_attempt:
            offset = WRAPPER_SIZE + RADIO_UPDATE_ATTEMPT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_UPDATE_ATTEMPT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio update attempt command is not stock-backed")
            obj = stage / "radio-update-attempt.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_UPDATE_ATTEMPT_SOURCE), "-o", str(obj)]
            with (stage / "radio-update-attempt-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_UPDATE_ATTEMPT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_UPDATE_ATTEMPT_SIZE:
                raise ValueError("Radio update attempt command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_UPDATE_ATTEMPT_SIZE, "kind": "code"}]:
                raise ValueError("Radio update attempt command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_UPDATE_ATTEMPT_BINDINGS):
                raise ValueError("Radio update attempt bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_UPDATE_ATTEMPT_ADDRESS,
                RADIO_UPDATE_ATTEMPT_BINDINGS, stage / "radio-update-attempt-linked")
            if len(body) != RADIO_UPDATE_ATTEMPT_SIZE:
                raise ValueError("Radio update attempt body changed size")
            image[offset:offset + RADIO_UPDATE_ATTEMPT_SIZE] = body
            providers.append((offset, RADIO_UPDATE_ATTEMPT_SIZE))
            (stage / "radio-update-attempt-provider.bin").write_bytes(body)
            radio_update_attempt_receipt = {
                "symbol": RADIO_UPDATE_ATTEMPT_SYMBOL,
                "source": str(RADIO_UPDATE_ATTEMPT_SOURCE),
                "source_sha256": digest((ROOT / RADIO_UPDATE_ATTEMPT_SOURCE).read_bytes()),
                "address": hex(RADIO_UPDATE_ATTEMPT_ADDRESS),
                "bytes": RADIO_UPDATE_ATTEMPT_SIZE,
                "stock_span_bytes": RADIO_UPDATE_ATTEMPT_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_UPDATE_ATTEMPT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_UPDATE_ATTEMPT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_header_copy_receipt = None
        if with_radio_header_copy:
            offset = WRAPPER_SIZE + RADIO_HEADER_COPY_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_HEADER_COPY_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio header copy command is not stock-backed")
            obj = stage / "radio-header-copy.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_HEADER_COPY_SOURCE), "-o", str(obj)]
            with (stage / "radio-header-copy-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_HEADER_COPY_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_HEADER_COPY_SIZE:
                raise ValueError("Radio header copy command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_HEADER_COPY_SIZE, "kind": "code"}]:
                raise ValueError("Radio header copy command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_HEADER_COPY_BINDINGS):
                raise ValueError("Radio header copy bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_HEADER_COPY_ADDRESS,
                RADIO_HEADER_COPY_BINDINGS, stage / "radio-header-copy-linked")
            if len(body) != RADIO_HEADER_COPY_SIZE:
                raise ValueError("Radio header copy body changed size")
            image[offset:offset + RADIO_HEADER_COPY_SIZE] = body
            providers.append((offset, RADIO_HEADER_COPY_SIZE))
            (stage / "radio-header-copy-provider.bin").write_bytes(body)
            radio_header_copy_receipt = {
                "symbol": RADIO_HEADER_COPY_SYMBOL,
                "source": str(RADIO_HEADER_COPY_SOURCE),
                "source_sha256": digest((ROOT / RADIO_HEADER_COPY_SOURCE).read_bytes()),
                "address": hex(RADIO_HEADER_COPY_ADDRESS),
                "bytes": RADIO_HEADER_COPY_SIZE,
                "stock_span_bytes": RADIO_HEADER_COPY_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_HEADER_COPY_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_HEADER_COPY_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_file_size_receipt = None
        if with_radio_file_size:
            offset = WRAPPER_SIZE + RADIO_FILE_SIZE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_FILE_SIZE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio file size command is not stock-backed")
            obj = stage / "radio-file-size.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_FILE_SIZE_SOURCE), "-o", str(obj)]
            with (stage / "radio-file-size-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_FILE_SIZE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_FILE_SIZE_SIZE:
                raise ValueError("Radio file size command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_FILE_SIZE_SIZE, "kind": "code"}]:
                raise ValueError("Radio file size command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_FILE_SIZE_BINDINGS):
                raise ValueError("Radio file size bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_FILE_SIZE_ADDRESS,
                RADIO_FILE_SIZE_BINDINGS, stage / "radio-file-size-linked")
            if len(body) != RADIO_FILE_SIZE_SIZE:
                raise ValueError("Radio file size body changed size")
            image[offset:offset + RADIO_FILE_SIZE_SIZE] = body
            providers.append((offset, RADIO_FILE_SIZE_SIZE))
            (stage / "radio-file-size-provider.bin").write_bytes(body)
            radio_file_size_receipt = {
                "symbol": RADIO_FILE_SIZE_SYMBOL,
                "source": str(RADIO_FILE_SIZE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_FILE_SIZE_SOURCE).read_bytes()),
                "address": hex(RADIO_FILE_SIZE_ADDRESS),
                "bytes": RADIO_FILE_SIZE_SIZE,
                "stock_span_bytes": RADIO_FILE_SIZE_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_FILE_SIZE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_FILE_SIZE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_file_mode_receipt = None
        if with_radio_file_mode:
            offset = WRAPPER_SIZE + RADIO_FILE_MODE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_FILE_MODE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio file mode command is not stock-backed")
            obj = stage / "radio-file-mode.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_FILE_MODE_SOURCE), "-o", str(obj)]
            with (stage / "radio-file-mode-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_FILE_MODE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_FILE_MODE_SIZE:
                raise ValueError("Radio file mode command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_FILE_MODE_SIZE, "kind": "code"}]:
                raise ValueError("Radio file mode command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_FILE_MODE_BINDINGS):
                raise ValueError("Radio file mode bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_FILE_MODE_ADDRESS,
                RADIO_FILE_MODE_BINDINGS, stage / "radio-file-mode-linked")
            if len(body) != RADIO_FILE_MODE_SIZE:
                raise ValueError("Radio file mode body changed size")
            image[offset:offset + RADIO_FILE_MODE_SIZE] = body
            providers.append((offset, RADIO_FILE_MODE_SIZE))
            (stage / "radio-file-mode-provider.bin").write_bytes(body)
            radio_file_mode_receipt = {
                "symbol": RADIO_FILE_MODE_SYMBOL,
                "source": str(RADIO_FILE_MODE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_FILE_MODE_SOURCE).read_bytes()),
                "address": hex(RADIO_FILE_MODE_ADDRESS),
                "bytes": RADIO_FILE_MODE_SIZE,
                "stock_span_bytes": RADIO_FILE_MODE_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_FILE_MODE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_FILE_MODE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_stack_reset_receipt = None
        if with_radio_stack_reset:
            offset = WRAPPER_SIZE + RADIO_STACK_RESET_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_STACK_RESET_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio stack reset command is not stock-backed")
            obj = stage / "radio-stack-reset.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_STACK_RESET_SOURCE), "-o", str(obj)]
            with (stage / "radio-stack-reset-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_STACK_RESET_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_STACK_RESET_SIZE:
                raise ValueError("Radio stack reset command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_STACK_RESET_SIZE, "kind": "code"}]:
                raise ValueError("Radio stack reset command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_STACK_RESET_BINDINGS):
                raise ValueError("Radio stack reset bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_STACK_RESET_ADDRESS,
                RADIO_STACK_RESET_BINDINGS, stage / "radio-stack-reset-linked")
            if len(body) != RADIO_STACK_RESET_SIZE:
                raise ValueError("Radio stack reset body changed size")
            image[offset:offset + RADIO_STACK_RESET_SIZE] = body
            providers.append((offset, RADIO_STACK_RESET_SIZE))
            (stage / "radio-stack-reset-provider.bin").write_bytes(body)
            radio_stack_reset_receipt = {
                "symbol": RADIO_STACK_RESET_SYMBOL,
                "source": str(RADIO_STACK_RESET_SOURCE),
                "source_sha256": digest((ROOT / RADIO_STACK_RESET_SOURCE).read_bytes()),
                "address": hex(RADIO_STACK_RESET_ADDRESS),
                "bytes": RADIO_STACK_RESET_SIZE,
                "stock_span_bytes": RADIO_STACK_RESET_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_STACK_RESET_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_STACK_RESET_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_mode_state_receipt = None
        if with_radio_mode_state:
            offset = WRAPPER_SIZE + RADIO_MODE_STATE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_MODE_STATE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio mode state command is not stock-backed")
            obj = stage / "radio-mode-state.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_MODE_STATE_SOURCE), "-o", str(obj)]
            with (stage / "radio-mode-state-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_MODE_STATE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_MODE_STATE_SIZE:
                raise ValueError("Radio mode state command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_MODE_STATE_SIZE, "kind": "code"}]:
                raise ValueError("Radio mode state command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_MODE_STATE_BINDINGS):
                raise ValueError("Radio mode state bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_MODE_STATE_ADDRESS,
                RADIO_MODE_STATE_BINDINGS, stage / "radio-mode-state-linked")
            if len(body) != RADIO_MODE_STATE_SIZE:
                raise ValueError("Radio mode state body changed size")
            image[offset:offset + RADIO_MODE_STATE_SIZE] = body
            providers.append((offset, RADIO_MODE_STATE_SIZE))
            (stage / "radio-mode-state-provider.bin").write_bytes(body)
            radio_mode_state_receipt = {
                "symbol": RADIO_MODE_STATE_SYMBOL,
                "source": str(RADIO_MODE_STATE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_MODE_STATE_SOURCE).read_bytes()),
                "address": hex(RADIO_MODE_STATE_ADDRESS),
                "bytes": RADIO_MODE_STATE_SIZE,
                "stock_span_bytes": RADIO_MODE_STATE_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_MODE_STATE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_MODE_STATE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_mux_on_receipt = None
        if with_radio_mux_on:
            offset = WRAPPER_SIZE + RADIO_MUX_ON_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_MUX_ON_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio mux on command is not stock-backed")
            obj = stage / "radio-mux-on.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_MUX_ON_SOURCE), "-o", str(obj)]
            with (stage / "radio-mux-on-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_MUX_ON_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_MUX_ON_SIZE:
                raise ValueError("Radio mux on command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_MUX_ON_SIZE, "kind": "code"}]:
                raise ValueError("Radio mux on command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_MUX_ON_BINDINGS):
                raise ValueError("Radio mux on bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_MUX_ON_ADDRESS,
                RADIO_MUX_ON_BINDINGS, stage / "radio-mux-on-linked")
            if len(body) != RADIO_MUX_ON_SIZE:
                raise ValueError("Radio mux on body changed size")
            image[offset:offset + RADIO_MUX_ON_SIZE] = body
            providers.append((offset, RADIO_MUX_ON_SIZE))
            (stage / "radio-mux-on-provider.bin").write_bytes(body)
            radio_mux_on_receipt = {
                "symbol": RADIO_MUX_ON_SYMBOL,
                "source": str(RADIO_MUX_ON_SOURCE),
                "source_sha256": digest((ROOT / RADIO_MUX_ON_SOURCE).read_bytes()),
                "address": hex(RADIO_MUX_ON_ADDRESS),
                "bytes": RADIO_MUX_ON_SIZE,
                "stock_span_bytes": RADIO_MUX_ON_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_MUX_ON_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_MUX_ON_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_identifier_caps_receipt = None
        if with_radio_identifier_caps:
            offset = WRAPPER_SIZE + RADIO_IDENTIFIER_CAPS_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_IDENTIFIER_CAPS_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio identifier caps command is not stock-backed")
            obj = stage / "radio-identifier-caps.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_IDENTIFIER_CAPS_SOURCE), "-o", str(obj)]
            with (stage / "radio-identifier-caps-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_IDENTIFIER_CAPS_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_IDENTIFIER_CAPS_SIZE:
                raise ValueError("Radio identifier caps command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_IDENTIFIER_CAPS_SIZE, "kind": "code"}]:
                raise ValueError("Radio identifier caps command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_IDENTIFIER_CAPS_BINDINGS):
                raise ValueError("Radio identifier caps bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_IDENTIFIER_CAPS_ADDRESS,
                RADIO_IDENTIFIER_CAPS_BINDINGS, stage / "radio-identifier-caps-linked")
            if len(body) != RADIO_IDENTIFIER_CAPS_SIZE:
                raise ValueError("Radio identifier caps body changed size")
            image[offset:offset + RADIO_IDENTIFIER_CAPS_SIZE] = body
            providers.append((offset, RADIO_IDENTIFIER_CAPS_SIZE))
            (stage / "radio-identifier-caps-provider.bin").write_bytes(body)
            radio_identifier_caps_receipt = {
                "symbol": RADIO_IDENTIFIER_CAPS_SYMBOL,
                "source": str(RADIO_IDENTIFIER_CAPS_SOURCE),
                "source_sha256": digest((ROOT / RADIO_IDENTIFIER_CAPS_SOURCE).read_bytes()),
                "address": hex(RADIO_IDENTIFIER_CAPS_ADDRESS),
                "bytes": RADIO_IDENTIFIER_CAPS_SIZE,
                "stock_span_bytes": RADIO_IDENTIFIER_CAPS_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_IDENTIFIER_CAPS_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_IDENTIFIER_CAPS_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_identifier_receipt = None
        if with_radio_identifier:
            offset = WRAPPER_SIZE + RADIO_IDENTIFIER_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_IDENTIFIER_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio identifier command is not stock-backed")
            obj = stage / "radio-identifier.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_IDENTIFIER_SOURCE), "-o", str(obj)]
            with (stage / "radio-identifier-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_IDENTIFIER_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_IDENTIFIER_SIZE:
                raise ValueError("Radio identifier command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_IDENTIFIER_SIZE, "kind": "code"}]:
                raise ValueError("Radio identifier command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_IDENTIFIER_BINDINGS):
                raise ValueError("Radio identifier bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_IDENTIFIER_ADDRESS,
                RADIO_IDENTIFIER_BINDINGS, stage / "radio-identifier-linked")
            if len(body) != RADIO_IDENTIFIER_SIZE:
                raise ValueError("Radio identifier body changed size")
            image[offset:offset + RADIO_IDENTIFIER_SIZE] = body
            providers.append((offset, RADIO_IDENTIFIER_SIZE))
            (stage / "radio-identifier-provider.bin").write_bytes(body)
            radio_identifier_receipt = {
                "symbol": RADIO_IDENTIFIER_SYMBOL,
                "source": str(RADIO_IDENTIFIER_SOURCE),
                "source_sha256": digest((ROOT / RADIO_IDENTIFIER_SOURCE).read_bytes()),
                "address": hex(RADIO_IDENTIFIER_ADDRESS),
                "bytes": RADIO_IDENTIFIER_SIZE,
                "stock_span_bytes": RADIO_IDENTIFIER_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_IDENTIFIER_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_IDENTIFIER_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_identifier_details_receipt = None
        if with_radio_identifier_details:
            offset = WRAPPER_SIZE + RADIO_IDENTIFIER_DETAILS_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_IDENTIFIER_DETAILS_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio identifier details command is not stock-backed")
            obj = stage / "radio-identifier-details.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_IDENTIFIER_DETAILS_SOURCE), "-o", str(obj)]
            with (stage / "radio-identifier-details-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_IDENTIFIER_DETAILS_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_IDENTIFIER_DETAILS_SIZE:
                raise ValueError("Radio identifier details command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_IDENTIFIER_DETAILS_SIZE, "kind": "code"}]:
                raise ValueError("Radio identifier details command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_IDENTIFIER_DETAILS_BINDINGS):
                raise ValueError("Radio identifier details bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_IDENTIFIER_DETAILS_ADDRESS,
                RADIO_IDENTIFIER_DETAILS_BINDINGS, stage / "radio-identifier-details-linked")
            if len(body) != RADIO_IDENTIFIER_DETAILS_SIZE:
                raise ValueError("Radio identifier details body changed size")
            image[offset:offset + RADIO_IDENTIFIER_DETAILS_SIZE] = body
            providers.append((offset, RADIO_IDENTIFIER_DETAILS_SIZE))
            (stage / "radio-identifier-details-provider.bin").write_bytes(body)
            radio_identifier_details_receipt = {
                "symbol": RADIO_IDENTIFIER_DETAILS_SYMBOL,
                "source": str(RADIO_IDENTIFIER_DETAILS_SOURCE),
                "source_sha256": digest((ROOT / RADIO_IDENTIFIER_DETAILS_SOURCE).read_bytes()),
                "address": hex(RADIO_IDENTIFIER_DETAILS_ADDRESS),
                "bytes": RADIO_IDENTIFIER_DETAILS_SIZE,
                "stock_span_bytes": RADIO_IDENTIFIER_DETAILS_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_IDENTIFIER_DETAILS_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_IDENTIFIER_DETAILS_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        radio_state_prepare_receipt = None
        if with_radio_state_prepare:
            offset = WRAPPER_SIZE + RADIO_STATE_PREPARE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + RADIO_STATE_PREPARE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("Radio state prepare command is not stock-backed")
            obj = stage / "radio-state-prepare.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / RADIO_STATE_PREPARE_SOURCE), "-o", str(obj)]
            with (stage / "radio-state-prepare-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == RADIO_STATE_PREPARE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != RADIO_STATE_PREPARE_SIZE:
                raise ValueError("Radio state prepare command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": RADIO_STATE_PREPARE_SIZE, "kind": "code"}]:
                raise ValueError("Radio state prepare command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(RADIO_STATE_PREPARE_BINDINGS):
                raise ValueError("Radio state prepare bindings changed")
            body, link_command = link_function(
                obj, matches[0], RADIO_STATE_PREPARE_ADDRESS,
                RADIO_STATE_PREPARE_BINDINGS, stage / "radio-state-prepare-linked")
            if len(body) != RADIO_STATE_PREPARE_SIZE:
                raise ValueError("Radio state prepare body changed size")
            image[offset:offset + RADIO_STATE_PREPARE_SIZE] = body
            providers.append((offset, RADIO_STATE_PREPARE_SIZE))
            (stage / "radio-state-prepare-provider.bin").write_bytes(body)
            radio_state_prepare_receipt = {
                "symbol": RADIO_STATE_PREPARE_SYMBOL,
                "source": str(RADIO_STATE_PREPARE_SOURCE),
                "source_sha256": digest((ROOT / RADIO_STATE_PREPARE_SOURCE).read_bytes()),
                "address": hex(RADIO_STATE_PREPARE_ADDRESS),
                "bytes": RADIO_STATE_PREPARE_SIZE,
                "stock_span_bytes": RADIO_STATE_PREPARE_SIZE,
                "stock_sha256": digest(stock[offset:offset + RADIO_STATE_PREPARE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in RADIO_STATE_PREPARE_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_subsystem_primary_receipt = None
        if with_ble_subsystem_primary:
            offset = WRAPPER_SIZE + BLE_SUBSYSTEM_PRIMARY_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_SUBSYSTEM_PRIMARY_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE subsystem callback command is not stock-backed")
            obj = stage / "ble-subsystem-primary.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / BLE_SUBSYSTEM_PRIMARY_SOURCE), "-o", str(obj)]
            with (stage / "ble-subsystem-primary-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_SUBSYSTEM_PRIMARY_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_SUBSYSTEM_PRIMARY_SIZE:
                raise ValueError("BLE subsystem callback command is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_SUBSYSTEM_PRIMARY_SIZE, "kind": "code"}]:
                raise ValueError("BLE subsystem callback command layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_SUBSYSTEM_PRIMARY_BINDINGS):
                raise ValueError("BLE subsystem callback bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_SUBSYSTEM_PRIMARY_ADDRESS,
                BLE_SUBSYSTEM_PRIMARY_BINDINGS, stage / "ble-subsystem-primary-linked")
            if len(body) != BLE_SUBSYSTEM_PRIMARY_SIZE:
                raise ValueError("BLE subsystem callback body changed size")
            image[offset:offset + BLE_SUBSYSTEM_PRIMARY_SIZE] = body
            providers.append((offset, BLE_SUBSYSTEM_PRIMARY_SIZE))
            (stage / "ble-subsystem-primary-provider.bin").write_bytes(body)
            ble_subsystem_primary_receipt = {
                "symbol": BLE_SUBSYSTEM_PRIMARY_SYMBOL,
                "source": str(BLE_SUBSYSTEM_PRIMARY_SOURCE),
                "source_sha256": digest((ROOT / BLE_SUBSYSTEM_PRIMARY_SOURCE).read_bytes()),
                "address": hex(BLE_SUBSYSTEM_PRIMARY_ADDRESS),
                "bytes": BLE_SUBSYSTEM_PRIMARY_SIZE,
                "stock_span_bytes": BLE_SUBSYSTEM_PRIMARY_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_SUBSYSTEM_PRIMARY_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_SUBSYSTEM_PRIMARY_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_subsystem_rows_receipt = None
        if with_ble_subsystem_rows:
            offset = WRAPPER_SIZE + BLE_SUBSYSTEM_ROWS_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_SUBSYSTEM_ROWS_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE subsystem rows are not stock-backed")
            obj = stage / "ble-subsystem-rows.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-include", str(ROOT / "g2/src/apollo-main/include/g2_fw_version.h"),
                               "-c", str(ROOT / BLE_SUBSYSTEM_ROWS_SOURCE), "-o", str(obj)]
            with (stage / "ble-subsystem-rows-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_SUBSYSTEM_ROWS_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_SUBSYSTEM_ROWS_SIZE:
                raise ValueError("BLE subsystem rows are not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_SUBSYSTEM_ROWS_SIZE, "kind": "code"}]:
                raise ValueError("BLE subsystem rows layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_SUBSYSTEM_ROWS_BINDINGS):
                raise ValueError("BLE subsystem rows bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_SUBSYSTEM_ROWS_ADDRESS,
                BLE_SUBSYSTEM_ROWS_BINDINGS, stage / "ble-subsystem-rows-linked")
            if len(body) != BLE_SUBSYSTEM_ROWS_SIZE:
                raise ValueError("BLE subsystem rows body changed size")
            image[offset:offset + BLE_SUBSYSTEM_ROWS_SIZE] = body
            providers.append((offset, BLE_SUBSYSTEM_ROWS_SIZE))
            (stage / "ble-subsystem-rows-provider.bin").write_bytes(body)
            ble_subsystem_rows_receipt = {
                "symbol": BLE_SUBSYSTEM_ROWS_SYMBOL,
                "source": str(BLE_SUBSYSTEM_ROWS_SOURCE),
                "source_sha256": digest((ROOT / BLE_SUBSYSTEM_ROWS_SOURCE).read_bytes()),
                "address": hex(BLE_SUBSYSTEM_ROWS_ADDRESS),
                "bytes": BLE_SUBSYSTEM_ROWS_SIZE,
                "stock_span_bytes": BLE_SUBSYSTEM_ROWS_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_SUBSYSTEM_ROWS_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_SUBSYSTEM_ROWS_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_subsystem_link_receipt = None
        if with_ble_subsystem_link:
            offset = WRAPPER_SIZE + BLE_SUBSYSTEM_LINK_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_SUBSYSTEM_LINK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE subsystem link is not stock-backed")
            obj = stage / "ble-subsystem-link.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-include", str(ROOT / "g2/src/apollo-main/include/g2_fw_version.h"),
                               "-c", str(ROOT / BLE_SUBSYSTEM_LINK_SOURCE), "-o", str(obj)]
            with (stage / "ble-subsystem-link-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_SUBSYSTEM_LINK_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_SUBSYSTEM_LINK_SIZE:
                raise ValueError("BLE subsystem link is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_SUBSYSTEM_LINK_SIZE, "kind": "code"}]:
                raise ValueError("BLE subsystem link layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_SUBSYSTEM_LINK_BINDINGS):
                raise ValueError("BLE subsystem link bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_SUBSYSTEM_LINK_ADDRESS,
                BLE_SUBSYSTEM_LINK_BINDINGS, stage / "ble-subsystem-link-linked")
            if len(body) != BLE_SUBSYSTEM_LINK_SIZE:
                raise ValueError("BLE subsystem link body changed size")
            image[offset:offset + BLE_SUBSYSTEM_LINK_SIZE] = body
            providers.append((offset, BLE_SUBSYSTEM_LINK_SIZE))
            (stage / "ble-subsystem-link-provider.bin").write_bytes(body)
            ble_subsystem_link_receipt = {
                "symbol": BLE_SUBSYSTEM_LINK_SYMBOL,
                "source": str(BLE_SUBSYSTEM_LINK_SOURCE),
                "source_sha256": digest((ROOT / BLE_SUBSYSTEM_LINK_SOURCE).read_bytes()),
                "address": hex(BLE_SUBSYSTEM_LINK_ADDRESS),
                "bytes": BLE_SUBSYSTEM_LINK_SIZE,
                "stock_span_bytes": BLE_SUBSYSTEM_LINK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_SUBSYSTEM_LINK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_SUBSYSTEM_LINK_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_subsystem_init_receipt = None
        if with_ble_subsystem_init:
            offset = WRAPPER_SIZE + BLE_SUBSYSTEM_INIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_SUBSYSTEM_INIT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE subsystem init is not stock-backed")
            obj = stage / "ble-subsystem-init.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-fno-optimize-sibling-calls", "-mllvm",
                               "-enable-machine-outliner=never", "-mpure-code",
                               "-c", str(ROOT / BLE_SUBSYSTEM_INIT_SOURCE), "-o", str(obj)]
            with (stage / "ble-subsystem-init-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_SUBSYSTEM_INIT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_SUBSYSTEM_INIT_SIZE:
                raise ValueError("BLE subsystem init is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_SUBSYSTEM_INIT_SIZE, "kind": "code"}]:
                raise ValueError("BLE subsystem init layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_SUBSYSTEM_INIT_BINDINGS):
                raise ValueError("BLE subsystem init bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_SUBSYSTEM_INIT_ADDRESS,
                BLE_SUBSYSTEM_INIT_BINDINGS, stage / "ble-subsystem-init-linked")
            if len(body) != BLE_SUBSYSTEM_INIT_SIZE:
                raise ValueError("BLE subsystem init body changed size")
            image[offset:offset + BLE_SUBSYSTEM_INIT_SIZE] = body
            providers.append((offset, BLE_SUBSYSTEM_INIT_SIZE))
            (stage / "ble-subsystem-init-provider.bin").write_bytes(body)
            ble_subsystem_init_receipt = {
                "symbol": BLE_SUBSYSTEM_INIT_SYMBOL,
                "source": str(BLE_SUBSYSTEM_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_SUBSYSTEM_INIT_SOURCE).read_bytes()),
                "address": hex(BLE_SUBSYSTEM_INIT_ADDRESS),
                "bytes": BLE_SUBSYSTEM_INIT_SIZE,
                "stock_span_bytes": BLE_SUBSYSTEM_INIT_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_SUBSYSTEM_INIT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_SUBSYSTEM_INIT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_privacy_start_receipt = None
        if with_ble_privacy_start:
            offset = WRAPPER_SIZE + BLE_PRIVACY_START_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_PRIVACY_START_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE privacy start is not stock-backed")
            obj = stage / "ble-privacy-start.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-I", str(ROOT / "g2/src/apollo-main/include"),
                               "-c", str(ROOT / BLE_PRIVACY_START_SOURCE), "-o", str(obj)]
            with (stage / "ble-privacy-start-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_PRIVACY_START_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_PRIVACY_START_SIZE:
                raise ValueError("BLE privacy start is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_PRIVACY_START_SIZE, "kind": "code"}]:
                raise ValueError("BLE privacy start layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_PRIVACY_START_BINDINGS):
                raise ValueError("BLE privacy start bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_PRIVACY_START_ADDRESS,
                BLE_PRIVACY_START_BINDINGS, stage / "ble-privacy-start-linked")
            if len(body) != BLE_PRIVACY_START_SIZE:
                raise ValueError("BLE privacy start body changed size")
            image[offset:offset + BLE_PRIVACY_START_SIZE] = body
            providers.append((offset, BLE_PRIVACY_START_SIZE))
            (stage / "ble-privacy-start-provider.bin").write_bytes(body)
            ble_privacy_start_receipt = {
                "symbol": BLE_PRIVACY_START_SYMBOL,
                "source": str(BLE_PRIVACY_START_SOURCE),
                "source_sha256": digest((ROOT / BLE_PRIVACY_START_SOURCE).read_bytes()),
                "address": hex(BLE_PRIVACY_START_ADDRESS),
                "bytes": BLE_PRIVACY_START_SIZE,
                "stock_span_bytes": BLE_PRIVACY_START_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_PRIVACY_START_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_PRIVACY_START_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_hci_core_init_receipt = None
        if with_ble_hci_core_init:
            offset = WRAPPER_SIZE + BLE_HCI_CORE_INIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_CORE_INIT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI core init is not stock-backed")
            obj = stage / "ble-hci-core-init.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-c", str(ROOT / BLE_HCI_CORE_INIT_SOURCE), "-o", str(obj)]
            with (stage / "ble-hci-core-init-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_HCI_CORE_INIT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_HCI_CORE_INIT_SIZE:
                raise ValueError("BLE HCI core init is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_HCI_CORE_INIT_SIZE, "kind": "code"}]:
                raise ValueError("BLE HCI core init layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_HCI_CORE_INIT_BINDINGS):
                raise ValueError("BLE HCI core init bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_HCI_CORE_INIT_ADDRESS,
                BLE_HCI_CORE_INIT_BINDINGS, stage / "ble-hci-core-init-linked")
            if len(body) != BLE_HCI_CORE_INIT_SIZE:
                raise ValueError("BLE HCI core init body changed size")
            image[offset:offset + BLE_HCI_CORE_INIT_SIZE] = body
            providers.append((offset, BLE_HCI_CORE_INIT_SIZE))
            (stage / "ble-hci-core-init-provider.bin").write_bytes(body)
            ble_hci_core_init_receipt = {
                "symbol": BLE_HCI_CORE_INIT_SYMBOL,
                "source": str(BLE_HCI_CORE_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CORE_INIT_SOURCE).read_bytes()),
                "address": hex(BLE_HCI_CORE_INIT_ADDRESS),
                "bytes": BLE_HCI_CORE_INIT_SIZE,
                "stock_span_bytes": BLE_HCI_CORE_INIT_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_CORE_INIT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_HCI_CORE_INIT_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_stack_state2_receipt = None
        if with_ble_stack_state2:
            offset = WRAPPER_SIZE + BLE_STACK_STATE2_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_STACK_STATE2_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE stack state two is not stock-backed")
            obj = stage / "ble-stack-state2.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-fno-optimize-sibling-calls", "-mllvm",
                               "-enable-machine-outliner=never", "-mpure-code",
                               "-c", str(ROOT / BLE_STACK_STATE2_SOURCE), "-o", str(obj)]
            with (stage / "ble-stack-state2-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_STACK_STATE2_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_STACK_STATE2_SIZE:
                raise ValueError("BLE stack state two is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_STACK_STATE2_SIZE, "kind": "code"}]:
                raise ValueError("BLE stack state two layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_STACK_STATE2_BINDINGS):
                raise ValueError("BLE stack state two bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_STACK_STATE2_ADDRESS,
                BLE_STACK_STATE2_BINDINGS, stage / "ble-stack-state2-linked")
            if len(body) != BLE_STACK_STATE2_SIZE:
                raise ValueError("BLE stack state two body changed size")
            image[offset:offset + BLE_STACK_STATE2_SIZE] = body
            providers.append((offset, BLE_STACK_STATE2_SIZE))
            (stage / "ble-stack-state2-provider.bin").write_bytes(body)
            ble_stack_state2_receipt = {
                "symbol": BLE_STACK_STATE2_SYMBOL,
                "source": str(BLE_STACK_STATE2_SOURCE),
                "source_sha256": digest((ROOT / BLE_STACK_STATE2_SOURCE).read_bytes()),
                "address": hex(BLE_STACK_STATE2_ADDRESS),
                "bytes": BLE_STACK_STATE2_SIZE,
                "stock_span_bytes": BLE_STACK_STATE2_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_STACK_STATE2_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_STACK_STATE2_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_stack_state0_receipt = None
        if with_ble_stack_state0:
            offset = WRAPPER_SIZE + BLE_STACK_STATE0_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_STACK_STATE0_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE stack state zero is not stock-backed")
            obj = stage / "ble-stack-state0.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-c", str(ROOT / BLE_STACK_STATE0_SOURCE), "-o", str(obj)]
            with (stage / "ble-stack-state0-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_STACK_STATE0_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_STACK_STATE0_SIZE:
                raise ValueError("BLE stack state zero is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_STACK_STATE0_SIZE, "kind": "code"}]:
                raise ValueError("BLE stack state zero layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_STACK_STATE0_BINDINGS):
                raise ValueError("BLE stack state zero bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_STACK_STATE0_ADDRESS,
                BLE_STACK_STATE0_BINDINGS, stage / "ble-stack-state0-linked")
            if len(body) != BLE_STACK_STATE0_SIZE:
                raise ValueError("BLE stack state zero body changed size")
            image[offset:offset + BLE_STACK_STATE0_SIZE] = body
            providers.append((offset, BLE_STACK_STATE0_SIZE))
            (stage / "ble-stack-state0-provider.bin").write_bytes(body)
            ble_stack_state0_receipt = {
                "symbol": BLE_STACK_STATE0_SYMBOL,
                "source": str(BLE_STACK_STATE0_SOURCE),
                "source_sha256": digest((ROOT / BLE_STACK_STATE0_SOURCE).read_bytes()),
                "address": hex(BLE_STACK_STATE0_ADDRESS),
                "bytes": BLE_STACK_STATE0_SIZE,
                "stock_span_bytes": BLE_STACK_STATE0_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_STACK_STATE0_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_STACK_STATE0_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_stack_shift1_receipt = None
        if with_ble_stack_shift1:
            offset = WRAPPER_SIZE + BLE_STACK_SHIFT1_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_STACK_SHIFT1_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE stack key shift is not stock-backed")
            obj = stage / "ble-stack-shift1.o"
            compile_command = ["clang", "--target=arm-none-eabi",
                               "-mcpu=cortex-m55+nomve", "-mthumb", "-mfpu=fpv5-d16",
                               "-mfloat-abi=hard", "-ffp-contract=off", "-std=c11",
                               "-Oz", "-ffreestanding", "-fwrapv", "-fno-builtin",
                               "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                               "-mllvm", "-enable-machine-outliner=never", "-mpure-code",
                               "-c", str(ROOT / BLE_STACK_SHIFT1_SOURCE), "-o", str(obj)]
            with (stage / "ble-stack-shift1-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_STACK_SHIFT1_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_STACK_SHIFT1_SIZE:
                raise ValueError("BLE stack key shift is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_STACK_SHIFT1_SIZE, "kind": "code"}]:
                raise ValueError("BLE stack key shift layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_STACK_SHIFT1_BINDINGS):
                raise ValueError("BLE stack key shift bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_STACK_SHIFT1_ADDRESS,
                BLE_STACK_SHIFT1_BINDINGS, stage / "ble-stack-shift1-linked")
            if len(body) != BLE_STACK_SHIFT1_SIZE:
                raise ValueError("BLE stack key shift body changed size")
            image[offset:offset + BLE_STACK_SHIFT1_SIZE] = body
            providers.append((offset, BLE_STACK_SHIFT1_SIZE))
            (stage / "ble-stack-shift1-provider.bin").write_bytes(body)
            ble_stack_shift1_receipt = {
                "symbol": BLE_STACK_SHIFT1_SYMBOL,
                "source": str(BLE_STACK_SHIFT1_SOURCE),
                "source_sha256": digest((ROOT / BLE_STACK_SHIFT1_SOURCE).read_bytes()),
                "address": hex(BLE_STACK_SHIFT1_ADDRESS),
                "bytes": BLE_STACK_SHIFT1_SIZE,
                "stock_span_bytes": BLE_STACK_SHIFT1_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_STACK_SHIFT1_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_STACK_SHIFT1_BINDINGS.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        ble_calc128_receipts = []
        if with_ble_calc128_trio:
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            profile = [flag.replace("{root}", str(ROOT))
                       for flag in manifest["profiles"]["g2-apollo-main-70"]]
            obj = stage / "ble-calc128.o"
            compile_command = ["clang", *profile, "-Oz", "-mpure-code",
                               "-fno-optimize-sibling-calls", "-c",
                               str(ROOT / BLE_CALC128_SOURCE), "-o", str(obj)]
            with (stage / "ble-calc128-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            compiled = functions(obj)
            for symbol, address, size, bindings in BLE_CALC128_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE Calc128 {symbol} is not stock-backed")
                matches = [item for item in compiled if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"BLE Calc128 {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"BLE Calc128 {symbol} layout changed")
                if set(matches[0]["relocation_symbols"]) != set(bindings):
                    raise ValueError(f"BLE Calc128 {symbol} bindings changed")
                body, link_command = link_function(
                    obj, matches[0], address, bindings,
                    stage / f"ble-calc128-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"BLE Calc128 {symbol} body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"ble-calc128-{symbol}-provider.bin").write_bytes(body)
                ble_calc128_receipts.append({
                    "symbol": symbol, "source": str(BLE_CALC128_SOURCE),
                    "source_sha256": digest((ROOT / BLE_CALC128_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": size,
                    "stock_span_bytes": size,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value)
                                       for key, value in bindings.items()},
                    "compile_command": compile_command,
                    "link_command": link_command,
                })
        ble_wsf_msg_receipt = None
        if with_ble_wsf_msg_send:
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            generated = [item for item in manifest["generated"]
                         if item["output"] == BLE_WSF_MSG_GENERATED]
            if len(generated) != 1 or generated[0]["from"] != str(BLE_WSF_MSG_SOURCE):
                raise ValueError("BLE WSF message source recipe changed")
            source_text = (ROOT / BLE_WSF_MSG_SOURCE).read_text()
            for old, new in generated[0]["replace"]:
                if source_text.count(old) != 1:
                    raise ValueError("BLE WSF message source replacement changed")
                source_text = source_text.replace(old, new, 1)
            source = stage / "ble-wsf-msg.c"
            source.write_text(source_text)
            unit = [item for item in manifest["units"]
                    if item["source"] == "{gen}/" + BLE_WSF_MSG_GENERATED]
            if len(unit) != 1 or unit[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("BLE WSF message source unit changed")
            profile = [flag.replace("{root}", str(ROOT))
                       for flag in manifest["profiles"][unit[0]["profile"]]]
            obj = stage / "ble-wsf-msg.o"
            compile_command = ["clang", *profile, *unit[0]["flags"], "-Oz",
                               "-mpure-code", "-fno-optimize-sibling-calls",
                               "-c", str(source), "-o", str(obj)]
            with (stage / "ble-wsf-msg-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_WSF_MSG_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_MSG_SIZE:
                raise ValueError("BLE WSF message send is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_MSG_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF message send layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_MSG_BINDINGS):
                raise ValueError("BLE WSF message send bindings changed")
            offset = WRAPPER_SIZE + BLE_WSF_MSG_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_MSG_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF message send is not stock-backed")
            body, link_command = link_function(
                obj, matches[0], BLE_WSF_MSG_ADDRESS, BLE_WSF_MSG_BINDINGS,
                stage / "ble-wsf-msg-linked")
            if len(body) != BLE_WSF_MSG_SIZE:
                raise ValueError("BLE WSF message send body changed size")
            image[offset:offset + BLE_WSF_MSG_SIZE] = body
            providers.append((offset, BLE_WSF_MSG_SIZE))
            (stage / "ble-wsf-msg-provider.bin").write_bytes(body)
            ble_wsf_msg_receipt = {
                "symbol": BLE_WSF_MSG_SYMBOL,
                "source": str(BLE_WSF_MSG_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_MSG_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_MSG_ADDRESS),
                "bytes": BLE_WSF_MSG_SIZE,
                "stock_span_bytes": BLE_WSF_MSG_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_MSG_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_MSG_BINDINGS.items()},
                "compile_command": compile_command,
                "link_command": link_command,
            }
        ble_wsf_msg_alloc_free_receipts = []
        if with_ble_wsf_msg_alloc_free:
            compiled = functions(obj)
            for symbol, address, size, bindings in BLE_WSF_MSG_ALLOC_FREE_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE WSF {symbol} is not stock-backed")
                matches = [item for item in compiled if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"BLE WSF {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"BLE WSF {symbol} layout changed")
                if set(matches[0]["relocation_symbols"]) != set(bindings):
                    raise ValueError(f"BLE WSF {symbol} bindings changed")
                body, link_command = link_function(
                    obj, matches[0], address, bindings,
                    stage / f"ble-wsf-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"BLE WSF {symbol} body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"ble-wsf-{symbol}-provider.bin").write_bytes(body)
                ble_wsf_msg_alloc_free_receipts.append({
                    "symbol": symbol, "source": str(BLE_WSF_MSG_SOURCE),
                    "source_sha256": digest((ROOT / BLE_WSF_MSG_SOURCE).read_bytes()),
                    "generated_sha256": digest(source_text.encode()),
                    "address": hex(address), "bytes": size,
                    "stock_span_bytes": size,
                    "stock_sha256": digest(stock[offset:offset + size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value)
                                       for key, value in bindings.items()},
                    "compile_command": compile_command,
                    "link_command": link_command,
                })
        ble_wsf_msg_data_alloc_receipt = None
        if with_ble_wsf_msg_data_alloc:
            offset = WRAPPER_SIZE + BLE_WSF_MSG_DATA_ALLOC_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_MSG_DATA_ALLOC_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF data allocation is not stock-backed")
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_WSF_MSG_DATA_ALLOC_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_MSG_DATA_ALLOC_SIZE:
                raise ValueError("BLE WSF data allocation is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_MSG_DATA_ALLOC_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF data allocation layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_MSG_DATA_ALLOC_BINDINGS):
                raise ValueError("BLE WSF data allocation bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_WSF_MSG_DATA_ALLOC_ADDRESS,
                BLE_WSF_MSG_DATA_ALLOC_BINDINGS, stage / "ble-wsf-msg-data-alloc-linked")
            if len(body) != BLE_WSF_MSG_DATA_ALLOC_SIZE:
                raise ValueError("BLE WSF data allocation body changed size")
            image[offset:offset + BLE_WSF_MSG_DATA_ALLOC_SIZE] = body
            providers.append((offset, BLE_WSF_MSG_DATA_ALLOC_SIZE))
            (stage / "ble-wsf-msg-data-alloc-provider.bin").write_bytes(body)
            ble_wsf_msg_data_alloc_receipt = {
                "symbol": BLE_WSF_MSG_DATA_ALLOC_SYMBOL,
                "source": str(BLE_WSF_MSG_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_MSG_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_MSG_DATA_ALLOC_ADDRESS),
                "bytes": BLE_WSF_MSG_DATA_ALLOC_SIZE,
                "stock_span_bytes": BLE_WSF_MSG_DATA_ALLOC_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_MSG_DATA_ALLOC_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_MSG_DATA_ALLOC_BINDINGS.items()},
                "compile_command": compile_command,
                "link_command": link_command,
            }
        ble_wsf_msg_enq_receipt = None
        if with_ble_wsf_msg_enq:
            offset = WRAPPER_SIZE + BLE_WSF_MSG_ENQ_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_MSG_ENQ_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF enqueue is not stock-backed")
            obj_enq = stage / "ble-wsf-msg-enq.o"
            enq_compile_command = ["clang", *profile, *unit[0]["flags"],
                                   "-Oz", "-mpure-code", "-c", str(source),
                                   "-o", str(obj_enq)]
            with (stage / "ble-wsf-msg-enq-compile.log").open("w") as log:
                subprocess.run(enq_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_enq)
                       if item["symbol"] == BLE_WSF_MSG_ENQ_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_MSG_ENQ_SIZE:
                raise ValueError("BLE WSF enqueue is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_MSG_ENQ_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF enqueue layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_MSG_ENQ_BINDINGS):
                raise ValueError("BLE WSF enqueue bindings changed")
            body, link_command = link_function(
                obj_enq, matches[0], BLE_WSF_MSG_ENQ_ADDRESS,
                BLE_WSF_MSG_ENQ_BINDINGS, stage / "ble-wsf-msg-enq-linked")
            if len(body) != BLE_WSF_MSG_ENQ_SIZE:
                raise ValueError("BLE WSF enqueue body changed size")
            image[offset:offset + BLE_WSF_MSG_ENQ_SIZE] = body
            providers.append((offset, BLE_WSF_MSG_ENQ_SIZE))
            (stage / "ble-wsf-msg-enq-provider.bin").write_bytes(body)
            ble_wsf_msg_enq_receipt = {
                "symbol": BLE_WSF_MSG_ENQ_SYMBOL,
                "source": str(BLE_WSF_MSG_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_MSG_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_MSG_ENQ_ADDRESS),
                "bytes": BLE_WSF_MSG_ENQ_SIZE,
                "stock_span_bytes": BLE_WSF_MSG_ENQ_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_MSG_ENQ_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_MSG_ENQ_BINDINGS.items()},
                "compile_command": enq_compile_command,
                "link_command": link_command,
            }
        ble_wsf_queue_enq_receipt = None
        if with_ble_wsf_queue_enq:
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            generated = [item for item in manifest["generated"]
                         if item["output"] == BLE_WSF_QUEUE_GENERATED]
            if len(generated) != 1 or generated[0]["from"] != str(BLE_WSF_QUEUE_SOURCE):
                raise ValueError("BLE WSF queue source recipe changed")
            source_text = (ROOT / BLE_WSF_QUEUE_SOURCE).read_text()
            for old, new in generated[0]["replace"]:
                if source_text.count(old) != 1:
                    raise ValueError("BLE WSF queue source replacement changed")
                source_text = source_text.replace(old, new, 1)
            source = stage / "ble-wsf-queue.c"
            source.write_text(source_text)
            unit = [item for item in manifest["units"]
                    if item["source"] == "{gen}/" + BLE_WSF_QUEUE_GENERATED]
            if len(unit) != 1 or unit[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("BLE WSF queue source unit changed")
            profile = [flag.replace("{root}", str(ROOT))
                       for flag in manifest["profiles"][unit[0]["profile"]]]
            obj = stage / "ble-wsf-queue.o"
            compile_command = ["clang", *profile, *unit[0]["flags"],
                               "-Oz", "-mpure-code", "-c", str(source),
                               "-o", str(obj)]
            with (stage / "ble-wsf-queue-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_WSF_QUEUE_ENQ_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_QUEUE_ENQ_SIZE:
                raise ValueError("BLE WSF queue enqueue is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_QUEUE_ENQ_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF queue enqueue layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_QUEUE_ENQ_BINDINGS):
                raise ValueError("BLE WSF queue enqueue bindings changed")
            offset = WRAPPER_SIZE + BLE_WSF_QUEUE_ENQ_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_QUEUE_ENQ_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF queue enqueue is not stock-backed")
            body, link_command = link_function(
                obj, matches[0], BLE_WSF_QUEUE_ENQ_ADDRESS,
                BLE_WSF_QUEUE_ENQ_BINDINGS, stage / "ble-wsf-queue-enq-linked")
            if len(body) != BLE_WSF_QUEUE_ENQ_SIZE:
                raise ValueError("BLE WSF queue enqueue body changed size")
            image[offset:offset + BLE_WSF_QUEUE_ENQ_SIZE] = body
            providers.append((offset, BLE_WSF_QUEUE_ENQ_SIZE))
            (stage / "ble-wsf-queue-enq-provider.bin").write_bytes(body)
            ble_wsf_queue_enq_receipt = {
                "symbol": BLE_WSF_QUEUE_ENQ_SYMBOL,
                "source": str(BLE_WSF_QUEUE_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_QUEUE_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_QUEUE_ENQ_ADDRESS),
                "bytes": BLE_WSF_QUEUE_ENQ_SIZE,
                "stock_span_bytes": BLE_WSF_QUEUE_ENQ_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_QUEUE_ENQ_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_QUEUE_ENQ_BINDINGS.items()},
                "compile_command": compile_command,
                "link_command": link_command,
            }
        ble_wsf_queue_deq_receipt = None
        if with_ble_wsf_queue_deq:
            offset = WRAPPER_SIZE + BLE_WSF_QUEUE_DEQ_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_QUEUE_DEQ_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF queue dequeue is not stock-backed")
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_WSF_QUEUE_DEQ_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_QUEUE_DEQ_SIZE:
                raise ValueError("BLE WSF queue dequeue is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_QUEUE_DEQ_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF queue dequeue layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_QUEUE_DEQ_BINDINGS):
                raise ValueError("BLE WSF queue dequeue bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_WSF_QUEUE_DEQ_ADDRESS,
                BLE_WSF_QUEUE_DEQ_BINDINGS, stage / "ble-wsf-queue-deq-linked")
            if len(body) != BLE_WSF_QUEUE_DEQ_SIZE:
                raise ValueError("BLE WSF queue dequeue body changed size")
            image[offset:offset + BLE_WSF_QUEUE_DEQ_SIZE] = body
            providers.append((offset, BLE_WSF_QUEUE_DEQ_SIZE))
            (stage / "ble-wsf-queue-deq-provider.bin").write_bytes(body)
            ble_wsf_queue_deq_receipt = {
                "symbol": BLE_WSF_QUEUE_DEQ_SYMBOL,
                "source": str(BLE_WSF_QUEUE_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_QUEUE_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_QUEUE_DEQ_ADDRESS),
                "bytes": BLE_WSF_QUEUE_DEQ_SIZE,
                "stock_span_bytes": BLE_WSF_QUEUE_DEQ_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_QUEUE_DEQ_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_QUEUE_DEQ_BINDINGS.items()},
                "compile_command": compile_command,
                "link_command": link_command,
            }
        ble_wsf_queue_push_receipt = None
        if with_ble_wsf_queue_push:
            offset = WRAPPER_SIZE + BLE_WSF_QUEUE_PUSH_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_QUEUE_PUSH_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF queue push is not stock-backed")
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_WSF_QUEUE_PUSH_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_QUEUE_PUSH_SIZE:
                raise ValueError("BLE WSF queue push is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_QUEUE_PUSH_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF queue push layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_QUEUE_PUSH_BINDINGS):
                raise ValueError("BLE WSF queue push bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_WSF_QUEUE_PUSH_ADDRESS,
                BLE_WSF_QUEUE_PUSH_BINDINGS, stage / "ble-wsf-queue-push-linked")
            if len(body) != BLE_WSF_QUEUE_PUSH_SIZE:
                raise ValueError("BLE WSF queue push body changed size")
            image[offset:offset + BLE_WSF_QUEUE_PUSH_SIZE] = body
            providers.append((offset, BLE_WSF_QUEUE_PUSH_SIZE))
            (stage / "ble-wsf-queue-push-provider.bin").write_bytes(body)
            ble_wsf_queue_push_receipt = {
                "symbol": BLE_WSF_QUEUE_PUSH_SYMBOL,
                "source": str(BLE_WSF_QUEUE_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_QUEUE_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_QUEUE_PUSH_ADDRESS),
                "bytes": BLE_WSF_QUEUE_PUSH_SIZE,
                "stock_span_bytes": BLE_WSF_QUEUE_PUSH_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_QUEUE_PUSH_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_QUEUE_PUSH_BINDINGS.items()},
                "compile_command": compile_command,
                "link_command": link_command,
            }
        ble_wsf_queue_insert_receipt = None
        if with_ble_wsf_queue_insert:
            offset = WRAPPER_SIZE + BLE_WSF_QUEUE_INSERT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_QUEUE_INSERT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF queue insert is not stock-backed")
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_WSF_QUEUE_INSERT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_QUEUE_INSERT_SIZE:
                raise ValueError("BLE WSF queue insert is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_QUEUE_INSERT_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF queue insert layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_QUEUE_INSERT_BINDINGS):
                raise ValueError("BLE WSF queue insert bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_WSF_QUEUE_INSERT_ADDRESS,
                BLE_WSF_QUEUE_INSERT_BINDINGS, stage / "ble-wsf-queue-insert-linked")
            if len(body) != BLE_WSF_QUEUE_INSERT_SIZE:
                raise ValueError("BLE WSF queue insert body changed size")
            image[offset:offset + BLE_WSF_QUEUE_INSERT_SIZE] = body
            providers.append((offset, BLE_WSF_QUEUE_INSERT_SIZE))
            (stage / "ble-wsf-queue-insert-provider.bin").write_bytes(body)
            ble_wsf_queue_insert_receipt = {
                "symbol": BLE_WSF_QUEUE_INSERT_SYMBOL,
                "source": str(BLE_WSF_QUEUE_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_QUEUE_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_QUEUE_INSERT_ADDRESS),
                "bytes": BLE_WSF_QUEUE_INSERT_SIZE,
                "stock_span_bytes": BLE_WSF_QUEUE_INSERT_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_QUEUE_INSERT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_QUEUE_INSERT_BINDINGS.items()},
                "compile_command": compile_command,
                "link_command": link_command,
            }
        ble_wsf_queue_remove_receipt = None
        if with_ble_wsf_queue_remove:
            offset = WRAPPER_SIZE + BLE_WSF_QUEUE_REMOVE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_QUEUE_REMOVE_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF queue remove is not stock-backed")
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_WSF_QUEUE_REMOVE_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_QUEUE_REMOVE_SIZE:
                raise ValueError("BLE WSF queue remove is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_QUEUE_REMOVE_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF queue remove layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_QUEUE_REMOVE_BINDINGS):
                raise ValueError("BLE WSF queue remove bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_WSF_QUEUE_REMOVE_ADDRESS,
                BLE_WSF_QUEUE_REMOVE_BINDINGS, stage / "ble-wsf-queue-remove-linked")
            if len(body) != BLE_WSF_QUEUE_REMOVE_SIZE:
                raise ValueError("BLE WSF queue remove body changed size")
            image[offset:offset + BLE_WSF_QUEUE_REMOVE_SIZE] = body
            providers.append((offset, BLE_WSF_QUEUE_REMOVE_SIZE))
            (stage / "ble-wsf-queue-remove-provider.bin").write_bytes(body)
            ble_wsf_queue_remove_receipt = {
                "symbol": BLE_WSF_QUEUE_REMOVE_SYMBOL,
                "source": str(BLE_WSF_QUEUE_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_QUEUE_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_QUEUE_REMOVE_ADDRESS),
                "bytes": BLE_WSF_QUEUE_REMOVE_SIZE,
                "stock_span_bytes": BLE_WSF_QUEUE_REMOVE_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_QUEUE_REMOVE_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_QUEUE_REMOVE_BINDINGS.items()},
                "compile_command": compile_command,
                "link_command": link_command,
            }
        ble_wsf_queue_count_receipt = None
        if with_ble_wsf_queue_count:
            offset = WRAPPER_SIZE + BLE_WSF_QUEUE_COUNT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_QUEUE_COUNT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF queue count is not stock-backed")
            matches = [item for item in functions(obj)
                       if item["symbol"] == BLE_WSF_QUEUE_COUNT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_QUEUE_COUNT_SIZE:
                raise ValueError("BLE WSF queue count is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_QUEUE_COUNT_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF queue count layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_QUEUE_COUNT_BINDINGS):
                raise ValueError("BLE WSF queue count bindings changed")
            body, link_command = link_function(
                obj, matches[0], BLE_WSF_QUEUE_COUNT_ADDRESS,
                BLE_WSF_QUEUE_COUNT_BINDINGS, stage / "ble-wsf-queue-count-linked")
            if len(body) != BLE_WSF_QUEUE_COUNT_SIZE:
                raise ValueError("BLE WSF queue count body changed size")
            image[offset:offset + BLE_WSF_QUEUE_COUNT_SIZE] = body
            providers.append((offset, BLE_WSF_QUEUE_COUNT_SIZE))
            (stage / "ble-wsf-queue-count-provider.bin").write_bytes(body)
            ble_wsf_queue_count_receipt = {
                "symbol": BLE_WSF_QUEUE_COUNT_SYMBOL,
                "source": str(BLE_WSF_QUEUE_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_QUEUE_SOURCE).read_bytes()),
                "generated_sha256": digest(source_text.encode()),
                "address": hex(BLE_WSF_QUEUE_COUNT_ADDRESS),
                "bytes": BLE_WSF_QUEUE_COUNT_SIZE,
                "stock_span_bytes": BLE_WSF_QUEUE_COUNT_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_QUEUE_COUNT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_QUEUE_COUNT_BINDINGS.items()},
                "compile_command": compile_command,
                "link_command": link_command,
            }
        ble_wsf_os_next_receipt = None
        if with_ble_wsf_os_next:
            offset = WRAPPER_SIZE + BLE_WSF_OS_NEXT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_OS_NEXT_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF OS next handler is not stock-backed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_OS_NEXT_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF OS next handler source unit changed")
            profile = [flag.replace("{root}", str(ROOT))
                       for flag in manifest["profiles"][units[0]["profile"]]]
            obj_next = stage / "ble-wsf-os-next.o"
            next_compile_command = ["clang", *profile, *units[0].get("flags", []),
                                    "-Oz", "-mpure-code", "-c",
                                    str(ROOT / BLE_WSF_OS_NEXT_SOURCE), "-o", str(obj_next)]
            with (stage / "ble-wsf-os-next-compile.log").open("w") as log:
                subprocess.run(next_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_next)
                       if item["symbol"] == BLE_WSF_OS_NEXT_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_OS_NEXT_SIZE:
                raise ValueError("BLE WSF OS next handler is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_OS_NEXT_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF OS next handler layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_OS_NEXT_BINDINGS):
                raise ValueError("BLE WSF OS next handler bindings changed")
            body, link_command = link_function(
                obj_next, matches[0], BLE_WSF_OS_NEXT_ADDRESS,
                BLE_WSF_OS_NEXT_BINDINGS, stage / "ble-wsf-os-next-linked")
            if len(body) != BLE_WSF_OS_NEXT_SIZE:
                raise ValueError("BLE WSF OS next handler body changed size")
            image[offset:offset + BLE_WSF_OS_NEXT_SIZE] = body
            providers.append((offset, BLE_WSF_OS_NEXT_SIZE))
            (stage / "ble-wsf-os-next-provider.bin").write_bytes(body)
            ble_wsf_os_next_receipt = {
                "symbol": BLE_WSF_OS_NEXT_SYMBOL,
                "source": str(BLE_WSF_OS_NEXT_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_OS_NEXT_SOURCE).read_bytes()),
                "address": hex(BLE_WSF_OS_NEXT_ADDRESS),
                "bytes": BLE_WSF_OS_NEXT_SIZE,
                "stock_span_bytes": BLE_WSF_OS_NEXT_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_OS_NEXT_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_OS_NEXT_BINDINGS.items()},
                "compile_command": next_compile_command,
                "link_command": link_command,
            }
        ble_wsf_msg_deq_peek_receipts = []
        if with_ble_wsf_msg_deq_peek:
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            generated = [item for item in manifest["generated"]
                         if item["output"] == BLE_WSF_MSG_GENERATED]
            if len(generated) != 1 or generated[0]["from"] != str(BLE_WSF_MSG_SOURCE):
                raise ValueError("BLE WSF message source recipe changed")
            source_text = (ROOT / BLE_WSF_MSG_SOURCE).read_text()
            for old, new in generated[0]["replace"]:
                if source_text.count(old) != 1:
                    raise ValueError("BLE WSF message source replacement changed")
                source_text = source_text.replace(old, new, 1)
            source = stage / "ble-wsf-msg-deq-peek.c"
            source.write_text(source_text)
            units = [item for item in manifest["units"]
                     if item["source"] == "{gen}/" + BLE_WSF_MSG_GENERATED]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("BLE WSF message source unit changed")
            profile = [flag.replace("{root}", str(ROOT))
                       for flag in manifest["profiles"][units[0]["profile"]]
                       if not flag.startswith("--target=")]
            obj_msg = stage / "ble-wsf-msg-deq-peek.o"
            msg_compile_command = ["arm-none-eabi-gcc", *profile, *units[0]["flags"],
                                   "-Os", "-c", str(source), "-o", str(obj_msg)]
            with (stage / "ble-wsf-msg-deq-peek-compile.log").open("w") as log:
                subprocess.run(msg_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for symbol, address, size, stock_span, bindings in BLE_WSF_MSG_DEQ_PEEK_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_span <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE WSF {symbol} is not stock-backed")
                matches = [item for item in functions(obj_msg)
                           if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"BLE WSF {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"BLE WSF {symbol} layout changed")
                if set(matches[0]["relocation_symbols"]) != set(bindings):
                    raise ValueError(f"BLE WSF {symbol} bindings changed")
                body, link_command = link_function(
                    obj_msg, matches[0], address, bindings,
                    stage / f"ble-wsf-msg-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"BLE WSF {symbol} body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"ble-wsf-msg-{symbol}-provider.bin").write_bytes(body)
                ble_wsf_msg_deq_peek_receipts.append({
                    "symbol": symbol,
                    "source": str(BLE_WSF_MSG_SOURCE),
                    "source_sha256": digest((ROOT / BLE_WSF_MSG_SOURCE).read_bytes()),
                    "generated_sha256": digest(source_text.encode()),
                    "address": hex(address),
                    "bytes": size,
                    "stock_span_bytes": stock_span,
                    "stock_sha256": digest(stock[offset:offset + stock_span]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": msg_compile_command,
                    "link_command": link_command,
                })
        ble_wsf_os_ready_receipt = None
        if with_ble_wsf_os_ready:
            offset = WRAPPER_SIZE + BLE_WSF_OS_READY_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_OS_READY_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF ready to sleep is not stock-backed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_OS_READY_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF ready to sleep source unit changed")
            profile = [flag.replace("{root}", str(ROOT))
                       for flag in manifest["profiles"][units[0]["profile"]]]
            obj_ready = stage / "ble-wsf-os-ready.o"
            ready_compile_command = ["clang", *profile, *units[0].get("flags", []),
                                     "-Oz", "-mpure-code", "-c",
                                     str(ROOT / BLE_WSF_OS_READY_SOURCE), "-o", str(obj_ready)]
            with (stage / "ble-wsf-os-ready-compile.log").open("w") as log:
                subprocess.run(ready_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_ready)
                       if item["symbol"] == BLE_WSF_OS_READY_SYMBOL]
            if len(matches) != 1 or matches[0]["size"] != BLE_WSF_OS_READY_SIZE:
                raise ValueError("BLE WSF ready to sleep is not bounded")
            if matches[0]["content_ranges"] != [
                    {"start": 0, "end": BLE_WSF_OS_READY_SIZE, "kind": "code"}]:
                raise ValueError("BLE WSF ready to sleep layout changed")
            if set(matches[0]["relocation_symbols"]) != set(BLE_WSF_OS_READY_BINDINGS):
                raise ValueError("BLE WSF ready to sleep bindings changed")
            body, link_command = link_function(
                obj_ready, matches[0], BLE_WSF_OS_READY_ADDRESS,
                BLE_WSF_OS_READY_BINDINGS, stage / "ble-wsf-os-ready-linked")
            if len(body) != BLE_WSF_OS_READY_SIZE:
                raise ValueError("BLE WSF ready to sleep body changed size")
            image[offset:offset + BLE_WSF_OS_READY_SIZE] = body
            providers.append((offset, BLE_WSF_OS_READY_SIZE))
            (stage / "ble-wsf-os-ready-provider.bin").write_bytes(body)
            ble_wsf_os_ready_receipt = {
                "symbol": BLE_WSF_OS_READY_SYMBOL,
                "source": str(BLE_WSF_OS_READY_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_OS_READY_SOURCE).read_bytes()),
                "address": hex(BLE_WSF_OS_READY_ADDRESS),
                "bytes": BLE_WSF_OS_READY_SIZE,
                "stock_span_bytes": BLE_WSF_OS_READY_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_OS_READY_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value)
                                   for key, value in BLE_WSF_OS_READY_BINDINGS.items()},
                "compile_command": ready_compile_command,
                "link_command": link_command,
            }
        ble_wsf_task_lock_receipts = []
        if with_ble_wsf_task_lock:
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_TASK_LOCK_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF task lock source unit changed")
            profile = [flag.replace("{root}", str(ROOT))
                       for flag in manifest["profiles"][units[0]["profile"]]]
            obj_task = stage / "ble-wsf-task-lock.o"
            task_compile_command = ["clang", *profile, *units[0].get("flags", []),
                                    "-c", str(ROOT / BLE_WSF_TASK_LOCK_SOURCE),
                                    "-o", str(obj_task)]
            with (stage / "ble-wsf-task-lock-compile.log").open("w") as log:
                subprocess.run(task_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for symbol, address, size, stock_span, bindings in BLE_WSF_TASK_LOCK_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_span <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE WSF {symbol} is not stock-backed")
                matches = [item for item in functions(obj_task)
                           if item["symbol"] == symbol]
                if len(matches) != 1 or matches[0]["size"] != size:
                    raise ValueError(f"BLE WSF {symbol} is not bounded")
                if matches[0]["content_ranges"] != [
                        {"start": 0, "end": size, "kind": "code"}]:
                    raise ValueError(f"BLE WSF {symbol} layout changed")
                if set(matches[0]["relocation_symbols"]) != set(bindings):
                    raise ValueError(f"BLE WSF {symbol} bindings changed")
                body, link_command = link_function(
                    obj_task, matches[0], address, bindings,
                    stage / f"ble-wsf-task-{symbol}-linked")
                if len(body) != size:
                    raise ValueError(f"BLE WSF {symbol} body changed size")
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"ble-wsf-task-{symbol}-provider.bin").write_bytes(body)
                ble_wsf_task_lock_receipts.append({
                    "symbol": symbol,
                    "source": str(BLE_WSF_TASK_LOCK_SOURCE),
                    "source_sha256": digest((ROOT / BLE_WSF_TASK_LOCK_SOURCE).read_bytes()),
                    "address": hex(address),
                    "bytes": size,
                    "stock_span_bytes": stock_span,
                    "stock_sha256": digest(stock[offset:offset + stock_span]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": task_compile_command,
                    "link_command": link_command,
                })
        ble_wsf_cs_receipts = []
        if with_ble_wsf_cs:
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_CS_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF critical-section source unit changed")
            pool_offset = WRAPPER_SIZE + BLE_WSF_CS_DEPTH_POOL - LOAD_ADDRESS
            if struct.unpack_from("<I", stock, pool_offset)[0] != BLE_WSF_CS_DEPTH_ADDRESS:
                raise ValueError("BLE WSF nesting-byte literal changed")
            if struct.unpack_from("<I", image, pool_offset)[0] != BLE_WSF_CS_DEPTH_ADDRESS:
                raise ValueError("BLE WSF nesting-byte literal was overlaid")
            obj_cs = stage / "ble-wsf-cs.o"
            cs_compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                                  "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                  "-std=c11", "-ffreestanding", "-fno-builtin", "-Os",
                                  "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                                  "-c", str(ROOT / BLE_WSF_CS_SOURCE), "-o", str(obj_cs)]
            with (stage / "ble-wsf-cs-compile.log").open("w") as log:
                subprocess.run(cs_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for symbol, address in BLE_WSF_CS_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and offset + 18 <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE WSF {symbol} is not stock-backed")
                matches = [item for item in functions(obj_cs) if item["symbol"] == symbol]
                if len(matches) != 1:
                    raise ValueError(f"BLE WSF {symbol} source symbol changed")
                candidate = matches[0]
                if (candidate["size"] != 20 or candidate["content_ranges"] != [
                        {"start": 0, "end": 16, "kind": "code"},
                        {"start": 16, "end": 20, "kind": "data"}] or
                        candidate["relocation_symbols"] != ["audio_wsf_cs_depth"] or
                        candidate["relocations"] != [16]):
                    raise ValueError(f"BLE WSF {symbol} code and literal layout changed")
                body = bytearray(candidate["data"][:16])
                if body[:2] != b"\x03\x4b":
                    raise ValueError(f"BLE WSF {symbol} literal load changed")
                pc = (address + 4) & ~3
                displacement = BLE_WSF_CS_DEPTH_POOL - pc
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError(f"BLE WSF {symbol} literal pool out of range")
                body[:2] = struct.pack("<H", 0x4B00 | (displacement // 4))
                image[offset:offset + 16] = body
                providers.append((offset, 16))
                (stage / f"ble-wsf-cs-{symbol}-provider.bin").write_bytes(body)
                ble_wsf_cs_receipts.append({
                    "symbol": symbol, "source": str(BLE_WSF_CS_SOURCE),
                    "source_sha256": digest((ROOT / BLE_WSF_CS_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": 16, "stock_span_bytes": 18,
                    "stock_sha256": digest(stock[offset:offset + 18]),
                    "source_region_sha256": digest(body),
                    "shared_literal_pool": hex(BLE_WSF_CS_DEPTH_POOL),
                    "nesting_byte": hex(BLE_WSF_CS_DEPTH_ADDRESS),
                    "compile_command": cs_compile_command,
                })
        ble_wsf_task_msg_queue_receipt = None
        if with_ble_wsf_task_msg_queue:
            address = BLE_WSF_TASK_MSG_QUEUE_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and offset + 4 <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF task message queue is not stock-backed")
            pool_offset = WRAPPER_SIZE + BLE_WSF_TASK_MSG_QUEUE_POOL - LOAD_ADDRESS
            if (struct.unpack_from("<I", stock, pool_offset)[0] !=
                    BLE_WSF_TASK_MSG_QUEUE_POINTER or
                    struct.unpack_from("<I", image, pool_offset)[0] !=
                    BLE_WSF_TASK_MSG_QUEUE_POINTER):
                raise ValueError("BLE WSF message queue literal changed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_TASK_MSG_QUEUE_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF task message queue source unit changed")
            obj_queue = stage / "ble-wsf-task-msg-queue.o"
            queue_compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                                     "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                     "-std=c11", "-ffreestanding", "-fno-builtin", "-Os",
                                     "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                                     "-c", str(ROOT / BLE_WSF_TASK_MSG_QUEUE_SOURCE),
                                     "-o", str(obj_queue)]
            with (stage / "ble-wsf-task-msg-queue-compile.log").open("w") as log:
                subprocess.run(queue_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_queue)
                       if item["symbol"] == "WsfTaskMsgQueue"]
            if len(matches) != 1:
                raise ValueError("BLE WSF task message queue source symbol changed")
            candidate = matches[0]
            if (candidate["size"] != 8 or candidate["content_ranges"] != [
                    {"start": 0, "end": 4, "kind": "code"},
                    {"start": 4, "end": 8, "kind": "data"}] or
                    candidate["relocation_symbols"] != ["audio_wsf_task_state"] or
                    candidate["relocations"] != [4] or
                    candidate["data"][:4] != b"\x00\x48\x70\x47"):
                raise ValueError("BLE WSF task message queue layout changed")
            pc = (address + 4) & ~3
            displacement = BLE_WSF_TASK_MSG_QUEUE_POOL - pc
            if displacement < 0 or displacement > 1020 or displacement % 4:
                raise ValueError("BLE WSF task message queue literal out of range")
            body = struct.pack("<H", 0x4800 | (displacement // 4)) + b"\x70\x47"
            if body != stock[offset:offset + 4]:
                raise ValueError("BLE WSF task message queue no longer matches stock")
            image[offset:offset + 4] = body
            providers.append((offset, 4))
            (stage / "ble-wsf-task-msg-queue-provider.bin").write_bytes(body)
            ble_wsf_task_msg_queue_receipt = {
                "symbol": "WsfTaskMsgQueue",
                "source": str(BLE_WSF_TASK_MSG_QUEUE_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_TASK_MSG_QUEUE_SOURCE).read_bytes()),
                "address": hex(address), "bytes": 4,
                "stock_sha256": digest(stock[offset:offset + 4]),
                "source_region_sha256": digest(body),
                "matches_stock": body == stock[offset:offset + 4],
                "shared_literal_pool": hex(BLE_WSF_TASK_MSG_QUEUE_POOL),
                "message_queue_pointer": hex(BLE_WSF_TASK_MSG_QUEUE_POINTER),
                "compile_command": queue_compile_command,
            }
        ble_wsf_task_set_ready_receipt = None
        if with_ble_wsf_task_set_ready:
            address = BLE_WSF_TASK_SET_READY_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_TASK_SET_READY_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF task ready is not stock-backed")
            pool_offset = WRAPPER_SIZE + BLE_WSF_TASK_SET_READY_POOL - LOAD_ADDRESS
            for payload in (stock, image):
                if struct.unpack_from("<I", payload, pool_offset)[0] != 0x20073230:
                    raise ValueError("BLE WSF task state literal changed")
            obj_ready = stage / "ble-wsf-task-set-ready.o"
            ready_compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                                     "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                     "-std=c11", "-ffreestanding", "-fno-builtin", "-Os",
                                     "-fno-optimize-sibling-calls", "-ffunction-sections",
                                     "-fdata-sections", "-fshort-enums", "-c",
                                     str(ROOT / BLE_WSF_TASK_SET_READY_SOURCE), "-o", str(obj_ready)]
            with (stage / "ble-wsf-task-set-ready-compile.log").open("w") as log:
                subprocess.run(ready_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_ready)
                       if item["symbol"] == "WsfTaskSetReady"]
            if len(matches) != 1:
                raise ValueError("BLE WSF task ready source symbol changed")
            candidate = matches[0]
            if (candidate["size"] != 36 or candidate["content_ranges"] != [
                    {"start": 0, "end": 32, "kind": "code"},
                    {"start": 32, "end": 36, "kind": "data"}] or
                    set(candidate["relocation_symbols"]) !=
                    set(BLE_WSF_TASK_SET_READY_BINDINGS)):
                raise ValueError("BLE WSF task ready code layout changed")
            link_dir = stage / "ble-wsf-task-set-ready-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52b95e : SUBALIGN(2) "
                "{ *(.text.WsfTaskSetReady) } /DISCARD/ : { *(*) } }\n")
            elf = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_ready),
                            *[f"--defsym={name}=0x{value:x}" for name, value in
                              sorted(BLE_WSF_TASK_SET_READY_BINDINGS.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            linked = [item for item in functions(elf)
                      if item["symbol"] == "WsfTaskSetReady"]
            if (len(linked) != 1 or linked[0]["address"] != address or
                    linked[0]["size"] != 36 or linked[0]["relocations"] or
                    linked[0]["data"][8:10] != b"\x05\x4b" or
                    linked[0]["data"][28:32] != b"\x10\xbd\x00\xbf"):
                raise ValueError("BLE WSF task ready linked layout changed")
            pc = (address + 8 + 4) & ~3
            displacement = BLE_WSF_TASK_SET_READY_POOL - pc
            if displacement < 0 or displacement > 1020 or displacement % 4:
                raise ValueError("BLE WSF task ready literal out of range")
            body = bytearray(linked[0]["data"][:BLE_WSF_TASK_SET_READY_SIZE])
            body[8:10] = struct.pack("<H", 0x4B00 | (displacement // 4))
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-task-set-ready-provider.bin").write_bytes(body)
            ble_wsf_task_set_ready_receipt = {
                "symbol": "WsfTaskSetReady",
                "source": str(BLE_WSF_TASK_SET_READY_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_TASK_SET_READY_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_sha256": digest(stock[offset:offset + len(body)]),
                "source_region_sha256": digest(body),
                "shared_literal_pool": hex(BLE_WSF_TASK_SET_READY_POOL),
                "stock_bindings": {key: hex(value) for key, value in
                                   BLE_WSF_TASK_SET_READY_BINDINGS.items()},
                "compile_command": ready_compile_command,
                "link_command": link_command,
            }
        ble_wsf_os_event_receipt = None
        if with_ble_wsf_os_event:
            address = BLE_WSF_OS_EVENT_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_OS_EVENT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF OS event is not stock-backed")
            for pool, value in ((BLE_WSF_OS_EVENT_GROUP_POOL, 0x20074EF0),
                                (BLE_WSF_OS_EVENT_NVIC_POOL, 0xE000ED04)):
                pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
                for payload in (stock, image):
                    if struct.unpack_from("<I", payload, pool_offset)[0] != value:
                        raise ValueError("BLE WSF OS event shared literal changed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_OS_EVENT_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF OS event source unit changed")
            obj_event = stage / "ble-wsf-os-event.o"
            event_compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                                     "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                     "-std=c11", "-ffreestanding", "-fno-builtin", "-Os",
                                     "-fno-optimize-sibling-calls", "-ffunction-sections",
                                     "-fdata-sections", "-fshort-enums", "-c",
                                     str(ROOT / BLE_WSF_OS_EVENT_SOURCE), "-o", str(obj_event)]
            with (stage / "ble-wsf-os-event-compile.log").open("w") as log:
                subprocess.run(event_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_event)
                       if item["symbol"] == "WsfSetOsSpecificEvent"]
            if len(matches) != 1:
                raise ValueError("BLE WSF OS event source symbol changed")
            candidate = matches[0]
            if (candidate["size"] != 76 or candidate["content_ranges"] != [
                    {"start": 0, "end": 68, "kind": "code"},
                    {"start": 68, "end": 76, "kind": "data"}] or
                    set(candidate["relocation_symbols"]) !=
                    set(BLE_WSF_OS_EVENT_BINDINGS)):
                raise ValueError("BLE WSF OS event code layout changed")
            linked, link_command = link_function(
                obj_event, candidate, address, BLE_WSF_OS_EVENT_BINDINGS,
                stage / "ble-wsf-os-event-linked")
            if (len(linked) != 76 or linked[:2] != b"\x10\x4b" or
                    linked[40:42] != b"\x07\x4b"):
                raise ValueError("BLE WSF OS event linked literal loads changed")
            body = bytearray(linked[:BLE_WSF_OS_EVENT_CODE_SIZE])
            for instruction_offset, pool, register in (
                    (0, BLE_WSF_OS_EVENT_GROUP_POOL, 3),
                    (40, BLE_WSF_OS_EVENT_NVIC_POOL, 3)):
                pc = (address + instruction_offset + 4) & ~3
                displacement = pool - pc
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError("BLE WSF OS event literal out of range")
                body[instruction_offset:instruction_offset + 2] = struct.pack(
                    "<H", 0x4800 | (register << 8) | (displacement // 4))
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-os-event-provider.bin").write_bytes(body)
            ble_wsf_os_event_receipt = {
                "symbol": "WsfSetOsSpecificEvent",
                "source": str(BLE_WSF_OS_EVENT_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_OS_EVENT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_WSF_OS_EVENT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_OS_EVENT_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "shared_literal_pools": [hex(BLE_WSF_OS_EVENT_GROUP_POOL),
                                         hex(BLE_WSF_OS_EVENT_NVIC_POOL)],
                "stock_bindings": {key: hex(value) for key, value in
                                   BLE_WSF_OS_EVENT_BINDINGS.items()},
                "compile_command": event_compile_command,
                "link_command": link_command,
            }
        ble_wsf_os_init_receipt = None
        if with_ble_wsf_os_init:
            address = BLE_WSF_OS_INIT_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_OS_INIT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF OS init is not stock-backed")
            for pool, value in ((0x52BABC, 0x20074EF0), (0x52BAC4, 0x20073230)):
                pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
                for payload in (stock, image):
                    if struct.unpack_from("<I", payload, pool_offset)[0] != value:
                        raise ValueError("BLE WSF OS init shared literal changed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_OS_INIT_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF OS init source unit changed")
            obj_init = stage / "ble-wsf-os-init.o"
            init_compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                                    "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                    "-std=c11", "-ffreestanding", "-fno-builtin", "-Os",
                                    "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                                    "-c", str(ROOT / BLE_WSF_OS_INIT_SOURCE), "-o", str(obj_init)]
            with (stage / "ble-wsf-os-init-compile.log").open("w") as log:
                subprocess.run(init_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_init)
                       if item["symbol"] == BLE_WSF_OS_INIT_SYMBOL]
            if len(matches) != 1:
                raise ValueError("BLE WSF OS init source symbol changed")
            candidate = matches[0]
            if (candidate["size"] != 36 or candidate["content_ranges"] != [
                    {"start": 0, "end": 28, "kind": "code"},
                    {"start": 28, "end": 36, "kind": "data"}] or
                    set(candidate["relocation_symbols"]) !=
                    set(BLE_WSF_OS_INIT_BINDINGS)):
                raise ValueError("BLE WSF OS init source layout changed")
            link_dir = stage / "ble-wsf-os-init-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52b9b2 : SUBALIGN(2) "
                "{ *(.text.audio_wsf_os_initialize) } /DISCARD/ : { *(*) } }\n")
            elf = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_init),
                            *[f"--defsym={name}=0x{value:x}" for name, value in
                              sorted(BLE_WSF_OS_INIT_BINDINGS.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            linked = [item for item in functions(elf)
                      if item["symbol"] == BLE_WSF_OS_INIT_SYMBOL]
            if (len(linked) != 1 or linked[0]["address"] != address or
                    linked[0]["size"] != 36 or linked[0]["relocations"] or
                    linked[0]["data"][2:4] != b"\x06\x4c" or
                    linked[0]["data"][8:10] != b"\x05\x48" or
                    linked[0]["data"][24:26] != b"\x10\xbd"):
                raise ValueError("BLE WSF OS init linked layout changed")
            body = bytearray(linked[0]["data"][:BLE_WSF_OS_INIT_CODE_SIZE])
            for instruction_offset, pool, register in (
                    (2, 0x52BABC, 4), (8, 0x52BAC4, 0)):
                pc = (address + instruction_offset + 4) & ~3
                displacement = pool - pc
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError("BLE WSF OS init literal out of range")
                body[instruction_offset:instruction_offset + 2] = struct.pack(
                    "<H", 0x4800 | (register << 8) | (displacement // 4))
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-os-init-provider.bin").write_bytes(body)
            ble_wsf_os_init_receipt = {
                "symbol": BLE_WSF_OS_INIT_SYMBOL,
                "stock_symbol": "WsfOsInit",
                "source": str(BLE_WSF_OS_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_OS_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_WSF_OS_INIT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_OS_INIT_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "shared_literal_pools": ["0x52babc", "0x52bac4"],
                "stock_bindings": {key: hex(value) for key, value in
                                   BLE_WSF_OS_INIT_BINDINGS.items()},
                "compile_command": init_compile_command,
                "link_command": link_command,
            }
        ble_wsf_set_event_receipt = None
        if with_ble_wsf_set_event:
            address = BLE_WSF_SET_EVENT_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_SET_EVENT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF set event is not stock-backed")
            pool_offset = WRAPPER_SIZE + 0x52BAC4 - LOAD_ADDRESS
            for payload in (stock, image):
                if struct.unpack_from("<I", payload, pool_offset)[0] != 0x20073230:
                    raise ValueError("BLE WSF set event task-state literal changed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_SET_EVENT_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF set event source unit changed")
            obj_set = stage / "ble-wsf-set-event.o"
            set_compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                                   "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                   "-std=c11", "-ffreestanding", "-fno-builtin", "-Os",
                                   "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                                   "-c", str(ROOT / BLE_WSF_SET_EVENT_SOURCE), "-o", str(obj_set)]
            with (stage / "ble-wsf-set-event-compile.log").open("w") as log:
                subprocess.run(set_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_set)
                       if item["symbol"] == BLE_WSF_SET_EVENT_SYMBOL]
            if len(matches) != 1:
                raise ValueError("BLE WSF set event source symbol changed")
            candidate = matches[0]
            if (candidate["size"] != 56 or candidate["content_ranges"] != [
                    {"start": 0, "end": 52, "kind": "code"},
                    {"start": 52, "end": 56, "kind": "data"}] or
                    set(candidate["relocation_symbols"]) !=
                    set(BLE_WSF_SET_EVENT_BINDINGS)):
                raise ValueError("BLE WSF set event source layout changed")
            link_dir = stage / "ble-wsf-set-event-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52b91e : SUBALIGN(2) "
                "{ *(.text.audio_ble_wsf_set_event_body) } /DISCARD/ : { *(*) } }\n")
            elf = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_set),
                            *[f"--defsym={name}=0x{value:x}" for name, value in
                              sorted(BLE_WSF_SET_EVENT_BINDINGS.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            linked = [item for item in functions(elf)
                      if item["symbol"] == BLE_WSF_SET_EVENT_SYMBOL]
            if (len(linked) != 1 or linked[0]["address"] != address or
                    linked[0]["size"] != 56 or linked[0]["relocations"] or
                    linked[0]["data"][16:18] != b"\x08\x4c" or
                    linked[0]["data"][48:50] != b"\x70\xbd"):
                raise ValueError("BLE WSF set event linked layout changed")
            body = bytearray(linked[0]["data"][:BLE_WSF_SET_EVENT_CODE_SIZE])
            pc = (address + 16 + 4) & ~3
            displacement = 0x52BAC4 - pc
            if displacement < 0 or displacement > 1020 or displacement % 4:
                raise ValueError("BLE WSF set event literal out of range")
            body[16:18] = struct.pack("<H", 0x4C00 | (displacement // 4))
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-set-event-provider.bin").write_bytes(body)
            ble_wsf_set_event_receipt = {
                "symbol": BLE_WSF_SET_EVENT_SYMBOL,
                "stock_symbol": "WsfSetEvent",
                "source": str(BLE_WSF_SET_EVENT_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_SET_EVENT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_WSF_SET_EVENT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_SET_EVENT_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "shared_literal_pool": "0x52bac4",
                "stock_bindings": {key: hex(value) for key, value in
                                   BLE_WSF_SET_EVENT_BINDINGS.items()},
                "compile_command": set_compile_command,
                "link_command": link_command,
            }
        ble_wsf_timer_expired_receipt = None
        if with_ble_wsf_timer_expired:
            address = BLE_WSF_TIMER_EXPIRED_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_TIMER_EXPIRED_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF expired timer is not stock-backed")
            pool_offset = WRAPPER_SIZE + BLE_WSF_TIMER_EXPIRED_POOL - LOAD_ADDRESS
            for payload in (stock, image):
                if struct.unpack_from("<I", payload, pool_offset)[0] != 0x200741B0:
                    raise ValueError("BLE WSF expired timer list literal changed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_TIMER_EXPIRED_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF expired timer source unit changed")
            obj_timer = stage / "ble-wsf-timer-expired.o"
            timer_compile_command = ["arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve",
                                     "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard",
                                     "-std=c11", "-ffreestanding", "-fno-builtin", "-Os",
                                     "-ffunction-sections", "-fdata-sections", "-fshort-enums",
                                     "-c", str(ROOT / BLE_WSF_TIMER_EXPIRED_SOURCE),
                                     "-o", str(obj_timer)]
            with (stage / "ble-wsf-timer-expired-compile.log").open("w") as log:
                subprocess.run(timer_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_timer)
                       if item["symbol"] == BLE_WSF_TIMER_EXPIRED_SYMBOL]
            if len(matches) != 1:
                raise ValueError("BLE WSF expired timer source symbol changed")
            candidate = matches[0]
            if (candidate["size"] != 48 or candidate["content_ranges"] != [
                    {"start": 0, "end": 44, "kind": "code"},
                    {"start": 44, "end": 48, "kind": "data"}] or
                    set(candidate["relocation_symbols"]) !=
                    set(BLE_WSF_TIMER_EXPIRED_BINDINGS)):
                raise ValueError("BLE WSF expired timer source layout changed")
            link_dir = stage / "ble-wsf-timer-expired-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52a542 : SUBALIGN(2) "
                "{ *(.text.WsfTimerServiceExpired) } /DISCARD/ : { *(*) } }\n")
            elf = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_timer),
                            *[f"--defsym={name}=0x{value:x}" for name, value in
                              sorted(BLE_WSF_TIMER_EXPIRED_BINDINGS.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            linked = [item for item in functions(elf)
                      if item["symbol"] == BLE_WSF_TIMER_EXPIRED_SYMBOL]
            if (len(linked) != 1 or linked[0]["address"] != address or
                    linked[0]["size"] != 48 or linked[0]["relocations"] or
                    linked[0]["data"][6:8] != b"\x09\x48" or
                    linked[0]["data"][40:42] != b"\xf9\xe7"):
                raise ValueError("BLE WSF expired timer linked layout changed")
            body = bytearray(linked[0]["data"][:BLE_WSF_TIMER_EXPIRED_CODE_SIZE])
            pc = (address + 6 + 4) & ~3
            displacement = BLE_WSF_TIMER_EXPIRED_POOL - pc
            if displacement < 0 or displacement > 1020 or displacement % 4:
                raise ValueError("BLE WSF expired timer literal out of range")
            body[6:8] = struct.pack("<H", 0x4800 | (displacement // 4))
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-timer-expired-provider.bin").write_bytes(body)
            ble_wsf_timer_expired_receipt = {
                "symbol": BLE_WSF_TIMER_EXPIRED_SYMBOL,
                "source": str(BLE_WSF_TIMER_EXPIRED_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_TIMER_EXPIRED_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_WSF_TIMER_EXPIRED_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_TIMER_EXPIRED_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "shared_literal_pool": hex(BLE_WSF_TIMER_EXPIRED_POOL),
                "stock_bindings": {key: hex(value) for key, value in
                                   BLE_WSF_TIMER_EXPIRED_BINDINGS.items()},
                "compile_command": timer_compile_command,
                "link_command": link_command,
            }
        ble_wsf_dispatcher_receipt = None
        if with_ble_wsf_dispatcher:
            address = BLE_WSF_DISPATCHER_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_DISPATCHER_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF dispatcher is not stock-backed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_DISPATCHER_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("BLE WSF dispatcher source unit changed")
            obj_dispatcher = stage / "ble-wsf-dispatcher.o"
            dispatcher_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fno-builtin", "-Os", "-ffunction-sections",
                "-fdata-sections", "-fshort-enums", "-c",
                str(ROOT / BLE_WSF_DISPATCHER_SOURCE), "-o", str(obj_dispatcher)]
            with (stage / "ble-wsf-dispatcher-compile.log").open("w") as log:
                subprocess.run(dispatcher_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_dispatcher)
                       if item["symbol"] == BLE_WSF_DISPATCHER_SYMBOL]
            if len(matches) != 1:
                raise ValueError("BLE WSF dispatcher source symbol changed")
            candidate = matches[0]
            if (candidate["size"] != BLE_WSF_DISPATCHER_SIZE or
                    candidate["content_ranges"] != [
                        {"start": 0, "end": 204, "kind": "code"},
                        {"start": 204, "end": 216, "kind": "data"}] or
                    set(candidate["relocation_symbols"]) !=
                    set(BLE_WSF_DISPATCHER_BINDINGS)):
                raise ValueError("BLE WSF dispatcher source layout changed")
            body, link_command = link_function(
                obj_dispatcher, candidate, address, BLE_WSF_DISPATCHER_BINDINGS,
                stage / "ble-wsf-dispatcher-linked")
            if len(body) != BLE_WSF_DISPATCHER_SIZE:
                raise ValueError("BLE WSF dispatcher linked body changed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-dispatcher-provider.bin").write_bytes(body)
            ble_wsf_dispatcher_receipt = {
                "symbol": BLE_WSF_DISPATCHER_SYMBOL,
                "source": str(BLE_WSF_DISPATCHER_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_DISPATCHER_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_WSF_DISPATCHER_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_DISPATCHER_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {key: hex(value) for key, value in
                                   BLE_WSF_DISPATCHER_BINDINGS.items()},
                "compile_command": dispatcher_compile_command,
                "link_command": link_command,
            }
        ble_wsf_timer_interval_receipts = []
        if with_ble_wsf_timer_interval:
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_TIMER_INTERVAL_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-2":
                raise ValueError("BLE WSF timer interval source unit changed")
            pool_offset = WRAPPER_SIZE + BLE_WSF_TIMER_INTERVAL_POOL - LOAD_ADDRESS
            for payload in (stock, image):
                if struct.unpack_from("<I", payload, pool_offset)[0] != 0x200741B0:
                    raise ValueError("BLE WSF timer interval list literal changed")
            obj_interval = stage / "ble-wsf-timer-interval.o"
            interval_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fno-builtin", "-Os", "-ffunction-sections",
                "-fdata-sections", "-fshort-enums", "-include",
                str(ROOT / "g2/src/apollo-main/include/g2_fw_version.h"),
                "-c", str(ROOT / BLE_WSF_TIMER_INTERVAL_SOURCE),
                "-o", str(obj_interval)]
            with (stage / "ble-wsf-timer-interval-compile.log").open("w") as log:
                subprocess.run(interval_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for symbol, address, size, stock_span, literal_offset, bindings in BLE_WSF_TIMER_INTERVAL_FUNCTIONS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_span <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE WSF {symbol} is not stock-backed")
                matches = [item for item in functions(obj_interval)
                           if item["symbol"] == symbol]
                if len(matches) != 1:
                    raise ValueError(f"BLE WSF {symbol} source symbol changed")
                candidate = matches[0]
                expected_object_size = 56 if symbol == "WsfTimerUpdate" else 40
                if (candidate["size"] != expected_object_size or
                        candidate["content_ranges"] != [
                            {"start": 0, "end": size + 2, "kind": "code"},
                            {"start": size + 2, "end": expected_object_size,
                             "kind": "data"}] or
                        set(candidate["relocation_symbols"]) != set(bindings)):
                    raise ValueError(f"BLE WSF {symbol} source layout changed")
                link_dir = stage / f"ble-wsf-{symbol}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                elf = link_dir / "provider.elf"
                link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                                str(obj_interval),
                                *[f"--defsym={name}=0x{value:x}" for name, value in
                                  sorted(bindings.items())]]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                linked = [item for item in functions(elf)
                          if item["symbol"] == symbol]
                literal_opcode = b"\x0a\x4b" if symbol == "WsfTimerUpdate" else b"\x06\x4b"
                if (len(linked) != 1 or linked[0]["address"] != address or
                        linked[0]["size"] != expected_object_size or
                        linked[0]["relocations"] or
                        linked[0]["data"][literal_offset:literal_offset + 2] !=
                        literal_opcode):
                    raise ValueError(f"BLE WSF {symbol} linked layout changed")
                body = bytearray(linked[0]["data"][:size])
                pc = (address + literal_offset + 4) & ~3
                displacement = BLE_WSF_TIMER_INTERVAL_POOL - pc
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError(f"BLE WSF {symbol} literal out of range")
                body[literal_offset:literal_offset + 2] = struct.pack(
                    "<H", 0x4B00 | (displacement // 4))
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"ble-wsf-{symbol}-provider.bin").write_bytes(body)
                ble_wsf_timer_interval_receipts.append({
                    "symbol": symbol,
                    "source": str(BLE_WSF_TIMER_INTERVAL_SOURCE),
                    "source_sha256": digest((ROOT / BLE_WSF_TIMER_INTERVAL_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": size,
                    "stock_span_bytes": stock_span,
                    "stock_sha256": digest(stock[offset:offset + stock_span]),
                    "source_region_sha256": digest(body),
                    "shared_literal_pool": hex(BLE_WSF_TIMER_INTERVAL_POOL),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": interval_compile_command,
                    "link_command": link_command,
                })
        ble_wsf_timer_ticks_receipt = None
        if with_ble_wsf_timer_ticks:
            address = BLE_WSF_TIMER_TICKS_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_TIMER_TICKS_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF timer ticks is not stock-backed")
            manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [item for item in manifest["units"]
                     if item["source"] == str(BLE_WSF_TIMER_TICKS_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-2":
                raise ValueError("BLE WSF timer ticks source unit changed")
            profile = [flag.replace("{root}", str(ROOT))
                       for flag in manifest["profiles"][units[0]["profile"]]]
            obj_ticks = stage / "ble-wsf-timer-ticks.o"
            ticks_compile_command = [
                "clang", *profile, "-Wno-nonportable-include-path", "-include",
                str(ROOT / "g2/src/apollo-main/include/g2_fw_version.h"),
                *units[0].get("flags", []), "-c",
                str(ROOT / BLE_WSF_TIMER_TICKS_SOURCE), "-o", str(obj_ticks)]
            with (stage / "ble-wsf-timer-ticks-compile.log").open("w") as log:
                subprocess.run(ticks_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            matches = [item for item in functions(obj_ticks)
                       if item["symbol"] == BLE_WSF_TIMER_TICKS_SYMBOL]
            if len(matches) != 1:
                raise ValueError("BLE WSF timer ticks source symbol changed")
            candidate = matches[0]
            expected_relocations = set(BLE_WSF_TIMER_TICKS_BINDINGS)
            expected_relocations.update(item[0] for item in BLE_WSF_TIMER_TICKS_STRINGS)
            if (candidate["size"] != 180 or candidate["content_ranges"] != [
                    {"start": 0, "end": 152, "kind": "code"},
                    {"start": 152, "end": 180, "kind": "data"}] or
                    set(candidate["relocation_symbols"]) != expected_relocations):
                raise ValueError("BLE WSF timer ticks source layout changed")
            link_dir = stage / "ble-wsf-timer-ticks-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            lines = ["SECTIONS { .provider 0x52a574 : { *(.text.WsfTimerUpdateTicks) }"]
            lines += [f"{section} 0x{value:x} : {{ *({source_section}) }}"
                      for source_section, section, value in BLE_WSF_TIMER_TICKS_STRINGS]
            lines += ["/DISCARD/ : { *(*) } }"]
            script.write_text("\n".join(lines) + "\n")
            elf = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_ticks),
                            *[f"--defsym={name}=0x{value:x}" for name, value in
                              sorted(BLE_WSF_TIMER_TICKS_BINDINGS.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for source_section, section, string_address in BLE_WSF_TIMER_TICKS_STRINGS:
                string_file = link_dir / f"{section[1:]}.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={string_file}", str(elf)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                data = string_file.read_bytes()
                string_offset = WRAPPER_SIZE + string_address - LOAD_ADDRESS
                if (not data or data[-1] != 0 or
                        stock[string_offset:string_offset + len(data)] != data or
                        image[string_offset:string_offset + len(data)] != data):
                    raise ValueError(f"BLE WSF timer ticks {source_section} differs from stock")
            linked = [item for item in functions(elf)
                      if item["symbol"] == BLE_WSF_TIMER_TICKS_SYMBOL]
            if (len(linked) != 1 or linked[0]["address"] != address or
                    linked[0]["size"] != 180 or linked[0]["relocations"]):
                raise ValueError("BLE WSF timer ticks linked layout changed")
            body = bytearray(linked[0]["data"][:BLE_WSF_TIMER_TICKS_CODE_SIZE])
            pool_values = {
                0x52A624: 0x20074EF8, 0x52A618: 0x20074EF4,
                0x52A628: 0x768250, 0x52A634: 0x78C968,
                0x52A630: 0x6DF034, 0x52A62C: 0x784B6C,
                0x52A638: 0x746CF4,
            }
            for instruction_offset, register, pool, original_opcode in BLE_WSF_TIMER_TICKS_LITERAL_LOADS:
                if struct.unpack_from("<H", body, instruction_offset)[0] != original_opcode:
                    raise ValueError("BLE WSF timer ticks literal load changed")
                pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
                for payload in (stock, image):
                    if struct.unpack_from("<I", payload, pool_offset)[0] != pool_values[pool]:
                        raise ValueError("BLE WSF timer ticks stock pool changed")
                pc = (address + instruction_offset + 4) & ~3
                displacement = pool - pc
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError("BLE WSF timer ticks literal out of range")
                struct.pack_into("<H", body, instruction_offset,
                                 0x4800 | (register << 8) | (displacement // 4))
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-timer-ticks-provider.bin").write_bytes(body)
            ble_wsf_timer_ticks_receipt = {
                "symbol": BLE_WSF_TIMER_TICKS_SYMBOL,
                "source": str(BLE_WSF_TIMER_TICKS_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_TIMER_TICKS_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_WSF_TIMER_TICKS_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_TIMER_TICKS_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "shared_literal_pool": [hex(item[2]) for item in
                                        BLE_WSF_TIMER_TICKS_LITERAL_LOADS],
                "stock_strings": [hex(item[2]) for item in BLE_WSF_TIMER_TICKS_STRINGS],
                "stock_bindings": {key: hex(value) for key, value in
                                   BLE_WSF_TIMER_TICKS_BINDINGS.items()},
                "compile_command": ticks_compile_command,
                "link_command": link_command,
            }
        ble_wsf_timer_init_receipt = None
        if with_ble_wsf_timer_init:
            address = BLE_WSF_TIMER_INIT_ADDRESS
            callback_address = BLE_WSF_TIMER_INIT_CALLBACK_ADDRESS
            for target, span in ((address, 68), (callback_address, 12)):
                target_offset = WRAPPER_SIZE + target - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= target_offset and
                              target_offset + span <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("BLE WSF timer init is not stock-backed")
            obj_init = stage / "ble-wsf-timer-init.o"
            init_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_WSF_TIMER_INIT_SOURCE), "-o", str(obj_init)]
            with (stage / "ble-wsf-timer-init-compile.log").open("w") as log:
                subprocess.run(init_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            link_dir = stage / "ble-wsf-timer-init-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS {\n"
                              " .callback 0x52a468 : { *(.text.audio_wsf_timer_callback) }\n"
                              " .provider 0x52a474 : { *(.text.WsfTimerInit) }\n"
                              " .timername 0x78c95c : { *(.rodata.timer_name) }\n"
                              " /DISCARD/ : { *(*) }\n}\n")
            elf = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_init),
                            *[f"--defsym={key}=0x{value:x}" for key, value in
                              sorted(BLE_WSF_TIMER_INIT_BINDINGS.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            section_data = {}
            for section in (".callback", ".provider", ".timername"):
                output_file = link_dir / f"{section[1:]}.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={output_file}", str(elf)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                section_data[section] = output_file.read_bytes()
            if (len(section_data[".callback"]) != 8 or
                    len(section_data[".provider"]) != 84 or
                    section_data[".timername"] != b"WSF Timer\0"):
                raise ValueError("BLE WSF timer init compiled layout changed")
            name_offset = WRAPPER_SIZE + 0x78C95C - LOAD_ADDRESS
            if (stock[name_offset:name_offset + 10] != section_data[".timername"] or
                    image[name_offset:name_offset + 10] != section_data[".timername"]):
                raise ValueError("BLE WSF timer name differs from stock")
            callback = section_data[".callback"]
            body = bytearray(section_data[".provider"][:60])
            for instruction_offset, register, pool, original_opcode, expected in BLE_WSF_TIMER_INIT_LITERAL_LOADS:
                if struct.unpack_from("<H", body, instruction_offset)[0] != original_opcode:
                    raise ValueError("BLE WSF timer init literal load changed")
                if pool != 0x52A4B0:
                    pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
                    for payload in (stock, image):
                        if struct.unpack_from("<I", payload, pool_offset)[0] != expected:
                            raise ValueError("BLE WSF timer init stock pool changed")
                pc = (address + instruction_offset + 4) & ~3
                displacement = pool - pc
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError("BLE WSF timer init literal out of range")
                struct.pack_into("<H", body, instruction_offset,
                                 0x4800 | register << 8 | displacement // 4)
            body += struct.pack("<I", 0xFFFFF000)
            callback_offset = WRAPPER_SIZE + callback_address - LOAD_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            image[callback_offset:callback_offset + len(callback)] = callback
            image[offset:offset + len(body)] = body
            providers.extend(((callback_offset, len(callback)), (offset, len(body))))
            (stage / "ble-wsf-timer-callback-provider.bin").write_bytes(callback)
            (stage / "ble-wsf-timer-init-provider.bin").write_bytes(body)
            ble_wsf_timer_init_receipt = {
                "source": str(BLE_WSF_TIMER_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_TIMER_INIT_SOURCE).read_bytes()),
                "callback_address": hex(callback_address),
                "callback_bytes": len(callback),
                "callback_stock_span_bytes": 12,
                "callback_stock_sha256": digest(stock[callback_offset:callback_offset + 12]),
                "callback_source_region_sha256": digest(callback),
                "init_address": hex(address), "init_bytes": len(body),
                "init_stock_span_bytes": 68,
                "init_stock_sha256": digest(stock[offset:offset + 68]),
                "init_source_region_sha256": digest(body),
                "shared_literal_pool": [hex(item[2]) for item in
                                        BLE_WSF_TIMER_INIT_LITERAL_LOADS if item[2] != 0x52A4B0],
                "stock_bindings": {key: hex(value) for key, value in
                                   BLE_WSF_TIMER_INIT_BINDINGS.items()},
                "compile_command": init_compile_command,
                "link_command": link_command,
            }
        ble_wsf_timer_start_stop_receipts = []
        if with_ble_wsf_timer_start_stop:
            gcc_common = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include")]
            objects = []
            compile_commands = {}
            for symbol, source, address, size, stock_span, section, no_tail in BLE_WSF_TIMER_START_STOP:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_span <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE WSF {symbol} is not stock-backed")
                obj = stage / f"ble-wsf-{symbol}.o"
                command = [*gcc_common, *(["-fno-optimize-sibling-calls"] if no_tail else []),
                           "-c", str(ROOT / source), "-o", str(obj)]
                with (stage / f"ble-wsf-{symbol}-compile.log").open("w") as log:
                    subprocess.run(command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                objects.append(obj)
                compile_commands[symbol] = command
            link_dir = stage / "ble-wsf-timer-start-stop-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS {\n" + "\n".join(
                f" {section} 0x{address:x} : {{ *(.text.{symbol}) }}"
                for symbol, source, address, size, stock_span, section, no_tail
                in BLE_WSF_TIMER_START_STOP) + "\n /DISCARD/ : { *(*) }\n}\n")
            elf = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            *map(str, objects),
                            *[f"--defsym={key}=0x{value:x}" for key, value in
                              sorted(BLE_WSF_TIMER_START_STOP_BINDINGS.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for symbol, source, address, size, stock_span, section, no_tail in BLE_WSF_TIMER_START_STOP:
                output_file = link_dir / f"{symbol}.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={output_file}", str(elf)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_file.read_bytes()
                if len(body) != size:
                    raise ValueError(f"BLE WSF {symbol} compiled size changed")
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                image[offset:offset + size] = body
                providers.append((offset, size))
                (stage / f"ble-wsf-{symbol}-provider.bin").write_bytes(body)
                ble_wsf_timer_start_stop_receipts.append({
                    "symbol": symbol, "source": str(source),
                    "source_sha256": digest((ROOT / source).read_bytes()),
                    "address": hex(address), "bytes": size,
                    "stock_span_bytes": stock_span,
                    "stock_sha256": digest(stock[offset:offset + stock_span]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in
                                       BLE_WSF_TIMER_START_STOP_BINDINGS.items()},
                    "compile_command": compile_commands[symbol],
                    "link_command": link_command,
                })
        ble_wsf_timer_remove_receipt = None
        if with_ble_wsf_timer_remove:
            address = BLE_WSF_TIMER_REMOVE_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_TIMER_REMOVE_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF timer remove is not stock-backed")
            obj_remove = stage / "ble-wsf-timer-remove.o"
            remove_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_WSF_TIMER_REMOVE_SOURCE), "-o", str(obj_remove)]
            with (stage / "ble-wsf-timer-remove-compile.log").open("w") as log:
                subprocess.run(remove_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            link_dir = stage / "ble-wsf-timer-remove-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS {\n .provider 0x52a3fc : { "
                              "*(.text.audio_wsf_timer_remove) }\n"
                              " /DISCARD/ : { *(*) }\n}\n")
            elf = link_dir / "provider.elf"
            bindings = {"audio_wsf_timer_list": 0x200741B0,
                        "audio_wsf_queue_remove": 0x538CC8}
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_remove),
                            *[f"--defsym={key}=0x{value:x}" for key, value in
                              sorted(bindings.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            output_file = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={output_file}", str(elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            linked = output_file.read_bytes()
            if len(linked) != 40:
                raise ValueError("BLE WSF timer remove compiled size changed")
            body = bytearray(linked[:BLE_WSF_TIMER_REMOVE_CODE_SIZE])
            pool = 0x52A614
            pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
            for payload in (stock, image):
                if struct.unpack_from("<I", payload, pool_offset)[0] != 0x200741B0:
                    raise ValueError("BLE WSF timer remove stock pool changed")
            for instruction_offset, register, original_opcode in ((2, 3, 0x4B08),
                                                                   (0x10, 0, 0x4804)):
                if struct.unpack_from("<H", body, instruction_offset)[0] != original_opcode:
                    raise ValueError("BLE WSF timer remove literal load changed")
                pc = (address + instruction_offset + 4) & ~3
                displacement = pool - pc
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError("BLE WSF timer remove literal out of range")
                struct.pack_into("<H", body, instruction_offset,
                                 0x4800 | register << 8 | displacement // 4)
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-timer-remove-provider.bin").write_bytes(body)
            ble_wsf_timer_remove_receipt = {
                "symbol": "audio_wsf_timer_remove",
                "source": str(BLE_WSF_TIMER_REMOVE_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_TIMER_REMOVE_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_WSF_TIMER_REMOVE_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_TIMER_REMOVE_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "shared_literal_pool": hex(pool),
                "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                "compile_command": remove_compile_command,
                "link_command": link_command,
            }
        ble_wsf_timer_insert_receipt = None
        if with_ble_wsf_timer_insert:
            address = BLE_WSF_TIMER_INSERT_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_WSF_TIMER_INSERT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE WSF timer insert is not stock-backed")
            obj_insert = stage / "ble-wsf-timer-insert.o"
            insert_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_WSF_TIMER_INSERT_SOURCE), "-o", str(obj_insert)]
            with (stage / "ble-wsf-timer-insert-compile.log").open("w") as log:
                subprocess.run(insert_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            link_dir = stage / "ble-wsf-timer-insert-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS {\n .provider 0x52a424 : { "
                              "*(.text.audio_ble_wsf_timer_insert) }\n"
                              " /DISCARD/ : { *(*) }\n}\n")
            elf = link_dir / "provider.elf"
            bindings = {"audio_wsf_timer_list": 0x200741B0,
                        "audio_wsf_timer_remove": 0x52A3FC,
                        "audio_wsf_queue_insert": 0x538C8C,
                        "WsfTaskLock": 0x52B8C8,
                        "WsfTaskUnlock": 0x52B8D0}
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_insert),
                            *[f"--defsym={key}=0x{value:x}" for key, value in
                              sorted(bindings.items())]]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            output_file = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={output_file}", str(elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            linked = output_file.read_bytes()
            if len(linked) != 68:
                raise ValueError("BLE WSF timer insert compiled size changed")
            body = bytearray(linked[:BLE_WSF_TIMER_INSERT_CODE_SIZE])
            pool = 0x52A614
            pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
            for payload in (stock, image):
                if struct.unpack_from("<I", payload, pool_offset)[0] != 0x200741B0:
                    raise ValueError("BLE WSF timer insert stock pool changed")
            for instruction_offset, register, original_opcode in ((0x1A, 3, 0x4B09),
                                                                   (0x24, 0, 0x4806)):
                if struct.unpack_from("<H", body, instruction_offset)[0] != original_opcode:
                    raise ValueError("BLE WSF timer insert literal load changed")
                pc = (address + instruction_offset + 4) & ~3
                displacement = pool - pc
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError("BLE WSF timer insert literal out of range")
                struct.pack_into("<H", body, instruction_offset,
                                 0x4800 | register << 8 | displacement // 4)
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-wsf-timer-insert-provider.bin").write_bytes(body)
            ble_wsf_timer_insert_receipt = {
                "symbol": "audio_ble_wsf_timer_insert",
                "source": str(BLE_WSF_TIMER_INSERT_SOURCE),
                "source_sha256": digest((ROOT / BLE_WSF_TIMER_INSERT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_WSF_TIMER_INSERT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_WSF_TIMER_INSERT_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "shared_literal_pool": hex(pool),
                "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                "compile_command": insert_compile_command,
                "link_command": link_command,
            }
        ble_hci_core_setter_receipts = []
        if with_ble_hci_core_setters:
            for symbol, source, address, size, stock_span, pool, expected, binding, original_opcode in BLE_HCI_CORE_SETTERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_span <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                obj = stage / f"ble-hci-{symbol}.o"
                compile_command = [
                    "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                    "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                    "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                    "-ffunction-sections", "-fdata-sections",
                    "-fno-asynchronous-unwind-tables",
                    "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                    str(ROOT / source), "-o", str(obj)]
                with (stage / f"ble-hci-{symbol}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                link_dir = stage / f"ble-hci-{symbol}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                                  f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                elf = link_dir / "provider.elf"
                link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                                str(obj), f"--defsym={binding}=0x{expected:x}"]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_file = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_file}", str(elf)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                linked = output_file.read_bytes()
                if len(linked) != size + 4:
                    raise ValueError(f"BLE HCI {symbol} compiled size changed")
                body = bytearray(linked[:size])
                if struct.unpack_from("<H", body, 0)[0] != original_opcode:
                    raise ValueError(f"BLE HCI {symbol} literal load changed")
                pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
                for payload in (stock, image):
                    if struct.unpack_from("<I", payload, pool_offset)[0] != expected:
                        raise ValueError(f"BLE HCI {symbol} stock pool changed")
                displacement = pool - ((address + 4) & ~3)
                if displacement < 0 or displacement > 1020 or displacement % 4:
                    raise ValueError(f"BLE HCI {symbol} literal out of range")
                struct.pack_into("<H", body, 0, 0x4B00 | displacement // 4)
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-{symbol}-provider.bin").write_bytes(body)
                ble_hci_core_setter_receipts.append({
                    "symbol": symbol, "source": str(source),
                    "source_sha256": digest((ROOT / source).read_bytes()),
                    "address": hex(address), "bytes": size,
                    "stock_span_bytes": stock_span,
                    "stock_sha256": digest(stock[offset:offset + stock_span]),
                    "source_region_sha256": digest(body),
                    "shared_literal_pool": hex(pool),
                    "stock_bindings": {binding: hex(expected)},
                    "compile_command": compile_command,
                    "link_command": link_command,
                })
        ble_hci_reset_suite_receipts = []
        if with_ble_hci_reset_suite:
            obj_reset = stage / "ble-hci-reset-suite.o"
            reset_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections",
                "-fdata-sections", "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_RESET_SUITE_SOURCE), "-o", str(obj_reset)]
            with (stage / "ble-hci-reset-suite-compile.log").open("w") as log:
                subprocess.run(reset_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for symbol, address, size, stock_span, literal_loads, bindings in BLE_HCI_RESET_SUITE:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_span <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-{symbol}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                                  f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                elf = link_dir / "provider.elf"
                link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                                str(obj_reset),
                                *[f"--defsym={key}=0x{value:x}" for key, value in
                                  sorted(bindings.items())]]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_file = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_file}", str(elf)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                linked = output_file.read_bytes()
                expected_size = size + 4 * len({item[3] for item in literal_loads})
                if len(linked) != expected_size:
                    raise ValueError(f"BLE HCI {symbol} compiled size changed")
                body = bytearray(linked[:size])
                for instruction_offset, register, original_opcode, pool, expected in literal_loads:
                    if struct.unpack_from("<H", body, instruction_offset)[0] != original_opcode:
                        raise ValueError(f"BLE HCI {symbol} literal load changed")
                    pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
                    for payload in (stock, image):
                        if struct.unpack_from("<I", payload, pool_offset)[0] != expected:
                            raise ValueError(f"BLE HCI {symbol} stock pool changed")
                    pc = (address + instruction_offset + 4) & ~3
                    displacement = pool - pc
                    if displacement < 0 or displacement > 1020 or displacement % 4:
                        raise ValueError(f"BLE HCI {symbol} literal out of range")
                    struct.pack_into("<H", body, instruction_offset,
                                     0x4800 | register << 8 | displacement // 4)
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-{symbol}-provider.bin").write_bytes(body)
                ble_hci_reset_suite_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_RESET_SUITE_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_RESET_SUITE_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": size,
                    "stock_span_bytes": stock_span,
                    "stock_sha256": digest(stock[offset:offset + stock_span]),
                    "source_region_sha256": digest(body),
                    "shared_literal_pool": sorted({hex(item[3]) for item in literal_loads}),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": reset_compile_command,
                    "link_command": link_command,
                })
        ble_hci_cmd_init_receipt = None
        ble_hci_cmd_timeout_receipt = None
        if with_ble_hci_cmd_init:
            address = BLE_HCI_CMD_INIT_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_CMD_INIT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI command init is not stock-backed")
            obj_cmd_init = stage / "ble-hci-cmd-init.o"
            cmd_init_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_cmd_init)]
            with (stage / "ble-hci-cmd-init-compile.log").open("w") as log:
                subprocess.run(cmd_init_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            link_dir = stage / "ble-hci-cmd-init-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS { .provider 0x52aec6 : SUBALIGN(2) "
                              "{ *(.text.hciCmdInit) } /DISCARD/ : { *(*) } }\n")
            elf = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(elf),
                            str(obj_cmd_init),
                            f"--defsym=audio_ble_hci_cmd_state_20073a90=0x{BLE_HCI_CMD_INIT_STATE_ADDRESS:x}"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            output_file = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={output_file}", str(elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            linked = output_file.read_bytes()
            if (len(linked) != 28 or
                    struct.unpack_from("<H", linked, 2)[0] != 0x4B05 or
                    struct.unpack_from("<I", linked, 24)[0] != BLE_HCI_CMD_INIT_STATE_ADDRESS):
                raise ValueError("BLE HCI command init compiled layout changed")
            # The stock entry is halfword aligned. Align the C literal after
            # its return so the compiled PC-relative load resolves correctly.
            body = linked[:BLE_HCI_CMD_INIT_CODE_SIZE] + b"\x00\xbf" + linked[24:28]
            if (len(body) != 30 or
                    ((address + 2 + 4) & ~3) + (0x4B05 & 0xFF) * 4 != address + 26):
                raise ValueError("BLE HCI command init literal alignment changed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "ble-hci-cmd-init-provider.bin").write_bytes(body)
            ble_hci_cmd_init_receipt = {
                "symbol": "hciCmdInit", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(body),
                "stock_span_bytes": BLE_HCI_CMD_INIT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_CMD_INIT_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "literal_address": hex(address + 26),
                "stock_bindings": {"audio_ble_hci_cmd_state_20073a90":
                                   hex(BLE_HCI_CMD_INIT_STATE_ADDRESS)},
                "compile_command": cmd_init_compile_command,
                "link_command": link_command,
            }
            timeout_address = BLE_HCI_CMD_TIMEOUT_ADDRESS
            timeout_offset = WRAPPER_SIZE + timeout_address - LOAD_ADDRESS
            timeout_owner = next((region for region in main_accounting["regions"]
                                  if region["start"] <= timeout_offset and
                                  timeout_offset + BLE_HCI_CMD_TIMEOUT_STOCK_SIZE <= region["end"]), None)
            if timeout_owner is None or timeout_owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI command timeout is not stock-backed")
            timeout_link_dir = stage / "ble-hci-cmd-timeout-linked"
            timeout_link_dir.mkdir()
            timeout_script = timeout_link_dir / "layout.ld"
            timeout_script.write_text(
                "SECTIONS { .provider 0x52aee6 : SUBALIGN(2) "
                "{ *(.text.hciCmdTimeout) } /DISCARD/ : { *(*) } }\n")
            timeout_elf = timeout_link_dir / "provider.elf"
            timeout_bindings = {
                "HciDrvRadioShutdown": 0x4B49CE,
                "HciDrvRadioBoot": 0x4B48A6,
                "DmDevReset": 0x4B3026,
            }
            timeout_link_command = [
                "arm-none-eabi-ld", "-T", str(timeout_script), "-o", str(timeout_elf),
                str(obj_cmd_init),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in timeout_bindings.items()),
            ]
            with (timeout_link_dir / "link.log").open("w") as log:
                subprocess.run(timeout_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            timeout_output = timeout_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={timeout_output}", str(timeout_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            timeout_body = timeout_output.read_bytes()
            if (len(timeout_body) != BLE_HCI_CMD_TIMEOUT_STOCK_SIZE or
                    timeout_body[:2] != b"\x08\xb5" or
                    timeout_body[-2:] != b"\x08\xbd"):
                raise ValueError("BLE HCI command timeout compiled layout changed")
            image[timeout_offset:timeout_offset + len(timeout_body)] = timeout_body
            providers.append((timeout_offset, len(timeout_body)))
            (stage / "ble-hci-cmd-timeout-provider.bin").write_bytes(timeout_body)
            ble_hci_cmd_timeout_receipt = {
                "symbol": "hciCmdTimeout", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(timeout_address), "bytes": len(timeout_body),
                "stock_span_bytes": BLE_HCI_CMD_TIMEOUT_STOCK_SIZE,
                "stock_sha256": digest(stock[timeout_offset:timeout_offset + len(timeout_body)]),
                "source_region_sha256": digest(timeout_body),
                "stock_bindings": {key: hex(value) for key, value in timeout_bindings.items()},
                "compile_command": cmd_init_compile_command,
                "link_command": timeout_link_command,
            }
        ble_hci_cmd_recv_cmpl_receipt = None
        if with_ble_hci_cmd_recv_cmpl:
            address = BLE_HCI_CMD_RECV_CMPL_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_CMD_RECV_CMPL_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI command completion is not stock-backed")
            obj_recv = stage / "ble-hci-cmd-recv-cmpl.o"
            recv_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-O1",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_recv),
            ]
            with (stage / "ble-hci-cmd-recv-cmpl-compile.log").open("w") as log:
                subprocess.run(recv_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            recv_link_dir = stage / "ble-hci-cmd-recv-cmpl-linked"
            recv_link_dir.mkdir()
            recv_script = recv_link_dir / "layout.ld"
            # Link two bytes after the real entry: removing the compiler's
            # local literal adds a four-byte shared-pool load at the entry.
            recv_script.write_text(
                f"SECTIONS {{ .provider 0x{address + 2:x} : SUBALIGN(2) "
                "{ *(.text.hciCmdRecvCmpl) } /DISCARD/ : { *(*) } }\n")
            recv_elf = recv_link_dir / "provider.elf"
            recv_bindings = {
                "audio_ble_hci_cmd_state_20073a90": BLE_HCI_CMD_INIT_STATE_ADDRESS,
                "WsfTimerStop": 0x52A4D2,
                "hciCmdSend": 0x52AE5E,
            }
            recv_link_command = [
                "arm-none-eabi-ld", "-T", str(recv_script), "-o", str(recv_elf),
                str(obj_recv),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in recv_bindings.items()),
            ]
            with (recv_link_dir / "link.log").open("w") as log:
                subprocess.run(recv_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            recv_output = recv_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={recv_output}", str(recv_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            recv_linked = recv_output.read_bytes()
            if (len(recv_linked) != 28 or
                    struct.unpack_from("<HHH", recv_linked, 0) !=
                    (0xB510, 0x4C05, 0x4620) or
                    struct.unpack_from("<H", recv_linked, 20)[0] != 0xBD10):
                raise ValueError("BLE HCI command completion compiled layout changed")
            pool = BLE_HCI_CMD_RECV_CMPL_POOL
            pool_offset = WRAPPER_SIZE + pool - LOAD_ADDRESS
            for payload in (stock, image):
                if struct.unpack_from("<I", payload, pool_offset)[0] != BLE_HCI_CMD_INIT_STATE_ADDRESS:
                    raise ValueError("BLE HCI command completion shared literal changed")
            pc = (address + 2 + 4) & ~3
            displacement = pool - pc
            if displacement < 0 or displacement > 4095:
                raise ValueError("BLE HCI command completion literal out of range")
            recv_body = (recv_linked[:2] +
                         struct.pack("<HH", 0xF8DF, (4 << 12) | displacement) +
                         recv_linked[4:22])
            if len(recv_body) != BLE_HCI_CMD_RECV_CMPL_STOCK_SIZE:
                raise ValueError("BLE HCI command completion exceeds stock span")
            image[offset:offset + len(recv_body)] = recv_body
            providers.append((offset, len(recv_body)))
            (stage / "ble-hci-cmd-recv-cmpl-provider.bin").write_bytes(recv_body)
            ble_hci_cmd_recv_cmpl_receipt = {
                "symbol": "hciCmdRecvCmpl", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(recv_body),
                "stock_span_bytes": BLE_HCI_CMD_RECV_CMPL_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + len(recv_body)]),
                "source_region_sha256": digest(recv_body),
                "shared_literal_pool": hex(pool),
                "stock_bindings": {key: hex(value) for key, value in recv_bindings.items()},
                "compile_command": recv_compile_command,
                "link_command": recv_link_command,
            }
        ble_hci_cmd_alloc_receipt = None
        if with_ble_hci_cmd_alloc:
            address = BLE_HCI_CMD_ALLOC_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_CMD_ALLOC_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI command allocator is not stock-backed")
            obj_alloc = stage / "ble-hci-cmd-alloc.o"
            alloc_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_alloc),
            ]
            with (stage / "ble-hci-cmd-alloc-compile.log").open("w") as log:
                subprocess.run(alloc_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            alloc_link_dir = stage / "ble-hci-cmd-alloc-linked"
            alloc_link_dir.mkdir()
            alloc_script = alloc_link_dir / "layout.ld"
            alloc_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.hciCmdAlloc) } /DISCARD/ : { *(*) } }\n")
            alloc_elf = alloc_link_dir / "provider.elf"
            alloc_link_command = [
                "arm-none-eabi-ld", "-T", str(alloc_script), "-o", str(alloc_elf),
                str(obj_alloc), "--defsym=WsfMsgAlloc=0x4bf99e",
            ]
            with (alloc_link_dir / "link.log").open("w") as log:
                subprocess.run(alloc_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            alloc_output = alloc_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={alloc_output}", str(alloc_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            alloc_body = alloc_output.read_bytes()
            if (len(alloc_body) != BLE_HCI_CMD_ALLOC_CODE_SIZE or
                    struct.unpack_from("<H", alloc_body, 0)[0] != 0xB538 or
                    struct.unpack_from("<H", alloc_body, len(alloc_body) - 2)[0] != 0xBD38):
                raise ValueError("BLE HCI command allocator compiled layout changed")
            image[offset:offset + len(alloc_body)] = alloc_body
            providers.append((offset, len(alloc_body)))
            (stage / "ble-hci-cmd-alloc-provider.bin").write_bytes(alloc_body)
            ble_hci_cmd_alloc_receipt = {
                "symbol": "hciCmdAlloc", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(alloc_body),
                "stock_span_bytes": BLE_HCI_CMD_ALLOC_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_CMD_ALLOC_STOCK_SIZE]),
                "source_region_sha256": digest(alloc_body),
                "stock_bindings": {"WsfMsgAlloc": "0x4bf99e"},
                "compile_command": alloc_compile_command,
                "link_command": alloc_link_command,
            }
        ble_hci_disconnect_receipt = None
        if with_ble_hci_disconnect:
            address = BLE_HCI_DISCONNECT_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_DISCONNECT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI disconnect is not stock-backed")
            obj_disconnect = stage / "ble-hci-disconnect.o"
            disconnect_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_disconnect),
            ]
            with (stage / "ble-hci-disconnect-compile.log").open("w") as log:
                subprocess.run(disconnect_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            disconnect_link_dir = stage / "ble-hci-disconnect-linked"
            disconnect_link_dir.mkdir()
            disconnect_script = disconnect_link_dir / "layout.ld"
            disconnect_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciDisconnectCmd) } /DISCARD/ : { *(*) } }\n")
            disconnect_elf = disconnect_link_dir / "provider.elf"
            disconnect_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": 0x52AE5E,
            }
            disconnect_link_command = [
                "arm-none-eabi-ld", "-T", str(disconnect_script),
                "-o", str(disconnect_elf), str(obj_disconnect),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in disconnect_bindings.items()),
            ]
            with (disconnect_link_dir / "link.log").open("w") as log:
                subprocess.run(disconnect_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            disconnect_output = disconnect_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={disconnect_output}", str(disconnect_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            disconnect_body = disconnect_output.read_bytes()
            if (len(disconnect_body) != BLE_HCI_DISCONNECT_CODE_SIZE or
                    struct.unpack_from("<H", disconnect_body, 0)[0] != 0xB538 or
                    struct.unpack_from("<H", disconnect_body, len(disconnect_body) - 2)[0] != 0xBD38):
                raise ValueError("BLE HCI disconnect compiled layout changed")
            image[offset:offset + len(disconnect_body)] = disconnect_body
            providers.append((offset, len(disconnect_body)))
            (stage / "ble-hci-disconnect-provider.bin").write_bytes(disconnect_body)
            ble_hci_disconnect_receipt = {
                "symbol": "HciDisconnectCmd", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(disconnect_body),
                "stock_span_bytes": BLE_HCI_DISCONNECT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_DISCONNECT_STOCK_SIZE]),
                "source_region_sha256": digest(disconnect_body),
                "stock_bindings": {key: hex(value) for key, value in disconnect_bindings.items()},
                "compile_command": disconnect_compile_command,
                "link_command": disconnect_link_command,
            }
        ble_hci_cmd_send_receipt = None
        if with_ble_hci_cmd_send:
            address = BLE_HCI_CMD_SEND_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_CMD_SEND_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI command send is not stock-backed")
            obj_send = stage / "ble-hci-cmd-send.o"
            send_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_send),
            ]
            with (stage / "ble-hci-cmd-send-compile.log").open("w") as log:
                subprocess.run(send_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            send_link_dir = stage / "ble-hci-cmd-send-linked"
            send_link_dir.mkdir()
            send_script = send_link_dir / "layout.ld"
            # The stock entry is 2 mod 4. Link the C function at the next
            # word boundary and let the two-byte NOP at the stock entry fall
            # through. This keeps the compiler's PC-relative literals aligned.
            send_script.write_text(
                f"SECTIONS {{ .provider 0x{BLE_HCI_CMD_SEND_LINK_ADDRESS:x} : SUBALIGN(2) "
                "{ *(.text.hciCmdSend) } /DISCARD/ : { *(*) } }\n")
            send_elf = send_link_dir / "provider.elf"
            send_bindings = {
                "audio_ble_hci_cmd_state_20073a90": BLE_HCI_CMD_INIT_STATE_ADDRESS,
                "WsfMsgEnq": 0x4BF9DE,
                "WsfMsgPeek": 0x4BFA00,
                "WsfMsgDeq": 0x4BF9EC,
                "WsfMsgFree": 0x4BF9B0,
                "WsfTimerStartSec": 0x52A4B8,
                "audio_ble_hci_transport_send_cmd": 0x530166,
            }
            send_link_command = [
                "arm-none-eabi-ld", "-T", str(send_script),
                "-o", str(send_elf), str(obj_send),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in send_bindings.items()),
            ]
            with (send_link_dir / "link.log").open("w") as log:
                subprocess.run(send_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            send_output = send_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={send_output}", str(send_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            linked_send_body = send_output.read_bytes()
            send_body = b"\x00\xbf" + linked_send_body
            if (len(send_body) != BLE_HCI_CMD_SEND_CODE_SIZE or
                    struct.unpack_from("<H", linked_send_body, 0)[0] != 0x4602 or
                    struct.unpack_from("<H", linked_send_body, 2)[0] != 0xB573):
                raise ValueError("BLE HCI command send compiled layout changed")
            image[offset:offset + len(send_body)] = send_body
            providers.append((offset, len(send_body)))
            (stage / "ble-hci-cmd-send-provider.bin").write_bytes(send_body)
            ble_hci_cmd_send_receipt = {
                "symbol": "hciCmdSend", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "linked_address": hex(BLE_HCI_CMD_SEND_LINK_ADDRESS),
                "bytes": len(send_body),
                "stock_span_bytes": BLE_HCI_CMD_SEND_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_CMD_SEND_STOCK_SIZE]),
                "source_region_sha256": digest(send_body),
                "stock_bindings": {key: hex(value) for key, value in send_bindings.items()},
                "compile_command": send_compile_command,
                "link_command": send_link_command,
            }
        ble_hci_read_p256_receipt = None
        if with_ble_hci_read_p256:
            address = BLE_HCI_READ_P256_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_READ_P256_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI P256 read is not stock-backed")
            obj_p256 = stage / "ble-hci-read-p256.o"
            p256_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_p256),
            ]
            with (stage / "ble-hci-read-p256-compile.log").open("w") as log:
                subprocess.run(p256_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            p256_link_dir = stage / "ble-hci-read-p256-linked"
            p256_link_dir.mkdir()
            p256_script = p256_link_dir / "layout.ld"
            p256_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciLeReadLocalP256PubKey) } /DISCARD/ : { *(*) } }\n")
            p256_elf = p256_link_dir / "provider.elf"
            p256_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
            }
            p256_link_command = [
                "arm-none-eabi-ld", "-T", str(p256_script),
                "-o", str(p256_elf), str(obj_p256),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in p256_bindings.items()),
            ]
            with (p256_link_dir / "link.log").open("w") as log:
                subprocess.run(p256_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            p256_output = p256_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={p256_output}", str(p256_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            p256_body = p256_output.read_bytes()
            if (len(p256_body) != BLE_HCI_READ_P256_CODE_SIZE or
                    struct.unpack_from("<H", p256_body, 0)[0] != 0xB508 or
                    struct.unpack_from("<H", p256_body, len(p256_body) - 2)[0] != 0xBD08):
                raise ValueError("BLE HCI P256 read compiled layout changed")
            image[offset:offset + len(p256_body)] = p256_body
            providers.append((offset, len(p256_body)))
            (stage / "ble-hci-read-p256-provider.bin").write_bytes(p256_body)
            ble_hci_read_p256_receipt = {
                "symbol": "HciLeReadLocalP256PubKey", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(p256_body),
                "stock_span_bytes": BLE_HCI_READ_P256_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_READ_P256_STOCK_SIZE]),
                "source_region_sha256": digest(p256_body),
                "stock_bindings": {key: hex(value) for key, value in p256_bindings.items()},
                "compile_command": p256_compile_command,
                "link_command": p256_link_command,
            }
        ble_hci_read_max_data_len_receipt = None
        if with_ble_hci_read_max_data_len:
            address = BLE_HCI_READ_MAX_DATA_LEN_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_READ_MAX_DATA_LEN_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI maximum data length read is not stock-backed")
            obj_max_data_len = stage / "ble-hci-read-max_data_len.o"
            max_data_len_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_max_data_len),
            ]
            with (stage / "ble-hci-read-max_data_len-compile.log").open("w") as log:
                subprocess.run(max_data_len_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            max_data_len_link_dir = stage / "ble-hci-read-max_data_len-linked"
            max_data_len_link_dir.mkdir()
            max_data_len_script = max_data_len_link_dir / "layout.ld"
            max_data_len_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciLeReadMaxDataLen) } /DISCARD/ : { *(*) } }\n")
            max_data_len_elf = max_data_len_link_dir / "provider.elf"
            max_data_len_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
            }
            max_data_len_link_command = [
                "arm-none-eabi-ld", "-T", str(max_data_len_script),
                "-o", str(max_data_len_elf), str(obj_max_data_len),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in max_data_len_bindings.items()),
            ]
            with (max_data_len_link_dir / "link.log").open("w") as log:
                subprocess.run(max_data_len_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            max_data_len_output = max_data_len_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={max_data_len_output}", str(max_data_len_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            max_data_len_body = max_data_len_output.read_bytes()
            if (len(max_data_len_body) != BLE_HCI_READ_MAX_DATA_LEN_CODE_SIZE or
                    struct.unpack_from("<H", max_data_len_body, 0)[0] != 0xB508 or
                    struct.unpack_from("<H", max_data_len_body, len(max_data_len_body) - 2)[0] != 0xBD08):
                raise ValueError("BLE HCI maximum data length read compiled layout changed")
            image[offset:offset + len(max_data_len_body)] = max_data_len_body
            providers.append((offset, len(max_data_len_body)))
            (stage / "ble-hci-read-max_data_len-provider.bin").write_bytes(max_data_len_body)
            ble_hci_read_max_data_len_receipt = {
                "symbol": "HciLeReadMaxDataLen", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(max_data_len_body),
                "stock_span_bytes": BLE_HCI_READ_MAX_DATA_LEN_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_READ_MAX_DATA_LEN_STOCK_SIZE]),
                "source_region_sha256": digest(max_data_len_body),
                "stock_bindings": {key: hex(value) for key, value in max_data_len_bindings.items()},
                "compile_command": max_data_len_compile_command,
                "link_command": max_data_len_link_command,
            }
        ble_hci_le_encrypt_receipt = None
        if with_ble_hci_le_encrypt:
            address = BLE_HCI_LE_ENCRYPT_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_LE_ENCRYPT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI encrypt is not stock-backed")
            obj_encrypt = stage / "ble-hci-le-encrypt.o"
            encrypt_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_encrypt),
            ]
            with (stage / "ble-hci-le-encrypt-compile.log").open("w") as log:
                subprocess.run(encrypt_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            encrypt_link_dir = stage / "ble-hci-le-encrypt-linked"
            encrypt_link_dir.mkdir()
            encrypt_script = encrypt_link_dir / "layout.ld"
            encrypt_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciLeEncryptCmd) } /DISCARD/ : { *(*) } }\n")
            encrypt_elf = encrypt_link_dir / "provider.elf"
            encrypt_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                "memcpy": 0x439BE4,
            }
            encrypt_link_command = [
                "arm-none-eabi-ld", "-T", str(encrypt_script),
                "-o", str(encrypt_elf), str(obj_encrypt),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in encrypt_bindings.items()),
            ]
            with (encrypt_link_dir / "link.log").open("w") as log:
                subprocess.run(encrypt_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            encrypt_output = encrypt_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={encrypt_output}", str(encrypt_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            encrypt_body = encrypt_output.read_bytes()
            if (len(encrypt_body) != BLE_HCI_LE_ENCRYPT_CODE_SIZE or
                    struct.unpack_from("<H", encrypt_body, 0)[0] != 0xB570 or
                    struct.unpack_from("<H", encrypt_body, len(encrypt_body) - 2)[0] != 0xBD70):
                raise ValueError("BLE HCI encrypt compiled layout changed")
            image[offset:offset + len(encrypt_body)] = encrypt_body
            providers.append((offset, len(encrypt_body)))
            (stage / "ble-hci-le-encrypt-provider.bin").write_bytes(encrypt_body)
            ble_hci_le_encrypt_receipt = {
                "symbol": "HciLeEncryptCmd", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(encrypt_body),
                "stock_span_bytes": BLE_HCI_LE_ENCRYPT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_LE_ENCRYPT_STOCK_SIZE]),
                "source_region_sha256": digest(encrypt_body),
                "stock_bindings": {key: hex(value) for key, value in encrypt_bindings.items()},
                "compile_command": encrypt_compile_command,
                "link_command": encrypt_link_command,
            }
        ble_hci_noarg_read_receipts = []
        if with_ble_hci_noarg_reads:
            obj_noarg = stage / "ble-hci-noarg-reads.o"
            noarg_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_noarg),
            ]
            with (stage / "ble-hci-noarg-reads-compile.log").open("w") as log:
                subprocess.run(noarg_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            noarg_link_dir = stage / "ble-hci-noarg-reads-linked"
            noarg_link_dir.mkdir()
            noarg_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
            }
            for symbol, address, opcode in BLE_HCI_NOARG_READS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + 26 <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                name = symbol.lower()
                link_dir = noarg_link_dir / name
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                    str(obj_noarg),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in noarg_bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != 20 or
                        struct.unpack_from("<H", body, 0)[0] != 0xB508 or
                        struct.unpack_from("<H", body, 18)[0] != 0xBD08):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-{name}-provider.bin").write_bytes(body)
                ble_hci_noarg_read_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "opcode": hex(opcode),
                    "bytes": len(body), "stock_span_bytes": 26,
                    "stock_sha256": digest(stock[offset:offset + 26]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in noarg_bindings.items()},
                    "compile_command": noarg_compile_command,
                    "link_command": link_command,
                })
        ble_hci_ltk_response_receipts = []
        if with_ble_hci_ltk_responses:
            obj_ltk = stage / "ble-hci-ltk-responses.o"
            ltk_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_ltk),
            ]
            with (stage / "ble-hci-ltk-responses-compile.log").open("w") as log:
                subprocess.run(ltk_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            ltk_link_dir = stage / "ble-hci-ltk-responses-linked"
            ltk_link_dir.mkdir()
            ltk_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                "memcpy": 0x439BE4,
            }
            for symbol, address, opcode, code_size, stock_size, first, last in BLE_HCI_LTK_RESPONSES:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                name = symbol.lower()
                link_dir = ltk_link_dir / name
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                    str(obj_ltk),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in ltk_bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-{name}-provider.bin").write_bytes(body)
                ble_hci_ltk_response_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "opcode": hex(opcode),
                    "bytes": len(body), "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in ltk_bindings.items()},
                    "compile_command": ltk_compile_command,
                    "link_command": link_command,
                })
        ble_hci_read_remote_feat_receipt = None
        if with_ble_hci_read_remote_feat:
            address = BLE_HCI_READ_REMOTE_FEAT_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_READ_REMOTE_FEAT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI remote feature read is not stock-backed")
            obj_feat = stage / "ble-hci-read-remote-feat.o"
            feat_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_feat),
            ]
            with (stage / "ble-hci-read-remote-feat-compile.log").open("w") as log:
                subprocess.run(feat_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            feat_link_dir = stage / "ble-hci-read-remote-feat-linked"
            feat_link_dir.mkdir()
            feat_script = feat_link_dir / "layout.ld"
            feat_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciLeReadRemoteFeatCmd) } /DISCARD/ : { *(*) } }\n")
            feat_elf = feat_link_dir / "provider.elf"
            feat_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
            }
            feat_link_command = [
                "arm-none-eabi-ld", "-T", str(feat_script),
                "-o", str(feat_elf), str(obj_feat),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in feat_bindings.items()),
            ]
            with (feat_link_dir / "link.log").open("w") as log:
                subprocess.run(feat_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            feat_output = feat_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={feat_output}", str(feat_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            feat_body = feat_output.read_bytes()
            if (len(feat_body) != BLE_HCI_READ_REMOTE_FEAT_CODE_SIZE or
                    struct.unpack_from("<H", feat_body, 0)[0] != 0xB510 or
                    struct.unpack_from("<H", feat_body, len(feat_body) - 2)[0] != 0xBD10):
                raise ValueError("BLE HCI remote feature read compiled layout changed")
            image[offset:offset + len(feat_body)] = feat_body
            providers.append((offset, len(feat_body)))
            (stage / "ble-hci-read-remote-feat-provider.bin").write_bytes(feat_body)
            ble_hci_read_remote_feat_receipt = {
                "symbol": "HciLeReadRemoteFeatCmd", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(feat_body),
                "stock_span_bytes": BLE_HCI_READ_REMOTE_FEAT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_READ_REMOTE_FEAT_STOCK_SIZE]),
                "source_region_sha256": digest(feat_body),
                "stock_bindings": {key: hex(value) for key, value in feat_bindings.items()},
                "compile_command": feat_compile_command,
                "link_command": feat_link_command,
            }
        ble_hci_set_adv_enable_receipt = None
        if with_ble_hci_set_adv_enable:
            address = BLE_HCI_SET_ADV_ENABLE_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_SET_ADV_ENABLE_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI advertising enable is not stock-backed")
            obj_adv = stage / "ble-hci-set-adv-enable.o"
            adv_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_adv),
            ]
            with (stage / "ble-hci-set-adv-enable-compile.log").open("w") as log:
                subprocess.run(adv_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            adv_link_dir = stage / "ble-hci-set-adv-enable-linked"
            adv_link_dir.mkdir()
            adv_script = adv_link_dir / "layout.ld"
            adv_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciLeSetAdvEnableCmd) } /DISCARD/ : { *(*) } }\n")
            adv_elf = adv_link_dir / "provider.elf"
            adv_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
            }
            adv_link_command = [
                "arm-none-eabi-ld", "-T", str(adv_script),
                "-o", str(adv_elf), str(obj_adv),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in adv_bindings.items()),
            ]
            with (adv_link_dir / "link.log").open("w") as log:
                subprocess.run(adv_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            adv_output = adv_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={adv_output}", str(adv_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            adv_body = adv_output.read_bytes()
            if (len(adv_body) != BLE_HCI_SET_ADV_ENABLE_CODE_SIZE or
                    struct.unpack_from("<H", adv_body, 0)[0] != 0xB510 or
                    struct.unpack_from("<H", adv_body, len(adv_body) - 2)[0] != 0xBD10):
                raise ValueError("BLE HCI advertising enable compiled layout changed")
            image[offset:offset + len(adv_body)] = adv_body
            providers.append((offset, len(adv_body)))
            (stage / "ble-hci-set-adv-enable-provider.bin").write_bytes(adv_body)
            ble_hci_set_adv_enable_receipt = {
                "symbol": "HciLeSetAdvEnableCmd", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(adv_body),
                "stock_span_bytes": BLE_HCI_SET_ADV_ENABLE_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_SET_ADV_ENABLE_STOCK_SIZE]),
                "source_region_sha256": digest(adv_body),
                "stock_bindings": {key: hex(value) for key, value in adv_bindings.items()},
                "compile_command": adv_compile_command,
                "link_command": adv_link_command,
            }
        ble_hci_set_adv_data_receipt = None
        if with_ble_hci_set_adv_data:
            address = BLE_HCI_SET_ADV_DATA_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_SET_ADV_DATA_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI advertising data is not stock-backed")
            obj_data = stage / "ble-hci-set-adv-data.o"
            data_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_data),
            ]
            with (stage / "ble-hci-set-adv-data-compile.log").open("w") as log:
                subprocess.run(data_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            data_link_dir = stage / "ble-hci-set-adv-data-linked"
            data_link_dir.mkdir()
            data_script = data_link_dir / "layout.ld"
            data_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciLeSetAdvDataCmd) } /DISCARD/ : { *(*) } }\n")
            data_elf = data_link_dir / "provider.elf"
            data_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                "memcpy": 0x439BE4,
            }
            data_link_command = [
                "arm-none-eabi-ld", "-T", str(data_script),
                "-o", str(data_elf), str(obj_data),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in data_bindings.items()),
            ]
            with (data_link_dir / "link.log").open("w") as log:
                subprocess.run(data_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            data_output = data_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={data_output}", str(data_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            data_body = data_output.read_bytes()
            if (len(data_body) != BLE_HCI_SET_ADV_DATA_CODE_SIZE or
                    struct.unpack_from("<H", data_body, 0)[0] != 0xB5F8 or
                    struct.unpack_from("<H", data_body, len(data_body) - 2)[0] != 0xE7F5):
                raise ValueError("BLE HCI advertising data compiled layout changed")
            image[offset:offset + len(data_body)] = data_body
            providers.append((offset, len(data_body)))
            (stage / "ble-hci-set-adv-data-provider.bin").write_bytes(data_body)
            ble_hci_set_adv_data_receipt = {
                "symbol": "HciLeSetAdvDataCmd", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(data_body),
                "stock_span_bytes": BLE_HCI_SET_ADV_DATA_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_SET_ADV_DATA_STOCK_SIZE]),
                "source_region_sha256": digest(data_body),
                "stock_bindings": {key: hex(value) for key, value in data_bindings.items()},
                "compile_command": data_compile_command,
                "link_command": data_link_command,
            }
        ble_hci_set_adv_param_receipt = None
        if with_ble_hci_set_adv_param:
            address = BLE_HCI_SET_ADV_PARAM_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_SET_ADV_PARAM_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI advertising parameters are not stock-backed")
            obj_param = stage / "ble-hci-set-adv-param.o"
            param_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_param),
            ]
            with (stage / "ble-hci-set-adv-param-compile.log").open("w") as log:
                subprocess.run(param_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            param_link_dir = stage / "ble-hci-set-adv-param-linked"
            param_link_dir.mkdir()
            param_script = param_link_dir / "layout.ld"
            param_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciLeSetAdvParamCmd) } /DISCARD/ : { *(*) } }\n")
            param_elf = param_link_dir / "provider.elf"
            param_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                "BdaToBstream": 0x4D293C,
                "BdaClr": 0x4D2960,
            }
            param_link_command = [
                "arm-none-eabi-ld", "-T", str(param_script),
                "-o", str(param_elf), str(obj_param),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in param_bindings.items()),
            ]
            with (param_link_dir / "link.log").open("w") as log:
                subprocess.run(param_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            param_output = param_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={param_output}", str(param_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            param_body = param_output.read_bytes()
            if (len(param_body) != BLE_HCI_SET_ADV_PARAM_CODE_SIZE or
                    struct.unpack_from("<H", param_body, 0)[0] != 0xE92D or
                    struct.unpack_from("<H", param_body, len(param_body) - 2)[0] != 0xE7F1):
                raise ValueError("BLE HCI advertising parameters compiled layout changed")
            image[offset:offset + len(param_body)] = param_body
            providers.append((offset, len(param_body)))
            (stage / "ble-hci-set-adv-param-provider.bin").write_bytes(param_body)
            ble_hci_set_adv_param_receipt = {
                "symbol": "HciLeSetAdvParamCmd", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(param_body),
                "stock_span_bytes": BLE_HCI_SET_ADV_PARAM_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_SET_ADV_PARAM_STOCK_SIZE]),
                "source_region_sha256": digest(param_body),
                "stock_bindings": {key: hex(value) for key, value in param_bindings.items()},
                "compile_command": param_compile_command,
                "link_command": param_link_command,
            }
        ble_hci_set_event_mask_receipt = None
        if with_ble_hci_set_event_mask:
            address = BLE_HCI_SET_EVENT_MASK_ADDRESS
            offset = WRAPPER_SIZE + address - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + BLE_HCI_SET_EVENT_MASK_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("BLE HCI event mask is not stock-backed")
            obj_mask = stage / "ble-hci-set-event-mask.o"
            mask_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_mask),
            ]
            with (stage / "ble-hci-set-event-mask-compile.log").open("w") as log:
                subprocess.run(mask_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            mask_link_dir = stage / "ble-hci-set-event-mask-linked"
            mask_link_dir.mkdir()
            mask_script = mask_link_dir / "layout.ld"
            mask_script.write_text(
                f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                "{ *(.text.HciLeSetEventMaskCmd) } /DISCARD/ : { *(*) } }\n")
            mask_elf = mask_link_dir / "provider.elf"
            mask_bindings = {
                "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                "memcpy": 0x439BE4,
            }
            mask_link_command = [
                "arm-none-eabi-ld", "-T", str(mask_script),
                "-o", str(mask_elf), str(obj_mask),
                *(f"--defsym={symbol}=0x{value:x}"
                  for symbol, value in mask_bindings.items()),
            ]
            with (mask_link_dir / "link.log").open("w") as log:
                subprocess.run(mask_link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            mask_output = mask_link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={mask_output}", str(mask_elf)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            mask_body = mask_output.read_bytes()
            if (len(mask_body) != BLE_HCI_SET_EVENT_MASK_CODE_SIZE or
                    struct.unpack_from("<H", mask_body, 0)[0] != 0xB538 or
                    struct.unpack_from("<H", mask_body, len(mask_body) - 2)[0] != 0xBD38):
                raise ValueError("BLE HCI event mask compiled layout changed")
            image[offset:offset + len(mask_body)] = mask_body
            providers.append((offset, len(mask_body)))
            (stage / "ble-hci-set-event-mask-provider.bin").write_bytes(mask_body)
            ble_hci_set_event_mask_receipt = {
                "symbol": "HciLeSetEventMaskCmd", "source": str(BLE_HCI_CMD_INIT_SOURCE),
                "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                "address": hex(address), "bytes": len(mask_body),
                "stock_span_bytes": BLE_HCI_SET_EVENT_MASK_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + BLE_HCI_SET_EVENT_MASK_STOCK_SIZE]),
                "source_region_sha256": digest(mask_body),
                "stock_bindings": {key: hex(value) for key, value in mask_bindings.items()},
                "compile_command": mask_compile_command,
                "link_command": mask_link_command,
            }
        ble_hci_rand_scan_receipts = []
        if with_ble_hci_rand_scan:
            obj_rand_scan = stage / "ble-hci-rand-scan.o"
            rand_scan_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_rand_scan),
            ]
            with (stage / "ble-hci-rand-scan-compile.log").open("w") as log:
                subprocess.run(rand_scan_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_RAND_SCAN_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_rand_scan),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-{name}-provider.bin").write_bytes(body)
                ble_hci_rand_scan_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": rand_scan_compile_command,
                    "link_command": link_command,
                })
        ble_hci_scan_data_receipts = []
        if with_ble_hci_scan_data:
            obj_scan_data = stage / "ble-hci-scan-data.o"
            scan_data_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_scan_data),
            ]
            with (stage / "ble-hci-scan-data-compile.log").open("w") as log:
                subprocess.run(scan_data_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_SCAN_DATA_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_scan_data),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-{name}-provider.bin").write_bytes(body)
                ble_hci_scan_data_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": scan_data_compile_command,
                    "link_command": link_command,
                })
        ble_hci_encrypt_classic_receipts = []
        if with_ble_hci_encrypt_classic:
            obj_encrypt_classic = stage / "ble-hci-encrypt-classic.o"
            encrypt_classic_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_encrypt_classic),
            ]
            with (stage / "ble-hci-encrypt-classic-compile.log").open("w") as log:
                subprocess.run(encrypt_classic_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_ENCRYPT_CLASSIC_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_encrypt_classic),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-{name}-provider.bin").write_bytes(body)
                ble_hci_encrypt_classic_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": encrypt_classic_compile_command,
                    "link_command": link_command,
                })
        ble_hci_rssi_receipts = []
        if with_ble_hci_rssi:
            obj_rssi = stage / "ble-hci-rssi.o"
            rssi_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_rssi),
            ]
            with (stage / "ble-hci-rssi-compile.log").open("w") as log:
                subprocess.run(rssi_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_RSSI_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_rssi),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-{name}-provider.bin").write_bytes(body)
                ble_hci_rssi_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": rssi_compile_command,
                    "link_command": link_command,
                })
        ble_hci_event_masks_receipts = []
        if with_ble_hci_event_masks:
            obj_event_masks = stage / "ble-hci-event-masks.o"
            event_masks_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_event_masks),
            ]
            with (stage / "ble-hci-event-masks-compile.log").open("w") as log:
                subprocess.run(event_masks_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_EVENT_MASK_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-classic-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_event_masks),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-classic-{name}-provider.bin").write_bytes(body)
                ble_hci_event_masks_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": event_masks_compile_command,
                    "link_command": link_command,
                })
        ble_hci_auth_timeout_receipts = []
        if with_ble_hci_auth_timeout:
            obj_auth_timeout = stage / "ble-hci-auth-timeout.o"
            auth_timeout_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_auth_timeout),
            ]
            with (stage / "ble-hci-auth-timeout-compile.log").open("w") as log:
                subprocess.run(auth_timeout_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_AUTH_TIMEOUT_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-classic-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_auth_timeout),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-classic-{name}-provider.bin").write_bytes(body)
                ble_hci_auth_timeout_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": auth_timeout_compile_command,
                    "link_command": link_command,
                })
        ble_hci_resolving_list_receipts = []
        if with_ble_hci_resolving_list:
            obj_resolving_list = stage / "ble-hci-resolving-list.o"
            resolving_list_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_resolving_list),
            ]
            with (stage / "ble-hci-resolving-list-compile.log").open("w") as log:
                subprocess.run(resolving_list_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_RESOLVING_LIST_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-classic-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if symbol != "HciLeClearResolvingList":
                    bindings["BdaToBstream"] = 0x4D293C
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_resolving_list),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-classic-{name}-provider.bin").write_bytes(body)
                ble_hci_resolving_list_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": resolving_list_compile_command,
                    "link_command": link_command,
                })
        ble_hci_resolving_controls_receipts = []
        if with_ble_hci_resolving_controls:
            obj_resolving_controls = stage / "ble-hci-resolving-controls.o"
            resolving_controls_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_resolving_controls),
            ]
            with (stage / "ble-hci-resolving-controls-compile.log").open("w") as log:
                subprocess.run(resolving_controls_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_RESOLVING_CONTROL_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-classic-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if symbol == "HciLeSetPrivacyModeCmd":
                    bindings["BdaToBstream"] = 0x4D293C
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_resolving_controls),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-classic-{name}-provider.bin").write_bytes(body)
                ble_hci_resolving_controls_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": resolving_controls_compile_command,
                    "link_command": link_command,
                })
        ble_hci_vendor_cmd_receipts = []
        if with_ble_hci_vendor_cmd:
            obj_vendor_cmd = stage / "ble-hci-vendor-cmd.o"
            vendor_cmd_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_vendor_cmd),
            ]
            with (stage / "ble-hci-vendor-cmd-compile.log").open("w") as log:
                subprocess.run(vendor_cmd_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_VENDOR_CMD_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-classic-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_vendor_cmd),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-classic-{name}-provider.bin").write_bytes(body)
                ble_hci_vendor_cmd_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": vendor_cmd_compile_command,
                    "link_command": link_command,
                })
        ble_hci_peer_sca_receipts = []
        if with_ble_hci_peer_sca:
            obj_peer_sca = stage / "ble-hci-peer-sca.o"
            peer_sca_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-Os",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_HCI_CMD_INIT_SOURCE), "-o", str(obj_peer_sca),
            ]
            with (stage / "ble-hci-peer-sca-compile.log").open("w") as log:
                subprocess.run(peer_sca_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in BLE_HCI_PEER_SCA_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-classic-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "hciCmdAlloc": BLE_HCI_CMD_ALLOC_ADDRESS,
                    "hciCmdSend": BLE_HCI_CMD_SEND_ADDRESS,
                }
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_peer_sca),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-classic-{name}-provider.bin").write_bytes(body)
                ble_hci_peer_sca_receipts.append({
                    "symbol": symbol, "source": str(BLE_HCI_CMD_INIT_SOURCE),
                    "source_sha256": digest((ROOT / BLE_HCI_CMD_INIT_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": peer_sca_compile_command,
                    "link_command": link_command,
                })
        ble_slave_features_receipts = []
        ble_slave_sec_req_receipts = []
        ble_slave_ltk_rsp_receipts = []
        if with_ble_slave_features or with_ble_slave_sec_req or with_ble_slave_ltk_rsp:
            obj_slave_features = stage / "ble-slave-features.o"
            slave_features_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-O1",
                "-fno-optimize-sibling-calls", "-ffunction-sections", "-fdata-sections",
                "-fno-asynchronous-unwind-tables",
                "-I", str(ROOT / "g2/src/apollo-main/include"), "-c",
                str(ROOT / BLE_SLAVE_FEATURES_SOURCE), "-o", str(obj_slave_features),
            ]
            with (stage / "ble-slave-features-compile.log").open("w") as log:
                subprocess.run(slave_features_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            selected_slave_providers = []
            if with_ble_slave_features:
                selected_slave_providers.extend(BLE_SLAVE_FEATURES_PROVIDERS)
            if with_ble_slave_sec_req:
                selected_slave_providers.extend(BLE_SLAVE_SEC_REQ_PROVIDERS)
            if with_ble_slave_ltk_rsp:
                selected_slave_providers.extend(BLE_SLAVE_LTK_RSP_PROVIDERS)
            for name, symbol, address, code_size, stock_size, first, last, uses_memcpy in selected_slave_providers:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"BLE HCI {symbol} is not stock-backed")
                link_dir = stage / f"ble-hci-classic-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                bindings = {
                    "WsfMsgAlloc": 0x4BF99E,
                    "SmpDmMsgSend": 0x537BD6,
                }
                if name == "slave-ltk-rsp":
                    bindings.update({
                        "Calc128Cpy": 0x542A44,
                        "WsfMsgSend": 0x4BF9BA,
                        "audio_ble_dm_handler_state": 0x20073B78,
                    })
                if uses_memcpy:
                    bindings["memcpy"] = 0x439BE4
                link_command = [
                    "arm-none-eabi-ld", "-T", str(script),
                    "-o", str(linked), str(obj_slave_features),
                    *(f"--defsym={key}=0x{value:x}"
                      for key, value in bindings.items()),
                ]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"BLE HCI {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"ble-hci-classic-{name}-provider.bin").write_bytes(body)
                slave_receipt = {
                    "symbol": symbol, "source": str(BLE_SLAVE_FEATURES_SOURCE),
                    "source_sha256": digest((ROOT / BLE_SLAVE_FEATURES_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {key: hex(value) for key, value in bindings.items()},
                    "compile_command": slave_features_compile_command,
                    "link_command": link_command,
                }
                (ble_slave_ltk_rsp_receipts if name == "slave-ltk-rsp" else
                 ble_slave_sec_req_receipts if name == "slave-sec-req" else
                 ble_slave_features_receipts).append(slave_receipt)
        atts_ccc_accessor_receipts = []
        atts_ccc_enabled_receipts = []
        if with_atts_ccc_accessors or with_atts_ccc_enabled:
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            accessor_units = [unit for unit in source_manifest["units"]
                              if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            if len(accessor_units) != 1:
                raise ValueError("Cordio ATT CCC source unit changed")
            accessor_unit = accessor_units[0]
            accessor_profile = [flag.replace("{root}", str(ROOT))
                                for flag in source_manifest["profiles"][accessor_unit["profile"]]]
            obj_ccc_accessors = stage / "atts-ccc-accessors.o"
            ccc_compile_command = [
                "clang", *accessor_profile, *accessor_unit.get("flags", []),
                "-c", str(ROOT / ATTS_CCC_ACCESSOR_SOURCE),
                "-o", str(obj_ccc_accessors),
            ]
            with (stage / "atts-ccc-accessors-compile.log").open("w") as log:
                subprocess.run(ccc_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            selected_ccc_providers = []
            if with_atts_ccc_accessors:
                selected_ccc_providers.extend(ATTS_CCC_ACCESSOR_PROVIDERS)
            if with_atts_ccc_enabled:
                selected_ccc_providers.extend(ATTS_CCC_ENABLED_PROVIDERS)
            for name, symbol, address, code_size, stock_size, first, last in selected_ccc_providers:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"ATT CCC {symbol} is not stock-backed")
                link_dir = stage / f"atts-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                get_section = (".get 0x52c5f2 : SUBALIGN(2) "
                               "{ *(.text.AttsCccGet) } "
                               if name == "ccc-enabled" else "")
                script.write_text(
                    f"SECTIONS {{ .gettbl 0x52bcea : SUBALIGN(2) "
                    f"{{ *(.text.attsCccGetTbl) }} "
                    f"{get_section}"
                    f".provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} "
                    f".ccc_cb 0x20073b00 : {{ *(.bss.attsCccCb) }} "
                    f"/DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                link_command = ["arm-none-eabi-ld", "-T", str(script),
                                "-o", str(linked), str(obj_ccc_accessors)]
                if name == "ccc-enabled":
                    link_command.append("--defsym=DmConnSecLevel=0x4b71b2")
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"ATT CCC {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"atts-{name}-provider.bin").write_bytes(body)
                ccc_receipt = {
                    "symbol": symbol, "source": str(ATTS_CCC_ACCESSOR_SOURCE),
                    "source_sha256": digest((ROOT / ATTS_CCC_ACCESSOR_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_dependencies": {"attsCccGetTbl": "0x52bcea",
                                           "attsCccCb": "0x20073b00"},
                    "compile_command": ccc_compile_command,
                    "link_command": link_command,
                }
                (atts_ccc_enabled_receipts if name == "ccc-enabled" else
                 atts_ccc_accessor_receipts).append(ccc_receipt)
        atts_sign_accessor_receipts = []
        if with_atts_sign_accessors:
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            sign_units = [unit for unit in source_manifest["units"]
                          if unit["source"] == str(ATTS_SIGN_ACCESSOR_SOURCE)]
            if len(sign_units) != 1 or sign_units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("ATT sign accessor source unit changed")
            obj_sign_accessors = stage / "atts-sign-accessors.o"
            sign_compile_command = [
                "arm-none-eabi-gcc", "-mcpu=cortex-m55+nomve", "-mthumb",
                "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-std=c11",
                "-ffreestanding", "-fwrapv", "-fno-builtin", "-O1",
                "-fno-optimize-sibling-calls", "-ffunction-sections",
                "-fdata-sections", "-fno-asynchronous-unwind-tables", "-c",
                str(ROOT / ATTS_SIGN_ACCESSOR_SOURCE), "-o", str(obj_sign_accessors),
            ]
            with (stage / "atts-sign-accessors-compile.log").open("w") as log:
                subprocess.run(sign_compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, symbol, address, code_size, stock_size, first, last in ATTS_SIGN_ACCESSOR_PROVIDERS:
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + stock_size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"ATT sign {symbol} is not stock-backed")
                link_dir = stage / f"atts-sign-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                link_command = ["arm-none-eabi-ld", "-T", str(script),
                                "-o", str(linked), str(obj_sign_accessors),
                                "--defsym=attsSignCcbByConnId=0x52da58"]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != code_size or
                        struct.unpack_from("<H", body, 0)[0] != first or
                        struct.unpack_from("<H", body, len(body) - 2)[0] != last):
                    raise ValueError(f"ATT sign {symbol} compiled layout changed")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                (stage / f"atts-sign-{name}-provider.bin").write_bytes(body)
                atts_sign_accessor_receipts.append({
                    "symbol": symbol, "source": str(ATTS_SIGN_ACCESSOR_SOURCE),
                    "source_sha256": digest((ROOT / ATTS_SIGN_ACCESSOR_SOURCE).read_bytes()),
                    "address": hex(address), "bytes": len(body),
                    "stock_span_bytes": stock_size,
                    "stock_sha256": digest(stock[offset:offset + stock_size]),
                    "source_region_sha256": digest(body),
                    "stock_bindings": {"attsSignCcbByConnId": "0x52da58"},
                    "compile_command": sign_compile_command,
                    "link_command": link_command,
                })
        atts_sign_lookup_receipt = None
        if with_atts_sign_lookup:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_SIGN_LOOKUP_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_SIGN_LOOKUP_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT signing lookup source ownership changed")
            lookup_dir = stage / "atts-sign-lookup"
            lookup_dir.mkdir()
            gen = lookup_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            unit = units[0]
            ctx = {"root": str(ROOT), "out": str(lookup_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, unit, ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT signing lookup optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = lookup_dir / "atts-sign.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (lookup_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = lookup_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52da58 : SUBALIGN(2) { *(.text.attsSignCcbByConnId) } "
                ".strings 0x700000 : { *(.rodata.str1.1) } "
                ".sign_cb 0x2007335c : { *(.bss.attsSignCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = lookup_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj),
                            "--defsym=audio_ble_hci_vendor_log_enabled_4c9c50=0x4c9c50",
                            "--defsym=audio_l2c_strncmp=0x44b610",
                            "--defsym=platform_log_flags=0x43d0ce",
                            "--defsym=WsfTrace=0x52a63c",
                            "--defsym=audio_log_extended=0x43d574"]
            with (lookup_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            output_bin = lookup_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={output_bin}", str(linked)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            body = bytearray(output_bin.read_bytes())
            if len(body) != 288 or body[:2] != b"\x1f\xb5":
                raise ValueError("ATT signing lookup compiled layout changed")
            literal_offsets = (0x100, 0x104, 0x108, 0x10C, 0x110, 0x114, 0x118, 0x11C)
            for offset in literal_offsets:
                pointer = struct.unpack_from("<I", body, offset)[0]
                rodata_offset = pointer - 0x700000
                if rodata_offset not in ATTS_SIGN_LOOKUP_LITERAL_ADDRESSES:
                    raise ValueError(f"ATT signing lookup literal changed: {pointer:#x}")
                struct.pack_into("<I", body, offset,
                                 ATTS_SIGN_LOOKUP_LITERAL_ADDRESSES[rodata_offset])
            offset = WRAPPER_SIZE + ATTS_SIGN_LOOKUP_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_SIGN_LOOKUP_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT signing lookup is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (lookup_dir / "provider-rebased.bin").write_bytes(body)
            atts_sign_lookup_receipt = {
                "symbol": "attsSignCcbByConnId", "source": str(unit["origin"]),
                "source_sha256": digest((ROOT / unit["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_SIGN_LOOKUP_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_SIGN_LOOKUP_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_SIGN_LOOKUP_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsSignCb": "0x2007335c"},
                "compile_command": compile_command, "link_command": link_command,
            }
        em9305_interrupt_receipts = []
        if with_em9305_interrupts:
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            for name, source_name, symbol, address, mode in EM9305_INTERRUPT_PROVIDERS:
                units = [unit for unit in source_manifest["units"]
                         if unit["source"] == source_name]
                if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                    raise ValueError(f"EM9305 {name} source unit changed")
                source = ROOT / source_name
                obj = stage / f"em9305-interrupt-{name}.o"
                flags = [flag.format(root=ROOT) for flag in
                         source_manifest["profiles"]["g2-apollo-main-1"]]
                if flags.count("-O2") != 1:
                    raise ValueError("EM9305 interrupt optimization profile changed")
                flags[flags.index("-O2")] = "-Oz"
                compile_command = ["/usr/bin/clang", *flags, "-c", str(source),
                                   "-o", str(obj)]
                with (stage / f"em9305-interrupt-{name}-compile.log").open("w") as log:
                    subprocess.run(compile_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                link_dir = stage / f"em9305-interrupt-{name}-linked"
                link_dir.mkdir()
                script = link_dir / "layout.ld"
                script.write_text(
                    f"SECTIONS {{ .provider 0x{address:x} : SUBALIGN(2) "
                    f"{{ *(.text.{symbol}) }} /DISCARD/ : {{ *(*) }} }}\n")
                linked = link_dir / "provider.elf"
                link_command = ["arm-none-eabi-ld", "-T", str(script),
                                "-o", str(linked), str(obj),
                                "--defsym=audio_ble_hci_radio_pin_mask_4810b0=0x4810b0"]
                with (link_dir / "link.log").open("w") as log:
                    subprocess.run(link_command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                output_bin = link_dir / "provider.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".provider={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                body = output_bin.read_bytes()
                if (len(body) != 18 or body[:2] != b"\xe0\xb5" or
                        body[-2:] != b"\x8c\xbd"):
                    raise ValueError(f"EM9305 {name} compiled layout changed")
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + 18 <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"EM9305 {name} is not stock-backed")
                image[offset:offset + 18] = body
                providers.append((offset, 18))
                (stage / f"em9305-interrupt-{name}-provider.bin").write_bytes(body)
                em9305_interrupt_receipts.append({
                    "symbol": symbol, "stock_symbol": f"am_devices_em9305_{name}_interrupt",
                    "source": source_name, "source_sha256": digest(source.read_bytes()),
                    "address": hex(address), "bytes": 18,
                    "stock_sha256": digest(stock[offset:offset + 18]),
                    "source_region_sha256": digest(body),
                    "gpio_channel": 0, "gpio_mode": mode, "gpio_pin": 117,
                    "stock_bindings": {"am_hal_gpio_interrupt_control": "0x4810b0"},
                    "compile_command": compile_command, "link_command": link_command,
                })
        em9305_disable_receipt = None
        if with_em9305_disable:
            source_name = str(EM9305_DISABLE_SOURCE)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == source_name]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("EM9305 disable source unit changed")
            source = ROOT / EM9305_DISABLE_SOURCE
            obj = stage / "em9305-disable.o"
            flags = [flag.format(root=ROOT) for flag in
                     source_manifest["profiles"]["g2-apollo-main-1"]]
            if flags.count("-O2") != 1:
                raise ValueError("EM9305 disable optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            compile_command = ["/usr/bin/clang", *flags, "-c", str(source),
                               "-o", str(obj)]
            with (stage / "em9305-disable-compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            link_dir = stage / "em9305-disable-linked"
            link_dir.mkdir()
            script = link_dir / "layout.ld"
            script.write_text(
                f"SECTIONS {{ .provider 0x{EM9305_DISABLE_ADDRESS:x} : SUBALIGN(2) "
                f"{{ *(.text.{EM9305_DISABLE_SYMBOL}) }} /DISCARD/ : {{ *(*) }} }}\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), "--defsym=g2_gpio_hal_write=0x480fd6",
                            "--defsym=g2_codec_pin_function=0x480f0c"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            output_bin = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={output_bin}", str(linked)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            body = output_bin.read_bytes()
            if len(body) != 22 or body[:2] != b"\x80\xb5":
                raise ValueError("EM9305 disable compiled layout changed")
            offset = WRAPPER_SIZE + EM9305_DISABLE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and offset + 24 <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("EM9305 disable is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "em9305-disable-provider.bin").write_bytes(body)
            em9305_disable_receipt = {
                "symbol": EM9305_DISABLE_SYMBOL,
                "stock_symbol": "am_devices_em9305_disable",
                "source": source_name, "source_sha256": digest(source.read_bytes()),
                "address": hex(EM9305_DISABLE_ADDRESS), "bytes": len(body),
                "stock_span_bytes": 24,
                "stock_sha256": digest(stock[offset:offset + 24]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"am_hal_gpio_state_write": "0x480fd6",
                                   "am_hal_gpio_pinconfig": "0x480f0c",
                                   "pin_mode": 3},
                "compile_command": compile_command, "link_command": link_command,
            }
        atts_csf_hash_status_receipt = None
        if with_atts_csf_hash_status:
            source_name = str(ATTS_CSF_HASH_STATUS_SOURCE)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == source_name]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("ATT CSF hash status source unit changed")
            source = ROOT / ATTS_CSF_HASH_STATUS_SOURCE
            link_dir = stage / "atts-csf-hash-status-linked"
            link_dir.mkdir()
            obj = link_dir / "source.o"
            flags = [flag.format(root=ROOT) for flag in
                     source_manifest["profiles"]["g2-apollo-main-1"]]
            compile_command = ["/usr/bin/clang", *flags,
                               "-Wno-nonportable-include-path", "-include",
                               str(ROOT / "g2/src/apollo-main/include/g2_fw_version.h"),
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            layout = [f".provider 0x{ATTS_CSF_HASH_STATUS_ADDRESS:x} : SUBALIGN(2) "
                      "{ *(.text.attsCsfSetHashUpdateStatus) }"]
            for name, address in ATTS_CSF_HASH_STATUS_RODATA.items():
                layout.append(f".{name} 0x{address:x} : {{ *(.rodata.{name}) }}")
            script.write_text("SECTIONS { " + " ".join(layout) +
                              " /DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj),
                            "--defsym=attsCheckPendDbHashReadRsp=0x534dd8",
                            "--defsym=audio_ble_connection_state_table=0x20073e04",
                            "--defsym=audio_ble_hci_vendor_compare_44b610=0x44b610",
                            "--defsym=audio_ble_trace_level_cell=0x2007502f",
                            "--defsym=audio_ble_wsf_trace=0x52a63c",
                            "--defsym=audio_log_extended=0x43d574",
                            "--defsym=audio_log_flags=0x43d0ce"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            for name, address in ATTS_CSF_HASH_STATUS_RODATA.items():
                output_bin = link_dir / f"{name}.bin"
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".{name}={output_bin}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
                data = output_bin.read_bytes()
                stock_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                if not data or data != stock[stock_offset:stock_offset + len(data)]:
                    raise ValueError(f"ATT CSF hash status stock string changed: {name}")
            output_bin = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={output_bin}", str(linked)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            body = output_bin.read_bytes()
            if len(body) != 486 or body[:2] != b"\xb0\xb5":
                raise ValueError("ATT CSF hash status compiled layout changed")
            offset = WRAPPER_SIZE + ATTS_CSF_HASH_STATUS_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CSF_HASH_STATUS_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CSF hash status is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-csf-hash-status-provider.bin").write_bytes(body)
            atts_csf_hash_status_receipt = {
                "symbol": "attsCsfSetHashUpdateStatus",
                "source": source_name, "source_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CSF_HASH_STATUS_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CSF_HASH_STATUS_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CSF_HASH_STATUS_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_rodata": {name: hex(address) for name, address in
                                 ATTS_CSF_HASH_STATUS_RODATA.items()},
                "stock_bindings": {"attsCsfCb": "0x20073e04",
                                   "trace_level": "0x2007502f",
                                   "attsCheckPendDbHashReadRsp": "0x534dd8"},
                "compile_command": compile_command, "link_command": link_command,
            }
        atts_ccc_init_receipt = None
        if with_atts_ccc_init:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC initializer source ownership changed")
            link_dir = stage / "atts-ccc-init-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC initializer optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccAllocTbl",
                                 "--globalize-symbol=attsCccCback",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccAllocTbl",
                              "--weaken-symbol=attsCccCback",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52c244 : SUBALIGN(2) "
                "{ *(.text.AttsCccInitTable) } "
                ".strings 0x700000 : { *(.rodata.str1.1) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(weakened),
                            "--defsym=audio_ble_hci_vendor_log_enabled_4c9c50=0x4c9c50",
                            "--defsym=audio_l2c_strncmp=0x44b610",
                            "--defsym=platform_log_flags=0x43d0ce",
                            "--defsym=WsfTrace=0x52a63c",
                            "--defsym=audio_log_extended=0x43d574",
                            "--defsym=attsCccAllocTbl=0x52bb8a",
                            "--defsym=attsCccCback=0x52bb64",
                            "--defsym=memset=0x43bb00"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            string_bin = link_dir / "strings.bin"
            output_bin = link_dir / "provider.bin"
            for section, path in ((".strings", string_bin), (".provider", output_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            strings = string_bin.read_bytes()
            body = bytearray(output_bin.read_bytes())
            if len(body) != 336 or body[:2] != b"\x2d\xe9":
                raise ValueError("ATT CCC initializer compiled layout changed")
            for literal_offset in range(0x12C, 0x14C, 4):
                pointer = struct.unpack_from("<I", body, literal_offset)[0]
                string_offset = pointer - 0x700000
                if string_offset not in ATTS_CCC_INIT_LITERAL_ADDRESSES:
                    raise ValueError(f"ATT CCC initializer literal changed: {pointer:#x}")
                address = ATTS_CCC_INIT_LITERAL_ADDRESSES[string_offset]
                value = strings[string_offset:].split(b"\x00", 1)[0] + b"\x00"
                stock_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                if stock[stock_offset:stock_offset + len(value)] != value:
                    raise ValueError(f"ATT CCC initializer stock string changed: {pointer:#x}")
                struct.pack_into("<I", body, literal_offset, address)
            if struct.unpack_from("<I", body, 0x14C)[0] != 0x20073B00:
                raise ValueError("ATT CCC initializer state binding changed")
            offset = WRAPPER_SIZE + ATTS_CCC_INIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CCC_INIT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CCC initializer is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-ccc-init-provider.bin").write_bytes(body)
            atts_ccc_init_receipt = {
                "symbol": "AttsCccInitTable", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CCC_INIT_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CCC_INIT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CCC_INIT_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00",
                                   "attsCccAllocTbl": "0x52bb8a",
                                   "attsCccCback": "0x52bb64"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_clear_receipt = None
        if with_atts_ccc_clear:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC clear source ownership changed")
            link_dir = stage / "atts-ccc-clear-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC clear optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccFreeTbl",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccFreeTbl",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52c3d0 : SUBALIGN(2) "
                "{ *(.text.AttsCccClearTable) } "
                ".strings 0x700000 : { *(.rodata.str1.1) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(weakened),
                            "--defsym=audio_ble_hci_vendor_log_enabled_4c9c50=0x4c9c50",
                            "--defsym=audio_l2c_strncmp=0x44b610",
                            "--defsym=platform_log_flags=0x43d0ce",
                            "--defsym=WsfTrace=0x52a63c",
                            "--defsym=audio_log_extended=0x43d574",
                            "--defsym=attsCccFreeTbl=0x52be34"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            string_bin = link_dir / "strings.bin"
            output_bin = link_dir / "provider.bin"
            for section, path in ((".strings", string_bin), (".provider", output_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            strings = string_bin.read_bytes()
            body = bytearray(output_bin.read_bytes())
            if len(body) != 496 or body[:2] != b"\x1f\xb5":
                raise ValueError("ATT CCC clear compiled layout changed")
            for literal_offset in range(0x1CC, 0x1F0, 4):
                pointer = struct.unpack_from("<I", body, literal_offset)[0]
                string_offset = pointer - 0x700000
                if string_offset not in ATTS_CCC_CLEAR_LITERAL_ADDRESSES:
                    raise ValueError(f"ATT CCC clear literal changed: {pointer:#x}")
                address = ATTS_CCC_CLEAR_LITERAL_ADDRESSES[string_offset]
                value = strings[string_offset:].split(b"\x00", 1)[0] + b"\x00"
                stock_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                if stock[stock_offset:stock_offset + len(value)] != value:
                    raise ValueError(f"ATT CCC clear stock string changed: {pointer:#x}")
                struct.pack_into("<I", body, literal_offset, address)
            offset = WRAPPER_SIZE + ATTS_CCC_CLEAR_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CCC_CLEAR_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CCC clear is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-ccc-clear-provider.bin").write_bytes(body)
            atts_ccc_clear_receipt = {
                "symbol": "AttsCccClearTable", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CCC_CLEAR_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CCC_CLEAR_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CCC_CLEAR_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsCccFreeTbl": "0x52be34"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_free_receipt = None
        if with_atts_ccc_free:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC free source ownership changed")
            link_dir = stage / "atts-ccc-free-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC free optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccFreeTbl",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccFreeTbl",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52be34 : SUBALIGN(2) "
                "{ *(.text.attsCccFreeTbl) } "
                ".strings 0x700000 : { *(.rodata.str1.1) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(weakened),
                            "--defsym=audio_ble_hci_vendor_log_enabled_4c9c50=0x4c9c50",
                            "--defsym=audio_l2c_strncmp=0x44b610",
                            "--defsym=platform_log_flags=0x43d0ce",
                            "--defsym=WsfTrace=0x52a63c",
                            "--defsym=audio_log_extended=0x43d574",
                            "--defsym=WsfBufFree=0x5304d4"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            string_bin = link_dir / "strings.bin"
            output_bin = link_dir / "provider.bin"
            for section, path in ((".strings", string_bin), (".provider", output_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            strings = string_bin.read_bytes()
            body = bytearray(output_bin.read_bytes())
            if len(body) != 284 or body[:2] != b"\xbf\xb5":
                raise ValueError("ATT CCC free compiled layout changed")
            for literal_offset in range(0xFC, 0x11C, 4):
                pointer = struct.unpack_from("<I", body, literal_offset)[0]
                string_offset = pointer - 0x700000
                if string_offset not in ATTS_CCC_FREE_LITERAL_ADDRESSES:
                    raise ValueError(f"ATT CCC free literal changed: {pointer:#x}")
                address = ATTS_CCC_FREE_LITERAL_ADDRESSES[string_offset]
                value = strings[string_offset:].split(b"\x00", 1)[0] + b"\x00"
                stock_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                if stock[stock_offset:stock_offset + len(value)] != value:
                    raise ValueError(f"ATT CCC free stock string changed: {pointer:#x}")
                struct.pack_into("<I", body, literal_offset, address)
            if struct.unpack_from("<I", body, 0xF8)[0] != 0x20073B00:
                raise ValueError("ATT CCC free state binding changed")
            offset = WRAPPER_SIZE + ATTS_CCC_FREE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CCC_FREE_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CCC free is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-ccc-free-provider.bin").write_bytes(body)
            atts_ccc_free_receipt = {
                "symbol": "attsCccFreeTbl", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CCC_FREE_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CCC_FREE_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CCC_FREE_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00",
                                   "WsfBufFree": "0x5304d4"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_alloc_receipt = None
        if with_atts_ccc_alloc:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC alloc source ownership changed")
            link_dir = stage / "atts-ccc-alloc-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC alloc optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccAllocTbl",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccAllocTbl",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52bb8c : SUBALIGN(2) "
                "{ *(.text.attsCccAllocTbl) } "
                ".strings 0x700000 : { *(.rodata.str1.1) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(weakened),
                            "--defsym=audio_ble_hci_vendor_log_enabled_4c9c50=0x4c9c50",
                            "--defsym=audio_l2c_strncmp=0x44b610",
                            "--defsym=platform_log_flags=0x43d0ce",
                            "--defsym=WsfTrace=0x52a63c",
                            "--defsym=audio_log_extended=0x43d574",
                            "--defsym=WsfBufAlloc=0x530446"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            string_bin = link_dir / "strings.bin"
            output_bin = link_dir / "provider.bin"
            for section, path in ((".strings", string_bin), (".provider", output_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            strings = string_bin.read_bytes()
            body = bytearray(output_bin.read_bytes())
            if len(body) != 304 or body[:2] != b"\x7f\xb5":
                raise ValueError("ATT CCC alloc compiled layout changed")
            for literal_offset in range(0x110, 0x130, 4):
                pointer = struct.unpack_from("<I", body, literal_offset)[0]
                string_offset = pointer - 0x700000
                if string_offset not in ATTS_CCC_ALLOC_LITERAL_ADDRESSES:
                    raise ValueError(f"ATT CCC alloc literal changed: {pointer:#x}")
                address = ATTS_CCC_ALLOC_LITERAL_ADDRESSES[string_offset]
                value = strings[string_offset:].split(b"\x00", 1)[0] + b"\x00"
                stock_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                if stock[stock_offset:stock_offset + len(value)] != value:
                    raise ValueError(f"ATT CCC alloc stock string changed: {pointer:#x}")
                struct.pack_into("<I", body, literal_offset, address)
            if struct.unpack_from("<I", body, 0x10C)[0] != 0x20073B00:
                raise ValueError("ATT CCC alloc state binding changed")
            body = bytearray(b"\x00\xbf") + body  # entry at 0x52bb8a, aligned C at 0x52bb8c
            offset = WRAPPER_SIZE + ATTS_CCC_ALLOC_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CCC_ALLOC_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CCC alloc is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-ccc-alloc-provider.bin").write_bytes(body)
            atts_ccc_alloc_receipt = {
                "symbol": "attsCccAllocTbl", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CCC_ALLOC_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CCC_ALLOC_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CCC_ALLOC_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00",
                                   "WsfBufAlloc": "0x530446"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_get_receipt = None
        if with_atts_ccc_get:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC get source ownership changed")
            link_dir = stage / "atts-ccc-gettbl-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC get optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccGetTbl",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccGetTbl",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52bcec : SUBALIGN(2) "
                "{ *(.text.attsCccGetTbl) } "
                ".strings 0x700000 : { *(.rodata.str1.1) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(weakened),
                            "--defsym=audio_ble_hci_vendor_log_enabled_4c9c50=0x4c9c50",
                            "--defsym=audio_l2c_strncmp=0x44b610",
                            "--defsym=platform_log_flags=0x43d0ce",
                            "--defsym=WsfTrace=0x52a63c",
                            "--defsym=audio_log_extended=0x43d574"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            string_bin = link_dir / "strings.bin"
            output_bin = link_dir / "provider.bin"
            for section, path in ((".strings", string_bin), (".provider", output_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            strings = string_bin.read_bytes()
            body = bytearray(output_bin.read_bytes())
            if len(body) != 288 or body[:2] != b"\x1f\xb5":
                raise ValueError("ATT CCC get compiled layout changed")
            for literal_offset in range(0x100, 0x120, 4):
                pointer = struct.unpack_from("<I", body, literal_offset)[0]
                string_offset = pointer - 0x700000
                if string_offset not in ATTS_CCC_GET_LITERAL_ADDRESSES:
                    raise ValueError(f"ATT CCC get literal changed: {pointer:#x}")
                address = ATTS_CCC_GET_LITERAL_ADDRESSES[string_offset]
                value = strings[string_offset:].split(b"\x00", 1)[0] + b"\x00"
                stock_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                if stock[stock_offset:stock_offset + len(value)] != value:
                    raise ValueError(f"ATT CCC get stock string changed: {pointer:#x}")
                struct.pack_into("<I", body, literal_offset, address)
            if struct.unpack_from("<I", body, 0xFC)[0] != 0x20073B00:
                raise ValueError("ATT CCC get state binding changed")
            body = bytearray(b"\x00\xbf") + body  # entry at 0x52bcea, aligned C at 0x52bcec
            offset = WRAPPER_SIZE + ATTS_CCC_GET_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CCC_GET_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CCC get is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-ccc-gettbl-provider.bin").write_bytes(body)
            atts_ccc_get_receipt = {
                "symbol": "attsCccGetTbl", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CCC_GET_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CCC_GET_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CCC_GET_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_main_receipt = None
        if with_atts_ccc_main:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC main callback source ownership changed")
            link_dir = stage / "atts-ccc-maincback-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC main callback optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccReadValue",
                                 "--globalize-symbol=attsCccWriteValue",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccReadValue",
                              "--weaken-symbol=attsCccWriteValue",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52c0ac : SUBALIGN(2) "
                "{ *(.text.attsCccMainCback) } "
                ".strings 0x700000 : { *(.rodata.str1.1) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(weakened),
                            "--defsym=audio_ble_hci_vendor_log_enabled_4c9c50=0x4c9c50",
                            "--defsym=audio_l2c_strncmp=0x44b610",
                            "--defsym=platform_log_flags=0x43d0ce",
                            "--defsym=WsfTrace=0x52a63c",
                            "--defsym=audio_log_extended=0x43d574",
                            "--defsym=attsCccReadValue=0x52bf8e",
                            "--defsym=attsCccWriteValue=0x52bff0"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            string_bin = link_dir / "strings.bin"
            output_bin = link_dir / "provider.bin"
            for section, path in ((".strings", string_bin), (".provider", output_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            strings = string_bin.read_bytes()
            body = bytearray(output_bin.read_bytes())
            if len(body) != 300 or body[:2] != b"\xf0\xb5":
                raise ValueError("ATT CCC main callback compiled layout changed")
            for literal_offset in range(0x10C, 0x12C, 4):
                pointer = struct.unpack_from("<I", body, literal_offset)[0]
                string_offset = pointer - 0x700000
                if string_offset not in ATTS_CCC_MAIN_LITERAL_ADDRESSES:
                    raise ValueError(f"ATT CCC main callback literal changed: {pointer:#x}")
                address = ATTS_CCC_MAIN_LITERAL_ADDRESSES[string_offset]
                value = strings[string_offset:].split(b"\x00", 1)[0] + b"\x00"
                stock_offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                if stock[stock_offset:stock_offset + len(value)] != value:
                    raise ValueError(f"ATT CCC main callback stock string changed: {pointer:#x}")
                struct.pack_into("<I", body, literal_offset, address)
            offset = WRAPPER_SIZE + ATTS_CCC_MAIN_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CCC_MAIN_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CCC main callback is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-ccc-maincback-provider.bin").write_bytes(body)
            atts_ccc_main_receipt = {
                "symbol": "attsCccMainCback", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CCC_MAIN_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CCC_MAIN_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CCC_MAIN_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsCccReadValue": "0x52bf8e",
                                   "attsCccWriteValue": "0x52bff0"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_read_receipt = None
        if with_atts_ccc_read:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC read value source ownership changed")
            link_dir = stage / "atts-ccc-readval-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC read value optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccGetTbl",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccGetTbl",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52bf90 : SUBALIGN(2) "
                "{ *(.text.attsCccReadValue) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(weakened),
                            "--defsym=attsCccGetTbl=0x52bcea"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            output_bin = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={output_bin}", str(linked)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            compiled = output_bin.read_bytes()
            if len(compiled) != 68 or compiled[:2] != b"\x70\xb5":
                raise ValueError("ATT CCC read value compiled layout changed")
            if struct.unpack_from("<I", compiled, 0x40)[0] != 0x20073B00:
                raise ValueError("ATT CCC read value state binding changed")
            body = b"\x00\xbf" + compiled  # stock halfword entry, aligned C body
            offset = WRAPPER_SIZE + ATTS_CCC_READ_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CCC_READ_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CCC read value is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-ccc-readval-provider.bin").write_bytes(body)
            atts_ccc_read_receipt = {
                "symbol": "attsCccReadValue", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CCC_READ_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CCC_READ_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CCC_READ_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00",
                                   "attsCccGetTbl": "0x52bcea"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_write_receipt = None
        if with_atts_ccc_write:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC write value source ownership changed")
            link_dir = stage / "atts-ccc-writeval-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC write value optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccGetTbl",
                                 "--globalize-symbol=attsCccCback",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccGetTbl",
                              "--weaken-symbol=attsCccCback",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .provider 0x52bff0 : SUBALIGN(2) "
                "{ *(.text.attsCccWriteValue) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(weakened),
                            "--defsym=attsCccGetTbl=0x52bcea",
                            "--defsym=attsCccCback=0x52bb64"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            output_bin = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={output_bin}", str(linked)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            compiled = output_bin.read_bytes()
            if len(compiled) != 124 or compiled[:2] != b"\x2d\xe9":
                raise ValueError("ATT CCC write value compiled layout changed")
            if struct.unpack_from("<I", compiled, 0x78)[0] != 0x20073B00:
                raise ValueError("ATT CCC write value state binding changed")
            body = compiled
            offset = WRAPPER_SIZE + ATTS_CCC_WRITE_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + ATTS_CCC_WRITE_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("ATT CCC write value is not stock-backed")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            (stage / "atts-ccc-writeval-provider.bin").write_bytes(body)
            atts_ccc_write_receipt = {
                "symbol": "attsCccWriteValue", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "address": hex(ATTS_CCC_WRITE_ADDRESS), "bytes": len(body),
                "stock_span_bytes": ATTS_CCC_WRITE_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + ATTS_CCC_WRITE_STOCK_SIZE]),
                "source_region_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00",
                                   "attsCccGetTbl": "0x52bcea",
                                   "attsCccCback": "0x52bb64"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_cback_receipt = None
        if with_atts_ccc_cback:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC event callback source ownership changed")
            link_dir = stage / "atts-ccc-cback-split-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC event callback optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x52bb64 : SUBALIGN(2) "
                "{ *(.text.attsCccCback) } "
                ".body 0x52c394 : SUBALIGN(2) "
                "{ *(.text.attsCccCbackBody) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(obj)]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\x00\xf0\x16\xbc" or len(body) != ATTS_CCC_CBACK_BODY_SIZE:
                raise ValueError("ATT CCC event callback linked layout changed")
            if body[:2] != b"\xf8\xb5" or struct.unpack_from("<I", body, 0x24)[0] != 0x20073B00:
                raise ValueError("ATT CCC event callback state binding changed")
            if (ATTS_CCC_INIT_ADDRESS + 336 != ATTS_CCC_CBACK_BODY_ADDRESS or
                    ATTS_CCC_CBACK_BODY_ADDRESS + len(body) > ATTS_CCC_INIT_ADDRESS + ATTS_CCC_INIT_STOCK_SIZE):
                raise ValueError("ATT CCC initializer tail space changed")
            entry_offset = WRAPPER_SIZE + ATTS_CCC_CBACK_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + ATTS_CCC_CBACK_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, ATTS_CCC_CBACK_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("ATT CCC event callback region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("ATT CCC event callback overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "atts-ccc-cback-entry-provider.bin").write_bytes(entry)
            (stage / "atts-ccc-cback-body-provider.bin").write_bytes(body)
            atts_ccc_cback_receipt = {
                "symbol": "attsCccCback", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "entry_address": hex(ATTS_CCC_CBACK_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": ATTS_CCC_CBACK_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + ATTS_CCC_CBACK_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(ATTS_CCC_CBACK_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00"},
                "compile_command": compile_command, "link_command": link_command,
            }
        atts_ccc_register_receipt = None
        if with_atts_ccc_register:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC register source ownership changed")
            link_dir = stage / "atts-ccc-register-split-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC register optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            globalized = link_dir / "globalized.o"
            globalize_command = ["arm-none-eabi-objcopy",
                                 "--globalize-symbol=attsCccMainCback",
                                 str(obj), str(globalized)]
            subprocess.run(globalize_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            weakened = link_dir / "weak.o"
            weaken_command = ["arm-none-eabi-objcopy",
                              "--weaken-symbol=attsCccMainCback",
                              str(globalized), str(weakened)]
            subprocess.run(weaken_command, cwd=ROOT, check=True,
                           stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x52c224 : SUBALIGN(2) "
                "{ *(.text.AttsCccRegister) } "
                ".body 0x52c5c0 : SUBALIGN(2) "
                "{ *(.text.AttsCccRegisterBody) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(weakened),
                            "--defsym=attsCb=0x2006e5f0",
                            "--defsym=attsCccMainCback=0x52c0ac"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\x00\xf0\xcc\xb9" or len(body) != ATTS_CCC_REGISTER_BODY_SIZE:
                raise ValueError("ATT CCC register linked layout changed")
            if (body[:4] != b"\x04\x4b\xd9\x60" or
                    tuple(struct.unpack_from("<I", body, o)[0] for o in (0x14, 0x18, 0x1C)) !=
                    (0x20073B00, 0x2006E5F0, 0x52C0AD)):
                raise ValueError("ATT CCC register state binding changed")
            if (ATTS_CCC_CLEAR_ADDRESS + 496 != ATTS_CCC_REGISTER_BODY_ADDRESS or
                    ATTS_CCC_REGISTER_BODY_ADDRESS + len(body) > ATTS_CCC_CLEAR_ADDRESS + ATTS_CCC_CLEAR_STOCK_SIZE):
                raise ValueError("ATT CCC clearer tail space changed")
            entry_offset = WRAPPER_SIZE + ATTS_CCC_REGISTER_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + ATTS_CCC_REGISTER_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, ATTS_CCC_REGISTER_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("ATT CCC register region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("ATT CCC register overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "atts-ccc-register-entry-provider.bin").write_bytes(entry)
            (stage / "atts-ccc-register-body-provider.bin").write_bytes(body)
            atts_ccc_register_receipt = {
                "symbol": "AttsCccRegister", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "entry_address": hex(ATTS_CCC_REGISTER_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": ATTS_CCC_REGISTER_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + ATTS_CCC_REGISTER_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(ATTS_CCC_REGISTER_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00",
                                   "attsCb": "0x2006e5f0",
                                   "attsCccMainCback": "0x52c0ac"},
                "compile_command": compile_command,
                "symbol_commands": [globalize_command, weaken_command],
                "link_command": link_command,
            }
        atts_ccc_table_len_receipt = None
        if with_atts_ccc_table_len:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == ATTS_CCC_ACCESSOR_UNIT]
            generated = [item for item in source_manifest["generated"]
                         if item["output"] == ATTS_CCC_ACCESSOR_UNIT.removeprefix("{gen}/")]
            if len(units) != 1 or len(generated) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("ATT CCC table length source ownership changed")
            link_dir = stage / "atts-ccc-table-len-split-linked"
            link_dir.mkdir()
            gen = link_dir / "generated" / "g2"
            source_builder.generate({"generated": generated}, gen)
            source = gen / generated[0]["output"]
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CCC table length optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x52c664 : SUBALIGN(2) "
                "{ *(.text.AttsGetCccTableLen) } "
                ".body 0x52c5e0 : SUBALIGN(2) "
                "{ *(.text.AttsGetCccTableLenBody) } "
                ".ccc_cb 0x20073b00 : { *(.bss.attsCccCb) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(obj)]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\xff\xf7\xbc\xbf" or len(body) != ATTS_CCC_TABLE_LEN_BODY_SIZE:
                raise ValueError("ATT CCC table length linked layout changed")
            if body[:6] != b"\x01\x48\x00\x7d\x70\x47" or struct.unpack_from("<I", body, 8)[0] != 0x20073B00:
                raise ValueError("ATT CCC table length state binding changed")
            if (ATTS_CCC_REGISTER_BODY_ADDRESS + ATTS_CCC_REGISTER_BODY_SIZE != ATTS_CCC_TABLE_LEN_BODY_ADDRESS or
                    ATTS_CCC_TABLE_LEN_BODY_ADDRESS + len(body) > ATTS_CCC_CLEAR_ADDRESS + ATTS_CCC_CLEAR_STOCK_SIZE):
                raise ValueError("ATT CCC clearer tail space changed")
            entry_offset = WRAPPER_SIZE + ATTS_CCC_TABLE_LEN_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + ATTS_CCC_TABLE_LEN_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, ATTS_CCC_TABLE_LEN_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("ATT CCC table length region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("ATT CCC table length overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "atts-ccc-table-len-entry-provider.bin").write_bytes(entry)
            (stage / "atts-ccc-table-len-body-provider.bin").write_bytes(body)
            atts_ccc_table_len_receipt = {
                "symbol": "AttsGetCccTableLen", "source": str(units[0]["origin"]),
                "source_sha256": digest((ROOT / units[0]["origin"]).read_bytes()),
                "generated_sha256": digest(source.read_bytes()),
                "entry_address": hex(ATTS_CCC_TABLE_LEN_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": ATTS_CCC_TABLE_LEN_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + ATTS_CCC_TABLE_LEN_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(ATTS_CCC_TABLE_LEN_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"attsCccCb": "0x20073b00"},
                "compile_command": compile_command, "link_command": link_command,
            }
        atts_csf_get_status_receipt = None
        if with_atts_csf_get_status:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(ATTS_CSF_GET_STATUS_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("ATT CSF hash status getter source ownership changed")
            link_dir = stage / "atts-csf-get-status-split-linked"
            link_dir.mkdir()
            source = ROOT / ATTS_CSF_GET_STATUS_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CSF hash status getter optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x52c914 : SUBALIGN(2) "
                "{ *(.text.attsCsfGetHashUpdateStatus) } "
                ".body 0x52c8a8 : SUBALIGN(2) "
                "{ *(.text.attsCsfGetHashUpdateStatusBody) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(obj),
                            "--defsym=audio_ble_connection_state_table=0x20073e04"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\xff\xf7\xc8\xbf" or len(body) != ATTS_CSF_GET_STATUS_BODY_SIZE:
                raise ValueError("ATT CSF hash status getter linked layout changed")
            if body[:6] != b"\x01\x48\x00\x7b\x70\x47" or struct.unpack_from("<I", body, 8)[0] != 0x20073E04:
                raise ValueError("ATT CSF hash status getter state binding changed")
            if (ATTS_CSF_HASH_STATUS_ADDRESS + 486 > ATTS_CSF_GET_STATUS_BODY_ADDRESS or
                    ATTS_CSF_GET_STATUS_BODY_ADDRESS % 4 != 0 or
                    ATTS_CSF_GET_STATUS_BODY_ADDRESS + len(body) > ATTS_CSF_HASH_STATUS_ADDRESS + ATTS_CSF_HASH_STATUS_STOCK_SIZE):
                raise ValueError("ATT CSF status setter tail space changed")
            entry_offset = WRAPPER_SIZE + ATTS_CSF_GET_STATUS_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + ATTS_CSF_GET_STATUS_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, ATTS_CSF_GET_STATUS_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("ATT CSF hash status getter region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("ATT CSF hash status getter overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "atts-csf-get-status-entry-provider.bin").write_bytes(entry)
            (stage / "atts-csf-get-status-body-provider.bin").write_bytes(body)
            atts_csf_get_status_receipt = {
                "symbol": "attsCsfGetHashUpdateStatus", "source": str(ATTS_CSF_GET_STATUS_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "entry_address": hex(ATTS_CSF_GET_STATUS_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": ATTS_CSF_GET_STATUS_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + ATTS_CSF_GET_STATUS_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(ATTS_CSF_GET_STATUS_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"audio_ble_connection_state_table": "0x20073e04"},
                "compile_command": compile_command, "link_command": link_command,
            }
        atts_csf_register_receipt = None
        if with_atts_csf_register:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(ATTS_CSF_REGISTER_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("ATT CSF register source ownership changed")
            link_dir = stage / "atts-csf-register-split-linked"
            link_dir.mkdir()
            source = ROOT / ATTS_CSF_REGISTER_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("ATT CSF register optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x52d4e0 : SUBALIGN(2) "
                "{ *(.text.audio_ble_atts_csf_register) } "
                ".body 0x52c8b4 : SUBALIGN(2) "
                "{ *(.text.audio_ble_atts_csf_register_body) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(obj),
                            "--defsym=audio_ble_connection_state_table=0x20073e04"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\xff\xf7\xe8\xb9" or len(body) != ATTS_CSF_REGISTER_BODY_SIZE:
                raise ValueError("ATT CSF register linked layout changed")
            if body[:6] != b"\x01\x49\x88\x60\x70\x47" or struct.unpack_from("<I", body, 8)[0] != 0x20073E04:
                raise ValueError("ATT CSF register state binding changed")
            if (ATTS_CSF_GET_STATUS_BODY_ADDRESS + ATTS_CSF_GET_STATUS_BODY_SIZE > ATTS_CSF_REGISTER_BODY_ADDRESS or
                    ATTS_CSF_REGISTER_BODY_ADDRESS % 4 != 0 or
                    ATTS_CSF_REGISTER_BODY_ADDRESS + len(body) > ATTS_CSF_HASH_STATUS_ADDRESS + ATTS_CSF_HASH_STATUS_STOCK_SIZE):
                raise ValueError("ATT CSF status getter tail space changed")
            entry_offset = WRAPPER_SIZE + ATTS_CSF_REGISTER_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + ATTS_CSF_REGISTER_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, ATTS_CSF_REGISTER_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("ATT CSF register region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("ATT CSF register overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "atts-csf-register-entry-provider.bin").write_bytes(entry)
            (stage / "atts-csf-register-body-provider.bin").write_bytes(body)
            atts_csf_register_receipt = {
                "symbol": "AttsCsfRegister", "source": str(ATTS_CSF_REGISTER_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "entry_address": hex(ATTS_CSF_REGISTER_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": ATTS_CSF_REGISTER_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + ATTS_CSF_REGISTER_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(ATTS_CSF_REGISTER_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"audio_ble_connection_state_table": "0x20073e04"},
                "compile_command": compile_command, "link_command": link_command,
            }
        svc_core_gatt_cback_receipt = None
        if with_svc_core_gatt_cback:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(SVC_CORE_GATT_CBACK_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("core GATT callback registration source ownership changed")
            link_dir = stage / "svc-core-gatt-cback-split-linked"
            link_dir.mkdir()
            source = ROOT / SVC_CORE_GATT_CBACK_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("core GATT callback registration optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x52dc1c : SUBALIGN(2) "
                "{ *(.text.SvcCoreGattCbackRegister) } "
                ".body 0x52c8c0 : SUBALIGN(2) "
                "{ *(.text.SvcCoreGattCbackRegisterBody) } "
                ".state 0x20003b78 : { *(.data..L_MergedGlobals) } "
                ".otherdata 0x20010000 : { *(.data*) *(.bss*) } "
                ".rodata 0x700000 : { *(.rodata*) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(obj),
                            "--unresolved-symbols=ignore-all"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\xfe\xf7\x50\xbe" or len(body) != SVC_CORE_GATT_CBACK_BODY_SIZE:
                raise ValueError("core GATT callback registration linked layout changed")
            if body[:8] != b"\x01\x4a\x51\x62\x10\x62\x70\x47" or struct.unpack_from("<I", body, 8)[0] != 0x20003B78:
                raise ValueError("core GATT callback registration state binding changed")
            if (ATTS_CSF_REGISTER_BODY_ADDRESS + ATTS_CSF_REGISTER_BODY_SIZE > SVC_CORE_GATT_CBACK_BODY_ADDRESS or
                    SVC_CORE_GATT_CBACK_BODY_ADDRESS % 4 != 0 or
                    SVC_CORE_GATT_CBACK_BODY_ADDRESS + len(body) > ATTS_CSF_HASH_STATUS_ADDRESS + ATTS_CSF_HASH_STATUS_STOCK_SIZE):
                raise ValueError("ATT CSF status setter tail space changed")
            entry_offset = WRAPPER_SIZE + SVC_CORE_GATT_CBACK_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + SVC_CORE_GATT_CBACK_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, SVC_CORE_GATT_CBACK_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("core GATT callback registration region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("core GATT callback registration overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "svc-core-gatt-cback-entry-provider.bin").write_bytes(entry)
            (stage / "svc-core-gatt-cback-body-provider.bin").write_bytes(body)
            svc_core_gatt_cback_receipt = {
                "symbol": "SvcCoreGattCbackRegister", "source": str(SVC_CORE_GATT_CBACK_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "entry_address": hex(SVC_CORE_GATT_CBACK_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": SVC_CORE_GATT_CBACK_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + SVC_CORE_GATT_CBACK_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(SVC_CORE_GATT_CBACK_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"svcGattGroup": "0x20003b90", "merged_data_base": "0x20003b78"},
                "compile_command": compile_command, "link_command": link_command,
            }
        svc_core_car_update_receipt = None
        if with_svc_core_car_update:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(SVC_CORE_GATT_CBACK_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("core central-address update source ownership changed")
            link_dir = stage / "svc-core-car-update-split-linked"
            link_dir.mkdir()
            source = ROOT / SVC_CORE_GATT_CBACK_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("core central-address update optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x52dc24 : SUBALIGN(2) "
                "{ *(.text.SvcCoreGapCentAddrResUpdate) } "
                ".body 0x52c8cc : SUBALIGN(2) "
                "{ *(.text.SvcCoreGapCentAddrResUpdateBody) } "
                ".state 0x20003b78 : { *(.data..L_MergedGlobals) } "
                ".car 0x20075020 : { *(.bss.gapValCar) } "
                ".otherdata 0x20010000 : { *(.data*) *(.bss*) } "
                ".rodata 0x700000 : { *(.rodata*) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(obj),
                            "--unresolved-symbols=ignore-all"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\xfe\xf7\x52\xbe" or len(body) != SVC_CORE_CAR_UPDATE_BODY_SIZE:
                raise ValueError("core central-address update linked layout changed")
            if body[:6] != b"\x01\x49\x08\x70\x70\x47" or struct.unpack_from("<I", body, 8)[0] != 0x20075020:
                raise ValueError("core central-address update state binding changed")
            if (SVC_CORE_GATT_CBACK_BODY_ADDRESS + SVC_CORE_GATT_CBACK_BODY_SIZE > SVC_CORE_CAR_UPDATE_BODY_ADDRESS or
                    SVC_CORE_CAR_UPDATE_BODY_ADDRESS % 4 != 0 or
                    SVC_CORE_CAR_UPDATE_BODY_ADDRESS + len(body) > ATTS_CSF_HASH_STATUS_ADDRESS + ATTS_CSF_HASH_STATUS_STOCK_SIZE):
                raise ValueError("ATT CSF status setter tail space changed")
            entry_offset = WRAPPER_SIZE + SVC_CORE_CAR_UPDATE_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + SVC_CORE_CAR_UPDATE_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, SVC_CORE_CAR_UPDATE_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("core central-address update region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("core central-address update overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "svc-core-car-update-entry-provider.bin").write_bytes(entry)
            (stage / "svc-core-car-update-body-provider.bin").write_bytes(body)
            svc_core_car_update_receipt = {
                "symbol": "SvcCoreGapCentAddrResUpdate", "source": str(SVC_CORE_GATT_CBACK_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "entry_address": hex(SVC_CORE_CAR_UPDATE_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": SVC_CORE_CAR_UPDATE_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + SVC_CORE_CAR_UPDATE_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(SVC_CORE_CAR_UPDATE_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"gapValCar": "0x20075020"},
                "compile_command": compile_command, "link_command": link_command,
            }
        svc_core_add_group_receipt = None
        if with_svc_core_add_group:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(SVC_CORE_GATT_CBACK_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("core service group registration source ownership changed")
            link_dir = stage / "svc-core-add-group-split-linked"
            link_dir.mkdir()
            source = ROOT / SVC_CORE_GATT_CBACK_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("core service group registration optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-mllvm", "-arm-global-merge=false",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x52dbf0 : SUBALIGN(2) "
                "{ *(.text.SvcCoreAddGroup) } "
                ".body 0x52c1d8 : SUBALIGN(2) "
                "{ *(.text.SvcCoreAddGroupBody) } "
                ".gapdn 0x20003b60 : { *(.data.gapValDn) } "
                ".gapgroup 0x20003b7c : { *(.data.svcGapGroup) } "
                ".gattgroup 0x20003b90 : { *(.data.svcGattGroup) } "
                ".gaplen 0x20004532 : { *(.data.gapLenDn) } "
                ".otherdata 0x20010000 : { *(.data*) *(.bss*) } "
                ".rodata 0x700000 : { *(.rodata*) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(obj),
                            "--unresolved-symbols=ignore-all",
                            "--defsym=APP_BleNameGet=0x46ed08",
                            "--defsym=strlen=0x44a43c",
                            "--defsym=memcpy=0x439e90",
                            "--defsym=AttsAddGroup=0x5353ae"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\xfe\xf7\xf2\xba" or len(body) != SVC_CORE_ADD_GROUP_BODY_SIZE:
                raise ValueError("core service group registration linked layout changed")
            if (body[:2] != b"\x10\xb5" or
                    tuple(struct.unpack_from("<I", body, o)[0] for o in (0x30, 0x34, 0x38, 0x3C)) !=
                    (0x20004532, 0x20003B60, 0x20003B7C, 0x20003B90) or
                    digest(body) != "c6f27eac414a3ad55832d2b7803c4eabf0416af0cbe2844e20ad78fa6de68e27"):
                raise ValueError("core service group registration state binding changed")
            if (ATTS_CCC_MAIN_ADDRESS + 300 > SVC_CORE_ADD_GROUP_BODY_ADDRESS or
                    SVC_CORE_ADD_GROUP_BODY_ADDRESS % 4 != 0 or
                    SVC_CORE_ADD_GROUP_BODY_ADDRESS + len(body) > ATTS_CCC_MAIN_ADDRESS + ATTS_CCC_MAIN_STOCK_SIZE):
                raise ValueError("ATT CCC main callback tail space changed")
            entry_offset = WRAPPER_SIZE + SVC_CORE_ADD_GROUP_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + SVC_CORE_ADD_GROUP_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, SVC_CORE_ADD_GROUP_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("core service group registration region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("core service group registration overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "svc-core-add-group-entry-provider.bin").write_bytes(entry)
            (stage / "svc-core-add-group-body-provider.bin").write_bytes(body)
            svc_core_add_group_receipt = {
                "symbol": "SvcCoreAddGroup", "source": str(SVC_CORE_GATT_CBACK_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "entry_address": hex(SVC_CORE_ADD_GROUP_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": SVC_CORE_ADD_GROUP_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + SVC_CORE_ADD_GROUP_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(SVC_CORE_ADD_GROUP_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"gapLenDn": "0x20004532", "gapValDn": "0x20003b60",
                                   "svcGapGroup": "0x20003b7c", "svcGattGroup": "0x20003b90",
                                   "APP_BleNameGet": "0x46ed08", "strlen": "0x44a43c",
                                   "memcpy": "0x439e90", "AttsAddGroup": "0x5353ae"},
                "compile_command": compile_command, "link_command": link_command,
            }
        svc_dis_add_group_receipt = None
        if with_svc_dis_add_group:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(SVC_DIS_ADD_GROUP_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("device information group registration source ownership changed")
            link_dir = stage / "svc-dis-add-group-split-linked"
            link_dir.mkdir()
            source = ROOT / SVC_DIS_ADD_GROUP_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("device information group registration optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags, "-DG2_STOCK_OVERLAY",
                               "-mllvm", "-enable-machine-outliner=never",
                               "-mllvm", "-arm-global-merge=false",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text(
                "SECTIONS { .entry 0x53618c : SUBALIGN(2) "
                "{ *(.text.SvcDisAddGroup) } "
                ".body 0x52c8d8 : SUBALIGN(2) "
                "{ *(.text.SvcDisAddGroupBody) } "
                ".sn 0x20003ac4 : { *(.data.g2DisValSn) } "
                ".disgroup 0x20003b10 : { *(.data.svcDisGroup) } "
                ".otherdata 0x20010000 : { *(.data*) *(.bss*) } "
                ".rodata 0x700000 : { *(.rodata*) } "
                "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked), str(obj),
                            "--unresolved-symbols=ignore-all",
                            "--defsym=audio_ble_adv_config_state=0x20003838",
                            "--defsym=strlen=0x44a43c",
                            "--defsym=memcpy=0x439be4",
                            "--defsym=AttsAddGroup=0x5353ae"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            entry_bin = link_dir / "entry.bin"
            body_bin = link_dir / "body.bin"
            for section, path in ((".entry", entry_bin), (".body", body_bin)):
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)],
                               cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            entry = entry_bin.read_bytes()
            body = body_bin.read_bytes()
            if entry != b"\xf6\xf7\xa4\xbb" or len(body) != SVC_DIS_ADD_GROUP_BODY_SIZE:
                raise ValueError("device information group registration linked layout changed")
            if (body[:2] != b"\x10\xb5" or
                    tuple(struct.unpack_from("<I", body, o)[0] for o in (0x24, 0x28, 0x2C)) !=
                    (0x20003838, 0x20003AC4, 0x20003B10) or
                    digest(body) != "9af3e3965bab27929b79b614521791c67c74c90b0091e64676c751e0e4351b26"):
                raise ValueError("device information group registration state binding changed")
            if (SVC_CORE_CAR_UPDATE_BODY_ADDRESS + SVC_CORE_CAR_UPDATE_BODY_SIZE > SVC_DIS_ADD_GROUP_BODY_ADDRESS or
                    SVC_DIS_ADD_GROUP_BODY_ADDRESS % 4 != 0 or
                    SVC_DIS_ADD_GROUP_BODY_ADDRESS + len(body) > ATTS_CSF_HASH_STATUS_ADDRESS + ATTS_CSF_HASH_STATUS_STOCK_SIZE):
                raise ValueError("ATT CSF status setter tail space changed")
            entry_offset = WRAPPER_SIZE + SVC_DIS_ADD_GROUP_ADDRESS - LOAD_ADDRESS
            body_offset = WRAPPER_SIZE + SVC_DIS_ADD_GROUP_BODY_ADDRESS - LOAD_ADDRESS
            for offset, size in ((entry_offset, SVC_DIS_ADD_GROUP_STOCK_SIZE),
                                 (body_offset, len(body))):
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + size <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError("device information group registration region is not stock-backed")
            if any(start < entry_offset + len(entry) and entry_offset < start + size or
                   start < body_offset + len(body) and body_offset < start + size
                   for start, size in providers):
                raise ValueError("device information group registration overlaps another provider")
            image[entry_offset:entry_offset + len(entry)] = entry
            image[body_offset:body_offset + len(body)] = body
            providers.extend(((entry_offset, len(entry)), (body_offset, len(body))))
            (stage / "svc-dis-add-group-entry-provider.bin").write_bytes(entry)
            (stage / "svc-dis-add-group-body-provider.bin").write_bytes(body)
            svc_dis_add_group_receipt = {
                "symbol": "SvcDisAddGroup", "source": str(SVC_DIS_ADD_GROUP_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "entry_address": hex(SVC_DIS_ADD_GROUP_ADDRESS), "entry_bytes": len(entry),
                "stock_span_bytes": SVC_DIS_ADD_GROUP_STOCK_SIZE,
                "entry_stock_sha256": digest(stock[entry_offset:entry_offset + SVC_DIS_ADD_GROUP_STOCK_SIZE]),
                "entry_source_sha256": digest(entry),
                "body_address": hex(SVC_DIS_ADD_GROUP_BODY_ADDRESS), "body_bytes": len(body),
                "body_stock_sha256": digest(stock[body_offset:body_offset + len(body)]),
                "body_source_sha256": digest(body),
                "stock_bindings": {"audio_ble_adv_config_state": "0x20003838",
                                   "g2DisValSn": "0x20003ac4", "svcDisGroup": "0x20003b10",
                                   "strlen": "0x44a43c", "memcpy": "0x439be4",
                                   "AttsAddGroup": "0x5353ae"},
                "compile_command": compile_command, "link_command": link_command,
            }
        even_service_groups_receipt = None
        if with_even_service_groups:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(EVEN_SERVICE_GROUPS_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-2":
                raise ValueError("product service registration source ownership changed")
            link_dir = stage / "even-service-groups-linked"
            link_dir.mkdir()
            source = ROOT / EVEN_SERVICE_GROUPS_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            sections = []
            for name, add, callback in zip(EVEN_SERVICE_NAMES, EVEN_SERVICE_ADD_ADDRESSES,
                                           EVEN_SERVICE_CBACK_ADDRESSES):
                sections.append(f".add_{name} 0x{add:x} : "
                                f"{{ *(.text.svc_{name}_add_group_{add:x}) }}")
                sections.append(f".cb_{name} 0x{callback:x} : "
                                f"{{ *(.text.svc_{name}_cback_register_{callback:x}) }}")
            for index, (name, callback) in enumerate(zip(EVEN_SERVICE_NAMES,
                                                         EVEN_SERVICE_CBACK_ADDRESSES)):
                body_address = EVEN_SERVICE_BODY_ADDRESS + index * 12
                sections.append(f".cbbody_{name} 0x{body_address:x} : "
                                f"{{ *(.text.svc_{name}_cback_register_{callback:x}_body) }}")
            sections.extend((".helper 0x55bee4 : { *(.text.g2_add_service_group) }",
                             ".table 0x55bef4 : { *(.rodata..Lswitch.table.g2_add_service_group) }",
                             "/DISCARD/ : { *(*) }"))
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS {\n" + "\n".join(sections) + "\n}\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), "--defsym=AttsAddGroup=0x5353ae"]
            for name, address in zip(EVEN_SERVICE_NAMES, EVEN_SERVICE_GROUP_ADDRESSES):
                link_command.append(f"--defsym=svc_{name}_group_{address:x}=0x{address:x}")
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            section_sizes = {**{f".add_{name}": 6 for name in EVEN_SERVICE_NAMES},
                             **{f".cb_{name}": 4 for name in EVEN_SERVICE_NAMES},
                             **{f".cbbody_{name}": 12 for name in EVEN_SERVICE_NAMES},
                             ".helper": 16, ".table": 20}
            section_addresses = {**{f".add_{name}": address for name, address in
                                    zip(EVEN_SERVICE_NAMES, EVEN_SERVICE_ADD_ADDRESSES)},
                                 **{f".cb_{name}": address for name, address in
                                    zip(EVEN_SERVICE_NAMES, EVEN_SERVICE_CBACK_ADDRESSES)},
                                 **{f".cbbody_{name}": EVEN_SERVICE_BODY_ADDRESS + index * 12
                                    for index, name in enumerate(EVEN_SERVICE_NAMES)},
                                 ".helper": 0x55BEE4, ".table": 0x55BEF4}
            if 0x55BF08 > IOM_RECOVER_ADDRESS + IOM_RECOVER_SPAN or \
                    EVEN_SERVICE_BODY_ADDRESS < IOM_RECOVER_ADDRESS + IOM_RECOVER_SIZE:
                raise ValueError("product service helper tail space changed")
            entries = []
            for section, expected_size in section_sizes.items():
                path = link_dir / (section[1:] + ".bin")
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f"{section}={path}", str(linked)], cwd=ROOT,
                               check=True, stdout=subprocess.DEVNULL)
                body = path.read_bytes()
                if len(body) != expected_size:
                    raise ValueError(f"product service section {section} changed size")
                address = section_addresses[section]
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + len(body) <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"product service section {section} is not stock-backed")
                if any(start < offset + len(body) and offset < start + size
                       for start, size in providers):
                    raise ValueError(f"product service section {section} overlaps another provider")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                entries.append({"section": section, "address": hex(address),
                                "bytes": len(body), "stock_sha256": digest(stock[offset:offset + len(body)]),
                                "source_sha256": digest(body)})
            even_service_groups_receipt = {
                "source": str(EVEN_SERVICE_GROUPS_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "sections": entries, "stock_bindings": {
                    **{f"svc_{name}_group": hex(address) for name, address in
                       zip(EVEN_SERVICE_NAMES, EVEN_SERVICE_GROUP_ADDRESSES)},
                    "AttsAddGroup": "0x5353ae"},
                "compile_command": compile_command, "link_command": link_command,
            }
        sec_init_receipt = None
        if with_sec_init:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(SEC_INIT_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("security initializer source ownership changed")
            link_dir = stage / "sec-init-linked"
            link_dir.mkdir()
            source = ROOT / SEC_INIT_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("security initializer optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS { .provider 0x536324 : "
                              "{ *(.text.audio_ble_stack_lower_536324) } "
                              "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), "--defsym=audio_ble_stack_state_20072cb8=0x20072cb8",
                            "--defsym=secHciCback=0x536235",
                            "--defsym=HciSecRegister=0x5367ea"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            path = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={path}", str(linked)], cwd=ROOT,
                           check=True, stdout=subprocess.DEVNULL)
            body = path.read_bytes()
            if len(body) != SEC_INIT_SOURCE_SIZE or \
                    tuple(struct.unpack_from("<I", body, o)[0] for o in (0x1C, 0x20)) != \
                    (0x20072CB8, 0x536235):
                raise ValueError("security initializer linked layout changed")
            offset = WRAPPER_SIZE + SEC_INIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + SEC_INIT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("security initializer region is not stock-backed")
            if any(start < offset + len(body) and offset < start + size
                   for start, size in providers):
                raise ValueError("security initializer overlaps another provider")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            sec_init_receipt = {
                "symbol": "SecInit", "source": str(SEC_INIT_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "address": hex(SEC_INIT_ADDRESS), "bytes": len(body),
                "stock_span_bytes": SEC_INIT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + len(body)]),
                "provider_sha256": digest(body),
                "stock_bindings": {"secCb": "0x20072cb8",
                                   "secHciCback": "0x536235",
                                   "HciSecRegister": "0x5367ea"},
                "compile_command": compile_command, "link_command": link_command,
            }
        sec_callback_inits_receipt = None
        if with_sec_callback_inits:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(SEC_INIT_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-1":
                raise ValueError("security callback initialization source ownership changed")
            link_dir = stage / "sec-callback-inits-linked"
            link_dir.mkdir()
            source = ROOT / SEC_INIT_SOURCE
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(link_dir / "gen")}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            if flags.count("-O2") != 1:
                raise ValueError("security callback initialization optimization profile changed")
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS {\n" + "\n".join(
                f".{name} 0x{address:x} : {{ *({input_section}) }}"
                for name, address, _, input_section in SEC_CALLBACK_INIT_LAYOUT) +
                "\n/DISCARD/ : { *(*) }\n}\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), "--defsym=audio_ble_stack_state_20072cb8=0x20072cb8",
                            "--defsym=SecAesHciCback=0x536471",
                            "--defsym=SecCmacHciCback=0x536621",
                            "--defsym=SecEccHciCback=0x5366dd"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            expected_callbacks = {"aes_body": 0x536471, "cmac": 0x536621,
                                  "ecc_body": 0x5366DD}
            entries = []
            for name, address, expected_size, _ in SEC_CALLBACK_INIT_LAYOUT:
                path = link_dir / (name + ".bin")
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".{name}={path}", str(linked)], cwd=ROOT,
                               check=True, stdout=subprocess.DEVNULL)
                body = path.read_bytes()
                if len(body) != expected_size:
                    raise ValueError(f"security callback initializer {name} changed size")
                if name in expected_callbacks and \
                        (struct.unpack_from("<I", body, 8)[0] != 0x20072CB8 or
                         struct.unpack_from("<I", body, 12)[0] != expected_callbacks[name]):
                    raise ValueError(f"security callback initializer {name} bindings changed")
                if name.endswith("entry") and body != b"\x00\xf0\x01\xb8":
                    raise ValueError(f"security callback initializer {name} branch changed")
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + len(body) <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"security callback initializer {name} is not stock-backed")
                if any(start < offset + len(body) and offset < start + size
                       for start, size in providers):
                    raise ValueError(f"security callback initializer {name} overlaps another provider")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                entries.append({"name": name, "address": hex(address), "bytes": len(body),
                                "stock_sha256": digest(stock[offset:offset + len(body)]),
                                "provider_sha256": digest(body)})
            sec_callback_inits_receipt = {
                "source": str(SEC_INIT_SOURCE),
                "source_sha256": digest(source.read_bytes()),
                "sections": entries,
                "stock_bindings": {"secCb": "0x20072cb8", "SecAesHciCback": "0x536471",
                                   "SecCmacHciCback": "0x536621", "SecEccHciCback": "0x5366dd"},
                "compile_command": compile_command, "link_command": link_command,
            }
        hci_handler_init_receipt = None
        if with_hci_handler_init:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == str(HCI_HANDLER_INIT_SOURCE)]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("HCI handler initialization source ownership changed")
            link_dir = stage / "hci-handler-init-linked"
            link_dir.mkdir()
            gen_dir = link_dir / "gen"
            source_builder.generate(source_manifest, gen_dir)
            source = gen_dir / "cordio/ble-host/sources/stack/hci/hci_main.c"
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen_dir)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS { .provider 0x5367f8 : "
                              "{ *(.text.HciHandlerInit) } "
                              "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), "--defsym=hciCb=0x20073870",
                            "--defsym=HciCoreInit=0x52ac02"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            path = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={path}", str(linked)], cwd=ROOT,
                           check=True, stdout=subprocess.DEVNULL)
            body = path.read_bytes()
            if len(body) != HCI_HANDLER_INIT_SOURCE_SIZE or \
                    body[:8] != b"\x43\xf6\x70\x01\xc2\xf2\x07\x01" or \
                    body[12:14] != b"\x00\x20":
                raise ValueError("HCI handler initialization linked layout changed")
            offset = WRAPPER_SIZE + HCI_HANDLER_INIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + HCI_HANDLER_INIT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("HCI handler initialization region is not stock-backed")
            if any(start < offset + len(body) and offset < start + size
                   for start, size in providers):
                raise ValueError("HCI handler initialization overlaps another provider")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            hci_handler_init_receipt = {
                "symbol": "HciHandlerInit", "source": HCI_HANDLER_INIT_SOURCE,
                "source_sha256": digest(source.read_bytes()),
                "upstream_source": units[0]["origin"],
                "address": hex(HCI_HANDLER_INIT_ADDRESS), "bytes": len(body),
                "stock_span_bytes": HCI_HANDLER_INIT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + len(body)]),
                "provider_sha256": digest(body),
                "stock_bindings": {"hciCb": "0x20073870", "HciCoreInit": "0x52ac02"},
                "compile_command": compile_command, "link_command": link_command,
            }
        hci_registers_receipt = None
        if with_hci_registers:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            entry_units = [unit for unit in source_manifest["units"]
                           if unit["source"] == str(HCI_REGISTER_ENTRY_SOURCE)]
            body_units = [unit for unit in source_manifest["units"]
                          if unit["source"] == HCI_HANDLER_INIT_SOURCE]
            if len(entry_units) != 1 or entry_units[0]["profile"] != "g2-apollo-main-2" or \
                    len(body_units) != 1 or body_units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("HCI registration source ownership changed")
            link_dir = stage / "hci-registers-linked"
            link_dir.mkdir()
            gen_dir = link_dir / "gen"
            source_builder.generate(source_manifest, gen_dir)
            entry_source = ROOT / HCI_REGISTER_ENTRY_SOURCE
            body_source = gen_dir / "cordio/ble-host/sources/stack/hci/hci_main.c"
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen_dir)}
            compile_commands = []
            objects = []
            for unit, source, name in ((entry_units[0], entry_source, "entry"),
                                       (body_units[0], body_source, "body")):
                flags = source_builder.unit_argv(source_manifest, unit, ctx)
                obj = link_dir / f"{name}.o"
                command = ["/usr/bin/clang", *flags,
                           "-mllvm", "-enable-machine-outliner=never",
                           "-c", str(source), "-o", str(obj)]
                with (link_dir / f"{name}-compile.log").open("w") as log:
                    subprocess.run(command, cwd=ROOT, check=True,
                                   stdout=log, stderr=subprocess.STDOUT)
                compile_commands.append(command)
                objects.append(obj)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS {\n" + "\n".join(
                f".{name} 0x{address:x} : {{ *({input_section}) }}"
                for name, address, _, input_section in HCI_REGISTER_LAYOUT) +
                "\n/DISCARD/ : { *(*) }\n}\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            *(str(obj) for obj in objects), "--defsym=hciCb=0x20073870"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            if HCI_REGISTER_LAYOUT[3][1] < IOM_SERVICE_ADDRESS + IOM_SERVICE_PROVIDER_SIZE or \
                    HCI_REGISTER_LAYOUT[-1][1] + HCI_REGISTER_LAYOUT[-1][2] > \
                    IOM_SERVICE_ADDRESS + IOM_SERVICE_STOCK_SPAN:
                raise ValueError("HCI registration helper tail space changed")
            entries = []
            for name, address, expected_size, _ in HCI_REGISTER_LAYOUT:
                path = link_dir / (name + ".bin")
                subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                                f".{name}={path}", str(linked)], cwd=ROOT,
                               check=True, stdout=subprocess.DEVNULL)
                body = path.read_bytes()
                if len(body) != expected_size:
                    raise ValueError(f"HCI registration {name} changed size")
                offset = WRAPPER_SIZE + address - LOAD_ADDRESS
                owner = next((region for region in main_accounting["regions"]
                              if region["start"] <= offset and
                              offset + len(body) <= region["end"]), None)
                if owner is None or owner["owner"] != "binary-pull-through":
                    raise ValueError(f"HCI registration {name} is not stock-backed")
                if any(start < offset + len(body) and offset < start + size
                       for start, size in providers):
                    raise ValueError(f"HCI registration {name} overlaps another provider")
                image[offset:offset + len(body)] = body
                providers.append((offset, len(body)))
                entries.append({"name": name, "address": hex(address), "bytes": len(body),
                                "stock_sha256": digest(stock[offset:offset + len(body)]),
                                "provider_sha256": digest(body)})
            hci_registers_receipt = {
                "entry_source": str(HCI_REGISTER_ENTRY_SOURCE),
                "entry_source_sha256": digest(entry_source.read_bytes()),
                "body_source": HCI_HANDLER_INIT_SOURCE,
                "body_source_sha256": digest(body_source.read_bytes()),
                "upstream_source": body_units[0]["origin"],
                "sections": entries, "stock_bindings": {"hciCb": "0x20073870"},
                "compile_commands": compile_commands, "link_command": link_command,
            }
        hci_core_ps_init_receipt = None
        if with_hci_core_ps_init:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == HCI_CORE_PS_INIT_SOURCE]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("HCI core packet service initialization source ownership changed")
            link_dir = stage / "hci-core-ps-init-linked"
            link_dir.mkdir()
            gen_dir = link_dir / "gen"
            source_builder.generate(source_manifest, gen_dir)
            source = gen_dir / "cordio/ble-host/sources/hci/ambiq/hci_core_ps.c"
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen_dir)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS { .provider 0x530c00 : "
                              "{ *(.text.hciCoreInit) } "
                              "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), "--defsym=hciCmdInit=0x52aec6"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            path = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={path}", str(linked)], cwd=ROOT,
                           check=True, stdout=subprocess.DEVNULL)
            body = path.read_bytes()
            if len(body) != HCI_CORE_PS_INIT_SOURCE_SIZE:
                raise ValueError("HCI core packet service initializer linked layout changed")
            offset = WRAPPER_SIZE + HCI_CORE_PS_INIT_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + HCI_CORE_PS_INIT_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("HCI core packet service initializer is not stock-backed")
            if any(start < offset + len(body) and offset < start + size
                   for start, size in providers):
                raise ValueError("HCI core packet service initializer overlaps another provider")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            hci_core_ps_init_receipt = {
                "symbol": "hciCoreInit", "source": HCI_CORE_PS_INIT_SOURCE,
                "source_sha256": digest(source.read_bytes()),
                "upstream_source": units[0]["origin"],
                "address": hex(HCI_CORE_PS_INIT_ADDRESS), "bytes": len(body),
                "stock_span_bytes": HCI_CORE_PS_INIT_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + len(body)]),
                "provider_sha256": digest(body),
                "stock_bindings": {"hciCmdInit": "0x52aec6"},
                "compile_command": compile_command, "link_command": link_command,
            }
        hci_num_cmpl_pkts_receipt = None
        if with_hci_num_cmpl_pkts:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == HCI_CORE_PS_INIT_SOURCE]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("HCI completed packets source ownership changed")
            link_dir = stage / "hci-num-cmpl-pkts-linked"
            link_dir.mkdir()
            gen_dir = link_dir / "gen"
            source_builder.generate(source_manifest, gen_dir)
            source = gen_dir / "cordio/ble-host/sources/hci/ambiq/hci_core_ps.c"
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen_dir)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS { .provider 0x530c08 : "
                              "{ *(.text.hciCoreNumCmplPkts) } "
                              "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            bindings = {"hciCoreCb": 0x20071478, "hciCb": 0x20073870,
                        "hciCoreConnByHandle": 0x52A704, "hciCoreTxReady": 0x52A79E}
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), *(f"--defsym={name}=0x{address:x}"
                                        for name, address in bindings.items())]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            path = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={path}", str(linked)], cwd=ROOT,
                           check=True, stdout=subprocess.DEVNULL)
            body = path.read_bytes()
            if len(body) != HCI_NUM_CMPL_PKTS_SOURCE_SIZE or \
                    body[:4] != b"\x2d\xe9\xf0\x4f":
                raise ValueError("HCI completed packets linked layout changed")
            offset = WRAPPER_SIZE + HCI_NUM_CMPL_PKTS_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + HCI_NUM_CMPL_PKTS_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("HCI completed packets region is not stock-backed")
            if any(start < offset + len(body) and offset < start + size
                   for start, size in providers):
                raise ValueError("HCI completed packets overlaps another provider")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            hci_num_cmpl_pkts_receipt = {
                "symbol": "hciCoreNumCmplPkts", "source": HCI_CORE_PS_INIT_SOURCE,
                "source_sha256": digest(source.read_bytes()),
                "upstream_source": units[0]["origin"],
                "address": hex(HCI_NUM_CMPL_PKTS_ADDRESS), "bytes": len(body),
                "stock_span_bytes": HCI_NUM_CMPL_PKTS_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + len(body)]),
                "provider_sha256": digest(body),
                "stock_bindings": {name: hex(address) for name, address in bindings.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        hci_core_recv_receipt = None
        if with_hci_core_recv:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == HCI_CORE_PS_INIT_SOURCE]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("HCI core receive source ownership changed")
            link_dir = stage / "hci-core-recv-linked"
            link_dir.mkdir()
            gen_dir = link_dir / "gen"
            source_builder.generate(source_manifest, gen_dir)
            source = gen_dir / "cordio/ble-host/sources/hci/ambiq/hci_core_ps.c"
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen_dir)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS { .provider 0x530c88 : "
                              "{ *(.text.hciCoreRecv) } "
                              "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            bindings = {"hciCb": 0x20073870, "WsfMsgEnq": 0x4BF9DE,
                        "WsfSetEvent": 0x52B91E}
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), *(f"--defsym={name}=0x{address:x}"
                                        for name, address in bindings.items())]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            path = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={path}", str(linked)], cwd=ROOT,
                           check=True, stdout=subprocess.DEVNULL)
            body = path.read_bytes()
            if len(body) != HCI_CORE_RECV_SOURCE_SIZE or body[:2] != b"\x10\xb5":
                raise ValueError("HCI core receive linked layout changed")
            offset = WRAPPER_SIZE + HCI_CORE_RECV_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + HCI_CORE_RECV_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("HCI core receive region is not stock-backed")
            if any(start < offset + len(body) and offset < start + size
                   for start, size in providers):
                raise ValueError("HCI core receive overlaps another provider")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            hci_core_recv_receipt = {
                "symbol": "hciCoreRecv", "source": HCI_CORE_PS_INIT_SOURCE,
                "source_sha256": digest(source.read_bytes()),
                "upstream_source": units[0]["origin"],
                "address": hex(HCI_CORE_RECV_ADDRESS), "bytes": len(body),
                "stock_span_bytes": HCI_CORE_RECV_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + len(body)]),
                "provider_sha256": digest(body),
                "stock_bindings": {name: hex(address) for name, address in bindings.items()},
                "compile_command": compile_command, "link_command": link_command,
            }
        hci_core_handler_receipt = None
        if with_hci_core_handler:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == HCI_CORE_PS_INIT_SOURCE]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("HCI core handler source ownership changed")
            link_dir = stage / "hci-core-handler-linked"
            link_dir.mkdir()
            gen_dir = link_dir / "gen"
            source_builder.generate(source_manifest, gen_dir)
            source = gen_dir / "cordio/ble-host/sources/hci/ambiq/hci_core_ps.c"
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen_dir)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            flags[flags.index("-O2")] = "-Oz"
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS { .provider 0x530cb2 : "
                              "{ *(.text.HciCoreHandler) } "
                              "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            bindings = {"hciCb": 0x20073870, "hciCmdTimeout": 0x52AEE6,
                        "WsfMsgDeq": 0x4BF9EC, "hciEvtProcessMsg": 0x56B390,
                        "hciCoreResetSequence": 0x569B56,
                        "hciCoreAclReassembly": 0x52A962,
                        "WsfMsgFree": 0x4BF9B0}
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(obj), *(f"--defsym={name}=0x{address:x}"
                                        for name, address in bindings.items())]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            path = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={path}", str(linked)], cwd=ROOT,
                           check=True, stdout=subprocess.DEVNULL)
            body = bytearray(path.read_bytes())
            if len(body) != HCI_CORE_HANDLER_SOURCE_SIZE or body[:4] != b"\x00\x00\x7c\xb5":
                raise ValueError("HCI core handler linked layout changed")
            # The section's four-byte alignment inserts an entry halfword.  Keep
            # the aligned literal pool and execute a Thumb NOP at the entry.
            body[:2] = b"\x00\xbf"
            offset = WRAPPER_SIZE + HCI_CORE_HANDLER_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + HCI_CORE_HANDLER_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("HCI core handler region is not stock-backed")
            if any(start < offset + len(body) and offset < start + size
                   for start, size in providers):
                raise ValueError("HCI core handler overlaps another provider")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            hci_core_handler_receipt = {
                "symbol": "HciCoreHandler", "source": HCI_CORE_PS_INIT_SOURCE,
                "source_sha256": digest(source.read_bytes()),
                "upstream_source": units[0]["origin"],
                "address": hex(HCI_CORE_HANDLER_ADDRESS), "bytes": len(body),
                "stock_span_bytes": HCI_CORE_HANDLER_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + len(body)]),
                "provider_sha256": digest(body),
                "stock_bindings": {name: hex(address) for name, address in bindings.items()},
                "entry_alignment": "Thumb NOP before four-byte-aligned generated body",
                "compile_command": compile_command, "link_command": link_command,
            }
        hci_handler_receipt = None
        if with_hci_handler:
            spec = importlib.util.spec_from_file_location("g2_source_builder", ROOT / "tools/build/sources.py")
            source_builder = importlib.util.module_from_spec(spec)
            spec.loader.exec_module(source_builder)
            source_manifest = json.loads((ROOT / "g2/src/sources.json").read_text())
            units = [unit for unit in source_manifest["units"]
                     if unit["source"] == HCI_HANDLER_INIT_SOURCE]
            if len(units) != 1 or units[0]["profile"] != "g2-apollo-main-70":
                raise ValueError("HCI dispatch source ownership changed")
            link_dir = stage / "hci-handler-linked"
            link_dir.mkdir()
            gen_dir = link_dir / "gen"
            source_builder.generate(source_manifest, gen_dir)
            source = gen_dir / "cordio/ble-host/sources/stack/hci/hci_main.c"
            ctx = {"root": str(ROOT), "out": str(link_dir), "gen": str(gen_dir)}
            flags = source_builder.unit_argv(source_manifest, units[0], ctx)
            obj = link_dir / "source.o"
            compile_command = ["/usr/bin/clang", *flags,
                               "-mllvm", "-enable-machine-outliner=never",
                               "-c", str(source), "-o", str(obj)]
            with (link_dir / "compile.log").open("w") as log:
                subprocess.run(compile_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            aligned_obj = link_dir / "aligned.o"
            subprocess.run(["arm-none-eabi-objcopy", "--set-section-alignment",
                            ".text.HciHandler=2", str(obj), str(aligned_obj)],
                           cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
            script = link_dir / "layout.ld"
            script.write_text("SECTIONS { .provider 0x536816 : "
                              "{ *(.text.HciHandler) } "
                              "/DISCARD/ : { *(*) } }\n")
            linked = link_dir / "provider.elf"
            bindings = {"HciCoreHandler": HCI_CORE_HANDLER_ADDRESS}
            link_command = ["arm-none-eabi-ld", "-T", str(script), "-o", str(linked),
                            str(aligned_obj),
                            "--defsym=HciCoreHandler=0x530cb2"]
            with (link_dir / "link.log").open("w") as log:
                subprocess.run(link_command, cwd=ROOT, check=True,
                               stdout=log, stderr=subprocess.STDOUT)
            path = link_dir / "provider.bin"
            subprocess.run(["arm-none-eabi-objcopy", "--dump-section",
                            f".provider={path}", str(linked)], cwd=ROOT,
                           check=True, stdout=subprocess.DEVNULL)
            body = b"\xc0\xb2" + path.read_bytes()
            if len(body) != HCI_HANDLER_SOURCE_SIZE or body[2:] != b"\xfa\xf7\x4c\xba":
                raise ValueError("HCI dispatch linked layout changed")
            offset = WRAPPER_SIZE + HCI_HANDLER_ADDRESS - LOAD_ADDRESS
            owner = next((region for region in main_accounting["regions"]
                          if region["start"] <= offset and
                          offset + HCI_HANDLER_STOCK_SIZE <= region["end"]), None)
            if owner is None or owner["owner"] != "binary-pull-through":
                raise ValueError("HCI dispatch handler region is not stock-backed")
            if any(start < offset + len(body) and offset < start + size
                   for start, size in providers):
                raise ValueError("HCI dispatch handler overlaps another provider")
            image[offset:offset + len(body)] = body
            providers.append((offset, len(body)))
            hci_handler_receipt = {
                "symbol": "HciHandler", "source": HCI_HANDLER_INIT_SOURCE,
                "source_sha256": digest(source.read_bytes()),
                "upstream_source": units[0]["origin"],
                "address": hex(HCI_HANDLER_ADDRESS), "bytes": len(body),
                "stock_span_bytes": HCI_HANDLER_STOCK_SIZE,
                "stock_sha256": digest(stock[offset:offset + len(body)]),
                "provider_sha256": digest(body),
                "stock_bindings": {name: hex(address) for name, address in bindings.items()},
                "entry_adapter": "uxtb r0,r0 preserves stock event-byte ABI",
                "compile_command": compile_command, "link_command": link_command,
            }
        struct.pack_into("<I", image, 4, zlib.crc32(image[8:]) & 0xFFFFFFFF)
        if zlib.crc32(image[8:]) & 0xFFFFFFFF != struct.unpack_from("<I", image, 4)[0]:
            raise ValueError("application wrapper CRC mismatch")

        manifest = json.loads((ROOT / "g2/manifests/g2-2.2.6.10.json").read_text())
        payloads = {
            component["name"]: (bytes(image) if component["name"] == "apollo_main" else
                                (baseline / "payloads" / Path(component["provider"]["path"]).name).read_bytes())
            for component in manifest["components"]
        }
        packager = load_packager()
        bundle, _ = packager.assemble_evenota(manifest, payloads)
        packager.validate_evenota_image(bundle, manifest)
        (stage / PAYLOAD).write_bytes(image)
        (stage / "mainapp.bin").write_bytes(image[WRAPPER_SIZE:])
        bundle_name = ("g2-boot-source-candidate.evenota.bin" if with_icache else
                       "g2-watchdog-source-candidate.evenota.bin")
        (stage / bundle_name).write_bytes(bundle)
        (stage / "provider.bin").write_bytes(provider)
        changed = [index for index, (left, right) in enumerate(zip(stock, image)) if left != right]
        if any(not any(start <= index < start + size for start, size in providers)
               and index not in range(4, 8)
               for index in changed):
            raise ValueError("unexpected mutation outside watchdog and wrapper CRC")
        receipt = {
            "schema": 1,
            "status": "simulator_candidate",
            "source_completeness_proven": False,
            "source": str(SOURCE),
            "source_sha256": digest((ROOT / SOURCE).read_bytes()),
            "qualification": {"candidate_units": 1, "compiled_units": 1,
                              "selected_exact_regions": qualification_report.get("selected_regions", 0)},
            "link_command": link_command,
            "stock_region": {"address": hex(ADDRESS), "size": PROVIDER_SIZE,
                             "sha256": digest(stock[offset:offset + PROVIDER_SIZE])},
            "source_region": {"address": hex(ADDRESS), "size": PROVIDER_SIZE,
                              "sha256": digest(provider)},
            "payload_sha256": digest(image),
            "bundle_sha256": digest(bundle),
            "changed_payload_offsets": [hex(index) for index in changed],
            "apollo_main_binary_pull_through_bytes": main_accounting["totals"]["binary-pull-through"] - sum(size for _, size in providers),
            "apollo_main_source_built_bytes": main_accounting["totals"]["source-built"] + sum(size for _, size in providers),
            "icache_provider": icache_receipt,
            "boot_delay_provider": delay_receipt,
            "reset_status_provider": reset_receipt,
            "wdt_config_provider": wdt_config_receipt,
            "wdt_start_provider": wdt_start_receipt,
            "wdt_stop_provider": wdt_stop_receipt,
            "wdt_restart_provider": wdt_restart_receipt,
            "clock_request_provider": clock_request_receipt,
            "clock_release_provider": clock_release_receipt,
            "clock_release_all_provider": clock_release_all_receipt,
            "clock_user_provider": clock_user_receipt,
            "clock_set_provider": clock_set_receipt,
            "clock_bit_count_provider": clock_bit_count_receipt,
            "clock_any_provider": clock_any_receipt,
            "clock_count_provider": clock_count_receipt,
            "xtal_status_provider": xtal_status_receipt,
            "xtal_release_provider": xtal_release_receipt,
            "xtal_request_provider": xtal_request_receipt,
            "clock_counter_wait_provider": clock_counter_wait_receipt,
            "hfadj_disable_provider": hfadj_disable_receipt,
            "hf2adj_disable_provider": hf2adj_disable_receipt,
            "hfadj_apply_provider": hfadj_apply_receipt,
            "hf2adj_apply_provider": hf2adj_apply_receipt,
            "clock_config_provider": clock_config_receipt,
            "lfrc_request_provider": lfrc_request_receipt,
            "lfrc_release_provider": lfrc_release_receipt,
            "xtal_ls_request_provider": xtal_ls_request_receipt,
            "xtal_ls_release_provider": xtal_ls_release_receipt,
            "ext_request_provider": ext_request_receipt,
            "ext_release_provider": ext_release_receipt,
            "hfrc_release_provider": hfrc_release_receipt,
            "hfrc2_release_provider": hfrc2_release_receipt,
            "syspll_release_provider": syspll_release_receipt,
            "audio_clock_stop_provider": audio_clock_stop_receipt,
            "pdm_clock_enable_provider": pdm_clock_enable_receipt,
            "i2s_clock_enable_provider": i2s_clock_enable_receipt,
            "pdm_clock_disable_provider": pdm_clock_disable_receipt,
            "codec_pin_write_provider": codec_pin_write_receipt,
            "codec_gpio_selector_provider": codec_gpio_selector_receipt,
            "gpio_input_provider": gpio_input_receipt,
            "nvic_helper_providers": nvic_helper_receipts,
            "gpio_table_provider": gpio_table_receipt,
            "gpio_bank_isr_providers": gpio_bank_isr_receipts,
            "gpio_irq59_provider": gpio_irq59_receipt,
            "gpio_service_provider": gpio_service_receipt,
            "gpio_irq_clear_provider": gpio_irq_clear_receipt,
            "gpio_irq_status_provider": gpio_irq_status_receipt,
            "gpio_interrupt_suite_providers": gpio_interrupt_suite_receipts,
            "gpio_state_write_provider": gpio_state_write_receipt,
            "gpio_pinconfig_provider": gpio_pinconfig_receipt,
            "gpio_interrupt_control_provider": gpio_interrupt_control_receipt,
            "iom_irq_helper_providers": iom_irq_receipts,
            "iom_cq_helper_providers": iom_cq_receipts,
            "iom_program_dma_provider": iom_program_dma_receipt,
            "iom_interrupt_service_provider": iom_service_receipt,
            "iom_disable_provider": iom_disable_receipt,
            "iom_lifecycle_providers": iom_lifecycle_receipts,
            "iom_transfer_providers": iom_transfer_receipts,
            "iom_control_providers": iom_control_receipts,
            "iom_cq_reset_provider": iom_cq_reset_receipt,
            "iom_divider_providers": iom_divider_receipts,
            "iom_recover_provider": iom_recover_receipt,
            "iom_radio_config_providers": iom_radio_config_receipts,
            "iom_transfer_loop_providers": iom_transfer_loop_receipts,
            "radio_platform_pins_provider": radio_platform_receipt,
            "radio_context_init_provider": radio_context_receipt,
            "radio_acquire_provider": radio_acquire_receipt,
            "radio_reset_provider": radio_reset_receipt,
            "radio_alt_mode_provider": radio_alt_mode_receipt,
            "radio_switch_provider": radio_switch_receipt,
            "radio_serial_byte_providers": radio_serial_byte_receipts,
            "radio_bus_select_provider": radio_bus_select_receipt,
            "radio_tx_space_provider": radio_tx_space_receipt,
            "radio_exchange_begin_provider": radio_exchange_begin_receipt,
            "radio_context_check_provider": radio_context_check_receipt,
            "radio_context_setup_provider": radio_context_setup_receipt,
            "radio_reset_wait_provider": radio_reset_wait_receipt,
            "radio_recover_pulse_provider": radio_recover_pulse_receipt,
            "radio_pin_reset_provider": radio_pin_reset_receipt,
            "radio_exchange_receive_provider": radio_exchange_receive_receipt,
            "radio_command_exchange_provider": radio_command_exchange_receipt,
            "radio_reconfigure_cells_providers": radio_reconfigure_cells_receipts,
            "radio_erase_info_provider": radio_erase_info_receipt,
            "radio_erase_nvm_provider": radio_erase_nvm_receipt,
            "radio_crc_remote_provider": radio_crc_remote_receipt,
            "radio_update_write_provider": radio_update_write_receipt,
            "radio_write_command_provider": radio_write_command_receipt,
            "radio_update_current_provider": radio_update_current_receipt,
            "radio_update_check_provider": radio_update_check_receipt,
            "radio_crc_local_provider": radio_crc_local_receipt,
            "radio_pump_prepare_provider": radio_pump_prepare_receipt,
            "radio_read_command_provider": radio_read_command_receipt,
            "radio_read_revision_provider": radio_read_revision_receipt,
            "radio_recover_special_provider": radio_recover_special_receipt,
            "radio_recover_read_provider": radio_recover_read_receipt,
            "radio_recover_set_provider": radio_recover_set_receipt,
            "radio_recover_commit_provider": radio_recover_commit_receipt,
            "radio_nvm_commit_provider": radio_nvm_commit_receipt,
            "radio_update_attempt_provider": radio_update_attempt_receipt,
            "radio_header_copy_provider": radio_header_copy_receipt,
            "radio_file_size_provider": radio_file_size_receipt,
            "radio_file_mode_provider": radio_file_mode_receipt,
            "radio_stack_reset_provider": radio_stack_reset_receipt,
            "radio_mode_state_provider": radio_mode_state_receipt,
            "radio_mux_on_provider": radio_mux_on_receipt,
            "radio_identifier_caps_provider": radio_identifier_caps_receipt,
            "radio_identifier_provider": radio_identifier_receipt,
            "radio_identifier_details_provider": radio_identifier_details_receipt,
            "radio_state_prepare_provider": radio_state_prepare_receipt,
            "ble_subsystem_primary_provider": ble_subsystem_primary_receipt,
            "ble_subsystem_rows_provider": ble_subsystem_rows_receipt,
            "ble_subsystem_link_provider": ble_subsystem_link_receipt,
            "ble_subsystem_init_provider": ble_subsystem_init_receipt,
            "ble_privacy_start_provider": ble_privacy_start_receipt,
            "ble_hci_core_init_provider": ble_hci_core_init_receipt,
            "ble_stack_state2_provider": ble_stack_state2_receipt,
            "ble_stack_state0_provider": ble_stack_state0_receipt,
            "ble_stack_shift1_provider": ble_stack_shift1_receipt,
            "ble_calc128_providers": ble_calc128_receipts,
            "ble_wsf_msg_send_provider": ble_wsf_msg_receipt,
            "ble_wsf_msg_alloc_free_providers": ble_wsf_msg_alloc_free_receipts,
            "ble_wsf_msg_data_alloc_provider": ble_wsf_msg_data_alloc_receipt,
            "ble_wsf_msg_enq_provider": ble_wsf_msg_enq_receipt,
            "ble_wsf_queue_enq_provider": ble_wsf_queue_enq_receipt,
            "ble_wsf_queue_deq_provider": ble_wsf_queue_deq_receipt,
            "ble_wsf_queue_push_provider": ble_wsf_queue_push_receipt,
            "ble_wsf_queue_insert_provider": ble_wsf_queue_insert_receipt,
            "ble_wsf_queue_remove_provider": ble_wsf_queue_remove_receipt,
            "ble_wsf_queue_count_provider": ble_wsf_queue_count_receipt,
            "ble_wsf_os_next_provider": ble_wsf_os_next_receipt,
            "ble_wsf_msg_deq_peek_providers": ble_wsf_msg_deq_peek_receipts,
            "ble_wsf_os_ready_provider": ble_wsf_os_ready_receipt,
            "ble_wsf_task_lock_providers": ble_wsf_task_lock_receipts,
            "ble_wsf_cs_providers": ble_wsf_cs_receipts,
            "ble_wsf_task_msg_queue_provider": ble_wsf_task_msg_queue_receipt,
            "ble_wsf_task_set_ready_provider": ble_wsf_task_set_ready_receipt,
            "ble_wsf_os_event_provider": ble_wsf_os_event_receipt,
            "ble_wsf_os_init_provider": ble_wsf_os_init_receipt,
            "ble_wsf_set_event_provider": ble_wsf_set_event_receipt,
            "ble_wsf_timer_expired_provider": ble_wsf_timer_expired_receipt,
            "ble_wsf_dispatcher_provider": ble_wsf_dispatcher_receipt,
            "ble_wsf_timer_interval_providers": ble_wsf_timer_interval_receipts,
            "ble_wsf_timer_ticks_provider": ble_wsf_timer_ticks_receipt,
            "ble_wsf_timer_init_provider": ble_wsf_timer_init_receipt,
            "ble_wsf_timer_start_stop_providers": ble_wsf_timer_start_stop_receipts,
            "ble_wsf_timer_remove_provider": ble_wsf_timer_remove_receipt,
            "ble_wsf_timer_insert_provider": ble_wsf_timer_insert_receipt,
            "ble_hci_core_setter_providers": ble_hci_core_setter_receipts,
            "ble_hci_reset_suite_providers": ble_hci_reset_suite_receipts,
            "ble_hci_cmd_init_provider": ble_hci_cmd_init_receipt,
            "ble_hci_cmd_timeout_provider": ble_hci_cmd_timeout_receipt,
            "ble_hci_cmd_recv_cmpl_provider": ble_hci_cmd_recv_cmpl_receipt,
            "ble_hci_cmd_alloc_provider": ble_hci_cmd_alloc_receipt,
            "ble_hci_disconnect_provider": ble_hci_disconnect_receipt,
            "ble_hci_cmd_send_provider": ble_hci_cmd_send_receipt,
            "ble_hci_read_p256_provider": ble_hci_read_p256_receipt,
            "ble_hci_read_max_data_len_provider": ble_hci_read_max_data_len_receipt,
            "ble_hci_le_encrypt_provider": ble_hci_le_encrypt_receipt,
            "ble_hci_noarg_read_providers": ble_hci_noarg_read_receipts,
            "ble_hci_ltk_response_providers": ble_hci_ltk_response_receipts,
            "ble_hci_read_remote_feat_provider": ble_hci_read_remote_feat_receipt,
            "ble_hci_set_adv_enable_provider": ble_hci_set_adv_enable_receipt,
            "ble_hci_set_adv_data_provider": ble_hci_set_adv_data_receipt,
            "ble_hci_set_adv_param_provider": ble_hci_set_adv_param_receipt,
            "ble_hci_set_event_mask_provider": ble_hci_set_event_mask_receipt,
            "ble_hci_rand_scan_providers": ble_hci_rand_scan_receipts,
            "ble_hci_scan_data_providers": ble_hci_scan_data_receipts,
            "ble_hci_encrypt_classic_providers": ble_hci_encrypt_classic_receipts,
            "ble_hci_rssi_providers": ble_hci_rssi_receipts,
            "ble_hci_event_mask_providers": ble_hci_event_masks_receipts,
            "ble_hci_auth_timeout_providers": ble_hci_auth_timeout_receipts,
            "ble_hci_resolving_list_providers": ble_hci_resolving_list_receipts,
            "ble_hci_resolving_control_providers": ble_hci_resolving_controls_receipts,
            "ble_hci_vendor_cmd_providers": ble_hci_vendor_cmd_receipts,
            "ble_hci_peer_sca_providers": ble_hci_peer_sca_receipts,
            "ble_slave_features_providers": ble_slave_features_receipts,
            "ble_slave_sec_req_providers": ble_slave_sec_req_receipts,
            "ble_slave_ltk_rsp_providers": ble_slave_ltk_rsp_receipts,
            "atts_ccc_accessor_providers": atts_ccc_accessor_receipts,
            "atts_ccc_enabled_providers": atts_ccc_enabled_receipts,
            "atts_sign_accessor_providers": atts_sign_accessor_receipts,
            "atts_sign_lookup_provider": atts_sign_lookup_receipt,
            "em9305_interrupt_providers": em9305_interrupt_receipts,
            "em9305_disable_provider": em9305_disable_receipt,
            "atts_csf_hash_status_provider": atts_csf_hash_status_receipt,
            "atts_ccc_init_provider": atts_ccc_init_receipt,
            "atts_ccc_clear_provider": atts_ccc_clear_receipt,
            "atts_ccc_free_provider": atts_ccc_free_receipt,
            "atts_ccc_alloc_provider": atts_ccc_alloc_receipt,
            "atts_ccc_get_provider": atts_ccc_get_receipt,
            "atts_ccc_main_provider": atts_ccc_main_receipt,
            "atts_ccc_read_provider": atts_ccc_read_receipt,
            "atts_ccc_write_provider": atts_ccc_write_receipt,
            "atts_ccc_cback_provider": atts_ccc_cback_receipt,
            "atts_ccc_register_provider": atts_ccc_register_receipt,
            "atts_ccc_table_len_provider": atts_ccc_table_len_receipt,
            "atts_csf_get_status_provider": atts_csf_get_status_receipt,
            "atts_csf_register_provider": atts_csf_register_receipt,
            "svc_core_gatt_cback_provider": svc_core_gatt_cback_receipt,
            "svc_core_car_update_provider": svc_core_car_update_receipt,
            "svc_core_add_group_provider": svc_core_add_group_receipt,
            "svc_dis_add_group_provider": svc_dis_add_group_receipt,
            "even_service_groups_provider": even_service_groups_receipt,
            "sec_init_provider": sec_init_receipt,
            "sec_callback_inits_provider": sec_callback_inits_receipt,
            "hci_handler_init_provider": hci_handler_init_receipt,
            "hci_registers_provider": hci_registers_receipt,
            "hci_core_ps_init_provider": hci_core_ps_init_receipt,
            "hci_num_cmpl_pkts_provider": hci_num_cmpl_pkts_receipt,
            "hci_core_recv_provider": hci_core_recv_receipt,
            "hci_core_handler_provider": hci_core_handler_receipt,
            "hci_handler_provider": hci_handler_receipt,
            "limits": ["Only the named bounded functions are replaced by source providers.",
                       "The remaining payload bytes retain stock or other baseline ownership.",
                       "Simulator execution and hardware behavior require separate verification."],
        }
        (stage / "overlay-report.json").write_text(json.dumps(receipt, indent=2) + "\n")
        stage.rename(output)
    print(json.dumps({"output": str(output), "payload_sha256": receipt["payload_sha256"],
                      "bundle_sha256": receipt["bundle_sha256"]}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--with-icache", action="store_true",
                        help="also replace the 68-byte instruction-cache enable function")
    parser.add_argument("--with-boot-delay", action="store_true",
                        help="also replace the 12-byte pre-scheduler millisecond delay function")
    parser.add_argument("--with-reset-status", action="store_true",
                        help="also replace the 96-byte reset-status capture function")
    parser.add_argument("--with-wdt-config", action="store_true",
                        help="also replace the 80-byte watchdog HAL configuration function")
    parser.add_argument("--with-wdt-start", action="store_true",
                        help="also replace the 72-byte watchdog HAL start function")
    parser.add_argument("--with-wdt-stop", action="store_true",
                        help="also replace the 66-byte watchdog HAL stop function")
    parser.add_argument("--with-wdt-restart", action="store_true",
                        help="also replace the 20-byte watchdog HAL restart function")
    parser.add_argument("--with-clock-request", action="store_true",
                        help="also replace the 70-byte clock manager request function")
    parser.add_argument("--with-clock-release", action="store_true",
                        help="also replace the 70-byte clock manager release function")
    parser.add_argument("--with-clock-release-all", action="store_true",
                        help="also replace the 42-byte clock manager release-all function")
    parser.add_argument("--with-clock-user", action="store_true",
                        help="also replace the 32-byte clock manager user lookup function")
    parser.add_argument("--with-clock-set", action="store_true",
                        help="also replace the 84-byte clock manager bitmap setter function")
    parser.add_argument("--with-clock-bit-count", action="store_true",
                        help="also replace the 40-byte clock manager population-count function")
    parser.add_argument("--with-clock-any", action="store_true",
                        help="also replace the 34-byte clock manager any-request function")
    parser.add_argument("--with-clock-count", action="store_true",
                        help="also replace the 38-byte clock manager user-count function")
    parser.add_argument("--with-xtal-status", action="store_true",
                        help="also replace the 30-byte XTAL status function")
    parser.add_argument("--with-xtal-release", action="store_true",
                        help="also replace the 88-byte XTAL release function")
    parser.add_argument("--with-xtal-request", action="store_true",
                        help="also replace the 246-byte XTAL request function")
    parser.add_argument("--with-clock-counter-wait", action="store_true",
                        help="also replace the 32-byte oscillator counter wait function")
    parser.add_argument("--with-hfadj-disable", action="store_true",
                        help="also replace the 8-byte HFADJ disable function")
    parser.add_argument("--with-hf2adj-disable", action="store_true",
                        help="also replace the 8-byte HF2ADJ disable function")
    parser.add_argument("--with-hfadj-apply", action="store_true",
                        help="also replace the 84-byte HFADJ apply function")
    parser.add_argument("--with-hf2adj-apply", action="store_true",
                        help="also replace the 12-byte HF2ADJ apply function")
    parser.add_argument("--with-clock-config", action="store_true",
                        help="also replace the 34-byte clock configuration dispatcher")
    parser.add_argument("--with-lfrc-request", action="store_true",
                        help="also replace the 44-byte LFRC request function")
    parser.add_argument("--with-lfrc-release", action="store_true",
                        help="also replace the 38-byte LFRC release function")
    parser.add_argument("--with-xtal-ls-request", action="store_true",
                        help="also replace the 56-byte XTAL LS request function")
    parser.add_argument("--with-xtal-ls-release", action="store_true",
                        help="also replace the 38-byte XTAL LS release function")
    parser.add_argument("--with-ext-request", action="store_true",
                        help="also replace the 64-byte external clock request function")
    parser.add_argument("--with-ext-release", action="store_true",
                        help="also replace the 64-byte external clock release function")
    parser.add_argument("--with-hfrc-release", action="store_true",
                        help="also replace the 56-byte HFRC release function")
    parser.add_argument("--with-hfrc2-release", action="store_true",
                        help="also replace the 100-byte HFRC2 release function")
    parser.add_argument("--with-syspll-release", action="store_true",
                        help="also replace the 106-byte SYSPLL release function")
    parser.add_argument("--with-audio-clock-stop", action="store_true",
                        help="also replace the 104-byte audio clock stop function")
    parser.add_argument("--with-pdm-clock-enable", action="store_true",
                        help="also replace the 36-byte PDM clock enable function")
    parser.add_argument("--with-i2s-clock-enable", action="store_true",
                        help="also replace the 180-byte I2S clock enable function")
    parser.add_argument("--with-pdm-clock-disable", action="store_true",
                        help="also replace the 32-byte PDM clock disable function")
    parser.add_argument("--with-codec-pin-write", action="store_true",
                        help="also replace the 24-byte codec GPIO write function")
    parser.add_argument("--with-codec-gpio-selector", action="store_true",
                        help="also replace the 150-byte codec GPIO selector function")
    parser.add_argument("--with-gpio-input", action="store_true",
                        help="also replace the 44-byte GPIO input getter function")
    parser.add_argument("--with-nvic-helpers", action="store_true",
                        help="also replace the GPIO NVIC enable and priority helper functions")
    parser.add_argument("--with-gpio-table", action="store_true",
                        help="also replace the 256-byte board GPIO table initializer")
    parser.add_argument("--with-gpio-bank-isrs", action="store_true",
                        help="also replace the three GPIO bank ISR functions")
    parser.add_argument("--with-gpio-irq59", action="store_true",
                        help="also replace the 44-byte GPIO IRQ59 handler")
    parser.add_argument("--with-gpio-service", action="store_true",
                        help="also replace the 104-byte GPIO interrupt service function")
    parser.add_argument("--with-gpio-irq-clear", action="store_true",
                        help="also replace the 46-byte GPIO IRQ clear function")
    parser.add_argument("--with-gpio-irq-status", action="store_true",
                        help="also replace the 76-byte GPIO IRQ status function")
    parser.add_argument("--with-gpio-interrupt-suite", action="store_true",
                        help="also replace four GPIO status, clear, registration, and read functions")
    parser.add_argument("--with-gpio-state-write", action="store_true",
                        help="also replace the 108-byte GPIO state write function")
    parser.add_argument("--with-gpio-pinconfig", action="store_true",
                        help="also replace the 116-byte GPIO pin configuration function")
    parser.add_argument("--with-gpio-interrupt-control", action="store_true",
                        help="also replace the 212-byte GPIO interrupt control function")
    parser.add_argument("--with-iom-irq-helpers", action="store_true",
                        help="also replace three IOM interrupt helper functions")
    parser.add_argument("--with-iom-cq-helpers", action="store_true",
                        help="also replace three IOM command queue helper functions")
    parser.add_argument("--with-iom-program-dma", action="store_true",
                        help="also replace the 84-byte IOM DMA programming function")
    parser.add_argument("--with-iom-interrupt-service", action="store_true",
                        help="also replace the 544-byte IOM interrupt service function")
    parser.add_argument("--with-iom-disable", action="store_true",
                        help="also replace the 96-byte IOM disable function")
    parser.add_argument("--with-iom-lifecycle", action="store_true",
                        help="also replace IOM initialize, enable, and uninitialize")
    parser.add_argument("--with-iom-transfer-helpers", action="store_true",
                        help="also replace IOM transfer validator and command encoder")
    parser.add_argument("--with-iom-control-helpers", action="store_true",
                        help="also replace IOM submodule enable and interrupt error helpers")
    parser.add_argument("--with-iom-cq-reset", action="store_true",
                        help="also replace IOM command queue reset")
    parser.add_argument("--with-iom-divider", action="store_true",
                        help="also replace IOM divider arithmetic and control functions")
    parser.add_argument("--with-iom-recover", action="store_true",
                        help="also replace IOM transfer error recovery")
    parser.add_argument("--with-iom-radio-config", action="store_true",
                        help="also replace IOM radio configuration and power control")
    parser.add_argument("--with-iom-transfer-loops", action="store_true",
                        help="also replace IOM receive and send loops")
    parser.add_argument("--with-radio-platform-pins", action="store_true",
                        help="also replace EM9305 radio platform pin setup")
    parser.add_argument("--with-radio-context-init", action="store_true",
                        help="also replace EM9305 radio context initialization")
    parser.add_argument("--with-radio-acquire", action="store_true",
                        help="also replace EM9305 radio resource acquisition")
    parser.add_argument("--with-radio-reset", action="store_true",
                        help="also replace EM9305 radio resource reset")
    parser.add_argument("--with-radio-alt-mode", action="store_true",
                        help="also replace EM9305 serial mode pin reconfiguration")
    parser.add_argument("--with-radio-switch", action="store_true",
                        help="also replace EM9305 radio enable pin switch")
    parser.add_argument("--with-radio-serial-bytes", action="store_true",
                        help="also replace EM9305 bit-banged serial byte read and write")
    parser.add_argument("--with-radio-bus-select", action="store_true",
                        help="also replace EM9305 serial bus selection")
    parser.add_argument("--with-radio-tx-space", action="store_true",
                        help="also replace EM9305 transmit-space polling")
    parser.add_argument("--with-radio-exchange-begin", action="store_true",
                        help="also replace EM9305 radio request send")
    parser.add_argument("--with-radio-context-check", action="store_true",
                        help="also replace EM9305 radio context check")
    parser.add_argument("--with-radio-context-setup", action="store_true",
                        help="also replace EM9305 radio context setup")
    parser.add_argument("--with-radio-reset-wait", action="store_true",
                        help="also replace EM9305 radio reset wait")
    parser.add_argument("--with-radio-recover-pulse", action="store_true",
                        help="also replace EM9305 radio recovery pulse")
    parser.add_argument("--with-radio-pin-reset", action="store_true",
                        help="also replace EM9305 radio reset pin sequence")
    parser.add_argument("--with-radio-exchange-receive", action="store_true",
                        help="also replace EM9305 radio response receive")
    parser.add_argument("--with-radio-command-exchange", action="store_true",
                        help="also replace EM9305 radio command exchange")
    parser.add_argument("--with-radio-reconfigure-cells", action="store_true",
                        help="also replace EM9305 radio configuration RAM cells")
    parser.add_argument("--with-radio-erase-info", action="store_true",
                        help="also replace EM9305 radio info-page erase command")
    parser.add_argument("--with-radio-erase-nvm", action="store_true",
                        help="also replace EM9305 radio NVM main-area erase command")
    parser.add_argument("--with-radio-crc-remote", action="store_true",
                        help="also replace EM9305 remote CRC request")
    parser.add_argument("--with-radio-update-write", action="store_true",
                        help="also replace EM9305 update data-write loop")
    parser.add_argument("--with-radio-write-command", action="store_true",
                        help="also replace EM9305 vendor register write command")
    parser.add_argument("--with-radio-update-current", action="store_true",
                        help="also replace EM9305 current-image CRC verification")
    parser.add_argument("--with-radio-update-check", action="store_true",
                        help="also replace EM9305 update CRC check")
    parser.add_argument("--with-radio-crc-local", action="store_true",
                        help="also replace local CRC function and table from C")
    parser.add_argument("--with-radio-pump-prepare", action="store_true",
                        help="also replace EM9305 pump setup routine")
    parser.add_argument("--with-radio-read-command", action="store_true",
                        help="also replace EM9305 vendor register read command")
    parser.add_argument("--with-radio-read-revision", action="store_true",
                        help="also replace EM9305 firmware revision read wrapper")
    parser.add_argument("--with-radio-recover-special", action="store_true",
                        help="also replace EM9305 recovery special command")
    parser.add_argument("--with-radio-recover-read", action="store_true",
                        help="also replace EM9305 recovery read command")
    parser.add_argument("--with-radio-recover-set", action="store_true",
                        help="also replace EM9305 recovery set command")
    parser.add_argument("--with-radio-recover-commit", action="store_true",
                        help="also replace EM9305 recovery commit command")
    parser.add_argument("--with-radio-nvm-commit", action="store_true",
                        help="also replace EM9305 NVM info page commit")
    parser.add_argument("--with-radio-update-attempt", action="store_true",
                        help="also replace EM9305 firmware update attempt")
    parser.add_argument("--with-radio-header-copy", action="store_true",
                        help="also replace EM9305 image header copy")
    parser.add_argument("--with-radio-file-size", action="store_true",
                        help="also replace EM9305 image file size helper")
    parser.add_argument("--with-radio-file-mode", action="store_true",
                        help="also replace EM9305 image file mode helper")
    parser.add_argument("--with-radio-stack-reset", action="store_true",
                        help="also replace EM9305 vendor stack reset helper")
    parser.add_argument("--with-radio-mode-state", action="store_true",
                        help="also replace EM9305 radio mode state selector")
    parser.add_argument("--with-radio-mux-on", action="store_true",
                        help="also replace EM9305 radio IRQ priority helper")
    parser.add_argument("--with-radio-identifier-caps", action="store_true",
                        help="also replace EM9305 radio identifier capabilities")
    parser.add_argument("--with-radio-identifier", action="store_true",
                        help="also replace EM9305 radio identifier dispatcher")
    parser.add_argument("--with-radio-identifier-details", action="store_true",
                        help="also replace EM9305 radio identifier details")
    parser.add_argument("--with-radio-state-prepare", action="store_true",
                        help="also replace EM9305 radio watchdog preparation")
    parser.add_argument("--with-ble-subsystem-primary", action="store_true",
                        help="also replace BLE subsystem event callback")
    parser.add_argument("--with-ble-subsystem-rows", action="store_true",
                        help="also replace BLE subsystem row initializer")
    parser.add_argument("--with-ble-subsystem-link", action="store_true",
                        help="also replace BLE subsystem link initializer")
    parser.add_argument("--with-ble-subsystem-init", action="store_true",
                        help="also replace BLE subsystem coordinator")
    parser.add_argument("--with-ble-privacy-start", action="store_true",
                        help="also replace BLE privacy startup")
    parser.add_argument("--with-ble-hci-core-init", action="store_true",
                        help="also replace BLE HCI core initializer")
    parser.add_argument("--with-ble-stack-state2", action="store_true",
                        help="also replace BLE stack state-two handoff")
    parser.add_argument("--with-ble-stack-state0", action="store_true",
                        help="also replace BLE stack state-zero transition")
    parser.add_argument("--with-ble-stack-shift1", action="store_true",
                        help="also replace BLE stack CMAC key shift")
    parser.add_argument("--with-ble-calc128-trio", action="store_true",
                        help="also replace three BLE Calc128 helpers")
    parser.add_argument("--with-ble-wsf-msg-send", action="store_true",
                        help="also replace BLE WSF message send")
    parser.add_argument("--with-ble-wsf-msg-alloc-free", action="store_true",
                        help="also replace BLE WSF message allocation and free")
    parser.add_argument("--with-ble-wsf-msg-data-alloc", action="store_true",
                        help="also replace BLE WSF data allocation")
    parser.add_argument("--with-ble-wsf-msg-enq", action="store_true",
                        help="also replace BLE WSF message enqueue")
    parser.add_argument("--with-ble-wsf-queue-enq", action="store_true",
                        help="also replace BLE WSF queue enqueue")
    parser.add_argument("--with-ble-wsf-queue-deq", action="store_true",
                        help="also replace BLE WSF queue dequeue")
    parser.add_argument("--with-ble-wsf-queue-push", action="store_true",
                        help="also replace BLE WSF queue push")
    parser.add_argument("--with-ble-wsf-queue-insert", action="store_true",
                        help="also replace BLE WSF queue insert")
    parser.add_argument("--with-ble-wsf-queue-remove", action="store_true",
                        help="also replace BLE WSF queue remove")
    parser.add_argument("--with-ble-wsf-queue-count", action="store_true",
                        help="also replace BLE WSF queue count")
    parser.add_argument("--with-ble-wsf-os-next", action="store_true",
                        help="also replace BLE WSF next handler registration")
    parser.add_argument("--with-ble-wsf-msg-deq-peek", action="store_true",
                        help="also replace BLE WSF message dequeue and peek")
    parser.add_argument("--with-ble-wsf-os-ready", action="store_true",
                        help="also replace BLE WSF ready to sleep")
    parser.add_argument("--with-ble-wsf-task-lock", action="store_true",
                        help="also replace BLE WSF task lock and unlock")
    parser.add_argument("--with-ble-wsf-cs", action="store_true",
                        help="also replace BLE WSF critical-section entry and exit")
    parser.add_argument("--with-ble-wsf-task-msg-queue", action="store_true",
                        help="also replace BLE WSF task message queue")
    parser.add_argument("--with-ble-wsf-task-set-ready", action="store_true",
                        help="also replace BLE WSF task ready-bit setter")
    parser.add_argument("--with-ble-wsf-os-event", action="store_true",
                        help="also replace BLE WSF OS event wake path")
    parser.add_argument("--with-ble-wsf-os-init", action="store_true",
                        help="also replace BLE WSF OS task-state initialization")
    parser.add_argument("--with-ble-wsf-set-event", action="store_true",
                        help="also replace BLE WSF handler-event setter")
    parser.add_argument("--with-ble-wsf-timer-expired", action="store_true",
                        help="also replace BLE WSF expired-timer service")
    parser.add_argument("--with-ble-wsf-dispatcher", action="store_true",
                        help="also replace BLE WSF OS dispatcher")
    parser.add_argument("--with-ble-wsf-timer-interval", action="store_true",
                        help="also replace BLE WSF timer update and next expiration")
    parser.add_argument("--with-ble-wsf-timer-ticks", action="store_true",
                        help="also replace BLE WSF timer tick service")
    parser.add_argument("--with-ble-wsf-timer-init", action="store_true",
                        help="also replace BLE WSF timer initialization and callback")
    parser.add_argument("--with-ble-wsf-timer-start-stop", action="store_true",
                        help="also replace BLE WSF timer start and stop helpers")
    parser.add_argument("--with-ble-wsf-timer-remove", action="store_true",
                        help="also replace BLE WSF timer list removal")
    parser.add_argument("--with-ble-wsf-timer-insert", action="store_true",
                        help="also replace BLE WSF timer list insertion")
    parser.add_argument("--with-ble-hci-core-setters", action="store_true",
                        help="also replace BLE HCI core receive limit and feature setters")
    parser.add_argument("--with-ble-hci-reset-suite", action="store_true",
                        help="also replace BLE HCI reset sequence and command helpers")
    parser.add_argument("--with-ble-hci-cmd-init", action="store_true",
                        help="also replace BLE HCI command initialization and timeout")
    parser.add_argument("--with-ble-hci-cmd-recv-cmpl", action="store_true",
                        help="also replace BLE HCI command completion")
    parser.add_argument("--with-ble-hci-cmd-alloc", action="store_true",
                        help="also replace BLE HCI command allocation")
    parser.add_argument("--with-ble-hci-disconnect", action="store_true",
                        help="also replace BLE HCI disconnect command")
    parser.add_argument("--with-ble-hci-cmd-send", action="store_true",
                        help="also replace BLE HCI command queue send")
    parser.add_argument("--with-ble-hci-read-p256", action="store_true",
                        help="also replace BLE HCI local P256 public key read command")
    parser.add_argument("--with-ble-hci-read-max-data-len", action="store_true",
                        help="also replace BLE HCI maximum data length read command")
    parser.add_argument("--with-ble-hci-le-encrypt", action="store_true",
                        help="also replace BLE HCI LE encrypt command")
    parser.add_argument("--with-ble-hci-noarg-reads", action="store_true",
                        help="also replace five BLE HCI no-argument read commands")
    parser.add_argument("--with-ble-hci-ltk-responses", action="store_true",
                        help="also replace two BLE HCI LTK response commands")
    parser.add_argument("--with-ble-hci-read-remote-feat", action="store_true",
                        help="also replace BLE HCI remote feature read command")
    parser.add_argument("--with-ble-hci-set-adv-enable", action="store_true",
                        help="also replace BLE HCI advertising enable command")
    parser.add_argument("--with-ble-hci-set-adv-data", action="store_true",
                        help="also replace BLE HCI advertising data command")
    parser.add_argument("--with-ble-hci-set-adv-param", action="store_true",
                        help="also replace BLE HCI advertising parameters command")
    parser.add_argument("--with-ble-hci-set-event-mask", action="store_true",
                        help="also replace BLE HCI event mask command")
    parser.add_argument("--with-ble-hci-rand-scan", action="store_true",
                        help="also replace BLE HCI random address and scan enable commands")
    parser.add_argument("--with-ble-hci-scan-data", action="store_true",
                        help="also replace BLE HCI scan parameters and response data commands")
    parser.add_argument("--with-ble-hci-encrypt-classic", action="store_true",
                        help="also replace HCI start encryption and classic read commands")
    parser.add_argument("--with-ble-hci-rssi", action="store_true",
                        help="also replace the HCI read RSSI command")
    parser.add_argument("--with-ble-hci-event-masks", action="store_true",
                        help="also replace both classic HCI event mask commands")
    parser.add_argument("--with-ble-hci-auth-timeout", action="store_true",
                        help="also replace the HCI authenticated payload timeout write")
    parser.add_argument("--with-ble-hci-resolving-list", action="store_true",
                        help="also replace LE resolving list add, remove, and clear commands")
    parser.add_argument("--with-ble-hci-resolving-controls", action="store_true",
                        help="also replace LE resolving size, enable, and privacy commands")
    parser.add_argument("--with-ble-hci-vendor-cmd", action="store_true",
                        help="also replace the generic HCI vendor command")
    parser.add_argument("--with-ble-hci-peer-sca", action="store_true",
                        help="also replace the HCI peer SCA request command")
    parser.add_argument("--with-ble-slave-features", action="store_true",
                        help="also replace the BLE slave feature message constructor")
    parser.add_argument("--with-ble-slave-sec-req", action="store_true",
                        help="also replace the BLE slave security request message constructor")
    parser.add_argument("--with-ble-slave-ltk-rsp", action="store_true",
                        help="also replace the BLE slave LTK response message constructor")
    parser.add_argument("--with-atts-ccc-accessors", action="store_true",
                        help="also replace ATT CCC get and set accessors from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-enabled", action="store_true",
                        help="also replace the ATT CCC security enabled check from Cordio C")
    parser.add_argument("--with-atts-sign-accessors", action="store_true",
                        help="also replace the ATT signing accessors from G2 C")
    parser.add_argument("--with-atts-sign-lookup", action="store_true",
                        help="also replace the ATT signing connection lookup from pinned Cordio C")
    parser.add_argument("--with-em9305-interrupts", action="store_true",
                        help="also replace EM9305 GPIO interrupt helpers from G2 C")
    parser.add_argument("--with-em9305-disable", action="store_true",
                        help="also replace EM9305 pin shutdown from G2 C")
    parser.add_argument("--with-atts-csf-hash-status", action="store_true",
                        help="also replace ATT CSF hash status from G2 C")
    parser.add_argument("--with-atts-ccc-init", action="store_true",
                        help="also replace ATT CCC table initialization from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-clear", action="store_true",
                        help="also replace ATT CCC table clearing from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-free", action="store_true",
                        help="also replace ATT CCC table free helper from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-alloc", action="store_true",
                        help="also replace ATT CCC table allocation helper from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-get", action="store_true",
                        help="also replace ATT CCC table lookup helper from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-main", action="store_true",
                        help="also replace ATT CCC read and write callback from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-read", action="store_true",
                        help="also replace ATT CCC value reader from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-write", action="store_true",
                        help="also replace ATT CCC value writer from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-cback", action="store_true",
                        help="also replace ATT CCC event callback from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-register", action="store_true",
                        help="also replace ATT CCC register from pinned Cordio C")
    parser.add_argument("--with-atts-ccc-table-len", action="store_true",
                        help="also replace ATT CCC table length from pinned Cordio C")
    parser.add_argument("--with-atts-csf-get-status", action="store_true",
                        help="also replace ATT CSF hash status getter from C")
    parser.add_argument("--with-atts-csf-register", action="store_true",
                        help="also replace ATT CSF registration from C")
    parser.add_argument("--with-svc-core-gatt-cback", action="store_true",
                        help="also replace core GATT callback registration from pinned Cordio C")
    parser.add_argument("--with-svc-core-car-update", action="store_true",
                        help="also replace core central-address update from pinned Cordio C")
    parser.add_argument("--with-svc-core-add-group", action="store_true",
                        help="also replace core service group registration from pinned Cordio C")
    parser.add_argument("--with-svc-dis-add-group", action="store_true",
                        help="also replace device information group registration from C")
    parser.add_argument("--with-even-service-groups", action="store_true",
                        help="also replace product service group registration from C")
    parser.add_argument("--with-sec-init", action="store_true",
                        help="also replace Cordio security initialization from C")
    parser.add_argument("--with-sec-callback-inits", action="store_true",
                        help="also replace Cordio AES, CMAC and ECC callback initialization from C")
    parser.add_argument("--with-hci-handler-init", action="store_true",
                        help="also replace Cordio HCI handler initialization from C")
    parser.add_argument("--with-hci-registers", action="store_true",
                        help="also replace HCI event, security and ACL registration from pinned Cordio C")
    parser.add_argument("--with-hci-core-ps-init", action="store_true",
                        help="also replace HCI core packet service initialization from pinned Cordio C")
    parser.add_argument("--with-hci-num-cmpl-pkts", action="store_true",
                        help="also replace HCI number-of-completed-packets handling from pinned Cordio C")
    parser.add_argument("--with-hci-core-recv", action="store_true",
                        help="also replace HCI receive enqueue and event dispatch from pinned Cordio C")
    parser.add_argument("--with-hci-core-handler", action="store_true",
                        help="also replace HCI receive handler from pinned Cordio C")
    parser.add_argument("--with-hci-handler", action="store_true",
                        help="also replace HCI dispatch handler from pinned Cordio C")
    args = parser.parse_args()
    build(args.baseline, args.out, args.with_icache, args.with_boot_delay,
          args.with_reset_status, args.with_wdt_config, args.with_wdt_start,
          args.with_wdt_stop, args.with_wdt_restart, args.with_clock_request,
          args.with_clock_release, args.with_clock_release_all, args.with_clock_user,
          args.with_clock_set, args.with_clock_bit_count, args.with_clock_any,
          args.with_clock_count, args.with_xtal_status, args.with_xtal_release,
          args.with_xtal_request, args.with_clock_counter_wait, args.with_hfadj_disable,
          args.with_hf2adj_disable, args.with_hfadj_apply, args.with_hf2adj_apply,
          args.with_clock_config, args.with_lfrc_request, args.with_lfrc_release,
          args.with_xtal_ls_request, args.with_xtal_ls_release, args.with_ext_request,
          args.with_ext_release, args.with_hfrc_release, args.with_hfrc2_release,
          args.with_syspll_release, args.with_audio_clock_stop,
          args.with_pdm_clock_enable, args.with_i2s_clock_enable,
          args.with_pdm_clock_disable, args.with_codec_pin_write,
          args.with_codec_gpio_selector, args.with_gpio_input,
          args.with_nvic_helpers, args.with_gpio_table,
          args.with_gpio_bank_isrs, args.with_gpio_irq59,
          args.with_gpio_service, args.with_gpio_irq_clear,
          args.with_gpio_irq_status, args.with_gpio_interrupt_suite,
          args.with_gpio_state_write, args.with_gpio_pinconfig,
          args.with_gpio_interrupt_control, args.with_iom_irq_helpers,
          args.with_iom_cq_helpers, args.with_iom_program_dma,
          args.with_iom_interrupt_service, args.with_iom_disable,
          args.with_iom_lifecycle, args.with_iom_transfer_helpers,
          args.with_iom_control_helpers, args.with_iom_cq_reset,
          args.with_iom_divider, args.with_iom_recover,
          args.with_iom_radio_config, args.with_iom_transfer_loops,
          args.with_radio_platform_pins, args.with_radio_context_init,
          args.with_radio_acquire, args.with_radio_reset,
          args.with_radio_alt_mode, args.with_radio_switch,
          args.with_radio_serial_bytes, args.with_radio_bus_select,
          args.with_radio_tx_space, args.with_radio_exchange_begin,
          args.with_radio_context_check, args.with_radio_context_setup,
          args.with_radio_reset_wait, args.with_radio_recover_pulse,
          args.with_radio_pin_reset, args.with_radio_exchange_receive,
          args.with_radio_command_exchange, args.with_radio_reconfigure_cells,
          args.with_radio_erase_info, args.with_radio_erase_nvm,
          args.with_radio_crc_remote, args.with_radio_update_write,
          args.with_radio_write_command, args.with_radio_update_current,
          args.with_radio_update_check, args.with_radio_crc_local,
          args.with_radio_pump_prepare, args.with_radio_read_command,
          args.with_radio_read_revision, args.with_radio_recover_special,
          args.with_radio_recover_read, args.with_radio_recover_set,
          args.with_radio_recover_commit, args.with_radio_nvm_commit,
          args.with_radio_update_attempt, args.with_radio_header_copy,
          args.with_radio_file_size, args.with_radio_file_mode,
          args.with_radio_stack_reset, args.with_radio_mode_state,
          args.with_radio_mux_on, args.with_radio_identifier_caps,
          args.with_radio_identifier, args.with_radio_identifier_details,
          args.with_radio_state_prepare, args.with_ble_subsystem_primary,
          args.with_ble_subsystem_rows, args.with_ble_subsystem_link,
          args.with_ble_subsystem_init, args.with_ble_privacy_start,
          args.with_ble_hci_core_init, args.with_ble_stack_state2,
          args.with_ble_stack_state0, args.with_ble_stack_shift1,
          args.with_ble_calc128_trio, args.with_ble_wsf_msg_send,
          args.with_ble_wsf_msg_alloc_free, args.with_ble_wsf_msg_data_alloc,
          args.with_ble_wsf_msg_enq, args.with_ble_wsf_queue_enq,
          args.with_ble_wsf_queue_deq, args.with_ble_wsf_queue_push,
          args.with_ble_wsf_queue_insert, args.with_ble_wsf_queue_remove,
          args.with_ble_wsf_queue_count, args.with_ble_wsf_os_next,
          args.with_ble_wsf_msg_deq_peek, args.with_ble_wsf_os_ready,
          args.with_ble_wsf_task_lock, args.with_ble_wsf_cs,
          args.with_ble_wsf_task_msg_queue, args.with_ble_wsf_task_set_ready,
          args.with_ble_wsf_os_event, args.with_ble_wsf_os_init,
          args.with_ble_wsf_set_event, args.with_ble_wsf_timer_expired,
          args.with_ble_wsf_dispatcher, args.with_ble_wsf_timer_interval,
          args.with_ble_wsf_timer_ticks, args.with_ble_wsf_timer_init,
          args.with_ble_wsf_timer_start_stop, args.with_ble_wsf_timer_remove,
          args.with_ble_wsf_timer_insert, args.with_ble_hci_core_setters,
          args.with_ble_hci_reset_suite, args.with_ble_hci_cmd_init,
          args.with_ble_hci_cmd_recv_cmpl, args.with_ble_hci_cmd_alloc,
          args.with_ble_hci_disconnect, args.with_ble_hci_cmd_send,
          args.with_ble_hci_read_p256, args.with_ble_hci_read_max_data_len,
          args.with_ble_hci_le_encrypt, args.with_ble_hci_noarg_reads,
          args.with_ble_hci_ltk_responses, args.with_ble_hci_read_remote_feat,
          args.with_ble_hci_set_adv_enable, args.with_ble_hci_set_adv_data,
          args.with_ble_hci_set_adv_param, args.with_ble_hci_set_event_mask,
          args.with_ble_hci_rand_scan, args.with_ble_hci_scan_data,
          args.with_ble_hci_encrypt_classic, args.with_ble_hci_rssi,
          args.with_ble_hci_event_masks, args.with_ble_hci_auth_timeout,
          args.with_ble_hci_resolving_list,
          args.with_ble_hci_resolving_controls, args.with_ble_hci_vendor_cmd,
          args.with_ble_hci_peer_sca, args.with_ble_slave_features,
          args.with_ble_slave_sec_req, args.with_ble_slave_ltk_rsp,
          args.with_atts_ccc_accessors, args.with_atts_ccc_enabled,
          args.with_atts_sign_accessors, args.with_atts_sign_lookup,
          args.with_em9305_interrupts, args.with_em9305_disable,
          args.with_atts_csf_hash_status, args.with_atts_ccc_init,
          args.with_atts_ccc_clear, args.with_atts_ccc_free,
          args.with_atts_ccc_alloc, args.with_atts_ccc_get,
          args.with_atts_ccc_main, args.with_atts_ccc_read,
          args.with_atts_ccc_write, args.with_atts_ccc_cback,
          args.with_atts_ccc_register, args.with_atts_ccc_table_len,
          args.with_atts_csf_get_status, args.with_atts_csf_register,
          args.with_svc_core_gatt_cback, args.with_svc_core_car_update,
          args.with_svc_core_add_group, args.with_svc_dis_add_group,
          args.with_even_service_groups, args.with_sec_init,
          args.with_sec_callback_inits, args.with_hci_handler_init,
          args.with_hci_registers, args.with_hci_core_ps_init,
          args.with_hci_num_cmpl_pkts, args.with_hci_core_recv,
          args.with_hci_core_handler, args.with_hci_handler)
