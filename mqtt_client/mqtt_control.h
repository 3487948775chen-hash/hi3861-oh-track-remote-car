#ifndef __MQTT_CONTROL_H__
#define __MQTT_CONTROL_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_os2.h"
#include "MQTTLiteOS.h"
#include "MQTTClient.h"
#include "lwip/netifapi.h"
#include "lwip/netif.h"

#include "command.h"

void MqttControlInit(void);
WifiCommand MqttGetCommand(void);
int MqttGetSpeed(void);
void MqttSetStatus(const char* status, int speed);
int MqttIsConnected(void);
void MqttGetIPString(char *ip, int len);

#endif
