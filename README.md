# 🤖 Mochi BT Robot — Compañero Interactivo con ESP32, OLED y Voz Bluetooth

Un mini robot interactivo de escritorio y bolsillo inspirado en *Dasai Mochi*, construido sobre **ESP32**, pantalla **OLED 1.3" (SH1106)** y sintetizador de voz robótica en tiempo real transmitido por **Bluetooth A2DP** a cualquier parlante o auricular inalámbrico.

---

## ✨ Características Principales

* **16 Estados Expresivos Estilo Anime:** Renderizado dinámico con iris, pupilas dilatables, cejas articuladas, destellos de brillo y mejillas sonrojadas.
* **Voz Robótica por Bluetooth (A2DP):** Generación de ondas sinusoidales a 44.1 kHz en segundo plano con melodías únicas para cada emoción, sin necesidad de zumbador físico ni cables de audio.
* **Interacción Táctil Capacitiva:** Responde al tacto directo en el pin `GPIO 15` (o al botón integrado `BOOT`), incluyendo detección de **4 toques rápidos** para activar el estado **Mareado**.
* **Comportamiento Autónomo:**
  * Seguimiento en tiempo real de una mosca volando por la pantalla.
  * Ciclo natural de cansancio por inactividad: *Normal → Cansado (ojos entrecerrados) → Bostezando → Durmiendo (`z Z`) → Despertar automático*.

---

## 🎭 Catálogo de Emociones y Gestos (16 Estados)

| Estado | Activación | Descripción Visual y Sonora |
| :--- | :--- | :--- |
| **`NORMAL`** | Reposo activo | Mirada estilo anime con parpadeo aleatorio y movimiento natural del iris. |
| **`CURIOSO`** | Tacto / Despertar | Pupilas dilatadas al máximo, mejillas sonrojadas (`///`) y tono ascendente. |
| **`ENAMORADO`** | Tacto | Dos corazones que laten suavemente en pantalla con sonrojo y melodía dulce. |
| **`GUINANDO`** | Tacto | Ojo izquierdo abierto con brillo y derecho cerrado en arco (`^`) + doble pitido pícaro. |
| **`RIENDO`** | Tacto | Ojos arqueados (`^ ^`) rebotando verticalmente con seguidilla de pitidos de risa. |
| **`ENOJADO`** | Tacto | Ojos geométricos con ceño fruncido diagonal pronunciado y tonos graves. |
| **`TRISTE`** | Tacto | Cejas inclinadas hacia afuera mirando hacia abajo con tono descendente. |
| **`SOSPECHA`** | Tacto | Un ojo abierto mirando de reojo y el otro entrecerrado con tonos interrogativos. |
| **`BIZCO`** | Tacto | Ambos iris convergen hacia el centro mirándose la nariz con tono cómico. |
| **`SUSTO`** | Tacto | Pupilas contraídas al mínimo y cejas altas con salto de frecuencia agudo. |
| **`TEMBLANDO`** | Tacto / Despertar brusco | Vibración horizontal rápida (`±3 px`) con pupilas chicas y trino de escalofrío. |
| **`MAREADO`** | **4 toques rápidos (< 2.5s)** | Espirales giratorias en sentidos opuestos con escala ondulante de vértigo. |
| **`MOSCA`** | Espontáneo en reposo | Una mosca vuela en zigzag; los ojos siguen sus coordenadas `(X, Y)` en tiempo real. |
| **`CANSADO`** | 60s sin interacción | Párpados entrecerrados anunciando sueño. |
| **`BOSTEZANDO`** | Tras `CANSADO` | Ojos entrecerrados con boca redonda animada y bostezo descendente. |
| **`DURMIENDO`** | Tras `BOSTEZANDO` | Ojos cerrados con animación `z Z` durante 60s antes de despertar solo. |

---

## 🛠️ Lista de Materiales (Hardware)

* **Microcontrolador:** ESP32 DevKit V1 (WROOM-32).
* **Pantalla:** Módulo OLED 1.3" monocromático `128x64` con controlador **SH1106** (interfaz I2C).
* **Sensor táctil:** Cable Dupont o placa/tornillo metálico conectado al pin capacitivo `G15`.
* **Audio:** Cualquier parlante o auricular Bluetooth estándar (modo receptor A2DP).
* **Alimentación portátil (Opcional):** Mini Power Bank USB o batería LiPo 3.7V + módulo cargador `TP4056`.

---

## 🔌 Diagrama de Conexiones (Pinout)

| Módulo / Componente | Pin del Módulo | Pin en ESP32 | Notas |
| :--- | :--- | :--- | :--- |
| **Pantalla OLED SH1106** | `VCC` | `3V3` | Alimentación a 3.3V |
| **Pantalla OLED SH1106** | `GND` | `GND` | Tierra común |
| **Pantalla OLED SH1106** | `SCL` | `GPIO 22` | Reloj I2C por defecto |
| **Pantalla OLED SH1106** | `SDA` | `GPIO 21` | Datos I2C por defecto |
| **Sensor Táctil** | Cable / Tornillo | `GPIO 15` | Sensor capacitivo táctil (`UMBRAL_TACTO = 35`) |
| **Botón Respaldo** | Integrado | `GPIO 0` | Botón `BOOT` de la placa ESP32 |

---

## 💻 Instalación y Carga del Firmware

### 1. Librerías necesarias en Arduino IDE
Instalá las siguientes librerías desde el **Gestor de Librerías** (`Programa -> Incluir Librería -> Administrar Bibliotecas`) o vía GitHub:
1. **`Adafruit GFX Library`** (por Adafruit)
2. **`Adafruit SH110X`** (por Adafruit)
3. **`ESP32-A2DP`** (por Phil Schatzmann — descargar ZIP desde [pschatzmann/ESP32-A2DP](https://github.com))

### 2. Configuración de la placa
* **Placa:** `ESP32 Dev Module`
* **Partition Scheme:** `Huge APP (3MB No OTA / 1MB SPIFFS)` *(Recomendado para que el stack Bluetooth A2DP y los gráficos compilen con amplio margen de memoria).*

### 3. Compilar y Subir
1. Abrí `mochi-bt-robot.ino` en Arduino IDE (asegurate de que `eyes.h` y `eyes.cpp` aparezcan como pestañas en el mismo proyecto).
2. Conectá el ESP32 por USB, seleccioná el puerto COM correspondiente y presioná **Subir**.
3. Encendé tu parlante Bluetooth en modo emparejamiento; el ESP32 se conectará automáticamente y mostrará el indicador `BT` en la esquina superior izquierda de la pantalla.

---

## 📄 Licencia

Este proyecto se distribuye bajo licencia **MIT**. Inspirado en los proyectos open-source *Dasai Mochi* y `dzonder/mochi-esp32`.
