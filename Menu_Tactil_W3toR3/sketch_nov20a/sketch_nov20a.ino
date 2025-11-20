/*  Menu táctil R3 - MCUFRIEND 3.5" (320x480) + Touch resistivo
    - Basado en tus sketches previos (MCUFRIEND_kbv + TouchScreen.h)
    - Resolución objetivo: 320 x 480 (portrait)
    - Uso: botones grandes, texto centrado, redibujo sólo en cambio de pantalla
    - Constants TS_* provistas por tu calibración original
*/

#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>
#include <TouchScreen.h>

// -----------------------------
// Hardware / objetos
// -----------------------------
MCUFRIEND_kbv tft;

// Pines touch (ejemplo según tu shield; ya los usaste antes)
const int XP = 8, XM = A2, YP = A3, YM = 9; // wiring del shield
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 300);

// -----------------------------
// Calibración touch (tus valores)
// -----------------------------
const int TS_LEFT = 124;
const int TS_RT   = 912;
const int TS_TOP  = 954;
const int TS_BOT  = 84;

#define MINPRESSURE 200
#define MAXPRESSURE 1000

// -----------------------------
// Colores (16-bit)
 // Puedes ajustar si quieres otro esquema
// -----------------------------
#define COLOR_BG       0x0000 // BLACK
#define COLOR_BTN      0x07FF // CYAN (llamativo)
#define COLOR_BTN_TXT  0x0000 // BLACK
#define COLOR_TITLE    0xFFE0 // YELLOW
#define COLOR_INFO_TXT 0x07E0 // GREEN
#define COLOR_HIGHLIGHT 0xF800 // RED

// -----------------------------
// Botones / layout (para 320x480)
// -----------------------------
const int SCREEN_W = 320;
const int SCREEN_H = 480;

// Botones estilo: ancho relativo y alto
const int BTN_WIDTH  = 240; // ancho grande centrado
const int BTN_HEIGHT = 70;
const int BTN_RADIUS = 10;
const int BTN_X = (SCREEN_W - BTN_WIDTH) / 2; // centrado en X

// Y positions (espaciado cómodos)
const int BTN_Y_INFO   = 100;
const int BTN_Y_CONFIG = BTN_Y_INFO + BTN_HEIGHT + 30;
const int BTN_Y_EXIT   = BTN_Y_CONFIG + BTN_HEIGHT + 30;

// Estado de pantalla
enum ScreenState { MENU_MAIN = 0, SCREEN_INFO = 1, SCREEN_CONFIG = 2 };
ScreenState screenState = MENU_MAIN;
ScreenState lastScreenState = (ScreenState)-1; // for redraw control

// Variables touch mapeadas
int pixel_x = -1, pixel_y = -1;

// Timing / debounce
unsigned long lastTouchMillis = 0;
const unsigned long TOUCH_DEBOUNCE_MS = 120;

// -----------------------------
// Prototipos
// -----------------------------
bool getTouchXY(void);
void drawMainMenu();
void drawInfoScreen();
void drawConfigScreen();
void handleMainTouch(int x, int y);
void handleSubmenuTouch(int x, int y);
void drawButtonRect(int x, int y, int w, int h, int radius, const char* label, bool pressed=false);

// -----------------------------
// Setup
// -----------------------------
void setup() {
  Serial.begin(115200);
  Serial.println(F("Inicializando TFT y Touch..."));

  uint16_t ID = tft.readID();
  Serial.print(F("TFT ID = 0x")); Serial.println(ID, HEX);
  if (ID == 0xD3D3) ID = 0x9486; // shield write-only fix (común)
  tft.begin(ID);

  // Ponemos en PORTRAIT (altura mayor)
  tft.setRotation(0); // portrait: width = 320, height = 480
  tft.fillScreen(COLOR_BG);

  // Primer dibujo
  screenState = MENU_MAIN;
  lastScreenState = (ScreenState)-1;
  drawMainMenu();
}

// -----------------------------
// Loop
// -----------------------------
void loop() {
  // Tomar el touch (si no hay, getTouchXY devuelve false rápidamente)
  bool touched = getTouchXY();

  // Debounce simple: requerir separación mínima entre toques
  unsigned long now = millis();
  if (!touched) {
    // nothing pressed
    pixel_x = -1; pixel_y = -1;
  } else {
    if (now - lastTouchMillis < TOUCH_DEBOUNCE_MS) {
      // ignore (debounce)
    } else {
      lastTouchMillis = now;
      // manejar toque según pantalla
      if (screenState == MENU_MAIN) {
        handleMainTouch(pixel_x, pixel_y);
      } else {
        handleSubmenuTouch(pixel_x, pixel_y);
      }
    }
  }

  // Dibujar nueva pantalla solo si cambió el estado
  if (screenState != lastScreenState) {
    switch (screenState) {
      case MENU_MAIN: drawMainMenu(); break;
      case SCREEN_INFO: drawInfoScreen(); break;
      case SCREEN_CONFIG: drawConfigScreen(); break;
    }
    lastScreenState = screenState;
  }

  // pequeña espera para no saturar loop
  delay(10);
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
    // Mapear según calibración a resolución dinámica (tft.width()/height())
    // Aten: TS_LEFT/RT/TOP/BOT fueron calibrados en otra pantalla, pero los estamos usando como base
    int w = tft.width();   // expected 320
    int h = tft.height();  // expected 480

    pixel_x = map(p.x, TS_LEFT, TS_RT, 0, w - 1);
    pixel_y = map(p.y, TS_TOP,  TS_BOT, 0, h - 1);

    // Asegurar límites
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
// Dibujo de botones genérico (rounded rect + texto centrado)
// -----------------------------
void drawButtonRect(int x, int y, int w, int h, int radius, const char* label, bool pressed) {
  // Colores según estado
  uint16_t fill = pressed ? COLOR_HIGHLIGHT : COLOR_BTN;
  uint16_t txt  = COLOR_BTN_TXT;
  uint16_t bord = 0xFFFF; // blanco

  // Fondo (redondeado)
  tft.fillRoundRect(x, y, w, h, radius, fill);
  tft.drawRoundRect(x, y, w, h, radius, bord);

  // Texto centrado
  tft.setTextSize(3); // tamaño de letra grande para 320x480
  tft.setTextColor(txt, fill);

  // medir texto ancho aproximado: cada carácter ~ 6px * size (aprox) -> calcular cursor
  int16_t x1, y1;
  uint16_t tbw, tbh;
  // Usamos getTextBounds para centrar correctamente
  tft.getTextBounds(label, 0, 0, &x1, &y1, &tbw, &tbh);

  int tx = x + (w - tbw) / 2;
  int ty = y + (h - tbh) / 2 + 2; // ajuste vertical pequeño
  tft.setCursor(tx, ty);
  tft.print(label);
}

// -----------------------------
// DIBUJOS: menú principal / info / config
// -----------------------------
void drawMainMenu() {
  tft.fillScreen(COLOR_BG);

  // Título
  tft.setTextSize(4);
  tft.setTextColor(COLOR_TITLE);
  const char* title = "MENU TACTIL";
  // Centrar título:
  int16_t x1,y1; uint16_t wtxt, htxt;
  tft.getTextBounds(title, 0, 0, &x1, &y1, &wtxt, &htxt);
  tft.setCursor((SCREEN_W - wtxt) / 2, 20);
  tft.print(title);

  // Botones
  drawButtonRect(BTN_X, BTN_Y_INFO,  BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, "INFO",   false);
  drawButtonRect(BTN_X, BTN_Y_CONFIG,BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, "CONFIG", false);
  drawButtonRect(BTN_X, BTN_Y_EXIT,  BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, "SALIR",  false);
}

void drawInfoScreen() {
  tft.fillScreen(COLOR_BG);

  tft.setTextSize(3);
  tft.setTextColor(COLOR_TITLE);
  const char* title = "INFO DEL SISTEMA";
  int16_t x1,y1; uint16_t wtxt, htxt;
  tft.getTextBounds(title, 0, 0, &x1, &y1, &wtxt, &htxt);
  tft.setCursor((SCREEN_W - wtxt) / 2, 18);
  tft.print(title);

  tft.setTextSize(2);
  tft.setTextColor(COLOR_INFO_TXT);
  tft.setCursor(28, 80); tft.print("Voltaje: 5.0V");
  tft.setCursor(28, 120); tft.print("Temp: 26 C");
  tft.setCursor(28, 160); tft.print("Nivel fuki: 9000+");

  // Botón REGRESAR grande abajo
  drawButtonRect(BTN_X, BTN_Y_EXIT, BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, "REGRESAR", false);
}

void drawConfigScreen() {
  tft.fillScreen(COLOR_BG);

  tft.setTextSize(3);
  tft.setTextColor(COLOR_TITLE);
  const char* title = "CONFIGURACION";
  int16_t x1,y1; uint16_t wtxt, htxt;
  tft.getTextBounds(title, 0, 0, &x1, &y1, &wtxt, &htxt);
  tft.setCursor((SCREEN_W - wtxt) / 2, 18);
  tft.print(title);

  tft.setTextSize(2);
  tft.setTextColor(COLOR_INFO_TXT);
  tft.setCursor(28, 80); tft.print("Color: Azul");
  tft.setCursor(28, 120); tft.print("Modo: Fuki ON");
  tft.setCursor(28, 160); tft.print("Brillo: MAX");

  // Botón REGRESAR
  drawButtonRect(BTN_X, BTN_Y_EXIT, BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, "REGRESAR", false);
}

// -----------------------------
// Manejo de toques en menú principal
// -----------------------------
void handleMainTouch(int x, int y) {
  // Comprueba si tocó dentro de los rectángulos de botones
  if ( x >= BTN_X && x <= BTN_X + BTN_WIDTH ) {
    if ( y >= BTN_Y_INFO && y <= BTN_Y_INFO + BTN_HEIGHT ) {
      // animación de pulsado visual rápida
      drawButtonRect(BTN_X, BTN_Y_INFO, BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, "INFO", true);
      delay(140);
      screenState = SCREEN_INFO;
      return;
    }
    if ( y >= BTN_Y_CONFIG && y <= BTN_Y_CONFIG + BTN_HEIGHT ) {
      drawButtonRect(BTN_X, BTN_Y_CONFIG, BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, "CONFIG", true);
      delay(140);
      screenState = SCREEN_CONFIG;
      return;
    }
    if ( y >= BTN_Y_EXIT && y <= BTN_Y_EXIT + BTN_HEIGHT ) {
      // SALIR: efecto rápido y volver al menu (puedes cambiarlo para apagar algo)
      // Efecto: flash rojo y regreso al menú
      tft.fillScreen(COLOR_HIGHLIGHT);
      tft.setTextSize(3);
      tft.setTextColor(0xFFFF);
      const char* msg = "SALIENDO...";
      int16_t x1,y1; uint16_t wtxt, htxt;
      tft.getTextBounds(msg, 0, 0, &x1, &y1, &wtxt, &htxt);
      tft.setCursor((SCREEN_W - wtxt)/2, (SCREEN_H - htxt)/2);
      tft.print(msg);
      delay(350);
      // Volvemos a menú principal visualmente
      screenState = MENU_MAIN;
      return;
    }
  }
}

// -----------------------------
// Manejo de toques en submenús (REGRESAR)
// -----------------------------
void handleSubmenuTouch(int x, int y) {
  // El botón REGRESAR está en las mismas coords que EXIT en el main screen
  if ( x >= BTN_X && x <= BTN_X + BTN_WIDTH ) {
    if ( y >= BTN_Y_EXIT && y <= BTN_Y_EXIT + BTN_HEIGHT ) {
      // efecto visual
      drawButtonRect(BTN_X, BTN_Y_EXIT, BTN_WIDTH, BTN_HEIGHT, BTN_RADIUS, "REGRESAR", true);
      delay(120);
      screenState = MENU_MAIN;
    }
  }
}
