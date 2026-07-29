

# yeTTY
![screenshot](img/screenshot1.png "captura de pantalla")
yeTTY es una aplicación de código abierto para desarrolladores embebidos que permite ver los registros desde un puerto serie.

## Descarga

El código fuente está disponible en [https://github.com/aa55-dev/yeTTY/](https://github.com/aa55-dev/yeTTY/)

## Características
1. Resaltado de texto

    yeTTY utiliza KTextEditor de KDE para mostrar los registros. KTextEditor proporciona a yeTTY resaltado de sintaxis y búsqueda de texto.

2. Reconexión automática

    En caso de que tu placa se desconecte, yeTTY seguirá intentando reconectarse al mismo puerto.

3. Alerta de audio al coincidir una cadena

    yeTTY puede monitorear la salida en busca de una palabra clave específica y alertarte con un sonido al encontrar una coincidencia.

4. Modo de ejecución prolongada

    Esto es útil si necesitas mantener la placa en funcionamiento durante la noche. yeTTY capturará los registros del puerto serie, los comprimirá y los guardará en el almacenamiento.

5. Suspensión durante la programación (flashing)

    Si tu placa utiliza el mismo puerto serie para registros y programación, precede el comando de programación con `yetty_suspend` para suspender yeTTY mientras se programa la placa.

    Ejemplo para ESP32:

    ```
    yetty_suspend ttyUSB0 idf.py -p /dev/ttyUSB0 flash
    ```

6. Detección automática de baudios

    yeTTY puede intentar detectar automáticamente la velocidad de baudios probando diferentes valores hasta encontrar uno con texto ASCII legible.

7. Cambio automático del color de fondo al reiniciar el microcontrolador

   Para que esta función funcione, debes hacer que tu microcontrolador imprima una cadena específica al iniciar.
   Ejemplo:
   ```
   puts("=======================");
   ```
   Ahora abre "Herramientas" -> "Cambio de color de fondo" y establece `=======================` como la cadena. Ahora, con cada reinicio, yeTTY cambiará el color de fondo.
   
## Instalación

Puedes instalar esta aplicación desde flatpak, pero se recomienda compilarla desde el código fuente ya que algunas funciones no funcionan debido al entorno restringido (sandbox) de flatpak.

<a href='https://flathub.org/apps/dev.aa55.yetty'>
    <img width='240' alt='Get it on Flathub' src='https://flathub.org/api/badge?locale=en'/>
</a>
   
   
## Compilación

**1. Instalar dependencias**

Debian trixie:
```
sudo apt install cmake g++ qt6-base-dev qt6-serialport-dev qt6-multimedia-dev libkf6texteditor-dev libzstd-dev libsystemd-dev libboost-stacktrace-dev libbacktrace-dev
```
**2. Compilar**

```
cmake -B build .
cmake --build build
```

**3. Instalar**
```
cmake --install build
```
