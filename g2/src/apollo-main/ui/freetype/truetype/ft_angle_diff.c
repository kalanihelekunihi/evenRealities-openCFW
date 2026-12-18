long g2_ft_angle_diff(long angle1, long angle2)
{
    long delta = angle2 - angle1;
    while (delta <= -0xb40000L) delta += 0x1680000L;
    while (delta > 0xb40000L) delta -= 0x1680000L;
    return delta;
}
