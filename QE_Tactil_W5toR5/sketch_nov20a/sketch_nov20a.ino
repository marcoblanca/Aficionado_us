/*
  EQ táctil - MCUFRIEND 3.5" (320x480) + Touch resistivo
  Basado en el sketch Wokwi (ILI9341 + FT6206) que me pasaste.
  - Resolución objetivo: 320 x 480 (portrait)
  - Touch resistivo: TouchScreen.h
  - Dibujo optimizado: solo se redibuja la barra que cambia
  - Autor: adaptado para "El Aficionado de los Microcontroladores"
*/

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
#include <TouchScreen.h>
#include <SPI.h>

// -----------------------------
// Hardware / Pines
// -----------------------------
MCUFRIEND_kbv tft;

// Pines del touch (shield típico)
const int XP = 8;    // must be an analog pin on the shield wiring
const int XM = A2;
const int YP = A3;
const int YM = 9;
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

// -----------------------------
// Calibración (tus valores)
// -----------------------------
const int TS_LEFT = 124;
const int TS_RT   = 912;
const int TS_TOP  = 954;
const int TS_BOT  = 84;

#define MINPRESSURE 200
#define MAXPRESSURE 1000

// -----------------------------
// Pantalla (320x480)
 // Ajusta si cambias rotation
// -----------------------------
const int SCREEN_W = 320;
const int SCREEN_H = 480;

// -----------------------------
// Layout de barras (3 barras centradas)
 // Calculadas para verse bien en 320x480
// -----------------------------
const int BAR_COUNT = 3;
const int BAR_WIDTH = 70;
const int BAR_SPACING = 30;
const int BAR_TOTAL_WIDTH = BAR_COUNT * BAR_WIDTH + (BAR_COUNT - 1) * BAR_SPACING;
const int BAR_START_X = (SCREEN_W - BAR_TOTAL_WIDTH) / 2; // margen izquierdo
const int BASE_Y = 420;            // línea base (abajo)
const int BAR_HEIGHT_MAX = 300;    // altura máxima de cada barra (top = BASE_Y - BAR_HEIGHT_MAX)
int barX[BAR_COUNT];
int barValue[BAR_COUNT] = {30, 60, 90}; // valores iniciales 0..100
uint16_t barColors[BAR_COUNT] = { 0xF800, 0x07E0, 0x07FF }; // RED, GREEN, CYAN

// -----------------------------
// Variables touch mapeadas
// -----------------------------
int pixel_x = -1, pixel_y = -1;

// -----------------------------
// Redibujo / Flags
// -----------------------------
bool needFullRedraw = true;

// -----------------------------
// Prototipos
// -----------------------------
bool getTouchXY(void);
void drawStaticLayout();
void drawBar(int idx);
void drawBarClearArea(int idx);

// -----------------------------
// Setup
// -----------------------------
void setup() {
  Serial.begin(115200);
  Serial.println(F("EQ Touch MCUFRIEND"));

  // calcular posiciones X de las barras
  for (int i = 0; i < BAR_COUNT; i++) {
    barX[i] = BAR_START_X + i * (BAR_WIDTH + BAR_SPACING);
  }

  // Inicializar TFT
  uint16_t ID = tft.readID();
  Serial.print(F("TFT ID = 0x")); Serial.println(ID, HEX);
  if (ID == 0xD3D3) ID = 0x9486; // fix shields write-only
  tft.begin(ID);
  tft.setRotation(0); // portrait esperada: width=320 height=480
  tft.fillScreen(0x0000); // BLACK

  // Dibujo inicial
  drawStaticLayout();
  for (int i = 0; i < BAR_COUNT; i++) drawBar(i);
}

// -----------------------------
// Loop
// -----------------------------
void loop() {
  bool pressed = getTouchXY();

  if (pressed) {
    // detectar cuál barra se tocó (por X)
    for (int i = 0; i < BAR_COUNT; i++) {
      int bx = barX[i];
      if (pixel_x >= bx && pixel_x <= bx + BAR_WIDTH) {
        // mapear Y a 0..100 (0 = bottom, 100 = top)
        // pixel_y=0 en top, pixel_y=SCREEN_H-1 en bottom
        int newVal = map(pixel_y, SCREEN_H - 1, 0, 0, 100);
        newVal = constrain(newVal, 0, 100);
        if (newVal != barValue[i]) {
          barValue[i] = newVal;
          // redibuja solo la barra afectada
          drawBar(i);

          // indicador temporal en la parte superior
          tft.fillRect(0, 40, SCREEN_W, 26, 0x0000); // clear area
          tft.setCursor(8, 44);
          tft.setTextColor(0xFFFF); // white
          tft.setTextSize(2);
          tft.print(F("Barra "));
          tft.print(i + 1);
          tft.print(F(": "));
          tft.print(newVal);
        }
        break; // solo una barra a la vez
      }
    }
    delay(40); // respuesta suave
  } else {
    // no presionado
  }

  // opcional: si quieres redibujar todo por alguna razón
  if (needFullRedraw) {
    drawStaticLayout();
    for (int i = 0; i < BAR_COUNT; i++) drawBar(i);
    needFullRedraw = false;
  }
}

// -----------------------------
// Lectura touch y mapeo a pixel_x/pixel_y
// -----------------------------
bool getTouchXY(void) {
  TSPoint p = ts.getPoint();

  // Restaurar pines compartidos (importante)
  pinMode(YP, OUTPUT);
  pinMode(XM, OUTPUT);
  digitalWrite(YP, HIGH);
  digitalWrite(XM, HIGH);

  bool pressed = (p.z > MINPRESSURE && p.z < MAXPRESSURE);
  if (pressed) {
    // mapear según calibración a resolución dinámica
    int w = tft.width();   // expected 320
    int h = tft.height();  // expected 480

    pixel_x = map(p.x, TS_LEFT, TS_RT, 0, w - 1);
    pixel_y = map(p.y, TS_TOP,  TS_BOT, 0, h - 1);

    // límites
    if (pixel_x < 0) pixel_x = 0;
    if (pixel_x >= w) pixel_x = w - 1;
    if (pixel_y < 0) pixel_y = 0;
    if (pixel_y >= h) pixel_y = h - 1;

    Serial.print("TOUCH -> x="); Serial.print(pixel_x);
    Serial.print(" y="); Serial.print(pixel_y);
    Serial.print(" z="); Serial.println(p.z);
  }
  return pressed;
}

// -----------------------------
// Dibujo del layout estático
// -----------------------------
void drawStaticLayout() {
  // fondo
  tft.fillScreen(0x0000); // black

  // Título
  tft.fillRect(0, 0, SCREEN_W, 50, 0x0000);
  tft.setTextSize(3);
  tft.setTextColor(0xFFE0); // yellow
  tft.setCursor(10, 10);
  tft.print(F("EQ TACTIL 3.5 TFT"));

  // lineas guía / base
  tft.drawFastHLine(0, BASE_Y + 2, SCREEN_W, 0xFFFF); // base line white
  tft.drawFastHLine(0, BASE_Y + 1, SCREEN_W, 0x7BEF); // slight shadow

  // ejes / labels minima
  tft.setTextSize(2);
  tft.setTextColor(0xFFFF);
  tft.setCursor(8, SCREEN_H - 24);
  tft.print(F("0"));
  tft.setCursor(SCREEN_W - 26, 8);
  tft.print(F("100"));

  // limpiar area superior del status
  tft.fillRect(0, 50, SCREEN_W, 30, 0x0000);
}

// -----------------------------
// Limpiar área de la barra (antes de dibujar)
// -----------------------------
void drawBarClearArea(int idx) {
  int x = barX[idx];
  int clearX = x - 6;
  int clearW = BAR_WIDTH + 12;
  int clearY = BASE_Y - BAR_HEIGHT_MAX - 28; // espacio para etiqueta %
  int clearH = BAR_HEIGHT_MAX + 48;
  tft.fillRect(clearX, clearY, clearW, clearH, 0x0000);
}

// -----------------------------
// Dibuja una barra (índice idx)
 // Redibuja solo lo necesario
// -----------------------------
void drawBar(int idx) {
  int x = barX[idx];
  // limpiar area de la barra
  drawBarClearArea(idx);

  // calcular altura actual desde valor 0..100
  int h = map(barValue[idx], 0, 100, 0, BAR_HEIGHT_MAX);

  // dibujar barra (desde baseY-h hasta baseY)
  int topY = BASE_Y - h;
  tft.fillRect(x, topY, BAR_WIDTH, h, barColors[idx]);
  tft.drawRect(x, topY, BAR_WIDTH, h, 0xFFFF); // borde blanco

  // etiqueta del % encima de la barra (centro)
  char buf[8];
  sprintf(buf, "%d%%", barValue[idx]);
  int labelW = (int) (6 * strlen(buf) * 2); // aproximación: 6px per char * size(2)
  int labelX = x + (BAR_WIDTH - labelW) / 2;
  tft.setTextSize(2);
  tft.setTextColor(0xFFFF);
  tft.setCursor(x + 10, BASE_Y - BAR_HEIGHT_MAX - 22);
  tft.print(buf);

  // nombre de la barra abajo (opcional)
  tft.setTextSize(2);
  tft.setCursor(x + 10, BASE_Y + 8);
  tft.setTextColor(0xFFFF);
  tft.print(F("B"));
  tft.print(idx + 1);
}

