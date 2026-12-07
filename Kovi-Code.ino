#include <SoftwareSerial.h>
#include <Servo.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Bluetooth en pines 4 y 5
SoftwareSerial BT(4, 5);

// Joystick en Arduino UNO
const int PIN_VRX = A0;
const int PIN_VRY = A1;
const int PIN_SW  = 2;

// Declaración de los servomotores
Servo servoIzq;
Servo servoDer;

const int pinServoIzq = 9;
const int pinServoDer = 10;

// Buzzer
const int pinBuzzer = 6;
const bool buzzerActivo = false;

char ultimoComando = ' ';
unsigned long ultimoParpadeo = 0;
const unsigned long intervaloParpadeo = 2800;

enum EstadoSistema {
  MODO_KAVI,
  MENU_JUEGOS,
  JUEGO_PACMAN,
  JUEGO_SNAKE
};

EstadoSistema estadoActual = MODO_KAVI;
int seleccionMenu = 0; // 0 = Pacman, 1 = Snake

// Declaraciones adelantadas
void mostrarPantallaInicioKovi();
void ejecutarMenuJuegos();
void jugarPacman();
void jugarSnake();
bool botonJoystickPresionado();
int leerDireccionJoystick();

void avanzar();
void retroceder();
void girarIzquierda();
void girarDerecha();
void detener();

void dibujarOjoTroko(int cx, int cy, int radio, int offsetPupilaX, int offsetPupilaY);
void caraTrokoNeutra(int dx, int dy);
void caraTrokoMirada(int dx, int dy);
void caraTrokoFeliz();
void caraTrokoSorpresa();
void parpadeoTroko();

void apagarBuzzer();
void pulsoSonido(int freq, int ms);
void ruidoEncendido();
void ruidoAvance();
void ruidoSorpresa();
void ruidoGiro(bool izquierda);
void ruidoFreno();

void setup() {
  Serial.begin(9600);
  BT.begin(9600);

  pinMode(PIN_SW, INPUT_PULLUP);
  pinMode(pinBuzzer, OUTPUT);
  apagarBuzzer();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
      // Si falla, continúa la ejecución
    }
  }

  servoIzq.attach(pinServoIzq);
  servoDer.attach(pinServoDer);

  detener();
  mostrarPantallaInicioKovi();
  ruidoEncendido();
  caraTrokoNeutra(0, 0);

  Serial.println(F("Robot Kovi listo."));
}

void loop() {
  switch (estadoActual) {
    case MODO_KAVI:
      if (botonJoystickPresionado()) {
        detener();
        seleccionMenu = 0;
        estadoActual = MENU_JUEGOS;
        ruidoAvance();
        delay(180);
        break;
      }

      if (BT.available() > 0) {
        char comando = BT.read();

        if (comando != ultimoComando) {
          ultimoComando = comando;

          Serial.print(F("Comando recibido: "));
          Serial.println(comando);

          switch (comando) {
            case 'F':
              avanzar();
              caraTrokoFeliz();
              ruidoAvance();
              break;

            case 'B':
              retroceder();
              caraTrokoSorpresa();
              ruidoSorpresa();
              break;

            case 'L':
              girarIzquierda();
              caraTrokoMirada(-8, 0);
              ruidoGiro(true);
              break;

            case 'R':
              girarDerecha();
              caraTrokoMirada(8, 0);
              ruidoGiro(false);
              break;

            case 'S':
              detener();
              caraTrokoNeutra(0, 0);
              ruidoFreno();
              ultimoParpadeo = millis();
              break;
          }
        }
      }

      if (ultimoComando == 'S' && (millis() - ultimoParpadeo >= intervaloParpadeo)) {
        ultimoParpadeo = millis();
        parpadeoTroko();
      }
      break;

    case MENU_JUEGOS:
      ejecutarMenuJuegos();
      break;

    case JUEGO_PACMAN:
      jugarPacman();
      estadoActual = MENU_JUEGOS;
      break;

    case JUEGO_SNAKE:
      jugarSnake();
      estadoActual = MENU_JUEGOS;
      break;
  }
}

void mostrarPantallaInicioKovi() {
  display.clearDisplay();
  display.setTextSize(3);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(26, 18);
  display.println(F("Kovi"));
  display.display();
  delay(1200);
}

bool botonJoystickPresionado() {
  if (digitalRead(PIN_SW) == LOW) {
    delay(35);
    if (digitalRead(PIN_SW) == LOW) {
      while (digitalRead(PIN_SW) == LOW) {
        delay(10);
      }
      return true;
    }
  }
  return false;
}

// 0 = centro, 1 = arriba, 2 = abajo, 3 = izquierda, 4 = derecha
int leerDireccionJoystick() {
  int x = analogRead(PIN_VRX);
  int y = analogRead(PIN_VRY);

  if (y < 250) return 1;
  if (y > 770) return 2;
  if (x < 250) return 3;
  if (x > 770) return 4;
  return 0;
}

// ==========================================
// MENÚ DE MINIJUEGOS (PACMAN Y SNAKE)
// ==========================================

void ejecutarMenuJuegos() {
  int dir = leerDireccionJoystick();
  if (dir == 1 || dir == 2) {
    seleccionMenu = (seleccionMenu == 0) ? 1 : 0;
    pulsoSonido(850, 30);
    delay(180);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(22, 4);
  display.println(F("MINIJUEGOS KOVI"));
  display.drawLine(0, 14, 128, 14, SSD1306_WHITE);

  display.setCursor(16, 24);
  display.print(seleccionMenu == 0 ? F("> ") : F("  "));
  display.println(F("1. Pacman"));

  display.setCursor(16, 38);
  display.print(seleccionMenu == 1 ? F("> ") : F("  "));
  display.println(F("2. Snake"));

  display.setCursor(10, 54);
  display.println(F("Click: Jugar"));
  display.display();

  if (botonJoystickPresionado()) {
    pulsoSonido(1100, 60);
    if (seleccionMenu == 0) {
      estadoActual = JUEGO_PACMAN;
    } else {
      estadoActual = JUEGO_SNAKE;
    }
  }
}

// ==========================================
// MINIJUEGO 1: PACMAN
// ==========================================

void jugarPacman() {
  const int cols = 16;
  const int rows = 7;
  // 1 bit por celda en 7 filas de 16 bits (uint16_t) para ahorrar RAM
  uint16_t puntos[rows];

  for (int r = 0; r < rows; r++) {
    puntos[r] = 0xFFFF;
  }

  int px = 1, py = 1;
  int pDir = 4; // 1=arriba, 2=abajo, 3=izq, 4=der
  int ex = 14, ey = 5;
  int puntaje = 0;
  bool bocaAbierta = true;
  unsigned long ultimoPaso = 0;

  bitClear(puntos[py], px);

  while (true) {
    if (botonJoystickPresionado()) {
      return;
    }

    int dir = leerDireccionJoystick();
    if (dir >= 1 && dir <= 4) {
      pDir = dir;
    }

    if (millis() - ultimoPaso >= 170) {
      ultimoPaso = millis();
      bocaAbierta = !bocaAbierta;

      int nx = px;
      int ny = py;
      if (pDir == 1) ny--;
      else if (pDir == 2) ny++;
      else if (pDir == 3) nx--;
      else if (pDir == 4) nx++;

      if (nx >= 0 && nx < cols && ny >= 0 && ny < rows) {
        px = nx;
        py = ny;
        if (bitRead(puntos[py], px)) {
          bitClear(puntos[py], px);
          puntaje++;
          pulsoSonido(950, 20);
        }
      }

      if (puntaje % 2 == 0) {
        if (ex < px && ex < cols - 1) ex++;
        else if (ex > px && ex > 0) ex--;
        else if (ey < py && ey < rows - 1) ey++;
        else if (ey > py && ey > 0) ey--;
      }

      if (px == ex && py == ey) {
        ruidoSorpresa();
        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(10, 14);
        display.println(F("GAME OVER"));
        display.setTextSize(1);
        display.setCursor(32, 42);
        display.print(F("Puntos: "));
        display.println(puntaje);
        display.display();
        delay(1800);
        return;
      }

      if (puntaje >= cols * rows - 1) {
        ruidoEncendido();
        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(22, 16);
        display.println(F("GANASTE!"));
        display.setTextSize(1);
        display.setCursor(32, 42);
        display.print(F("Puntos: "));
        display.println(puntaje);
        display.display();
        delay(1800);
        return;
      }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(2, 0);
    display.print(F("PACMAN  Pts:"));
    display.println(puntaje);
    display.drawRect(0, 8, 128, 56, SSD1306_WHITE);

    for (int r = 0; r < rows; r++) {
      for (int c = 0; c < cols; c++) {
        if (bitRead(puntos[r], c)) {
          display.drawPixel(2 + c * 8 + 3, 10 + r * 8 + 3, SSD1306_WHITE);
        }
      }
    }

    int pacScreenX = 2 + px * 8 + 3;
    int pacScreenY = 10 + py * 8 + 3;
    display.fillCircle(pacScreenX, pacScreenY, 3, SSD1306_WHITE);
    if (bocaAbierta) {
      display.drawPixel(pacScreenX + (pDir == 4 ? 2 : (pDir == 3 ? -2 : 0)),
                        pacScreenY + (pDir == 2 ? 2 : (pDir == 1 ? -2 : 0)),
                        SSD1306_BLACK);
    }

    int ghScreenX = 2 + ex * 8 + 3;
    int ghScreenY = 10 + ey * 8 + 3;
    display.fillRect(ghScreenX - 3, ghScreenY - 3, 6, 6, SSD1306_WHITE);

    display.display();
  }
}

// ==========================================
// MINIJUEGO 2: SNAKE
// ==========================================

void jugarSnake() {
  const int cell = 4;
  const int maxLen = 24;
  uint8_t sx[maxLen];
  uint8_t sy[maxLen];
  int len = 3;
  int dir = 4; // 1=arriba, 2=abajo, 3=izq, 4=der
  int puntaje = 0;

  sx[0] = 12; sy[0] = 8;
  sx[1] = 11; sy[1] = 8;
  sx[2] = 10; sy[2] = 8;

  uint8_t foodX = 22;
  uint8_t foodY = 8;
  unsigned long ultimoPaso = 0;

  while (true) {
    if (botonJoystickPresionado()) {
      return;
    }

    int nuevaDir = leerDireccionJoystick();
    if (nuevaDir == 1 && dir != 2) dir = 1;
    else if (nuevaDir == 2 && dir != 1) dir = 2;
    else if (nuevaDir == 3 && dir != 4) dir = 3;
    else if (nuevaDir == 4 && dir != 3) dir = 4;

    if (millis() - ultimoPaso >= 150) {
      ultimoPaso = millis();

      int nx = sx[0];
      int ny = sy[0];
      if (dir == 1) ny--;
      else if (dir == 2) ny++;
      else if (dir == 3) nx--;
      else if (dir == 4) nx++;

      if (nx < 0 || nx >= 32 || ny < 2 || ny >= 16) {
        ruidoSorpresa();
        display.clearDisplay();
        display.setTextSize(2);
        display.setCursor(10, 14);
        display.println(F("GAME OVER"));
        display.setTextSize(1);
        display.setCursor(32, 42);
        display.print(F("Puntos: "));
        display.println(puntaje);
        display.display();
        delay(1800);
        return;
      }

      for (int i = 0; i < len; i++) {
        if (sx[i] == nx && sy[i] == ny) {
          ruidoSorpresa();
          display.clearDisplay();
          display.setTextSize(2);
          display.setCursor(10, 14);
          display.println(F("GAME OVER"));
          display.setTextSize(1);
          display.setCursor(32, 42);
          display.print(F("Puntos: "));
          display.println(puntaje);
          display.display();
          delay(1800);
          return;
        }
      }

      bool comio = (nx == foodX && ny == foodY);
      if (comio && len < maxLen) {
        len++;
        puntaje++;
        pulsoSonido(1050, 25);
        foodX = random(1, 31);
        foodY = random(3, 15);
      }

      for (int i = len - 1; i > 0; i--) {
        sx[i] = sx[i - 1];
        sy[i] = sy[i - 1];
      }
      sx[0] = nx;
      sy[0] = ny;
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(2, 0);
    display.print(F("SNAKE   Pts:"));
    display.println(puntaje);
    display.drawLine(0, 8, 128, 8, SSD1306_WHITE);

    display.fillRect(foodX * cell, foodY * cell, cell, cell, SSD1306_WHITE);

    for (int i = 0; i < len; i++) {
      display.fillRect(sx[i] * cell, sy[i] * cell, cell - 1, cell - 1, SSD1306_WHITE);
    }

    display.display();
  }
}

// ==========================================
// MOVIMIENTOS (INTACTOS)
// ==========================================

void avanzar() {
  servoIzq.write(130);
  servoDer.write(50);
}

void retroceder() {
  servoIzq.write(50);
  servoDer.write(130);
}

void girarIzquierda() {
  servoIzq.write(50);
  servoDer.write(50);
}

void girarDerecha() {
  servoIzq.write(130);
  servoDer.write(130);
}

void detener() {
  servoIzq.write(90);
  servoDer.write(90);
}

// ==========================================
// CARAS ESTILO TROKO (OLED 128x64)
// ==========================================

void dibujarOjoTroko(int cx, int cy, int radio, int offsetPupilaX, int offsetPupilaY) {
  display.fillCircle(cx, cy, radio, SSD1306_WHITE);
  display.fillCircle(cx + offsetPupilaX, cy + offsetPupilaY, radio / 2, SSD1306_BLACK);
  display.fillCircle(cx + offsetPupilaX + 3, cy + offsetPupilaY - 3, 2, SSD1306_WHITE);
}

void caraTrokoNeutra(int dx, int dy) {
  display.clearDisplay();
  dibujarOjoTroko(38 + dx, 29 + dy, 16, dx / 2, dy / 2);
  dibujarOjoTroko(90 + dx, 29 + dy, 16, dx / 2, dy / 2);
  display.fillRoundRect(58 + dx / 2, 52, 12, 4, 2, SSD1306_WHITE);
  display.display();
}

void caraTrokoMirada(int dx, int dy) {
  display.clearDisplay();
  dibujarOjoTroko(38 + dx, 29 + dy, 15, dx / 2, dy / 2);
  dibujarOjoTroko(90 + dx, 29 + dy, 15, dx / 2, dy / 2);
  display.fillRoundRect(56 + dx / 2, 52, 16, 4, 2, SSD1306_WHITE);
  display.display();
}

void caraTrokoFeliz() {
  display.clearDisplay();
  display.fillCircle(38, 34, 15, SSD1306_WHITE);
  display.fillCircle(38, 39, 15, SSD1306_BLACK);

  display.fillCircle(90, 34, 15, SSD1306_WHITE);
  display.fillCircle(90, 39, 15, SSD1306_BLACK);

  display.fillRoundRect(54, 47, 20, 9, 4, SSD1306_WHITE);
  display.display();
}

void caraTrokoSorpresa() {
  display.clearDisplay();
  display.fillCircle(38, 28, 17, SSD1306_WHITE);
  display.fillCircle(38, 28, 5, SSD1306_BLACK);

  display.fillCircle(90, 28, 17, SSD1306_WHITE);
  display.fillCircle(90, 28, 5, SSD1306_BLACK);

  display.drawCircle(64, 52, 5, SSD1306_WHITE);
  display.display();
}

void parpadeoTroko() {
  display.clearDisplay();
  display.fillRoundRect(23, 28, 30, 5, 2, SSD1306_WHITE);
  display.fillRoundRect(75, 28, 30, 5, 2, SSD1306_WHITE);
  display.fillRoundRect(58, 52, 12, 4, 2, SSD1306_WHITE);
  display.display();
  delay(95);

  if (ultimoComando == 'S' && BT.available() == 0) {
    caraTrokoNeutra(0, 0);
  }
}

// ==========================================
// RUIDITOS DEL BUZZER (ACTIVO O PASIVO)
// ==========================================

void apagarBuzzer() {
  if (buzzerActivo) {
    digitalWrite(pinBuzzer, LOW);
  } else {
    noTone(pinBuzzer);
  }
}

void pulsoSonido(int freq, int ms) {
  if (buzzerActivo) {
    digitalWrite(pinBuzzer, HIGH);
    delay(ms);
    digitalWrite(pinBuzzer, LOW);
  } else {
    tone(pinBuzzer, freq, ms);
    delay(ms + 10);
    noTone(pinBuzzer);
  }
}

void ruidoEncendido() {
  pulsoSonido(650, 60);
  pulsoSonido(980, 60);
  pulsoSonido(1320, 90);
}

void ruidoAvance() {
  pulsoSonido(700, 50);
  pulsoSonido(1150, 70);
}

void ruidoSorpresa() {
  pulsoSonido(1200, 60);
  pulsoSonido(520, 90);
}

void ruidoGiro(bool izquierda) {
  if (izquierda) {
    pulsoSonido(760, 45);
    pulsoSonido(880, 45);
  } else {
    pulsoSonido(880, 45);
    pulsoSonido(1020, 45);
  }
}

void ruidoFreno() {
  pulsoSonido(480, 40);
}