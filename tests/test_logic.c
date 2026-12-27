#include "../mqtt_client/command.h"
#include "../drivers/motor/motion.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    int speed = 50;
    const char raw[] = {'F','W','D'};
    assert(ParseCommand(raw, sizeof raw, &speed) == CMD_FWD);
    assert(ParseCommand("BACK", 4, &speed) == CMD_BACK);
    assert(ParseCommand("LEFT", 4, &speed) == CMD_LEFT);
    assert(ParseCommand("RIGHT", 5, &speed) == CMD_RIGHT);
    assert(ParseCommand("STOP", 4, &speed) == CMD_STOP);
    assert(ParseCommand("STOP\0X", 6, &speed) == CMD_NONE);
    assert(ParseCommand(NULL, 1, &speed) == CMD_NONE);
    assert(ParseCommand("SPEED:1", 7, NULL) == CMD_NONE);
    const char *bad[] = {"", "FWD ", "SPEED:", "SPEED:-1", "SPEED:4x", "SPEED:101", "SPEED:0999"};
    for (size_t i = 0; i < sizeof bad / sizeof *bad; ++i)
        assert(ParseCommand(bad[i], strlen(bad[i]), &speed) == CMD_NONE);
    assert(speed == 50);
    for (int i = 0; i <= 100; ++i) {
        char text[16];
        int n = snprintf(text, sizeof text, "SPEED:%d", i);
        assert(ParseCommand(text, (size_t)n, &speed) == CMD_SPEED && speed == i);
    }
    puts("PASS  MQTT   exact payloads, embedded NUL, speeds 0..100");
    assert(!MayAdvance(-1, 0) && !MayAdvance(-1, 1));
    assert(!MayAdvance(0, 0) && !MayAdvance(14.99f, 0));
    assert(MayAdvance(15, 0) && !MayAdvance(19.99f, 1) && MayAdvance(20, 1));
    puts("PASS  RANGE  timeout, stop and resume boundaries");
    assert(!MotionExpired(749999, 0) && MotionExpired(750000, 0));
    assert(!MotionExpired(0, UINT32_MAX - 10));
    assert(MotionExpired(749989, UINT32_MAX - 10));
    puts("PASS  CLOCK  motion timeout and 32-bit wrap");
    return 0;
}
