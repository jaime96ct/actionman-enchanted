# ActionMan Enchanted — dest7

Modificación experimental del componente nativo GPL-3.0-or-later de [Action Man](https://github.com/DoctorXGR/switch-store), versión 2.9.19. Se conservan las licencias originales en la carpeta de fuentes.

Compilación y pruebas en GitHub Actions. Descarga el ZIP del artefacto cuando termine la ejecución. Conserva el archivo local torbox.key de tu PS5. No subas claves API a GitHub.

La dest7 incorpora escritura agrupada de 1 MiB, mediciones de transferencia y hasta ocho conexiones en TorBox si se validan las respuestas HTTP 206. Se vuelve a la descarga simple si el servidor no permite rangos. La pausa durante la transferencia segmentada reinicia la descarga simple. Los registros perf7 indican velocidad y tiempo de escritura. Solo para archivos que tengas derecho a descargar.
