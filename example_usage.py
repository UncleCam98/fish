from hand_recognition.hand_recognition import HandRecognizer
from fish_controller import FishController

if __name__ == "__main__":
    detector = HandRecognizer()
    detector.run()
    fish = FishController(detector)
    fish.run()
