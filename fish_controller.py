import time
import random
import lcm
from fish.led_cmd_t import led_cmd_t


class FishController:
    """
    Connect HandRecognizer with LCM commands to the fish.
    """
    # Parameters (Change if you want different behavior)
    FAST_PERIOD = 0.3      # seconds – threat mode
    CALM_PERIOD = 3.0      # seconds – calm mode
    FAST_COMMANDS = ["LEFT", "RIGHT"]
    CALM_COMMANDS = ["LEFT", "RIGHT"]

    def __init__(self, detector):
        self.detector = detector
        self.lc = lcm.LCM()
        self.msg = led_cmd_t()

        self.last_fast_cmd_time = 0.0
        self.last_calm_cmd_time = 0.0
        self.prev_gesture = None

    def run(self):
        print("FishController running…")

        try:
            while True:
                gesture = self.detector.get_gesture()
                now = time.time()

                # ======================
                # threat mode
                # ======================
                if gesture == "FIST":
                    if now - self.last_fast_cmd_time >= self.FAST_PERIOD:
                        cmd = random.choice(self.FAST_COMMANDS)
                        self._send(cmd)
                        self.last_fast_cmd_time = now

                else:
                    # just left FIST to STOP
                    if self.prev_gesture == "FIST":
                        self._send("STOP")
                        self.last_calm_cmd_time = now

                    # Calm roaming
                    if now - self.last_calm_cmd_time >= self.CALM_PERIOD:
                        cmd = random.choice(self.CALM_COMMANDS)
                        self._send(cmd)
                        self.last_calm_cmd_time = now

                self.prev_gesture = gesture
                time.sleep(0.05)

        except KeyboardInterrupt:
            self.detector.stop()
            print("FishController stopped")

    def _send(self, cmd):
        self.msg.state = cmd
        self.lc.publish("LED_CMD", self.msg.encode())
