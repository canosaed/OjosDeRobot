#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include "BluetoothA2DPSource.h"
#include "eyes.h"
#include <math.h>

// Pantalla OLED SH1106 (128x64)
Adafruit_SH1106G display(128, 64, &Wire, -1);
unsigned char eyeBuffer[1024];

// Audio Bluetooth
BluetoothA2DPSource a2dp_source;

#define PIN_TACTO 15     // Cable tactil en G15
#define PIN_BOOT  0      // Boton BOOT integrado
#define UMBRAL_TACTO 35

// Catalogo completo de emociones y gestos
enum Emocion { 
  NORMAL, 
  CURIOSO,
  SUSTO,
  TRISTE,
  ENOJADO,
  ENAMORADO,
  GUINANDO,
  SOSPECHA,     // Un ojo abierto y otro entrecerrado mirando de reojo
  RIENDO,       // Ojos arqueados (^^) rebotando arriba/abajo
  TEMBLANDO,    // Vibracion horizontal rapida con pupilas chicas
  BIZCO,        // Ojos mirandose la nariz
  MAREADO,      // Espirales giratorias al tocarlo varias veces rapido
  MOSCA,        // Sigue una mosca volando por la pantalla
  CANSADO,
  BOSTEZANDO,
  DURMIENDO
};
Emocion estadoActual = NORMAL;

// --- VARIABLES VOZ BLUETOOTH (COLA AMPLIADA A 8 NOTAS PARA RISAS Y MAREO) ---
const float sampleRate = 44100.0;
volatile int notasCola[8] = {0};
volatile int duracionesCola[8] = {0};
volatile int totalNotasCola = 0;
volatile int indiceNotaActual = 0;
volatile uint32_t muestrasRestantes = 0;
volatile bool reproduciendoVoz = false;

// --- VARIABLES DE DETECCION DE TOQUES RAPIDOS (PARA MAREO) ---
unsigned long tiemposToques[4] = {0, 0, 0, 0};
int indiceToque = 0;
const unsigned long VENTANA_MAREO_MS = 2500; // 4 toques en menos de 2.5s = MAREADO

// --- VARIABLES DE ANIMACION Y TIEMPOS ---
unsigned long ultimoParpadeo = 0;
unsigned long ultimoMovimiento = 0;
unsigned long tiempoEmocion = 0;
unsigned long ultimaInteraccion = 0;
unsigned long tiempoEstadoSueno = 0;
unsigned long animacionSueno = 0;
unsigned long proximoEventoMosca = 0;
unsigned long tiempoInicioMosca = 0;

float miradaX = 0.0f;
float miradaY = 0.0f;
float anguloMareo = 0.0f;
int pasoSueno = 0;

float moscaX = 64.0f;
float moscaY = 32.0f;
float anguloMosca = 0.0f;

const unsigned long TIEMPO_PARA_CANSANCIO = 60000; // 60s sin tocar -> ojos entrecerrados
const unsigned long DURACION_CANSANCIO    = 3000;  // 3s medio dormido
const unsigned long DURACION_BOSTEZO      = 2500;  // 2.5s bostezando
const unsigned long DURACION_SIESTA       = 60000; // 60s durmiendo -> despierta solo
const unsigned long DURACION_MOSCA        = 5000;  // 5s siguiendo mosca

// ==========================================
// GENERADOR DE VOZ ROBOTICA BLUETOOTH
// ==========================================
int32_t generarVozRobot(Frame *frame, int32_t frame_count) {
  static float fase = 0.0;

  for (int i = 0; i < frame_count; i++) {
    int16_t muestra = 1;

    if (reproduciendoVoz) {
      if (muestrasRestantes == 0) {
        if (indiceNotaActual < totalNotasCola) {
          int durMs = duracionesCola[indiceNotaActual];
          muestrasRestantes = (44100 * durMs) / 1000;
          indiceNotaActual++;
        } else {
          reproduciendoVoz = false;
          fase = 0.0;
        }
      }

      if (reproduciendoVoz && muestrasRestantes > 0) {
        int freq = notasCola[indiceNotaActual - 1];
        if (freq > 0) {
          float incremento = (2.0 * PI * freq) / sampleRate;
          muestra = (int16_t)(18000.0 * sin(fase));
          fase += incremento;
          if (fase >= 2.0 * PI) fase -= 2.0 * PI;
        }
        muestrasRestantes--;
      }
    }

    frame[i].channel1 = muestra;
    frame[i].channel2 = muestra;
  }
  return frame_count;
}

void emitirVozEmocion(Emocion emo) {
  if (!a2dp_source.is_connected()) return;

  reproduciendoVoz = false;
  indiceNotaActual = 0;
  muestrasRestantes = 0;

  if (emo == CURIOSO) {
    notasCola[0] = 523; duracionesCola[0] = 110;
    notasCola[1] = 659; duracionesCola[1] = 110;
    notasCola[2] = 784; duracionesCola[2] = 200;
    totalNotasCola = 3;
  } 
  else if (emo == GUINANDO) {
    notasCola[0] = 784;  duracionesCola[0] = 80;
    notasCola[1] = 1046; duracionesCola[1] = 150;
    totalNotasCola = 2;
  }
  else if (emo == SUSTO) {
    notasCola[0] = 400;  duracionesCola[0] = 70;
    notasCola[1] = 1300; duracionesCola[1] = 200;
    totalNotasCola = 2;
  } 
  else if (emo == TRISTE) {
    notasCola[0] = 440; duracionesCola[0] = 200;
    notasCola[1] = 349; duracionesCola[1] = 300;
    totalNotasCola = 2;
  }
  else if (emo == ENOJADO) {
    notasCola[0] = 220; duracionesCola[0] = 160;
    notasCola[1] = 175; duracionesCola[1] = 260;
    totalNotasCola = 2;
  }
  else if (emo == SOSPECHA) {
    // Dos tonos graves interrogativos
    notasCola[0] = 330; duracionesCola[0] = 180;
    notasCola[1] = 294; duracionesCola[1] = 280;
    totalNotasCola = 2;
  }
  else if (emo == RIENDO) {
    // Seguidilla de pitidos cortos de risa ("ja-ja-ja-ja")
    notasCola[0] = 784; duracionesCola[0] = 65;
    notasCola[1] = 0;   duracionesCola[1] = 40;
    notasCola[2] = 880; duracionesCola[2] = 65;
    notasCola[3] = 0;   duracionesCola[3] = 40;
    notasCola[4] = 987; duracionesCola[4] = 65;
    notasCola[5] = 0;   duracionesCola[5] = 40;
    notasCola[6] = 1046; duracionesCola[6] = 90;
    totalNotasCola = 7;
  }
  else if (emo == TEMBLANDO) {
    // Trino rapido de escalofrio
    notasCola[0] = 587; duracionesCola[0] = 55;
    notasCola[1] = 659; duracionesCola[1] = 55;
    notasCola[2] = 587; duracionesCola[2] = 55;
    notasCola[3] = 659; duracionesCola[3] = 55;
    notasCola[4] = 587; duracionesCola[4] = 80;
    totalNotasCola = 5;
  }
  else if (emo == BIZCO) {
    // Doble tono comico descendente
    notasCola[0] = 600; duracionesCola[0] = 120;
    notasCola[1] = 420; duracionesCola[1] = 220;
    totalNotasCola = 2;
  }
  else if (emo == MAREADO) {
    // Escala ondulante de vertigo
    notasCola[0] = 880; duracionesCola[0] = 100;
    notasCola[1] = 659; duracionesCola[1] = 100;
    notasCola[2] = 740; duracionesCola[2] = 100;
    notasCola[3] = 523; duracionesCola[3] = 120;
    notasCola[4] = 587; duracionesCola[4] = 120;
    notasCola[5] = 392; duracionesCola[5] = 220;
    totalNotasCola = 6;
  }
  else if (emo == MOSCA) {
    notasCola[0] = 950;  duracionesCola[0] = 60;
    notasCola[1] = 1050; duracionesCola[1] = 60;
    notasCola[2] = 900;  duracionesCola[2] = 80;
    totalNotasCola = 3;
  }
  else if (emo == BOSTEZANDO) {
    notasCola[0] = 500; duracionesCola[0] = 250;
    notasCola[1] = 400; duracionesCola[1] = 350;
    notasCola[2] = 300; duracionesCola[2] = 450;
    totalNotasCola = 3;
  }
  else if (emo == ENAMORADO) {
    notasCola[0] = 523; duracionesCola[0] = 120; // Do
    notasCola[1] = 659; duracionesCola[1] = 120; // Mi
    notasCola[2] = 784; duracionesCola[2] = 220; // Sol
    totalNotasCola = 3;
  }

  reproduciendoVoz = true;
}

bool dispositivoDetectado(const char* nombre, esp_bd_addr_t direccion, int rssi) {
  return (nombre != nullptr && strlen(nombre) > 0 && rssi > -80);
}

// ==========================================
// DIBUJO DE CORAZON EN PANTALLA OLED
// ==========================================
void dibujarCorazon(int x, int y, int pulso) {
  int r = 7 + pulso;          // Radio de los circulos superiores (7 a 11 px)
  int offsetX = 6 + pulso;    // Separacion entre los dos lobulos
  int offsetY = 4 + (pulso / 2);
  int anchoBase = 13 + (pulso * 2);
  int puntaY = 13 + (pulso * 2);

  display.fillCircle(x - offsetX, y - offsetY, r, SH110X_WHITE);
  display.fillCircle(x + offsetX, y - offsetY, r, SH110X_WHITE);
  display.fillTriangle(x - anchoBase, y - 2, x + anchoBase, y - 2, x, y + puntaY, SH110X_WHITE);
}

// ==========================================
// DIBUJO DE MEJILLAS SONROJADAS (ESTILO ANIME)
// ==========================================
void dibujarMejillasSonrojadas() {
  // Tres rayitas diagonales bajo el ojo izquierdo (alrededor de X=22, Y=58)
  for (int i = 0; i < 3; i++) {
    int baseX = 16 + (i * 5);
    display.drawLine(baseX + 2, 56, baseX, 61, SH110X_WHITE);
  }

  // Tres rayitas diagonales bajo el ojo derecho (alrededor de X=102, Y=58)
  for (int i = 0; i < 3; i++) {
    int baseX = 100 + (i * 5);
    display.drawLine(baseX + 2, 56, baseX, 61, SH110X_WHITE);
  }
}

// ==========================================
// RENDERIZADO DEL ROSTRO EN OLED
// ==========================================
void renderizarRostro(Emocion emo, float px, float py, bool parpadeando, int paramExtra = 0) {
  int desplazamientoBitmapX = 0;

  if (parpadeando || emo == DURMIENDO) {
    Eyes::draw_closed(eyeBuffer);
  }
  else if (emo == CANSADO || emo == BOSTEZANDO) {
    Eyes::draw_half_open(eyeBuffer);
  }
  else if (emo == NORMAL || emo == MOSCA) {
    // Pupilas un poco mas grandes (0.8) para mantener la ternura estilo anime
    Eyes::draw_open(py, px, 0.1f, 0.0f, 5.0f, eyeBuffer);//0.0f, 1.0f, 5.0f
  }
  else if (emo == CURIOSO) {
    Eyes::draw_open(-0.2f, 0.0f, 0.0f, 1.0f, 5.0f, eyeBuffer);
  }
  else if (emo == SUSTO) {
    Eyes::draw_open(0.0f, 0.0f, 0.0f, 0.0f, 10.0f, eyeBuffer);
  }
  else if (emo == TRISTE) {
    Eyes::draw_open(0.6f, 0.0f, 0.75f, 0.7f, 10.0f, eyeBuffer);
  }
  /*else if (emo == ENOJADO) {
    Eyes::draw_open(0.1f, 0.0f, 0.1f, 0.0f, -10.0f, eyeBuffer);
  }*/
  else if (emo == GUINANDO) {
    Eyes::draw_wink(0.0f, -0.2f, 0.1f, 0.8f, 4.0f, eyeBuffer);
  }
  else if (emo == SOSPECHA) {
    Eyes::draw_suspicious(0.85f, eyeBuffer);
  }
  else if (emo == BIZCO) {
    Eyes::draw_cross_eyed(0.3f, 0.7f, eyeBuffer);
  }
  else if (emo == RIENDO) {
    int reboteY = ((millis() / 75) % 2 == 0) ? -3 : 3;
    Eyes::draw_laughing(reboteY, eyeBuffer);
  }
  else if (emo == TEMBLANDO) {
    Eyes::draw_open(0.0f, 0.0f, 0.1f, 0.0f, 8.0f, eyeBuffer);
    desplazamientoBitmapX = ((millis() / 45) % 2 == 0) ? -3 : 3;
  }
  else if (emo == MAREADO) {
    Eyes::draw_dizzy(anguloMareo, eyeBuffer);
  }

  // Volcar buffer de ojos a la pantalla SH1106
  display.clearDisplay();
  display.drawBitmap(desplazamientoBitmapX, 0, eyeBuffer, 128, 64, SH110X_WHITE);

  //Si el estado es ENOJADO, sobreescribir con los ojos en bloque y cejas triangulares
  if (emo == ENOJADO) {
    display.clearDisplay();
    int ojoIzqX = 36;
    int ojoDerX = 92;
    int ojoY = 34;

    display.fillRoundRect(ojoIzqX - 16, ojoY - 14, 32, 30, 7, SH110X_WHITE);
    display.fillRoundRect(ojoDerX - 16, ojoY - 14, 32, 30, 7, SH110X_WHITE);
    display.fillTriangle(ojoIzqX - 18, ojoY - 17, ojoIzqX + 18, ojoY - 17, ojoIzqX + 18, ojoY + 1, SH110X_BLACK);
    display.fillTriangle(ojoDerX - 18, ojoY - 17, ojoDerX + 18, ojoY - 17, ojoDerX - 18, ojoY + 1, SH110X_BLACK);
  }

  if (emo == ENAMORADO) {
    display.clearDisplay();
    int ojoIzqX = 36;
    int ojoDerX = 92;
    int ojoY = 33;

    // Calcula un pulso suave que oscila entre 0 y 3 pixeles
    float ondaLatido = sin((millis() % 800) * 2.0 * PI / 800.0);
    int pulso = (ondaLatido > 0) ? (int)(ondaLatido * 3.5f) : 0;

    dibujarCorazon(ojoIzqX, ojoY - 2, pulso);
    dibujarCorazon(ojoDerX, ojoY - 2, pulso);
    dibujarMejillasSonrojadas();
  }

  // Activar mejillas sonrojadas en las emociones tiernas o alegres
  if (emo == CURIOSO || emo == GUINANDO || emo == RIENDO) {
    dibujarMejillasSonrojadas();
  }

  if (a2dp_source.is_connected()) {
    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);
    display.setCursor(10, 0);
    display.print("BT");
  }

  if (emo == MOSCA) {
    int mx = (int)moscaX;
    int my = (int)moscaY;
    display.fillCircle(mx, my, 2, SH110X_INVERSE);
    if ((millis() / 60) % 2 == 0) {
      display.drawLine(mx - 4, my - 2, mx + 4, my - 2, SH110X_INVERSE);
    } else {
      display.drawLine(mx - 3, my - 3, mx + 3, my - 1, SH110X_INVERSE);
    }
  }
  else if (emo == BOSTEZANDO && paramExtra > 0) {
    display.fillCircle(64, 54, paramExtra, SH110X_WHITE);
    if (paramExtra > 3) {
      display.fillCircle(64, 54, paramExtra - 2, SH110X_BLACK);
    }
  }
  else if (emo == DURMIENDO) {
    display.setTextColor(SH110X_WHITE);
    if (pasoSueno >= 1) {
      display.setTextSize(1);
      display.setCursor(98, 16);
      display.print("z");
    }
    if (pasoSueno >= 2) {
      display.setTextSize(2);
      display.setCursor(108, 2);
      display.print("Z");
    }
  }

  display.display();
}

// ==========================================
// SETUP Y LOOP PRINCIPAL
// ==========================================
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  
  display.begin(0x3C, true);
  randomSeed(analogRead(34));

  a2dp_source.set_auto_reconnect(false);
  a2dp_source.set_ssid_callback(dispositivoDetectado);
  a2dp_source.set_data_callback_in_frames(generarVozRobot);
  a2dp_source.set_volume(85);
  a2dp_source.start();

  // Secuencia inicial de despertar
  renderizarRostro(DURMIENDO, 0, 0, true);
  delay(500);
  renderizarRostro(CANSADO, 0, 0, false);
  delay(500);
  renderizarRostro(CURIOSO, 0, 0, false);
  delay(600);
  
  estadoActual = NORMAL;
  ultimaInteraccion = millis();
  proximoEventoMosca = millis() + random(6000, 10000);
  renderizarRostro(NORMAL, 0, 0, false);
}

void loop() {
  unsigned long ahora = millis();

  // 1. Interaccion tactil (G15) o boton BOOT
  int lecturaTacto = touchRead(PIN_TACTO);
  bool botonPresionado = (digitalRead(PIN_BOOT) == LOW);

  if ((lecturaTacto < UMBRAL_TACTO && lecturaTacto > 0) || botonPresionado) {
    ultimaInteraccion = ahora;
    miradaX = 0.0f;
    miradaY = 0.0f;

    // Registrar marca de tiempo para detectar 4 toques rapidos
    tiemposToques[indiceToque] = ahora;
    int toqueMasAntiguo = tiemposToques[(indiceToque + 1) % 4];
    indiceToque = (indiceToque + 1) % 4;

    if (toqueMasAntiguo > 0 && (ahora - toqueMasAntiguo < VENTANA_MAREO_MS)) {
      // Se toco 4 veces seguidas muy rapido -> MAREADO
      estadoActual = MAREADO;
      anguloMareo = 0.0f;
      // Limpiar historial para no encadenar mareos infinitos
      memset(tiemposToques, 0, sizeof(tiemposToques));
    }
    else if (estadoActual == DURMIENDO || estadoActual == BOSTEZANDO || estadoActual == CANSADO || estadoActual == MOSCA) {
      estadoActual = TEMBLANDO; // Se sobresalta temblando si lo despertas de golpe
    } 
    else {
      // Elige al azar entre todas las reacciones expresivas (incluyendo los nuevos gestos)
      Emocion reacciones[] = {
        CURIOSO, GUINANDO, SUSTO, TRISTE, ENOJADO, ENAMORADO,
        SOSPECHA, RIENDO, TEMBLANDO, BIZCO
      };
      estadoActual = reacciones[random(0, 10)];
    }

    tiempoEmocion = ahora;
    renderizarRostro(estadoActual, 0, 0, false);
    emitirVozEmocion(estadoActual);
    delay(280); // Pausa corta para permitir toques rapidos seguidos
  }

  // 2. Animacion continua en tiempo real para estados dinamicos (RIENDO, TEMBLANDO, MAREADO)
  if (estadoActual == RIENDO || estadoActual == TEMBLANDO || estadoActual == ENAMORADO) {
    renderizarRostro(estadoActual, 0, 0, false);
  }
  else if (estadoActual == MAREADO) {
    anguloMareo += 0.35f; // Gira las espirales continuamente
    renderizarRostro(MAREADO, 0, 0, false);
  }

  // 3. Volver a NORMAL despues de cumplir el tiempo de reaccion (3.2s para mareo, 2.6s el resto)
  unsigned long duracionReaccion = (estadoActual == MAREADO) ? 3400 : 2600;
  if (estadoActual != NORMAL && estadoActual != MOSCA && estadoActual != CANSADO && 
      estadoActual != BOSTEZANDO && estadoActual != DURMIENDO && (ahora - tiempoEmocion > duracionReaccion)) {
    estadoActual = NORMAL;
    renderizarRostro(NORMAL, miradaX, miradaY, false);
  }

  // 4. Evento MOSCA en estado NORMAL
  if (estadoActual == NORMAL && ahora > proximoEventoMosca) {
    estadoActual = MOSCA;
    tiempoInicioMosca = ahora;
    anguloMosca = random(0, 628) / 100.0f;
    emitirVozEmocion(MOSCA);
  }

  if (estadoActual == MOSCA) {
    if (ahora - tiempoInicioMosca < DURACION_MOSCA) {
      anguloMosca += 0.14f;
      moscaX = 64.0f + sin(anguloMosca) * 52.0f;
      moscaY = 32.0f + cos(anguloMosca * 1.7f) * 22.0f;

      float pupilaX = (moscaX - 64.0f) / 52.0f;
      float pupilaY = (moscaY - 32.0f) / 22.0f;
      renderizarRostro(MOSCA, pupilaX, pupilaY, false);
    } else {
      estadoActual = NORMAL;
      miradaX = 0.0f;
      miradaY = 0.0f;
      proximoEventoMosca = ahora + random(9000, 15000);
      renderizarRostro(NORMAL, 0, 0, false);
    }
  }

  // 5. Secuencia de sueno: NORMAL -> CANSADO -> BOSTEZANDO -> DURMIENDO -> DESPERTAR
  if (estadoActual == NORMAL && (ahora - ultimaInteraccion > TIEMPO_PARA_CANSANCIO)) {
    estadoActual = CANSADO;
    tiempoEstadoSueno = ahora;
    renderizarRostro(CANSADO, 0, 0, false);
  }

  if (estadoActual == CANSADO && (ahora - tiempoEstadoSueno > DURACION_CANSANCIO)) {
    estadoActual = BOSTEZANDO;
    tiempoEstadoSueno = ahora;
    emitirVozEmocion(BOSTEZANDO);
  }

  if (estadoActual == BOSTEZANDO) {
    unsigned long transcurrido = ahora - tiempoEstadoSueno;
    if (transcurrido < DURACION_BOSTEZO) {
      int radioBoca = map(transcurrido, 0, DURACION_BOSTEZO / 2, 2, 9);
      if (transcurrido > DURACION_BOSTEZO / 2) {
        radioBoca = map(transcurrido, DURACION_BOSTEZO / 2, DURACION_BOSTEZO, 9, 2);
      }
      renderizarRostro(BOSTEZANDO, 0, 0, false, radioBoca);
    } else {
      estadoActual = DURMIENDO;
      tiempoEstadoSueno = ahora;
      pasoSueno = 0;
      renderizarRostro(DURMIENDO, 0, 0, false);
    }
  }

  if (estadoActual == DURMIENDO) {
    if (ahora - animacionSueno > 700) {
      pasoSueno = (pasoSueno + 1) % 3;
      renderizarRostro(DURMIENDO, 0, 0, false);
      animacionSueno = ahora;
    }

    if (ahora - tiempoEstadoSueno > DURACION_SIESTA) {
      estadoActual = CURIOSO;
      tiempoEmocion = ahora;
      ultimaInteraccion = ahora;
      proximoEventoMosca = ahora + random(10000, 20000);
      pasoSueno = 0;
      renderizarRostro(CURIOSO, 0, 0, false);
      emitirVozEmocion(CURIOSO);
    }
  }

  // 6. Parpadeo y movimiento natural de iris en estado NORMAL
  if (estadoActual == NORMAL) {
    if (ahora - ultimoParpadeo > random(3000, 5500)) {
      renderizarRostro(NORMAL, miradaX, miradaY, true);
      delay(120);
      renderizarRostro(NORMAL, miradaX, miradaY, false);
      ultimoParpadeo = millis();
    }

    if (ahora - ultimoMovimiento > random(2000, 4000)) {
      float dirsX[] = {-0.8f, 0.0f, 0.8f, 0.0f};
      float dirsY[] = {0.0f, -0.4f, 0.0f, 0.4f};
      miradaX = dirsX[random(0, 4)];
      miradaY = dirsY[random(0, 4)];
      renderizarRostro(NORMAL, miradaX, miradaY, false);
      ultimoMovimiento = millis();
    }
  }

  delay(25);
}