#!/bin/sh
# Simulacoes e testes de game design no Linux. Emite um CSV na saida padrao.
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

mode="sim"
arg=
sanitize="${SANITIZE:-0}"
for opt in "$@"; do
	case "$opt" in
		--test) mode="test" ;;
		--journey) mode="sim"; arg=--journey ;;
		--sanitize) sanitize=1 ;;
		*) echo "Uso: $0 [--test|--journey] [--sanitize]" >&2; exit 2 ;;
	esac
done

if [ "$mode" = "test" ]; then
	set -- tools/test-design.cpp
else
	set -- tools/simulate-design.cpp
fi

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

SAN_FLAGS=""
if [ "$sanitize" = "1" ]; then
	SAN_FLAGS="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer"
else
	SAN_FLAGS="-O2"
fi

${CXX:-g++} -std=gnu++11 $SAN_FLAGS -Wall -Wextra -Isrc -Itools "$@" -o "$work/simulate" \
	-lSDL_image -lSDL_gfx -lSDL_ttf -lSDL_mixer -lSDL -lm

if [ "$sanitize" = "1" ]; then
	(cd "$work" && ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
		SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./simulate $arg)
else
	(cd "$work" && SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./simulate $arg)
fi
