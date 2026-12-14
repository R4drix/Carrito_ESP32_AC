import cv2
import requests
import time
from cvzone.HandTrackingModule import HandDetector

# --- IP DE TU ESP32 ---
ESP32_IP = "http://192.168.15.23"

# Detector de manos (minimo 70% de confianza)
detector = HandDetector(maxHands=1, detectionCon=0.7)

cap = cv2.VideoCapture(0)

ultimo_comando = ""
ultimo_envio = time.time()


def enviar_comando(comando):
    global ultimo_comando, ultimo_envio
    if comando != ultimo_comando or (time.time() - ultimo_envio > 0.25):
        try:
            requests.get(f"{ESP32_IP}/{comando}", timeout=0.1)
            ultimo_comando = comando
            ultimo_envio = time.time()
        except Exception:
            pass


while cap.isOpened():
    ret, frame = cap.read()
    if not ret:
        break

    frame = cv2.flip(frame, 1)  # Modo espejo
    hands, frame = detector.findHands(frame, draw=True)  # Detecta la mano y dibuja

    comando_actual = "S"  # Por defecto: Detener

    if hands:
        mano = hands[0]
        # detector.fingersUp devuelve una lista [pulgar, indice, medio, anular, menique] con 1 o 0
        dedos = detector.fingersUp(mano)

        # Ignoramos el pulgar para el conteo principal de direccion
        # dedos[1]: Indice, dedos[2]: Medio, dedos[3]: Anular, dedos[4]: Menique
        dedos_cuatro = dedos[1:]
        total_dedos = sum(dedos_cuatro)

        # --- DETECCION DE GESTOS ---
        if total_dedos == 4:
            comando_actual = "F"  # Mano abierta -> Avanzar
            cv2.putText(frame, "ADELANTE", (30, 60), cv2.FONT_HERSHEY_SIMPLEX, 1.2, (0, 255, 0), 3)

        elif total_dedos == 0:
            comando_actual = "S"  # Puno cerrado -> Detener
            cv2.putText(frame, "ALTO", (30, 60), cv2.FONT_HERSHEY_SIMPLEX, 1.2, (0, 0, 255), 3)

        elif total_dedos == 1 and dedos[1] == 1:
            comando_actual = "L"  # Dedo indice levantado -> Izquierda
            cv2.putText(frame, "IZQUIERDA", (30, 60), cv2.FONT_HERSHEY_SIMPLEX, 1.2, (255, 255, 0), 3)

        elif total_dedos == 2 and dedos[1] == 1 and dedos[2] == 1:
            comando_actual = "R"  # Indice y medio levantados -> Derecha
            cv2.putText(frame, "DERECHA", (30, 60), cv2.FONT_HERSHEY_SIMPLEX, 1.2, (255, 255, 0), 3)

    enviar_comando(comando_actual)

    cv2.imshow("Control por Gestos ESP32", frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
