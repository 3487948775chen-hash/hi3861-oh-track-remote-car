#ifndef ROBOT_COMMAND_H
#define ROBOT_COMMAND_H
#include <stddef.h>
typedef enum {
    CMD_NONE, CMD_FWD, CMD_BACK, CMD_STOP, CMD_LEFT, CMD_RIGHT, CMD_SPEED
} WifiCommand;

/* Accept exactly one complete ASCII command. Modify speed only on CMD_SPEED. */
WifiCommand ParseCommand(const void *data, size_t length, int *speed);
#endif
