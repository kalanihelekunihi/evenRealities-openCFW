#include <stdint.h>

#define ABS_BITS(value) ((value) < 0 ? 0U - (uint32_t)(value) : (uint32_t)(value))
#define ADD_BITS(left, right) ((int32_t)((uint32_t)(left) + (uint32_t)(right)))
#define HYPOT(x, y) ({ \
    int32_t _hx = (int32_t)ABS_BITS(x), _hy = (int32_t)ABS_BITS(y); \
    (int32_t)((uint32_t)(_hx > _hy ? _hx : _hy) + \
              (uint32_t)((int32_t)((uint32_t)3 * \
              (uint32_t)(_hx > _hy ? _hy : _hx)) >> 3)); \
})

int g2_ft_corner_is_flat(int32_t in_x, int32_t in_y,
                         int32_t out_x, int32_t out_y)
{
    int32_t ax = ADD_BITS(in_x, out_x), ay = ADD_BITS(in_y, out_y);
    int32_t d_in = HYPOT(in_x, in_y);
    int32_t d_out = HYPOT(out_x, out_y);
    int32_t d_hypot = HYPOT(ax, ay);

    return (int32_t)((uint32_t)d_in + (uint32_t)d_out -
                     (uint32_t)d_hypot) < (d_hypot >> 4);
}
