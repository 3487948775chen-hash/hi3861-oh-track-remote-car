"""Synthetic fixtures only. Do not print rejected content in tests."""
from check_staged import inspect


def main():
    marker = b'"' + b"synthetic" + b'"'
    assert inspect("src/app.c", b"cfg.password = MQTT_PASSWORD;") is None
    assert inspect("ui.html", b'<input id="broker" value="">') is None
    assert inspect("ui.html", b'<input id="broker" value=' + marker + b">")
    assert inspect("ui.html", b'<input type="password" value=' + marker + b">")
    assert inspect("src/app.c", b"\n#define WIFI_SSID" + b" " + marker)[1] == 2
    assert inspect("src/app.c", b"memcpy(cfg.preSharedKey" + b", " + marker + b", 3);")
    assert inspect("mqtt.c", b"opts.username" + b" = " + marker)
    assert inspect("mqtt.c", b"#define MQTT_BROKER_IP" + b" " + marker)
    assert inspect("demo/config/network.LOCAL.h", b"")
    assert inspect("network.example.h", b"changed")
    assert inspect("docs/host.png", b"changed")
    assert inspect("report.docx", b"")
    assert inspect("project.zip", b"")
    assert inspect("key.pem", b"")
    assert inspect("image.jpg", b"")
    assert inspect("log.md", b"\0")
    for field in (b"clientID", b"username", b"password"):
        assert inspect("mqtt.c", b"opts." + field + b".cstring = " + marker)
    for call in (b"NetworkConnect", b"MQTTSubscribe", b"MQTTPublish"):
        assert inspect("mqtt.c", call + b"(&net, " + marker + b", 0);")
    number = "0" * 10
    assert inspect("notes.md", number.encode())
    assert inspect("notes.md", ("学号 " + number).encode())
    assert inspect("notes.md", ("示例_" + number).encode())
    assert inspect("示例_" + number + ".md", b"")
    assert inspect("实验报告.md", b"")
    assert inspect("src/app.c", b"int hz = " + number.encode() + b";") is None
    print("Synthetic guard tests passed")


if __name__ == "__main__":
    main()
