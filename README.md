# Carrito ESP32 AC

Carrito robótico controlado desde un celular Android con una app hecha en **MIT App Inventor** y un **ESP32** que maneja los motores mediante un driver **L298N**. Se puede controlar de cuatro formas: botones, acelerómetro (con freno de emergencia por sacudida), voz y gestos con la cámara de una PC.

## Características

| Modo | Comunicación | Cómo se usa |
|---|---|---|
| Botones | Bluetooth | Mantén presionado Adelante, Atrás, Izq o Der. Al soltar, el carrito se detiene. |
| Acelerómetro | Bluetooth | Inclina el celular para mover el carrito. Sacudirlo activa el freno de emergencia. |
| Voz | Bluetooth | Toca el botón y di "adelante", "atrás", "derecha", "izquierda" o "para". |
| Gestos | WiFi (HTTP) | Una PC con cámara detecta tu mano con cvzone y envía comandos al ESP32. |

Seguridad:

- **Modo WiFi (gestos):** si el ESP32 no recibe ningún comando durante **1.2 s**, detiene los motores (watchdog).
- **Modo Bluetooth:** no hay temporizador. El carrito sigue en movimiento hasta recibir un comando de parada (botón STOP, "para" por voz, soltar un botón o freno por sacudida). Si se pierde la conexión Bluetooth, el ESP32 detiene los motores.
- Los cambios de velocidad usan una rampa de aceleración para evitar picos de corriente.

## Estructura del repositorio

```
Carrito_ESP32_AC/
├── README.md
├── carrito_arduino/
│   └── carrito_arduino.ino      # Firmware del ESP32
├── app_inventor/
│   └── Carrito_ESP32_V3.aia     # App de Android
└── gestos/
    └── gestos.py                # Script de Python (modo gestos)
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
4. Escribe los datos de tu red WiFi (solo se usan en el modo gestos):
   ```cpp
   const char* ssid = "NOMBREDERED";
   const char* password = "CONTRASEÑA";
   ```
   La red debe ser de **2.4 GHz**. El ESP32 no soporta 5 GHz. No subas tus datos reales a un repositorio público.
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
2. Ve a *Proyectos → Importar proyecto (.aia) desde mi computadora* y elige `Carrito_ESP32_V3.aia`.
3. Para instalarla en el celular:
   - **Rápido:** instala **MIT AI2 Companion** en el celular y conéctalo desde *Conectar → AI Companion*.
   - **APK:** en *Compilar → Android App (.apk)* y descarga el archivo.

App Inventor genera apps solo para **Android**. En iPhone no funciona este proyecto, porque el Bluetooth clásico (SPP) no está disponible.

## 3. Primer uso

1. Enciende el carrito (con las ruedas **en el aire** para la primera prueba).
2. En los **ajustes de Bluetooth del celular**, empareja **Carrito_ESP32** (si pide PIN, prueba `1234` o `0000`). La app solo lista dispositivos ya emparejados.
3. Abre la app, toca **Conectar Bluetooth** y elige `Carrito_ESP32`. El botón cambia a **Conectado**.
4. Usa el slider para ajustar la velocidad. El mínimo útil es 170 de 255, por debajo los motores no vencen la fricción.

## Modos de control

### Botones
Los botones direccionales envían el comando con la velocidad del slider mientras están presionados y detienen el carrito al soltarlos. El botón **STOP** envía una parada.

### Acelerómetro
Pulsa **Acelerometro: DESACTIVADO** con el Bluetooth ya conectado. El modo lee el acelerómetro cada 200 ms y envía un comando con la velocidad del slider. Los botones manuales se ocultan mientras el modo está activo.

| Acción | Resultado |
|---|---|
| Inclinar hacia adelante | Avanza (`F`) |
| Inclinar hacia atrás | Retrocede (`B`) |
| Inclinar a un lado | Gira a la derecha (`R`) o a la izquierda (`L`) |
| Celular casi plano (±2 en ambos ejes) | Se detiene (`S`) |
| Sacudir el celular | Freno de emergencia |

**Freno de emergencia:** al sacudir el celular, el carrito se detiene, la etiqueta muestra "FRENO DE EMERGENCIA" y aparece el botón rojo **REANUDAR**. Mientras esté bloqueado, el modo solo envía paradas y no hace caso a la inclinación. Pulsa **REANUDAR** para volver a controlarlo. El freno también se limpia al apagar y volver a encender el modo.

Si se mueve con demasiada o muy poca inclinación, cambia los umbrales (±2) en el bloque `Clock1.Timer`.

### Voz
No escucha todo el tiempo: reconoce una frase cada vez que tocas **Comando de Voz**.

1. Toca el botón. Se abre el reconocimiento de voz de Google, por lo que el celular necesita internet.
2. Di una palabra clave. La app busca la palabra dentro de lo que dijiste:

| Di | Comando enviado |
|---|---|
| "adelante" o "avanza" | `F:255` |
| "atrás" o "reversa" | `B:255` |
| "derecha" | `R:255` |
| "izquierda" | `L:255` |
| "para" | `S:0` |

Detalles:

- La voz siempre usa velocidad máxima (255) y no toma el valor del slider.
- El carrito sigue en movimiento hasta que digas "para" o toques STOP.
- La búsqueda de la palabra distingue mayúsculas de minúsculas.

### Gestos (WiFi + Python)
Este modo cambia el carrito de Bluetooth a WiFi. Mientras está activo, **la app ya no controla el carrito**: lo controla la PC.

**Cómo se activa:**

1. En la app toca **Cambiar a Modo Gestos**. La app envía `W` por Bluetooth.
2. El ESP32 se detiene y se conecta a tu WiFi (espera hasta 10 s).
   - Si conecta, envía su IP por Bluetooth (se ve en la etiqueta "IP: ..."), cierra el Bluetooth y abre un servidor web.
   - Si falla, envía `ERROR_WIFI` y se queda en modo Bluetooth.
3. Instala las dependencias en la PC:
   ```
   pip install opencv-python cvzone mediapipe requests
   ```
4. En el script, cambia `ESP32_IP` por la IP que muestra la app, con el formato `http://192.168.x.x`.
5. Conecta la PC a la **misma red WiFi** y ejecuta el script. Presiona `q` para salir.

**Gestos reconocidos** (el pulgar no se cuenta):

| Gesto | Comando |
|---|---|
| Mano abierta (4 dedos) | `F` Adelante |
| Puño cerrado (0 dedos) | `S` Detener |
| Solo el índice | `L` Izquierda |
| Índice y medio | `R` Derecha |
| No se ve la mano | `S` Detener |

El script repite el comando cada 0.25 s. Si cierras el script o la PC deja de enviar, el watchdog detiene el carrito a los 1.2 s.

**Cómo volver a Bluetooth:** abre `http://IP-del-carro/BT` en el navegador de la PC. El ESP32 se detiene, se desconecta del WiFi y reactiva el Bluetooth. Después reconecta desde **Conectar Bluetooth** en la app. Si no vuelve, presiona el botón EN del ESP32 para reiniciarlo.

## Protocolo de comandos

Por Bluetooth, la app envía una letra de acción y, opcionalmente, una velocidad después de `:` (por ejemplo `F:200`).

| Comando | Acción |
|---|---|
| `F` | Adelante |
| `B` | Atrás |
| `L` | Girar a la izquierda (sobre su eje) |
| `R` | Girar a la derecha (sobre su eje) |
| `S` | Detener |
| `1` a `5` | Nivel de velocidad (170, 190, 210, 230, 255) |
| `W` | Cambiar a modo WiFi |

La velocidad se limita entre 170 y 255. Por WiFi, el ESP32 responde a las rutas HTTP `/F`, `/B`, `/L`, `/R`, `/S` y `/BT`.

## Arquitectura del firmware

- Máquina de estados con dos modos: `MODO_BLUETOOTH` (inicial) y `MODO_WIFI`, para no procesar ambos canales a la vez.
- PWM a 20 kHz con resolución de 8 bits (0 a 255).
- Velocidad mínima de 170 para vencer la fricción de los motores.
- Rampa de aceleración: la velocidad cambia en pasos de 20 cada 4 ms para evitar picos de corriente (*brownout*) y desgaste de engranajes.
- Seguridad: watchdog de 1.2 s en modo WiFi, y parada automática si se pierde la conexión Bluetooth.

## Solución de problemas

| Problema | Posible causa |
|---|---|
| El celular no ve `Carrito_ESP32` | El ESP32 no está encendido, o se reinicia por falta de energía. Pruébalo con USB. |
| Los motores zumban pero no giran | Velocidad baja (sube el slider) o pilas con poca carga. |
| Se reinicia al arrancar los motores | Alimentación insuficiente. Usa 4 pilas AA con carga. |
| El carrito se detiene solo en modo gestos | Es el watchdog de 1.2 s: el script dejó de enviar comandos o la PC perdió la red. |
| El carrito no se mueve en modo acelerómetro | Puede estar bloqueado por el freno de emergencia. Pulsa **REANUDAR**. |
| La voz no reconoce "Adelante" | La búsqueda distingue mayúsculas. Di la palabra de nuevo o convierte el texto a minúsculas en el bloque. |
| No conecta al WiFi | La red debe ser de 2.4 GHz y los datos `ssid` y `password` correctos. |
| El script de gestos no mueve el carro | `ESP32_IP` no coincide con la IP actual, o la PC está en otra red. |
| Un lado no gira | Revisa ENA/ENB o los jumpers del L298N. |

## Tecnologías

MIT App Inventor, Arduino IDE (C++), ESP32, Python, OpenCV, MediaPipe, cvzone.

## Autor

Proyecto del curso, desarrollado por [R4drix](https://github.com/R4drix).
