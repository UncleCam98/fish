import lcm
import requests
from fish.led_cmd_t import led_cmd_t

ARDUINO_IP = "192.168.1.34" 

lc = lcm.LCM()

def handler(channel, data):
    msg = led_cmd_t.decode(data)
    state = msg.state.upper().strip()
    print(f"Got LCM '{state}' on channel {channel}")

    if state in ("FWD", "FORWARD"):
        path = "/F"
    elif state in ("LEFT", "L"):
        path = "/L"
    elif state in ("RIGHT", "R"):
        path = "/R"
    elif state in ("STOP", "S"):
        path = "/S"
    else:
        print("Unknown state, ignoring")
        return

    url = f"http://{ARDUINO_IP}{path}"
    try:
        r = requests.get(url, timeout=1)
        print("Sent HTTP", url, "status:", r.status_code)
    except Exception as e:
        print("HTTP error:", e)

subscription = lc.subscribe("LED_CMD", handler)

print("Bridge running, listening for LED_CMD… (now controlling FISH)")

try:
    while True:
        lc.handle()
except KeyboardInterrupt:
    pass
