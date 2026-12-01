# Macro-Keyboard-V2-GlideStrip.
A four-zone capacitive touch slider built around the STM32G030F6P6. Uses four TTP223 touch sensors to detect finger movement and translate sliding gestures into directional, distance-based volume adjustments. Implements interrupt-driven touch detection, an event queue, and gesture tracking for responsive input processing.


# Macro Keyboard V2 – GlideStrip

GlideStrip is a capacitive touch-based sliding controller developed as an attachment for **Macro Keyboard V2**. It uses an STM32G030F6P6 microcontroller and four TTP223 capacitive touch sensors to translate finger movements into volume adjustments.

Instead of using conventional buttons or a potentiometer, GlideStrip detects movement across four touch zones. The distance and direction of movement determine the volume adjustment.

## Features

- Four-zone capacitive touch interface using TTP223 sensors
- Directional sliding gesture detection
- Distance-based volume adjustment
- Configurable adjustment steps
- Continuous volume adjustment while holding a touch zone
- Adjustable 300 ms repeat interval
- Volume clamping between 0 and 100
- Interrupt-driven touch detection using GPIO EXTI
- Event queue for separating interrupt handling from application logic
- Non-blocking 50 ms PA3 notification pulse on every actual volume change
- Designed to interface with the ESP32-based Macro Keyboard V2 controller

## Hardware

| Component | Description |
|---|---|
| Microcontroller | STM32G030F6P6 |
| Touch sensors | 4 × TTP223 |
| Touch interface | Capacitive touch |
| Main controller | ESP32 (Macro Keyboard V2) |
| Notification output | PA3 |
| Firmware framework | STM32 HAL |
| Development environment | STM32CubeIDE |

## Pin Configuration

| STM32 Pin | Function |
|---|---|
| PA3 | Volume-change notification output |
| PA4 | Touch zone K1 |
| PA5 | Touch zone K2 |
| PA6 | Touch zone K3 |
| PA7 | Touch zone K4 |

The four TTP223 sensors operate in momentary mode: their output is HIGH while touched and LOW when released.

PA4–PA7 are configured for rising-edge and falling-edge EXTI detection with internal pull-down resistors.

PA3 is configured as a push-pull GPIO output. It generates a 50 ms HIGH pulse whenever the volume value changes.

## Touch Gesture Mapping

The four touch zones are arranged in a linear sequence:

`K1 → K2 → K3 → K4`

The first touched zone establishes the gesture origin. The destination zone determines the adjustment magnitude.

| Movement distance | Volume adjustment |
|---|---:|
| 1 zone | ±5 |
| 2 zones | ±10 |
| 3 zones | ±20 |

The direction determines whether the volume increases or decreases.

| Gesture | Adjustment |
|---|---:|
| K1 → K2 | +5 |
| K1 → K3 | +10 |
| K1 → K4 | +20 |
| K2 → K1 | -5 |
| K2 → K3 | +5 |
| K2 → K4 | +10 |
| K3 → K1 | -10 |
| K3 → K2 | -5 |
| K3 → K4 | +5 |
| K4 → K1 | -20 |
| K4 → K2 | -10 |
| K4 → K3 | -5 |

## Continuous Volume Adjustment

GlideStrip supports continuous volume adjustment when the user holds the destination touch zone. After the initial sliding adjustment, the controller repeats the same signed adjustment every 300 ms while the destination remains touched.

For example, starting at volume 20:

1. Touch K1.
2. Slide to K3.
3. The initial adjustment changes volume from 20 to 30.
4. Holding K3 produces further increments of 10 every 300 ms.
5. The volume stops increasing at 100.

The repeat interval is configurable through `increment_ms`.

## Volume-Change Notification

PA3 acts as a notification output for the main ESP32 controller. Whenever the volume value actually changes, PA3 is driven HIGH. After 50 ms, it automatically returns LOW. This notification is non-blocking and is managed using `HAL_GetTick()`. The ESP32 can use a rising-edge GPIO interrupt on this signal to know when to read the updated volume value.

**Note:** The current firmware implements the notification signal. The data-transfer mechanism between the STM32 and ESP32 is a separate integration step.

## Firmware Architecture

The firmware separates touch interrupt handling from gesture processing.

1. TTP223 sensors generate rising and falling edges.
2. STM32 EXTI callbacks detect these edges.
3. The callbacks enqueue compact touch events.
4. The main loop retrieves events from the queue.
5. Active touch zones are tracked using a bitmask.
6. `ProcessTouch()` calculates the volume adjustment.
7. The main loop handles continuous adjustment and gesture release.
8. PA3 generates a notification pulse whenever the volume changes.

## Timing Parameters

| Parameter | Value | Purpose |
|---|---:|---|
| `increment_ms` | 300 ms | Continuous adjustment interval |
| `notify_ms` | 50 ms | PA3 notification pulse duration |
| Release timeout | 200 ms | Gesture release confirmation |
| Queue size | 16 entries | Touch event buffer; 15 usable entries |

## Future Development

- Integrate STM32 and ESP32 communication.
- Send volume data to the main Macro Keyboard V2 controller.
- Expand the attachment's gesture-based control capabilities.

---

**GlideStrip** is one of the modular input attachments being developed for Macro Keyboard V2.