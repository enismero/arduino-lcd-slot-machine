/**
 * @file arduino_slot_machine.ino
 * @brief Interactive 16x2 I2C LCD Slot Machine with Weighted Probabilities & Synchronized LED/Audio Effects
 * @author Enes Meriç Tükenmez
 * @version 1.0.0
 * 
 * Hardware Connections:
 * - 16x2 I2C LCD  : SDA -> A4, SCL -> A5 (Address: 0x27)
 * - Potentiometer : Wiper -> A0 (Outer pins to 5V & GND)
 * - Push Button   : D2 (Internal Pull-up, connected to GND)
 * - Status LEDs   : D4, D5, D6, D7 (via 220-ohm resistors to GND)
 * - Piezo Buzzer  : D8 (Negative leg to GND)
 * - RNG Seed      : A1 (Leave floating/unconnected for random noise)
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Initialize 16x2 LCD at I2C address 0x27 (change to 0x3F if needed)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ============================================================================
// PIN DEFINITIONS & HARDWARE CONSTANTS
// ============================================================================
const int BTN_PIN     = 2;
const int BUZZER_PIN  = 8;
const int POT_PIN     = A0;
const int SEED_PIN    = A1;

const int LED_PINS[]  = {4, 5, 6, 7};
const int LED_COUNT   = 4;

// ============================================================================
// AUDIO FREQUENCIES & MELODIES (Hz)
// ============================================================================
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_G5  784
#define NOTE_A5  880
#define NOTE_B5  988
#define NOTE_C6  1047

// Background arcade loop played while reels are spinning
const int SPIN_MELODY[8] = {
  NOTE_C5, NOTE_E5, NOTE_G5, NOTE_E5,
  NOTE_D5, NOTE_F5, NOTE_A5, NOTE_G5
};

// ============================================================================
// CUSTOM 5x8 PIXEL CGRAM SYMBOLS
// ============================================================================
// Symbol IDs -> 0: Cherry (45%), 1: Diamond (10%), 2: Star (20%), 3: Heart (25%)
byte charCherry[8]  = {0b00100, 0b01010, 0b10001, 0b00000, 0b01110, 0b11111, 0b11111, 0b01110};
byte charDiamond[8] = {0b00100, 0b01110, 0b11111, 0b11111, 0b01110, 0b00100, 0b00000, 0b00000};
byte charStar[8]    = {0b00100, 0b00100, 0b11111, 0b01110, 0b01110, 0b10001, 0b00000, 0b00000};
byte charHeart[8]   = {0b00000, 0b01010, 0b11111, 0b11111, 0b01110, 0b00100, 0b00000, 0b00000};

// ============================================================================
// GAME STATE VARIABLES
// ============================================================================
int credits      = 100;
int currentBet   = 10;
int lastBet      = -1;          // Tracks UI changes to prevent LCD flicker
int freeSpins    = 0;
int reels[3]     = {0, 1, 2};   // Current symbol index on each of the 3 reels

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  for (int i = 0; i < LED_COUNT; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }

  // Seed pseudo-random generator using analog noise from an unconnected pin
  randomSeed(analogRead(SEED_PIN));

  lcd.init();
  lcd.backlight();

  // Load custom symbols into LCD memory slots 0-3
  lcd.createChar(0, charCherry);
  lcd.createChar(1, charDiamond);
  lcd.createChar(2, charStar);
  lcd.createChar(3, charHeart);
}

// ============================================================================
// MAIN LOOP
// ============================================================================
void loop() {
  // 1. Update Bet Amount via Potentiometer (unless Free Spins are active)
  if (freeSpins == 0) {
    int potValue = analogRead(POT_PIN);
    if (potValue < 205)      currentBet = 10;
    else if (potValue < 410) currentBet = 20;
    else if (potValue < 615) currentBet = 50;
    else if (potValue < 820) currentBet = 100;
    else                     currentBet = 200;

    // Refresh bottom LCD line only when bet or bankruptcy state changes
    if (currentBet != lastBet) {
      lastBet = currentBet;
      if (credits < 10) {
        updateDisplay("BANKRUPT! RESET");
      } else {
        updateDisplay("BET:" + String(currentBet) + " [SPIN]");
      }
    }
  } else {
    // Display remaining Free Spins
    if (lastBet != -2) {
      lastBet = -2;
      updateDisplay("FREE SPINS: " + String(freeSpins));
    }
  }

  // 2. Handle Spin Button Input
  if (digitalRead(BTN_PIN) == LOW) {
    unsigned long pressStartTime = millis();
    int demoSymbol = -1;

    // Holding the button for > 800ms activates Demo Mode (Guaranteed Diamond Jackpot)
    while (digitalRead(BTN_PIN) == LOW) {
      if (millis() - pressStartTime > 800) {
        demoSymbol = 1; // Force Diamond (1)
        break;
      }
    }

    // Case A: Execute Free Spin without deducting credits
    if (freeSpins > 0) {
      freeSpins--;
      spinReels();
      if (demoSymbol != -1) {
        reels[0] = reels[1] = reels[2] = demoSymbol;
      }
      evaluatePayout();
      lastBet = -1;
      while (digitalRead(BTN_PIN) == LOW); // Wait for button release
      return;
    }

    // Case B: Reset game if balance is below minimum bet (10)
    if (credits < 10) {
      credits = 100;
      updateDisplay("NEW GAME! +100");
      playStartupMelody();
      flashAllLeds(2, 120);
      lastBet = -1;
      while (digitalRead(BTN_PIN) == LOW);
      return;
    }

    // Case C: Prevent spin if selected bet exceeds available credits
    if (currentBet > credits) {
      updateDisplay("LOW CREDITS!");
      playLossMelody();
      flashAllLeds(2, 100);
      lastBet = -1;
      while (digitalRead(BTN_PIN) == LOW);
      return;
    }

    // Case D: Standard Paid Spin
    credits -= currentBet;
    spinReels();

    if (demoSymbol != -1) {
      reels[0] = reels[1] = reels[2] = demoSymbol;
    }

    evaluatePayout();
    lastBet = -1;
    while (digitalRead(BTN_PIN) == LOW);
  }

  delay(40); // Loop stability & debounce buffer
}

// ============================================================================
// CORE GAMEPLAY MECHANICS
// ============================================================================

/**
 * Selects a symbol based on weighted probabilities:
 * - Cherry  (0): 45%
 * - Heart   (3): 25%
 * - Star    (2): 20%
 * - Diamond (1): 10%
 */
int pickWeightedSymbol() {
  int roll = random(0, 100);
  if (roll < 45)      return 0;
  else if (roll < 70) return 3;
  else if (roll < 90) return 2;
  else                return 1;
}

/**
 * Animates the 3 reels sequentially stopping with synchronized LED sweep & audio
 */
void spinReels() {
  const int stopSteps[3] = {12, 20, 28}; // Step thresholds when each reel locks
  int activeLed = 0;
  int direction = 1;

  for (int step = 0; step <= 28; step++) {
    for (int m = 0; m < 3; m++) {
      if (step < stopSteps[m]) {
        // Assign weighted final symbol on the exact stopping step; cycle randomly before
        if (step == stopSteps[m] - 1) {
          reels[m] = pickWeightedSymbol();
        } else {
          reels[m] = random(0, 4);
        }
      }
    }

    // Sweep LEDs back and forth (Knight Rider / Larson Scanner effect)
    setAllLeds(LOW);
    digitalWrite(LED_PINS[activeLed], HIGH);
    activeLed += direction;
    if (activeLed >= LED_COUNT - 1 || activeLed <= 0) {
      direction = -direction;
    }

    // Play reel lock sound on stop steps, otherwise advance spin melody
    if (step == 12 || step == 20 || step == 28) {
      tone(BUZZER_PIN, NOTE_C6, 70);
    } else {
      tone(BUZZER_PIN, SPIN_MELODY[step % 8], 45);
    }

    if (freeSpins > 0) {
      updateDisplay("FREE SPINNING...");
    } else {
      updateDisplay("BET:" + String(currentBet) + " SPINNING");
    }

    delay(65 + (step * 3)); // Gradually decelerate reel speed
  }

  noTone(BUZZER_PIN);
  setAllLeds(LOW);
}

/**
 * Checks reel combinations, awards payouts/free spins, and triggers celebrations
 */
void evaluatePayout() {
  // 3-of-a-Kind Matches
  if (reels[0] == reels[1] && reels[1] == reels[2]) {
    int matchedSymbol = reels[0];
    int payout = 0;

    if (matchedSymbol == 1) {
      // 3x Diamond -> 25x Super Jackpot
      payout = currentBet * 25;
      credits += payout;
      updateDisplay("DIAMOND 25X+" + String(payout));
      celebrateJackpot();
    } 
    else if (matchedSymbol == 2) {
      // 3x Star -> 15x Big Win
      payout = currentBet * 15;
      credits += payout;
      updateDisplay("STAR 15X! +" + String(payout));
      celebrateJackpot();
    } 
    else if (matchedSymbol == 0) {
      // 3x Cherry -> 10x Standard Jackpot
      payout = currentBet * 10;
      credits += payout;
      updateDisplay("CHERRY 10X +" + String(payout));
      celebrateJackpot();
    } 
    else if (matchedSymbol == 3) {
      // 3x Heart -> 5x Payout + 3 Free Spins
      payout = currentBet * 5;
      credits += payout;
      freeSpins += 3;
      updateDisplay("HEART +3 SPINS!");
      celebrateJackpot();
    }
  } 
  // 2-of-a-Kind Matches -> 2x Payout
  else if (reels[0] == reels[1] || reels[1] == reels[2] || reels[0] == reels[2]) {
    int payout = currentBet * 2;
    credits += payout;
    updateDisplay("PAIR 2X! +" + String(payout));
    celebrateDoubleWin();
  } 
  // No Match
  else {
    updateDisplay("NO MATCH! -" + String(currentBet));
    playLossMelody();
    delay(600);
  }
}

// ============================================================================
// AUDIO-VISUAL CELEBRATION & FEEDBACK HELPERS
// ============================================================================

/**
 * Plays an 8-note victory fanfare with LEDs flashing in sync to every beat
 */
void celebrateJackpot() {
  const int notes[] = {
    NOTE_C5, NOTE_E5, NOTE_G5, NOTE_C6,
    NOTE_A5, NOTE_C6, NOTE_B5, NOTE_C6
  };
  const int durations[] = {110, 110, 110, 220, 110, 110, 130, 420};

  for (int i = 0; i < 8; i++) {
    setAllLeds(HIGH);
    tone(BUZZER_PIN, notes[i], durations[i]);
    delay(durations[i]);

    setAllLeds(LOW);
    noTone(BUZZER_PIN);
    delay(35);
  }
  sweepLeds(2, 55);
}

/**
 * Plays a short 3-note fanfare synchronized with LEDs for 2-of-a-kind wins
 */
void celebrateDoubleWin() {
  const int notes[]     = {NOTE_E5, NOTE_G5, NOTE_C6};
  const int durations[] = {100, 100, 260};

  for (int i = 0; i < 3; i++) {
    setAllLeds(HIGH);
    tone(BUZZER_PIN, notes[i], durations[i]);
    delay(durations[i]);

    setAllLeds(LOW);
    noTone(BUZZER_PIN);
    delay(35);
  }
  sweepLeds(1, 65);
}

void playLossMelody() {
  tone(BUZZER_PIN, NOTE_E5, 130); delay(150);
  tone(BUZZER_PIN, NOTE_C5, 250); delay(260);
  noTone(BUZZER_PIN);
}

void playStartupMelody() {
  tone(BUZZER_PIN, NOTE_C5, 90);  delay(110);
  tone(BUZZER_PIN, NOTE_G5, 160); delay(180);
  noTone(BUZZER_PIN);
}

void setAllLeds(int state) {
  for (int i = 0; i < LED_COUNT; i++) {
    digitalWrite(LED_PINS[i], state);
  }
}

void flashAllLeds(int count, int delayMs) {
  for (int t = 0; t < count; t++) {
    setAllLeds(HIGH);
    delay(delayMs);
    setAllLeds(LOW);
    delay(delayMs);
  }
}

void sweepLeds(int cycles, int delayMs) {
  for (int t = 0; t < cycles; t++) {
    for (int i = 0; i < LED_COUNT; i++) {
      setAllLeds(LOW);
      digitalWrite(LED_PINS[i], HIGH);
      delay(delayMs);
    }
    for (int i = LED_COUNT - 2; i > 0; i--) {
      setAllLeds(LOW);
      digitalWrite(LED_PINS[i], HIGH);
      delay(delayMs);
    }
  }
  setAllLeds(LOW);
}

/**
 * Renders the top row (Reels + Credits) and bottom row (Status Message) on the LCD
 */
void updateDisplay(String statusMessage) {
  lcd.clear();

  // Top Row: [Reel1|Reel2|Reel3] and Current Credits
  lcd.setCursor(0, 0);
  lcd.print("[");
  lcd.write(byte(reels[0]));
  lcd.print("|");
  lcd.write(byte(reels[1]));
  lcd.print("|");
  lcd.write(byte(reels[2]));
  lcd.print("]");

  lcd.setCursor(8, 0);
  lcd.print("CR:");
  lcd.print(credits);

  // Bottom Row: Active Bet or Outcome Notification
  lcd.setCursor(0, 1);
  lcd.print(statusMessage);
}
