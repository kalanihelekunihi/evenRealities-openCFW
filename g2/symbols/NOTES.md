
## TDK ICM-45608 IMU driver pass (2026-11-26)
- IMU is TDK ICM-45608 (binary strings `icm45608`, `imu_icm45608`). Public TDK icm456xx driver cloned to `third-party/upstream/tdk-icm456xx-driver` (github tdk-invn-oss/motion.mcu.icm45686.driver, releases 2.0.1..3.0.0 in its history).
- `inv_imu_transport.c` matches 0x508E5C..0x508FA6 exactly (9 names, Strong; map_tdk_transport.tsv).
- 0x504784..0x508E58 (~90 rows) is the IMU driver body above the transport, but its shape (e.g. 760 B / 1708 B sram-heavy functions at 0x506BD2/0x506ECA, many read_sram/write_sram users) does not match any public release of driver.c/driver_advanced.c/edmp.c in order or call graph. Left unnamed; needs the ICM-45608-specific vendor drop.

## FreeType ftsystem/ftglyph/ftstroke + LVGL leftovers pass (2026-11-26)

- lv_ftsystem.c (7), ftglyph.c + ftstroke.c (49) named from source order; FreeType defines
  functions at column 2 so definitions were listed with a custom regex, not cgraph.
- LVGL: lv_display getters/setters (12), lv_rb/lv_freertos/lv_fs (11), lv_obj_class, obj_pos
  transform helpers, obj_draw dsc inits, lv_scale.c statics 0x5C9FEC..0x5CB402 (15),
  lv_freetype_outline vector/callbacks 0x529E88..0x529F78, lv_draw_buf handler init 0x48AA60..0x48AAA2.
- lv_memzero is static inline (stdlib/lv_string.h); 28 per-TU copies matched by exact body.
- New tool build/ws-single-20261123/clonematch.py: names unnamed rows whose body equals a
  Strong/Proven named row after normalizing bl targets (21 style-getter copies). A clone of
  am_hal_interrupt_master_disable at 0x47DCE4 was left unnamed on purpose.
- Unnamed (size <= 16384, empty/FUN_): 2326.

## FreeRTOS tasks/queue/port + LVGL/FreeType/spotmgr sandwich pass (2026-11-26, 23:55 CST)

Unnamed (size <= 16384, empty/FUN_) went from 2326 to 2034. Maps are in build/ws-single-20261123/ and were applied with seqapply (fill-empty only):

- `map_frtos_tasks.tsv` (41): FreeRTOS-Kernel V10.5.1 tasks.c in definition order, from xTaskCreateStatic 0x454820 through prvAddCurrentTaskToDelayedList 0x455FA8. It includes vTaskSwitchContext 0x4551B4 (caller PendSV), prvIdleTask 0x4555F0, priority inherit/disinherit 0x4558CC/0x45596E/0x455A1C, and the task-notify family 0x455AFC–0x455F5E (callers osThreadFlags* / lv_thread_sync_*).
- `map_frtos_queue_port.tsv` (36): queue.c from xQueueGenericReset 0x441516 to vQueueWaitForMessageRestricted 0x442030. It also covers port.c (IAR ARM_CM33_NTZ): prvTaskExitError 0x44207C, prvSetupFPU 0x4420A6, vPortYield 0x4420BC, vPortEnter/ExitCritical 0x4420D0/0x4420E8, pxPortInitialiseStack 0x44215A, xPortStartScheduler 0x4421E2 and xPortIsInsideInterrupt 0x442228, plus the CMSIS __NVIC_EnableIRQ/__NVIC_SetPriority inlines 0x442238/0x442256.
- `map_lv_color2.tsv` (8): lv_color_to_int/hex/make/color32_make/white/black/premultiply/color16_premultiply, 0x441016–0x4410EE.
- `map_spotmgr22.tsv` (5): pcm2_2 internal_power_domain_set, power_ton_adjust, state_transition_sequence_determine, temperature_transition_separate and simobuck_init_aft_enable (0x5A4D00). The transition_sequence_N rows (0x5A1F04–0x5A40B6) are still unnamed because the function-pointer table isn't in the flash image as plain words and the #if variants are ambiguous.
- `map_lv_misc5.tsv` (16): slider bar wrappers, lv_draw_buf buf_malloc/buf_free/buf_align, lv_style is_const/get_prop_inlined/get_prop_group, lv_draw_task_get_fill_dsc/border_dsc, lv_dpx 0x44FF44 and lv_obj_center 0x4409FA.
- `map_lv_misc6.tsv` (9): switch anim cbs, keyboard update_map/update_ctrl_map, calendar get_month_length/is_leap_year, and draw_label lv_text_is_marker/glyph_dsc_init/hex_char_to_num.
- These were applied earlier in the same session but hadn't been noted here: map_lv_misc3, map_lv_ambiq_draw, map_lv_ambiq_units, map_lv_array_inl, map_lv_area, map_lv_math_color, map_lv_text_btnm, map_lv_utf8, map_lv_misc4 and map_ft_sfnt2 (see each map's evidence column). 0x489934 was renamed from lv_text_get_width_with_flags to lv_text_get_width because the body has no is_cmd call; the prior name is kept in evidence.

Rows left alone on purpose:
- The lv_mem/tlsf wrappers 0x4840C8–0x484234 are a vendor-customized mutex+tlsf pool, so I couldn't tie them to an upstream name.
- 0x44FC42 (returns disp+0x34 != NULL) has no upstream match.
- These rows are row-boundary or data artifacts, not functions: 0x440A18/0x440A1C, 0x5DF880 (mid tt_face_free_name), 0x5B00FC and 0x5E006A (literal data).

## LVGL misc / BSP / UART / InvenSense IMU+mag pass (2026-11-27, 00:04 CST)

Unnamed (size <= 16 KiB, empty/FUN_) went from 2034 to 1894. All maps are in build/ws-single-20261123/.

- map_lv_misc7.tsv (23, Strong): LVGL arc/spinner/button/obj-style inlines, draw_buf flag, flex init, arc draw dsc, FreeType gzip inflate_* (infblock/infcodes/inftrees/infutil include order).
- map_bsp.tsv (9, Inferred): am_bsp low_power_init and iom/i2s/pdm/mspi pin enable/disable, named from caller roles because am_bsp.c is not in the tree.
- map_uart2.tsv (3, Strong): am_hal_uart flags_get, interrupt_enable, interrupt_disable.
- map_imu_mrm.tsv (5) and map_imu_edmp.tsv (30), both Strong: inv_imu_edmp_mrm.c, the inv_imu_edmp.c tail, and extended_features aid_*.
- map_imu_drv.tsv (50 Strong + 1 Inferred): inv_imu_driver_advanced.c, inv_imu_driver.c, and the head of inv_imu_edmp.c. Each one is checked against its register immediates (WHO_AM_I 0x72, PWR_MGMT0 0x10, ACCEL/GYRO_CONFIG0 0x1B/0x1C, FIFO_CONFIG 0x1D, INT regs 0x16/0x19, and so on).
- map_imu_mag.tsv (14, Strong): inv_imu_i2cm.c, the Ict1531x magnetometer driver, and the Ict1531xSerif.h inlines. The existing row 0x55D63C "codec_wrapper_delay" is really Ict1531x wait_us; I left it as is.
- map_invn_mag.tsv (5 Strong + 1 Inferred): invn_mag.c glue. 0x508AB4 is a vendor-modified enable_automrm.
- Skipped:
  - 0x4C2B30
  - the cmdq/syspll gap 0x53916E-0x539304
  - 0x5082D0-0x50842E (b2s order conflict)
  - 0x508A4E, 0x508B5A, 0x508E58 (no source body match)
