# Pruebas de código y control con AutoModelCar

> **AutoModelCar**: firmware de tracción y dirección, y visión artificial para navegación autónoma.

**Equipo Representativo STEM UDLAP · Torneo Mexicano de Robótica (TMR 2027) · Puebla · 2026–2027**

| | |
|---|---|
| **Problema** | Se requiere convertir la detección visual de carriles y obstáculos en comandos estables y de baja latencia para los motores de tracción y dirección. |
| **Solución** | Firmware de control PWM en ESP32 comunicado con nodos de procesamiento de visión en Python y OpenCV sobre ROS 2 para seguimiento de carril y evasión básica. |
| **Mi rol** | Programación del firmware en Embedded C++, desarrollo de scripts de prueba en Python/OpenCV y validación dinámica en pista. |
| **Herramientas** | C++ embebido (ESP32), Python, OpenCV, ROS 2 y NVIDIA Jetson Orin Nano. |
| **Estado** | En desarrollo · Pruebas de integración en pista |

## Evidencias

![Pruebas de encendido y control](evidencias/Automodel_Encendido.jpeg)

💻 Código de prueba en ESP32: [AutomodelPrueba.ino](evidencias/AutomodelPrueba.ino)
