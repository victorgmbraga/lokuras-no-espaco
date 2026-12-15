#!/bin/sh
# ---------------------------------------------------------------------------
# setup-sdl12.sh - SDL 1.2 local (sem root) para compilar no Linux
#
# Baixa os pacotes do SDL 1.2 (headers + libs) e as dependencias que faltam no
# sistema, e extrai tudo em tools/sdl12/ - nada e instalado no sistema e nao e
# preciso sudo. Usa apenas apt-get (modo --download-only) e dpkg-deb.
#
# O build.sh usa esse prefixo automaticamente quando ele existe.
# Para desfazer: rm -rf tools/sdl12
#
# Funciona em distros com apt/dpkg (Debian, Ubuntu, Mint e derivados); nas
# outras, instale os pacotes do SDL 1.2 pelo gerenciador de pacotes.
#
# Saida: exit 0 = prefixo pronto | exit 1 = falha.
# ---------------------------------------------------------------------------

set -u

raiz="$(cd "$(dirname "$0")/.." && pwd)" || exit 1
prefixo="$raiz/tools/sdl12"
pacotes="libsdl1.2-dev libsdl-image1.2-dev libsdl-ttf2.0-dev libsdl-mixer1.2-dev libsdl-gfx1.2-dev"

for ferramenta in apt-get dpkg-deb; do
	if ! command -v "$ferramenta" >/dev/null 2>&1; then
		echo "Este script precisa do apt-get e do dpkg-deb (Debian, Ubuntu, Mint e derivados)."
		echo "Na sua distro, instale os pacotes do SDL 1.2 pelo gerenciador de pacotes."
		exit 1
	fi
done

if [ -e "$prefixo/usr/include/SDL/SDL.h" ]; then
	echo "SDL 1.2 local ja esta em tools/sdl12"
	echo "(para baixar de novo: rm -rf tools/sdl12)"
	exit 0
fi

tmp="$(mktemp -d "${TMPDIR:-/tmp}/lokuras-sdl12.XXXXXX")" || {
	echo "Nao foi possivel criar um diretorio temporario"
	exit 1
}
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' INT TERM

# O APT resolve os espelhos (inclusive mirror+file:), baixa e verifica os
# pacotes. --download-only nao executa o dpkg. O cache privado dispensa o
# lock de instalacao do sistema, que exigiria root.
cache=$(cd "$tmp" && pwd) || exit 1
cache="$cache/debs"
mkdir -p "$cache/partial" || exit 1
echo "Baixando os pacotes do SDL 1.2 (apt-get --download-only)..."
if ! apt-get -o Debug::NoLocking=1 -o Dir::Cache::archives="$cache" \
	install --download-only -y --no-install-recommends $pacotes > "$tmp/apt.log" 2>&1; then
	cat "$tmp/apt.log" >&2
	exit 1
fi

set -- "$cache"/*.deb
if [ ! -f "$1" ]; then
	echo "Nada para baixar: o SDL 1.2 ja deve estar instalado no sistema."
	echo "Rode ./build.sh (o prefixo tools/sdl12 nao e necessario nesse caso)."
	exit 1
fi

echo "Baixados $# pacotes. Extraindo em tools/sdl12..."

rm -rf "$prefixo"
mkdir -p "$prefixo"

for deb in "$@"; do
	if ! dpkg-deb -x "$deb" "$prefixo"; then
		echo "Falha ao extrair $deb" >&2
		rm -rf "$prefixo"
		exit 1
	fi
done

# So headers e libs interessam: fora documentacao e manuais dos pacotes
rm -rf "$prefixo/usr/share/doc" "$prefixo/usr/share/man"

# Mesma verificacao que o build.sh faz para usar o prefixo: headers + libSDL.so
libdir=""
for dir in "$prefixo"/usr/lib/*-linux-gnu "$prefixo"/usr/lib "$prefixo"/usr/lib64; do
	if [ -e "$dir/libSDL.so" ]; then
		libdir="$dir"
		break
	fi
done

if [ ! -e "$prefixo/usr/include/SDL/SDL.h" ] || [ -z "$libdir" ]; then
	echo "Extracao incompleta: headers ou libSDL.so nao apareceram em tools/sdl12" >&2
	rm -rf "$prefixo"
	exit 1
fi

cat <<FIM

SDL 1.2 local pronto em tools/sdl12
  headers: tools/sdl12/usr/include/SDL
  libs:    ${libdir#"$raiz"/}
  espaco:  $(du -sh "$prefixo" | cut -f1) em disco

O build.sh usa esse prefixo automaticamente (sem sudo e sem mexer no sistema).
Para desfazer: rm -rf tools/sdl12
FIM
exit 0
