#!/bin/sh
# Simulacoes de game design no Linux. Emite um CSV na saida padrao.
set -eu
cd "$(dirname "$0")/.."

# O jogo grava lokuras.rec no diretorio de trabalho. Isole ate o primeiro
# carregamento para nao ler ou alterar o progresso de quem roda o teste.
work=$(mktemp -d "${TMPDIR:-/tmp}/lokuras-sim.XXXXXX")
trap 'rm -rf "$work"' EXIT
trap 'exit 1' INT TERM
for asset in img sfx map ttf; do
	ln -s "$PWD/$asset" "$work/$asset"
done

arg=
case "${1:-}" in
	--test) set -- tools/test-design.cpp ;;
	--journey) set -- tools/simulate-design.cpp; arg=--journey ;;
	"") set -- tools/simulate-design.cpp ;;
	*) echo "Uso: $0 [--test|--journey]" >&2; exit 2 ;;
esac
for source in src/*.cpp; do
	if [ "$source" != src/main.cpp ]; then
		set -- "$@" "$source"
	fi
done

prefix=${SDL12_PREFIX:-tools/sdl12}
case "$prefix" in
	/*) ;;
	*) prefix="$PWD/$prefix" ;;
esac
for lib in "$prefix"/usr/lib/*-linux-gnu "$prefix"/usr/lib "$prefix"/usr/lib64; do
	if [ -e "$lib/libSDL.so" ]; then
		set -- "$@" "-I$prefix/usr/include" "-L$lib" "-Wl,-rpath,$lib,--disable-new-dtags"
		break
	fi
done

# Acesso ao teclado e ao estado interno apenas no executavel de medicao.
${CXX:-g++} -std=gnu++11 -O2 -fno-access-control -Isrc "$@" -o "$work/simulate" \
	-lSDL_image -lSDL_gfx -lSDL_ttf -lSDL_mixer -lSDL -lm
(cd "$work" && SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./simulate $arg)
