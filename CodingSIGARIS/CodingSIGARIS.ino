// ===============================
// PIN ULTRASONIC HC-SR04
// ===============================
const int trigPin = 9;
const int echoPin = 10;

// ===============================
// PIN L298N
// ===============================
const int ENA = 11;
const int IN1 = 8;
const int IN2 = 7;

const int ENB = 3;
const int IN3 = 6;
const int IN4 = 5;

// ===============================
// PIN LINE FOLLOWER (MH Sensor / Flying-Fish)
// ===============================
const int sensorKiri  = A0;  // OUT sensor kiri
const int sensorKanan = A1;  // OUT sensor kanan

// ===============================
// PIN LED & TOMBOL
// ===============================
const int pinLED    = 13;
const int pinTombol = 2;   // Gunakan pin interrupt-capable

// ===============================
// PARAMETER
// ===============================
const int motorSpeed  = 180;
const int batasJarak  = 20;   // cm
const unsigned long timeoutMicros = 30000UL;

// ===============================
// STATE MESIN
// ===============================
// 0 = line follower aktif (normal)
// 1 = berhenti karena obstacle, tunggu tombol
enum State { LINE_FOLLOW, OBSTACLE_STOP };
State stateRobot = LINE_FOLLOW;

// Flag dari interrupt tombol
volatile bool tombolDitekan = false;

long duration;
int  distance;

// ===============================
// INTERRUPT HANDLER TOMBOL
// ===============================
void ISR_Tombol() {
  // Debounce sederhana — hanya proses jika sedang OBSTACLE_STOP
  tombolDitekan = true;
}

// ===============================
// SETUP
// ===============================
void setup() {
  // Ultrasonic
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Motor
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);

  // Line sensor (output digital: LOW = deteksi garis hitam, HIGH = tidak)
  pinMode(sensorKiri,  INPUT);
  pinMode(sensorKanan, INPUT);

  // LED & Tombol
  pinMode(pinLED,    OUTPUT);
  pinMode(pinTombol, INPUT_PULLUP);          // tombol ke GND
  attachInterrupt(digitalPinToInterrupt(pinTombol), ISR_Tombol, FALLING);

  Serial.begin(9600);
}

// ===============================
// LOOP UTAMA
// ===============================
void loop() {

  // ---------- STATE: OBSTACLE_STOP ----------
  if (stateRobot == OBSTACLE_STOP) {
    berhenti();

    // LED berkedip CEPAT → indikator obstacle / tunggu tombol
    // Blink 100ms ON / 100ms OFF
    blinkLED(100);

    if (tombolDitekan) {
      tombolDitekan  = false;
      stateRobot     = LINE_FOLLOW;
      Serial.println("[INFO] Tombol ditekan → lanjut line follower");
    }
    return; // jangan lanjut ke bawah
  }

  // ---------- STATE: LINE_FOLLOW ----------

  distance = bacaJarak();
  Serial.print("Jarak = "); Serial.print(distance); Serial.println(" cm");

  // Cek obstacle
  if (distance <= batasJarak) {
    berhenti();
    delay(300);
    stateRobot = OBSTACLE_STOP;
    Serial.println("[STOP] Obstacle terdeteksi!");
    return;
  }

  // Baca kedua sensor garis
  // Flying-Fish: LOW = sensor di atas garis hitam, HIGH = di luar garis
  bool kiri  = (digitalRead(sensorKiri)  == LOW);
  bool kanan = (digitalRead(sensorKanan) == LOW);

  Serial.print("Sensor Kiri="); Serial.print(kiri);
  Serial.print(" Kanan=");      Serial.println(kanan);

  if (kiri && kanan) {
    // Kedua sensor di atas garis → MAJU
    maju();
    // LED menyala SOLID (delay 0 = tidak berkedip)
    digitalWrite(pinLED, HIGH);

  } else if (!kiri && kanan) {
    // Garis ada di KANAN → belok kanan
    kananHalus();
    // LED berkedip LAMBAT → indikator koreksi kanan (500ms)
    blinkLED(500);

  } else if (kiri && !kanan) {
    // Garis ada di KIRI → belok kiri
    kiriHalus();
    // LED berkedip SEDANG → indikator koreksi kiri (250ms)
    blinkLED(250);

  } else {
    // Kedua sensor keluar garis → berhenti sementara
    berhenti();
    digitalWrite(pinLED, LOW);
  }

  delay(30);
}

// ===============================
// HELPER: BLINK LED (non-blocking style sederhana)
// Menyala selama interval ms lalu mati (1 siklus per pemanggilan)
// ===============================
void blinkLED(unsigned int interval) {
  digitalWrite(pinLED, HIGH);
  delay(interval);
  digitalWrite(pinLED, LOW);
  delay(interval);
}

// ===============================
// BACA JARAK (HC-SR04)
// ===============================
int bacaJarak() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, timeoutMicros);
  if (duration == 0) return 999;
  return (int)(duration * 0.034 / 2);
}

// ===============================
// FUNGSI GERAK
// ===============================
void maju() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void mundur() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}

// Belok kanan halus: motor kiri penuh, motor kanan pelan
void kananHalus() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed / 2);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

// Belok kiri halus: motor kanan penuh, motor kiri pelan
void kiriHalus() {
  analogWrite(ENA, motorSpeed / 2);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

// Belok kanan tajam (robot di luar garis sepenuhnya)
void kanan() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH);
}

void kiri() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void berhenti() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}