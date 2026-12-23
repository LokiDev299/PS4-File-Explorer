# PS4 File Explorer
Explorador homebrew experimental con interfaz azul y negra.

## Funciones previstas
- Navegación por directorios y visualización de tamaños.
- Aplicación (/app0) y espacio de trabajo (/data/PS4FileExplorer) si está disponible.
- Copiar archivos normales al espacio de trabajo sin sobrescribir.
- Mover archivos normales dentro del espacio de trabajo sin sobrescribir.
- Sin acceso privilegiado, FTP ni borrado.

## Controles
Cruceta: seleccionar. X: entrar. Círculo: subir. L1: alternar ubicación.
Cuadrado: marcar para copiar. Triángulo: marcar para mover dentro del espacio de trabajo.
R1: pegar en el espacio de trabajo. Options: salir.

## Compilación
Actions > Build PS4 PKG > Run workflow. El artefacto PS4-File-Explorer-PKG contiene el PKG si la compilación termina correctamente.
Requiere homebrew compatible y permisos de archivos. No probado en consola. Haz copia de seguridad antes de mover archivos.
