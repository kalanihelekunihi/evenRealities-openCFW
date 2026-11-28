/* Native 0x5588ac points at this 128-byte default layout (0x6d52d8).
 * The first 15 semantic fields are initialized; the remaining bytes are zero.
 * The live 0x200e7934 layout remains an externally placed RAM contract. */
#include <stdint.h>
const uint8_t audio_dashboard_layout_default[128]={0,5,0,1,2,4,3,0,1,0,0,0,0,1,4};
const char audio_dashboard_layout_module[]="dashboard.layout"; /* stock 0x77ec1c */
const char audio_dashboard_layout_source[]="D:\\01_workspace\\s200_ap510b_iar_git\\app\\gui\\dashboard\\dashboard_layout.c"; /* stock 0x6f2cc8 */
const char audio_dashboard_layout_set_function[]="dashboard_layout_set"; /* stock 0x77667c */
const char audio_dashboard_layout_reset_function[]="dashboard_layout_reset_default"; /* stock 0x75f190 */
const char audio_dashboard_layout_e_reset[]="dashboard layout reset to default"; /* stock 0x753474 */
const char audio_dashboard_layout_c_reset[]="[dashboard.layout]dashboard layout reset to default"; /* stock 0x7286b8 */
const char audio_dashboard_layout_e_count[]="widget_count %u exceeds max %u, clamped"; /* stock 0x748f34 */
const char audio_dashboard_layout_c_count[]="[dashboard.layout]widget_count %u exceeds max %u, clamped"; /* stock 0x713e64 */
const char audio_dashboard_layout_e_center[]="invalid layout: CENTER not allowed when widget_count>0, fallback to default"; /* stock 0x6f2d14 */
const char audio_dashboard_layout_c_center[]="[dashboard.layout]invalid layout: CENTER not allowed when widget_count>0, fallback to default"; /* stock 0x6dd054 */
const char audio_dashboard_layout_e_base[]="invalid base_pos %d, fallback to default"; /* stock 0x73d9d4 */
const char audio_dashboard_layout_c_base[]="[dashboard.layout]invalid base_pos %d, fallback to default"; /* stock 0x713ea0 */
const char audio_dashboard_layout_e_widget[]="invalid widget_order[%u]=%d, fallback to default"; /* stock 0x7286ec */
const char audio_dashboard_layout_c_widget[]="[dashboard.layout]invalid widget_order[%u]=%d, fallback to default"; /* stock 0x701d94 */
const char audio_dashboard_layout_e_face[]="invalid watchface cfg (kind=%d), fallback to default"; /* stock 0x71da08 */
const char audio_dashboard_layout_c_face[]="[dashboard.layout]invalid watchface cfg (kind=%d), fallback to default"; /* stock 0x6f9b9c */
const char audio_dashboard_layout_e_success[]="dashboard layout set: base_pos=%d widget_count=%u watchface_kind=%d"; /* stock 0x701dd8 */
const char audio_dashboard_layout_c_success[]="[dashboard.layout]dashboard layout set: base_pos=%d widget_count=%u watchface_kind=%d"; /* stock 0x6e2e30 */
