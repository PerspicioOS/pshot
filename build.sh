#!/bin/sh
# Compila o PShot e roda os testes automáticos (sem instalar nada).
#   ./build.sh            compila em build/ e roda os testes
#   ./build.sh --install  compila e instala em /usr/local (sudo)
# Para o pacote .deb use ./build-deb.sh (recomendado: é o pacote que deixa o KWin autorizar
# a captura no Wayland, porque o .desktop aponta para /usr/bin/pshot).
set -e
cd "$(dirname "$0")"

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DPSHOT_BUILD_TESTS=ON
cmake --build build

case "$1" in
    --install)
        sudo cmake --install build --prefix /usr/local
        echo "Instalado em /usr/local/bin/pshot."
        echo "Atenção: o .desktop autoriza /usr/bin/pshot; para o KWin aceitar a captura no"
        echo "Wayland instale pelo pacote .deb (./build-deb.sh). Sem isso, o PShot usa o portal XDG." ;;
    *)
        (cd build && QT_QPA_PLATFORM=offscreen ctest --output-on-failure)
        echo
        echo "Compilado: build/pshot" ;;
esac
