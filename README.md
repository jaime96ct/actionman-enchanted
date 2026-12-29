# ActionMan Enchanted — dest8

Modificación experimental del componente nativo GPL-3.0-or-later de [Action Man](https://github.com/DoctorXGR/switch-store), versión 2.9.19. Se conservan las licencias originales en la carpeta de fuentes.

Compilación y pruebas en GitHub Actions. Descarga el ZIP del artefacto cuando termine la ejecución. Conserva el archivo local torbox.key de tu PS5. No subas claves API a GitHub.

La dest8 restaura la ruta de descarga HTTPS por una conexión para TorBox. Conserva el búfer de 1 MiB y las mediciones de velocidad y tiempo de escritura. La descarga segmentada queda desactivada en PS5 tras el bloqueo observado con dest7; las pruebas de ese código se conservan en Actions. Las fuentes y carpetas personalizadas se mantienen. Solo para archivos que tengas derecho a descargar.
