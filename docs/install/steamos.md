# Instalación en SteamOS

SteamOS usa un sistema base inmutable. Para no modificarlo, raylib 5.5 está
instalada como submódulo en `lib/raylib` y se compila en su propio directorio
`src`. El script de compilación detecta primero esa copia y, si no existe, intenta
usar una instalación accesible mediante `pkg-config`.

Estos pasos se probaron desde el entorno de desarrollo de SteamOS con GCC, Git y
Make disponibles:

```sh
git submodule update --init lib/raylib
make -C lib/raylib/src -j2 \
  PLATFORM=PLATFORM_DESKTOP \
  GLFW_LINUX_ENABLE_WAYLAND=TRUE \
  RAYLIB_LIBTYPE=SHARED
```

Luego se compila y ejecuta con los scripts del proyecto:

```sh
sh run/build-linux.sh
sh run/run-linux.sh
```

No es necesario cambiar `LD_LIBRARY_PATH`: el ejecutable guarda la ruta absoluta
de `lib/raylib/src` mediante RPATH. Los scripts también resuelven la raíz del
repositorio por su propia ubicación, por lo que pueden invocarse desde cualquier
directorio.

Si raylib ya está instalada en otra ruta, se puede evitar la copia local:

```sh
RAYLIB_DIR=/ruta/a/raylib sh run/build-linux.sh
```

Esa ruta debe contener `src/raylib.h` y `src/libraylib.so`.

## Cambios necesarios en este equipo

- Se corrigió el borrado inicial del ejecutable para que una primera compilación
  no terminara silenciosamente por `set -e`.
- Se compiló raylib 5.5 localmente porque el runtime Flatpak no incluía
  `raylib.h` ni `libraylib` y el sistema base de SteamOS no debe modificarse. Se
  habilitó Wayland porque es el servidor gráfico expuesto por este entorno.
- Se eliminaron las rutas fijas `/usr/local/include` y `/usr/local/lib64` de los
  scripts y se añadió detección de la dependencia local o mediante `pkg-config`.

## GitHub CLI (`gh`)

Los pull requests se abren con `gh`. En este equipo está instalado como binario
estático en `~/.local/bin/gh` (versión 2.103.3), sin tocar el sistema base.
Para instalarlo en otro equipo, se descarga `gh_<versión>_linux_amd64.tar.gz`
desde <https://github.com/cli/cli/releases> y se copia el binario:

```sh
tar -xzf gh_*_linux_amd64.tar.gz
mkdir -p ~/.local/bin
cp gh_*_linux_amd64/bin/gh ~/.local/bin/
~/.local/bin/gh auth login
```

`~/.local/bin` no está en el `PATH` del editor Flatpak (VSCodium) ni en el del
host, así que `gh` a secas da `command not found`. Hay que llamarlo con la ruta
completa o añadirla al `PATH` de la sesión:

```sh
export PATH="$HOME/.local/bin:$PATH"
gh auth status
```

La sesión se guarda en el llavero del sistema (`keyring`) y funciona también
desde dentro del Flatpak. Para abrir un pull request contra `main`:

```sh
~/.local/bin/gh pr create --base main --head <rama>
```
