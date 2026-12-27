#include "command.h"
#include <string.h>

WifiCommand ParseCommand(const void *data, size_t length, int *speed)
{
    static const struct { const char *word; WifiCommand command; } actions[] = {
        {"FWD", CMD_FWD}, {"BACK", CMD_BACK}, {"LEFT", CMD_LEFT},
        {"RIGHT", CMD_RIGHT}, {"STOP", CMD_STOP}
    };
    if (!data || !length || length > 9) return CMD_NONE;
    const unsigned char *bytes = data;
    for (size_t i = 0; i < sizeof(actions) / sizeof(actions[0]); ++i) {
        if (length == strlen(actions[i].word) && !memcmp(data, actions[i].word, length))
            return actions[i].command;
    }
    if (!speed || length <= 6 || memcmp(data, "SPEED:", 6)) return CMD_NONE;
    int value = 0;
    for (size_t i = 6; i < length; ++i) {
        if (bytes[i] < '0' || bytes[i] > '9') return CMD_NONE;
        value = value * 10 + bytes[i] - '0';
    }
    if (value > 100) return CMD_NONE;
    *speed = value;
    return CMD_SPEED;
}
