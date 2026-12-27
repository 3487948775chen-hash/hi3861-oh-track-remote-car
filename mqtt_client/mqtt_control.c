#include "mqtt_control.h"
#include "hi_wifi_api.h"

#include "../network.local.h"

static Network n;
static MQTTClient mq_client;
static unsigned char mqtt_buf[5120];
static unsigned char mqtt_readbuf[5120];

static osMutexId_t command_lock;
static WifiCommand mqtt_cmd = CMD_NONE;
static int pending_speed = 50;
static int mqtt_speed = 50;
static volatile int mqtt_connected = 0;
static char car_ip[20] = {0};
static char car_status[50] = "IDLE";

static void messageArrived(MessageData* data) {
    if (!data || !data->message) return;
    int speed = 0;
    WifiCommand command = ParseCommand(data->message->payload, data->message->payloadlen, &speed);
    if (command == CMD_NONE || osMutexAcquire(command_lock, osWaitForever) != osOK) return;
    /* A queued stop must not be overwritten by a later direction or speed. */
    if (mqtt_cmd != CMD_STOP && !(mqtt_cmd == CMD_SPEED && pending_speed == 0)) {
        if (command == CMD_SPEED) pending_speed = speed;
        mqtt_cmd = command;
    }
    osMutexRelease(command_lock);
}

static int hi_wifi_start_connect(void) {
    int ret;
    hi_wifi_assoc_request assoc_req = {0};
    char ifname[16] = {0};
    int len = sizeof(ifname);

    if (!WIFI_SSID[0] || !WIFI_PASSWORD[0] || !MQTT_BROKER_IP[0] ||
        sizeof(WIFI_SSID) > sizeof(assoc_req.ssid) ||
        sizeof(WIFI_PASSWORD) > sizeof(assoc_req.key)) return -1;
    ret = hi_wifi_sta_start(ifname, &len);
    if (ret != 0) {
        printf("[WIFI] Start STA failed! ret=%d\n", ret);
        return -1;
    }

    strcpy(assoc_req.ssid, WIFI_SSID);
    assoc_req.auth = HI_WIFI_SECURITY_WPA2PSK;
    strcpy(assoc_req.key, WIFI_PASSWORD);

    ret = hi_wifi_sta_connect(&assoc_req);
    if (ret != 0) {
        printf("[WIFI] Connect failed! ret=%d\n", ret);
        return -1;
    }

    printf("[WIFI] Connect Success!\n");
    return 0;
}

static int mqtt_connect(void) {
    int rc = 0;

    NetworkInit(&n);
    printf("[MQTT] Connecting to Network...\n");

    rc = NetworkConnect(&n, MQTT_BROKER_IP, MQTT_BROKER_PORT);
    if (rc != 0) {
        printf("[MQTT] NetworkConnect failed! rc = %d\n", rc);
        return -1;
    }
    printf("[MQTT] NetworkConnect Success!\n");

    MQTTClientInit(&mq_client, &n, 1000, mqtt_buf, sizeof(mqtt_buf),
                   mqtt_readbuf, sizeof(mqtt_readbuf));

    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
    data.MQTTVersion = 3;
    data.keepAliveInterval = 30;
    data.cleansession = 1;
    data.clientID.cstring = MQTT_CLIENT_ID;
    data.username.cstring = MQTT_USERNAME;
    data.password.cstring = MQTT_PASSWORD;

    rc = MQTTConnect(&mq_client, &data);
    if (rc != 0) {
        printf("[MQTT] MQTTConnect failed, rc = %d\n", rc);
        return -1;
    }
    printf("[MQTT] Connected Successful!\n");

    rc = MQTTSubscribe(&mq_client, MQTT_TOPIC_SUB, QOS0, messageArrived);
    if (rc != 0) {
        printf("[MQTT] Subscribe failed!\n");
    } else {
        printf("[MQTT] Subscribe Success! Listening on %s\n", MQTT_TOPIC_SUB);
    }

    if (rc == 0) MQTTStartTask(&mq_client);
    else MQTTDisconnect(&mq_client);
    return rc;
}

static void MqttTask(void *arg) {
    (void)arg;
    int ret;

    printf("[MQTT] Task Started\n");

    while(1) {
        if (mqtt_connected) {
            osDelay(1000);
            continue;
        }

        printf("[MQTT] Trying to connect Wi-Fi...\n");

        // 【关键修复】：重试前，先断开并清理 Wi-Fi 状态
        hi_wifi_sta_disconnect();
        hi_wifi_sta_stop();
        osDelay(1000);

        ret = hi_wifi_start_connect();
        if (ret == 0) {
            struct netif *netif = netifapi_netif_find("wlan0");
            if (netif) {
                // 停止旧的 DHCP 状态
                netifapi_dhcp_stop(netif);
                netifapi_dhcp_start(netif);

                // 等待 DHCP 获取 IP
                int timeout = 100;
                while (timeout-- > 0 && ip4_addr_isany(&netif->ip_addr.u_addr.ip4)) {
                    osDelay(100);
                }

                if (!ip4_addr_isany(&netif->ip_addr.u_addr.ip4)) {
                    snprintf(car_ip, sizeof(car_ip), "%s", ipaddr_ntoa(&netif->ip_addr));
                    printf("[WIFI] Got IP: %s\n", car_ip);

                    // 仅在获取到 IP 后才尝试连接 MQTT
                    if (mqtt_connect() == 0) {
                        mqtt_connected = 1;
                        printf("[MQTT] Connection Established!\n");
                    }
                } else {
                    printf("[WIFI] DHCP Timeout, check router settings!\n");
                }
            }
        }

        if (!mqtt_connected) {
            printf("[MQTT] Connection failed, retrying later...\n");
            osDelay(5000);
        }
    }
}

void MqttControlInit(void) {
    command_lock = osMutexNew(NULL);
    if (!command_lock) return;
    osThreadAttr_t attr = {0};
    attr.name = "MqttTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096;
    attr.priority = osPriorityNormal;

    if (osThreadNew(MqttTask, NULL, &attr) == NULL) {
        printf("[MQTT] Failed to create MqttTask!\n");
    }
}

WifiCommand MqttGetCommand(void) {
    if (!command_lock || osMutexAcquire(command_lock, osWaitForever) != osOK) return CMD_STOP;
    WifiCommand cmd = mqtt_cmd;
    if (cmd == CMD_SPEED) mqtt_speed = pending_speed;
    mqtt_cmd = CMD_NONE;
    osMutexRelease(command_lock);
    return cmd;
}

int MqttGetSpeed(void) {
    return mqtt_speed;
}

void MqttSetStatus(const char* status, int speed) {
    if (!mqtt_connected) return;

    snprintf(car_status, sizeof(car_status), "%s,%d", status, speed);

    MQTTMessage message = {0};
    message.qos = QOS0;
    message.retained = 0;
    message.payload = (void *)car_status;
    message.payloadlen = strlen(car_status);

    int rc = MQTTPublish(&mq_client, MQTT_TOPIC_PUB_STATUS, &message);
    if (rc != 0) {
        printf("[MQTT] Publish status failed!\n");
    }
}

int MqttIsConnected(void) {
    return mqtt_connected;
}

void MqttGetIPString(char *ip, int len) {
    if (ip && len > 0) snprintf(ip, (size_t)len, "%s", car_ip);
}
