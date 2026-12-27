#ifndef ROBOT_MOTION_H
#define ROBOT_MOTION_H
#include <stdint.h>

/* GetDistance returns -1 when the echo times out. Never resume on that value. */
static inline int MayAdvance(float distance_cm, int stopped)
{
    return distance_cm >= (stopped ? 20.0f : 15.0f);
}

/* Unsigned subtraction keeps a single short command valid across timer wrap. */
static inline int MotionExpired(uint32_t now_us, uint32_t last_move_us)
{
    return (uint32_t)(now_us - last_move_us) >= 750000u;
}
#endif
