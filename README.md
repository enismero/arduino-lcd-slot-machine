# Arduino 16x2 LCD Slot Machine 🎰

![Circuit Diagram](SlotMachine.png)

| Pair Win (2x) | Default Screen | Diamond Jackpot (25x) |
| :---: | :---: | :---: |
| ![Pair](pair.png) | ![Default](default.png) | ![Diamond](diamond.png) |


An interactive, arcade-style Slot Machine built with **Arduino**, featuring custom 5x8 pixel graphics on a **16x2 I2C LCD**, dynamic potentiometer-controlled betting, weighted symbol probabilities, free spins, and rhythm-synchronized LED & buzzer celebrations.

## ✨ Features

* **Custom 5x8 Pixel Graphics:** Four custom symbols (*Cherry*, *Diamond*, *Star*, and *Heart*) rendered in LCD CGRAM.
* **Potentiometer Bet Selector:** Adjust your wager between **10, 20, 50, 100, and 200** credits before spinning.
* **Weighted Probability & Payout System:**
  * 💎 **3x Diamond (10% chance):** `25x` Super Jackpot
  * ⭐ **3x Star (20% chance):** `15x` Big Win
  * 🍒 **3x Cherry (45% chance):** `10x` Standard Jackpot
  * ❤️ **3x Heart (25% chance):** `5x` Payout + **3 Free Spins**
  * **Any 2 Matching Symbols:** `2x` Payout
* **Synchronized Audio-Visual Celebrations:** 4 LEDs sweep back and forth during spins and flash in sync with every musical note on wins.
* **Built-in Demo Mode:** Hold the spin button for **0.8 seconds** to trigger a guaranteed *Diamond Super Jackpot*.

## 🔌 Circuit Wiring

| Component | Arduino Pin | Notes |
| :--- | :---: | :--- |
| **16x2 I2C LCD (SDA)** | `A4` | Connect `VCC` to `5V` and `GND` to `GND` |
| **16x2 I2C LCD (SCL)** | `A5` | Default I2C address: `0x27` (or `0x3F`) |
| **Potentiometer (Wiper)** | `A0` | Outer pins connected to `5V` and `GND` |
| **Spin Push Button** | `D2` | Connected between `D2` and `GND` (`INPUT_PULLUP`) |
| **Celebration LEDs (1–4)** | `D4, D5, D6, D7` | Connected through `220Ω` resistors to `GND` |
| **Piezo Buzzer (+)** | `D8` | Negative (`-`) leg connected to `GND` |
| **RNG Entropy Seed** | `A1` | **Leave unconnected** (floating pin for `randomSeed`) |

## 📚 Dependencies

* **`LiquidCrystal I2C`** by Frank de Brabander *(Install via Arduino IDE Library Manager)*
* **`Wire.h`** *(Built into Arduino IDE)*

## 🚀 How to Run

1. Wire the components according to the table above.
2. Open the `.ino` file in Arduino IDE.
3. If your LCD doesn't display text, change `0x27` to `0x3F` in `LiquidCrystal_I2C lcd(0x27, 16, 2);`.
4. Upload the code to your Arduino board.
