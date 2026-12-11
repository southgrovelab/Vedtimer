"""Pico mini keyboard: GP2=Esc, GP3=Tab, GP4=Enter. Buttons to GND."""
import time
import board
import digitalio
import keypad
import usb_hid

# Standard USB keyboard usage codes: Escape, Tab, Return.
KEYCODES = (0x29, 0x2B, 0x28)
keyboard = next(device for device in usb_hid.devices
                if device.usage_page == 0x01 and device.usage == 0x06)
released = bytes(8)
report = bytearray(8)
led = digitalio.DigitalInOut(board.LED)
led.direction = digitalio.Direction.OUTPUT

# Five samples at 5 ms suppress mechanical contact bounce.
keys = keypad.Keys((board.GP2, board.GP3, board.GP4),
                   value_when_pressed=False, pull=True,
                   interval=0.005, debounce_threshold=5)

# Allow USB enumeration to finish. Do not generate a startup key press.
time.sleep(1)
keyboard.send_report(released)
keys.events.clear()
led.value = True
print("READY: GP2=ESC, GP3=TAB, GP4=ENTER; buttons connect to GND")

try:
    while True:
        event = keys.events.get()
        if event is not None and event.pressed:
            report[2] = KEYCODES[event.key_number]
            try:
                keyboard.send_report(report)
                time.sleep(0.02)
            finally:
                keyboard.send_report(released)
            # Only a press event sends a key: holding does not auto-repeat.
        time.sleep(0.001)
finally:
    keyboard.send_report(released)
    keys.deinit()
    led.value = False
