# Prompt para pegar en Claude Code

Copia el texto de abajo en Claude Code, con la carpeta `proyecto-asistencia-rampas` abierta (descomprimida) como directorio de trabajo.

---

Lee primero `CONTEXTO_PARA_CLAUDE_CODE.md` completo y `README.md`. Esta carpeta es el material de un proyecto universitario: un sistema de asistencia de propulsión para una silla de ruedas manual, con Arduino Uno, acelerómetro ADXL335, driver A4988 y un motor paso a paso 57BYGH420-2. Hoy es una demostración de banco y el motor aún no se mueve.

Quiero crear el repositorio de GitHub de este proyecto. Haz lo siguiente, en este orden, y pídeme confirmación antes de cada paso que cambie algo fuera de esta carpeta:

1. Resume en cinco líneas lo que entendiste del proyecto y del estado actual, para que yo lo corrija si algo está mal.
2. Propón el nombre del repositorio (sugerencia: `asistencia-rampas-silla`) y la estructura de carpetas. Respeta la estructura del paquete y deja `docs/legacy/` y `firmware/legacy_hoverboard_MM32/` como archivo histórico.
3. Crea `.gitignore` y `.gitattributes` adecuados para un proyecto Arduino con imágenes y un zip.
4. Revisa el `README.md` y ajústalo. Debe decir con claridad que es una demostración de banco y que el motor actual no alcanza para empujar una silla con una persona. Incluye los avisos de seguridad.
5. Si tienes `arduino-cli`, compila `firmware/prueba_motor_simple` y `firmware/prueba_motor_A4988_con_enable` para Arduino Uno e infórmame el resultado real. Si no puedes compilar, dilo. No afirmes que compilan sin haberlo comprobado.
6. Pregúntame qué licencia usar y si el repositorio será público o privado. No elijas tú.
7. Crea los issues de la sección 10 del documento de contexto.
8. Muéstrame el árbol final, el README y el primer commit antes de publicar nada.

Reglas: escribe todo en español. No inventes datos técnicos: si algo no está verificado, déjalo marcado como "por verificar", como en el documento de contexto. No incluyas datos personales. Commits pequeños y claros.
