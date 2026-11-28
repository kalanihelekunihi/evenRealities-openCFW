
## IAR init / CLI / vectors / HAL utils+cmdq pass (2026-11-26 23:09 CST)

- `build/ws-single-20261123/iarinit.py` decodes the IAR init table 0x75D3C8..0x75D410 (`__iar_zero_init3` 0x5FA01E x2, `__iar_lz77_init_single3` 0x43A11E x3) into `raminit_00000040.bin` (ITCM 24 B: `br_util_delay_cycles`), `raminit_20000000.bin`, `raminit_20080000.bin`.
- FreeRTOS+CLI command records at RAM 0x200030E4..0x20003660 give 76 handlers -> `prvCommand_<cmd>` (map_cli.tsv; filesystem table Strong after the `__func__`-proven prvCommand_mv/df, rest Inferred; 6 rows split, 14 gap rows added).
- IAR startup named: Reset_Handler (row end fixed to 0x5E4250), __low_level_init, __iar_program_start, __iar_init_vfp, __cmain, __iar_data_init3, exit/_exit, lz77/zero init (map_iarstart.tsv).
- Vector table 0x438000: 15 handlers named `<IRQ>_IRQHandler` from apollo510.h IRQn (map_vectors.tsv), plus SysTick_Handler -> xTaskIncrementTick 0x45504C.
- SDK5 am_hal_utils delay trio 0x4807A0/0x4807FC/0x480826 and am_hal_cmdq run 0x538D18..0x53916E (map_utils.tsv, map_cmdq.tsv).
- Unnamed (size <= 16384): 2909 -> 2818.

## 2026-11-27 02:20 CST — naming wave (unnamed 233 → 119)
- IAR float math: iar_FSin/iar_FAtan cores, sinf/cosf/atan2f/asinf/atanf/acosf, fmodf, floorf_bits/roundf_bits/ceilf(+bits), truncf shim, frexp/dscale core-reg shims; math_errno_domain_set (+veneer).
- IAR strtod chain: strtod -> _Stod -> _Stodx (0x542C20), _Stodx_core_regs (from _Scanf); semihost_exit / semihost_report_exception.
- Ambiq HAL exact matches: am_hal_mram_main_words_program, am_hal_mram_main_program, nv_program_main2 helper.
- Cordio: AppMasterSecProcDmMsg (vendor-extended). LVGL: is_transformed (Strong), tileview event cb/create/add_tile, get_instance_size and lv_rb_minimum_from boundary fixes. LZ4 helpers (isLittleEndian/read16/write32/readLE16/wildCopy8, Strong).
- TinyFrame TF_WriteImpl hook; vApplicationGetTimerTaskMemory; lv_port_disp_init/ui_lvgl_init.
- Terminal UI FSM table 0x650580..0x651380 decoded ({u32 next, fn} entries, 0x140-byte state rows); 16 action handlers + session-list helpers named.
- Boundary fixes: News_Widget_ext_init true entry 0x4F4670; overlapping fragment rows merged/deleted (0x440A1A/1C, 0x44D232/34, 0x541BC2, 0x5C379A/9C, 0x4F4678).
- InvenSense b2s edmp, codec uart porting (xx_uart_*), dashboard validators, board power helpers.

## 2026-11-27 02:33 CST — naming wave continued (unnamed 119 → 83)

- spotmgr pcm2_2: powerStateTransitionSeq[] recovered from the IAR init-data copy at 0x79198D. Added transition_sequence_1 (0x5A20E8), 3/4/5 (0x5A2462/0x5A2586/0x5A26BE), 7 (0x5A29A0, new row), 22 (0x5A3E80, new row), 23 (0x5A3FE8). The old 0x5A28C0 "transition_sequence_7" is slot 6 (table slot 7 = 0x5A29A1) and was renamed.
- spotmgr pcm2_0 tail in source order: simobuck_init_bfr/aft_enable, simobuck_lp_autosw_init/enable/disable (exact constants), pcm2_0_init, default_reset.
- memcmp (0x4751C8, 64 callers), tanf (0x563F40), am_hal_ota_add (0x475230, exact), SvcDisAddGroup (0x53618C), hci_drv_error_recover (0x4B4DC4 = ERROR_RECOVER body), s200_system_hw_init (0x5CDD14).
- lv_fs_littlefs driver: fs_close/fs_read/fs_write/fs_seek/fs_tell (fs_read and fs_tell new rows; old "lv_fs_write" row renamed fs_write since it calls lfs_file_write directly).
- lv_obj_set_style_pad_all copies at 0x45EC7C and 0x4D2B9C; style_pad_all 0x460128 absorbed its 0x460150 tail.
- box_detect getters/case_info_copy/send_case_info_to_peer, ui_display_timer0_init, disp_mgr_fb_sync_offset_clamped, otp_access_ready_wait, nema_load_default_shaders, _Scanf helpers (scan_get_char/unget_char/set_contains), _Printf helpers (_Litob, dmul_pow10).
- 18 empty-sha rows remain; all predate this wave.

## 2026-11-27 02:38 CST — naming wave continued (unnamed 83 → 70)

- NemaGFX: 0x5144FA is the real nema_cl_get_bound (returns ctx->bound_cl, same field nema_extend_bound_cl checks); old 0x513E4C guess contradicted by its body (flag-gated ambiq_color_register slot 3) and renamed ambiq_color_register_slot3_cond with its 0x513E56 tail merged. Also nema_context_ptr_get, nema_cl_add_interrupt_cmd (NEMA_INTERRUPT 0xF8), nema_rb_hw_reset (CLID/CMDRINGSTOP/0xF0/0xF4), nema_vg_line_intersect, nema_raster_triangle_fan_f.
- secHciCback (0x536234, before SecInit), conversate_note_collapse (0x5B7556), elog_set_filter_tag (0x43D406), lv_display_flush_is_last (0x44FC42, flushing_last @+0x34), am_util_delay_ms (0x4910F4), lz4 read_variable_length (0x54EE90), _Litob/dmul_pow10.
- Observation, not applied: 0x491102 "codec_wrapper_delay" is byte-for-byte the am_util_delay_us body (66 callers); left named because ws-hwdrivers code may use that name.
- lsset-a tests.c fixed at 01:33 (uint16 layout kind); rerun queued.

### 2026-11-27 13:11 CST (ws-app specs, cont.)
- inv-a: the 3 diffs were test-made. read_mreg returns before filling the caller buffer when the IREG address write fails, so inv_imu_edmp_wait_for_idle (stock 0x508282) tests edmp_idle (bit 1, both sides agree; regmap_le.h IPREG_MISC 0xa297) on stack garbage. f_sleep now ignores 5 us polls once `garb` is set. Rebuilt + requeued.
- elg-a m20 (elog_hexdump overflow clamp) survived because rows never reached 1024 bytes; 1/8 hexdumps now use width 200-299. Rebuilt + requeued.
- lvtree-a (getters) was already EQUIVALENT 2000/2000, 9/9 mutants. New lvtree-b: whole lv_obj_tree.c, lv_obj_set_parent 0x44d94c + lv_obj_move_to_index 0x44daca, 10 mutants, realloc arena; BUILD_OK, queued.
- lvdraw-a one-bit diff = real ABI difference: stock lv_draw_image_dsc_t.blend_mode is 3 bits (bfi #0,#3 at 0x452b04; reader ands #7 at 0x4c7652/0x4c765e in Ambiq dispatch 0x4c7548), upstream 344c7c31 declares 4. New patch g2/config-recovered/lvgl/tools-patches/lvgl-g2-image-dsc-blend-mode-3bit.patch (not applied; the vendored tree stays pristine). lvdraw-a masks bit 3 of +0x51 until the patch is applied; requeued.

### 2026-11-27 13:27 CST (ws-app specs, cont.)
- lvobj-b (lv_obj_event non-draw codes, 16 mutants) and lvobj-c (COVER_CHECK/DRAW_MAIN/DRAW_POST + scrollbar dsc, 17 mutants): BUILD_OK, queued.
- lvlbl-a (first widget: lv_label.c 0x499416..0x49acae, 20 mutants; text/static/long modes incl. dots + scroll anims, selection,
  letter_pos/letter_on/is_char_under_pos, ins_text): BUILD_OK, queued. utf8 helpers bound to stock lv_text_utf8_* 0x489dbc..0x489e6e;
  anim exec_cb compared by behavioural token (probe label offset.x/y); label layout asserted (text 0x2c .. offset 0x54, size 0x60).
- lan-a EQUIVALENT (1500 tests, 24/24 mutants killed): TSV lv_anim_delete, lv_anim_get, lv_anim_path_ease_in/out/in_out and
  anim_timer upgraded Inferred to Strong.

### 2026-11-27 13:35 CST (ws-app specs, cont.)
- lvbtnm-a (lv_buttonmatrix.c API + layout 0x5c16d8..0x5c2af2, 23 mutants): BUILD_OK, queued. Layout asserted (map_p 0x2c .. btn_id_sel 0x40, size 0x48).
- lvta-a (lv_textarea.c 0x5c7914..0x5c8ffc, 29 mutants; add_char/add_text/delete/set_text, cursor pos/left/right/up/down, password hider +
  auto-hide anim, accepted chars / max length, insert-replace): BUILD_OK, queued. Layout asserted from constructor 0x5c84d4 (label 0x2c ..
  cursor 0x48, bitfield byte 0x70, size 0x74). Stock static ta_insert_replace is at 0x200746d0 (literal 0x5c8fdc in insert_handler);
  the LV_EVENT_INSERT hook writes both it and the globalized C static. Label calls go to stock lv_label_* (validated separately by lvlbl-a).
- lvdraw-a now EQUIVALENT (2000 tests, 12/12 killed) with blend_mode compared as the stock 3-bit field; lsy-a (lv_style.c, 11/11) and
  lva-a (lv_area.c, 10/10) EQUIVALENT. TSV upgraded Inferred to Strong: lv_obj_init_draw_line_dsc, lv_obj_refresh_ext_draw_size,
  lv_obj_get_layer_type, lv_style_reset, lv_style_prop_get_default, lv_style_is_empty, lv_area_is_on, lv_area_align.

### 2026-11-27 13:48 CST (ws-app specs, cont.)
- lvrol-a (lv_roller.c 0x50ea10..0x50f810, 17 mutants), lvbar-a (lv_bar.c 0x55751e..0x55802e, 15 mutants), lvarc-a (lv_arc.c 0x5bfaf4..0x5c1048,
  22 mutants incl. get_angle 0x5C0B28): BUILD_OK, queued. ltm-a mutant 6 replaced (old `>` in lv_timer_time_remaining was equivalent; now `> period + 1`).
- lvscl-a (lv_scale.c section/tick helpers: find_section_tick_idx 0x5cb1a8, is_major_tick 0x5cb402, build_custom_label_text 0x5cb2c8,
  store_main/section_line_tick_width_compensation 0x5cb252/0x5cb310, get_center 0x5ca934; 16 mutants): BUILD_OK, queued. Layout matches
  upstream: constructor 0x5c9e92 (ll_init(+0x2c, 0x38), mode byte +0x3c, ticks bitfield +0x48, draw_ticks_on_top +0x4c bit0, angle_range
  +0x50 = 270, rotation +0x54 = 135, custom_label_cnt +0x58, last/first tick width +0x5c/+0x60).
- lvspn-a (lv_spinbox_updatevalue 0x5cc4a6, 9 mutants): BUILD_OK, queued. Struct value +0x74 .. bitfield +0x84.
- TSV flag (not edited): row lv_spinbox_updatevalue 0x5CC4A6 size 518 is too long. The function ends at 0x5cc5c8 (pop pc at 0x5cc5c4),
  literal pool to 0x5cc5fc, then an unlisted function at 0x5CC5FC..0x5CC6AC = lv_spinner_set_anim_params (called from lv_spinner_constructor
  at 0x5cc6c0; anim_delete, repeat -1, set_values(angle, 360+angle), bezier3 430/593/0/1024 = 0.42/0.58/0/1, then set_values(0,360)).
  Needs a new row; left for review because the rules only allow filling empty/FUN_ names.
- fgp-a survivor 5 (`s15 <= 0` -> `< 0`, g2c_fuel_gauge_leaves.c:1727) parked as likely equivalent.

### 2026-11-27 14:04 CST (ws-app specs, cont.)
- lvdd-a (lv_dropdown.c) now builds: lv_dropdown_open's callees stubbed by TSV address; lv_font_get_line_height is inlined in stock (ldr [r0,#12] at 0x5c56a2) so tests.c provides it. Queued.
- lvt-a (lv_text.c) EQUIVALENT 2000/2000, 10/10 mutants: lv_text_is_cmd 0x489652, lv_text_cut 0x489a8c, lv_text_utf8_next 0x489c5e upgraded Inferred -> Strong.
- lv_button_create 0x5C15B4 upgraded to Strong from disassembly: create_obj with literal 0x007551B4 (class named "lv_button") then init_obj.
- New specs queued: lvlbl-b (overwrite_anim_property 0x49a5c0), lvbtnm-b (button_is_click_trig/popover), lvcal-b (calendar header year/value_changed cbs; stock inlines lv_event_get_current_target/user_data), lvtree-c (get_screen/get_parent/get_child_count; stock assert lines 292/330/405 match upstream), lvcls-a (lv_obj_class.c is_editable/is_group_def/construct/get_instance_size), lvpos-c (mark_layout_as_dirty, get_click_area, clamp_width/height), lvrefr-a (get_disp_refreshing, alpha_test_area_on_obj, call_flush_cb).
- Already covered by queued specs (upgrade on EQUIVALENT): lv_obj_set_state / allocate_spec_attr (lvobj-a), lv_group_get_default / get_editing (lvgrp-a), scroll getters + scroll_by/to (lvscr-a), lv_obj_send_event (lvoev-a), lv_obj_invalidate (lvpos-b).
- lv_theme_apply 0x482F8A matches upstream by reading (get_from_obj, remove_style_all, apply_theme_recursion) but is not difft-able without stubbing a same-file static; left Inferred.
- New build/ws-app-20261122/harness/upgrade_equiv.py (dry-run by default, --apply to write): upgrades Inferred TSV rows to Strong when a spec's fresh report is EQUIVALENT with every mutant killed, the row address is in the spec's stock_ops table, and the row name is defined in a spec source whose basename matches the row module. ftsk-a (FreeType stroker) is held pending Kalani. First pass upgraded 36 rows from ftr-a, ftst-a, lc3e-a, lev-a, lla-a, lsy-a, lva-a, lvc-a, lvm-a, lvo-a, ptp-a. Rerun it after each queue pass.
- lvscr-a gained get_scroll_snap_x/y 0x44e45a/0x44e470; lvtree-c gained static obj_indev_reset 0x44df60 (2 mutants). Both rebuilt, still queued.

### 2026-11-27 16:58 CST (ws-app specs, cont.)
- harness/hrt.c: new weak hrt_quiet(addr). A test may skip recording a stub (call and return) while the hook still supplies the value. For pure getters whose C evaluation order is unspecified (C11 6.5p3) and for stubs whose raw callback argument differs between stock and C. Test must return the same value regardless of order (no hrt_rand in that hook).
- Real C fix in matrix_finalize.c:12: `__builtin_fabsf(determinant)<0x1.4f8b5ap-17f` (stock 0x561b88 vcmp / 0x561b90 bpl: a NaN determinant falls through and inverts). Was `!(fabsf >= thresh)`, which sent NaN down the early-out path.
- nmat-a EQUIVALENT 16/16. Tests canonicalize recorded NaNs to 0x7fc00000 (stock vmls/vnmul NaN sign/payload are unspecified). Mutant 12 replaced: old `phase>=pi` was equivalent; now drops `sign=-1` after `phase+=minus_pi`. O_SIN/O_COS get quadrant inputs 1/4 of the time.
- lvdd-a EQUIVALENT 18/18. Call-order false diff on 0x43fdda/0x43fe70 fixed with hrt_quiet. Edges for m13/m15: ch==lh, negative letter space, and a pty-boundary y.
- lvlbl-b EQUIVALENT 5/5 after forcing act_time==0 with mode 2/3 (m0).
- lvrol-a EQUIVALENT 17/17. Mutant 4 replaced (old `option_cnt * inf_page_cnt` was equivalent because of inf_normalize at lv_roller.c:180; now multiplies by inf_page_cnt-2). O_SELS edges for m5/m6.
- lvobj-c EQUIVALENT 17/17. Mutant 16 (scrollbar `shadow_opa != TRANSP` at lv_obj.c:729) survived because the mb==16 style bias sat as dead code between `switch` and the first `case`. Moved in front of the switch: bg/border opa 0, shadow opa 255, shadow width 1..8.
- lvlbl-a EQUIVALENT 20/20. Fixes: (1) static string literals were written by lv_label_set_dots and leaked across sides; now a fresh spool plus a per-label sbuf. (2) stock/C hung in get_letter_on when a recolor command was open at the NUL (lv_label.c:446 steps one past the terminator; utf8_next does not advance; is_cmd stays in PAR and `continue` spins). 0x489652 is now a stub that treats NUL as a non-command, quieted because its state pointer is a stack address. Edges for last_line equality, y_overed==line_height, -terminated text, POS_LAST, exactly 3 letters, narrow DOTS, and act_time >= resolved duration.
- tfr-a: NULL-data length clamp fixed earlier; m7 (`tx_pos == TF_SENDBUF_LEN` vs `>= LEN-1`) now also forces a 1014-byte first body chunk so the 9-byte head leaves tx_pos at SENDBUF_LEN-1. Rerun in progress.
- upgrade_equiv.py --apply: 20 Inferred rows to Strong (lvarc-a get_angle; lvdd-a btn_release_handler; lvgrp-a get_default/get_editing; lvmem-a malloc/malloc_zeroed/free/realloc; lvoev-a send_event; lvpos-b invalidate; lvscr-a scrollbar_mode, snap_x/y, scroll_end, scroll_by, scroll_to, scroll_to_x; lvstr-a memmove/strlen/strcpy). nmat-a rows stay Inferred: recovered C uses audio_uart_nema_*_addr names, so the name-in-source check does not pass.
- lv_button_create 0x5C15B4 was already Strong. FreeType stroker / 0x567FB0 still held. lfa-a autofit survivors 2,4,5,6,7,8,11: edge inputs added, rerun in progress.
