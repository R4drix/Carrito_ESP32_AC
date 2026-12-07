# Carrito ESP32 AC

Carrito robótico controlado desde un celular Android con una app hecha en **MIT App Inventor** y un **ESP32** que maneja los motores mediante un driver **L298N**. Se puede controlar de cinco formas: botones, acelerómetro, voz, gestos con la cámara de una PC y el nuevo modo **Volante** (fusión de sensores).

## Características

| Modo | Comunicación | Cómo se usa |
|---|---|---|
| Botones | Bluetooth | Mantén presionado Adelante, Atrás, Izq o Der. Al soltar, el carrito se detiene. |
| Acelerómetro | Bluetooth | Inclina el celular hacia adelante, atrás o a los lados. |
| Voz | Bluetooth | Di "adelante", "atrás", "derecha", "izquierda" o "para". |
| Gestos | WiFi (HTTP) | Una PC con cámara detecta tu mano con cvzone y envía comandos al ESP32. |
| Volante (V2) | Bluetooth | Acelerómetro + giroscopio + sacudida de emergencia (ver más abajo). |

Seguridad: si el ESP32 no recibe ningún comando durante **1.2 s**, detiene los motores (watchdog). Los cambios de velocidad usan una rampa de aceleración para evitar picos de corriente.

## Estructura del repositorio

```
Carrito_ESP32_AC/
├── README.md
├── carrito_arduino/
│   └── carrito_arduino.ino      # Firmware del ESP32
├── app_inventor/
│   └── Carrito_ESP32_V2.aia     # App de Android (incluye el modo Volante)
└── gestos/
    └── gestos.py                # Script de Python (opcional, modo gestos)
```

Ajusta los nombres si tus archivos se llaman distinto.

## Materiales

- Placa ESP32 DevKit (con Bluetooth y WiFi)
- Módulo driver de motores L298N
- 2 motores DC con ruedas y una rueda loca
- Chasis de madera (MDF)
- Portapilas con pilas AA (se recomiendan **4 pilas AA** para los motores)
- Cables jumper y tornillería
- Celular Android
- Opcional: PC con cámara web para el modo gestos

## Conexiones

| Pin del L298N | Pin del ESP32 |
|---|---|
| IN1 | GPIO 12 |
| IN2 | GPIO 14 |
| IN3 | GPIO 27 |
| IN4 | GPIO 26 |
| ENA (PWM) | GPIO 13 |
| ENB (PWM) | GPIO 25 |

Colores de los cables jumper usados: IN1 amarillo, IN2 verde, IN3 azul, IN4 violeta, ENA naranja, ENB gris.

Notas de cableado:

- Une la **tierra (GND)** del ESP32 con la del L298N.
- Las pilas van al borne de alimentación del L298N, no directamente al ESP32.
- El ESP32 también necesita su propia alimentación (USB o el pin de 5 V del driver). **No conectes el USB de la PC y las pilas a la vez** si el ESP32 recibe 5 V desde el driver.
- El L298N pierde cerca de 2 V internamente. Con solo 2 pilas AA los motores casi no se mueven.
- Si una rueda gira al revés, intercambia sus dos cables en el borne del L298N.

## 1. Cargar el firmware al ESP32

1. Instala **Arduino IDE 2.x**.
2. Agrega el soporte de ESP32 desde *Archivo → Preferencias → URL del gestor de tarjetas* (URL oficial de Espressif) e instala el paquete **esp32 versión 3.x** desde el *Gestor de tarjetas*. El código usa `ledcAttach()`, que no existe en la versión 2.x.
3. Abre `carrito_arduino.ino`.
4. Escribe los datos de tu red WiFi (solo para el modo gestos):
   ```cpp
   const char* ssid = "NOMBREDERED";
   const char* password = "CONTRASEÑA";
   ```
   La red debe ser de **2.4 GHz**. El ESP32 no soporta 5 GHz.
5. En *Herramientas* selecciona:
   - **Placa:** ESP32 Dev Module
   - **Partition Scheme:** *Huge APP (3MB No OTA/1MB SPIFFS)*. Sin esto da el error `text section exceeds available space in board`, porque Bluetooth y WiFi juntos pesan unos 1.7 MB.
   - **Puerto:** el que aparezca al conectar el ESP32.
6. Conecta el ESP32 por USB y presiona **Subir**. Si se queda en `Connecting......`, mantén presionado el botón **BOOT** de la placa hasta que empiece a cargar.
7. Abre el *Monitor Serie* a **115200 baudios**. Debe aparecer `[MODO] Bluetooth ACTIVO ('Carrito_ESP32')`.

### Problemas frecuentes al subir

| Síntoma | Solución |
|---|---|
| No aparece ningún puerto | Cambia el cable (muchos solo cargan), prueba otro puerto USB o instala el driver CP210x / CH340 según el chip de tu placa. |
| `Permission denied: /dev/ttyUSB0` (Linux) | `sudo usermod -aG dialout $USER`, luego cierra sesión y vuelve a entrar. |
| El puerto desaparece en Linux | `sudo apt remove brltty` y reconecta el ESP32. |
| Símbolos raros en el Monitor Serie | Verifica que esté a 115200 baudios y presiona el botón EN del ESP32. |

## 2. Instalar la app de Android

1. Entra a [appinventor.mit.edu](https://appinventor.mit.edu) desde el navegador de tu PC.
2. Ve a *Proyectos → Importar proyecto (.aia) desde mi computadora* y elige `Carrito_ESP32_V2.aia`.
3. Para instalarla en el celular:
   - **Rápido:** instala **MIT AI2 Companion** en el celular y conéctalo desde *Conectar → AI Companion*.
   - **APK:** en *Compilar → Android App (.apk)* y descarga el archivo.

App Inventor genera apps solo para **Android**. En iPhone no funciona este proyecto.

## 3. Primer uso

1. Enciende el carrito (con las ruedas **en el aire** para la primera prueba).
2. En los **ajustes de Bluetooth del celular**, empareja **Carrito_ESP32** (si pide PIN, prueba `1234` o `0000`). La app solo lista dispositivos ya emparejados.
3. Abre la app, toca **Conectar Bluetooth** y elige `Carrito_ESP32`. El botón cambia a **Conectado**.
4. Usa el slider para ajustar la velocidad. El mínimo útil es 170 de 255, por debajo los motores no vencen la fricción.

## Modos de control

### Botones
Los botones direccionales envían el comando mientras están presionados y envían `S` (detener) al soltarlos.

### Acelerómetro
Activa el modo con el botón correspondiente. La inclinación del celular en los ejes X e Y se traduce en comandos de movimiento. Al desactivarlo se envía una parada.

### Voz
Toca el botón de comando de voz y di una palabra clave: *adelante / avanza*, *atrás / reversa*, *derecha*, *izquierda*, *para*. Usa el servicio de reconocimiento de voz de Google, por lo que el celular necesita internet.

### Gestos (WiFi + Python)
1. En la app toca **Cambiar a Modo Gestos**. El ESP32 se conecta a tu WiFi, envía su IP a la app por Bluetooth y levanta un servidor web.
2. Instala las dependencias en la PC:
   ```
   pip install opencv-python cvzone mediapipe requests
   ```
3. En el script, cambia `ESP32_IP` por la IP que muestra la app.
4. Conecta la PC a la **misma red WiFi** y ejecuta el script. Presiona `q` para salir.

| Gesto | Comando |
|---|---|
| Puño cerrado (0 dedos) | `S` Detener |
| Índice (1 dedo) | `L` Izquierda |
| Índice + medio (2 dedos) | `R` Derecha |
| Mano abierta (4 dedos) | `F` Adelante |

La ruta `/BT` del servidor web permite volver al modo Bluetooth.

### Volante (V2)
Pulsa **Volante: DESACTIVADO** con el Bluetooth ya conectado y sostén el celular **plano, con la pantalla hacia arriba**.

| Acción | Resultado |
|---|---|
| Inclinar hacia adelante | Avanza (`F`) |
| Inclinar hacia atrás | Retrocede (`B`) |
| Inclinar más | Más velocidad (niveles 1 a 5) |
| Celular casi plano | Se detiene |
| Girar el celular como un volante | El carrito gira a la izquierda o a la derecha |
| Sacudir el celular | Freno de emergencia y aparece el botón rojo **REANUDAR** |

La app envía velocidad y dirección juntas (por ejemplo `3F`). Este modo y el del acelerómetro se desactivan entre sí.

**Cómo funciona:** es un control por *fusión de sensores*. El acelerómetro regula velocidad y dirección de avance, el giroscopio aporta el giro y la sacudida activa la parada de seguridad.

**Ajustes recomendados:**

- El giroscopio mide velocidad de giro, no ángulo. Por eso el giro funciona como un empujón: un movimiento rápido hace girar al carrito unos 0.45 s. Si devuelves el celular rápido, girará al lado contrario, devuélvelo despacio.
- Sensibilidad del giro: variable global `UmbralGiro` (valor inicial 1.2).
- Si gira al revés: intercambia `L` y `R` en el bloque `GyroscopeChanged`.
- Si el carrito va muy rápido con poca inclinación: sube los umbrales en el bloque `ClockVolante.Timer`.
- Si el celular no tiene giroscopio, el modo no girará, pero los demás controles siguen funcionando.

## Protocolo de comandos

| Comando | Acción |
|---|---|
| `F` | Adelante |
| `B` | Atrás |
| `L` | Girar a la izquierda (sobre su eje) |
| `R` | Girar a la derecha (sobre su eje) |
| `S` | Detener |
| `1` a `5` | Nivel de velocidad (170, 190, 210, 230, 255) |
| `W` | Cambiar a modo WiFi |

Por WiFi, el ESP32 responde a las rutas HTTP `/F`, `/B`, `/L`, `/R`, `/S` y `/BT`.

## Arquitectura del firmware

- Máquina de estados con dos modos: `MODO_BLUETOOTH` (inicial) y `MODO_WIFI`, para no procesar ambos canales a la vez.
- PWM a 20 kHz con resolución de 8 bits (0 a 255).
- Velocidad mínima de 170 para vencer la fricción de los motores.
- Rampa de aceleración: la velocidad cambia en pasos de 20 cada 4 ms para evitar picos de corriente (*brownout*) y desgaste de engranajes.
- Watchdog de 1.2 s que detiene los motores si se pierde la señal.

## Solución de problemas

| Problema | Posible causa |
|---|---|
| El celular no ve `Carrito_ESP32` | El ESP32 no está encendido, o se reinicia por falta de energía. Pruébalo con USB. |
| Los motores zumban pero no giran | Velocidad baja (sube el slider) o pilas con poca carga. |
| Se reinicia al arrancar los motores | Alimentación insuficiente. Usa 4 pilas AA con carga. |
| El carrito se detiene solo | Es el watchdog de 1.2 s. La app debe seguir enviando comandos. |
| No conecta al WiFi | La red debe ser de 2.4 GHz y los datos `ssid` y `password` correctos. |
| Un lado no gira | Revisa ENA/ENB o los jumpers del L298N. |

## Tecnologías

MIT App Inventor, Arduino IDE (C++), ESP32, Python, OpenCV, MediaPipe, cvzone.

## Autor

Proyecto del curso, desarrollado por [R4drix](https://github.com/R4drix).
