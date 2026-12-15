# Créditos e licenças dos assets

Todos os assets deste repositório são **de domínio público (CC0)**, licenciados
de forma permissiva, ou **gerados pelo próprio projeto**. Não há material de
terceiros com direitos reservados.

## Gerados pelo projeto (CC0)

A nave em pixel art, a nebulosa, o planeta com anéis, a estação, os destroços, as luzes e os painéis são desenhados em tempo de execução por [SpaceArt](src/SpaceArt.cpp). Os rastros e fragmentos são gerados por [FlightEffects](src/FlightEffects.cpp).

Gerados por `tools/make-assets.py` (Pillow, sem IA generativa) e dedicados ao
domínio público:

- `img/fundo.png`, `img/stateMenu.jpg`, `img/stateWin.jpg`, `img/stateLose.jpg`
- `img/ufo.png`, `img/PlanetaVermelho.png`, `img/Lua.png`
- `img/PowerVida.png`, `img/PowerEscudo.png`, `img/PowerTurbo.png`
- `img/NaveSheet.png`, `img/BoomSheet.png`, `img/Tileset.png`, `img/tileset/*`
- `sfx/boom.wav`, `sfx/pickup.wav`, `sfx/engine.wav`

Os retratos da tripulação são desenhados pelo [rádio de bordo](src/FlightRadio.cpp). A composição original **Frequência de Casa** e os efeitos novos são sintetizados com [make-score.py](tools/make-score.py), em Python 3 sem bibliotecas externas. Execute `python3 tools/make-score.py` para reproduzir os arquivos WAV.

- `orbit.wav`, `pursuit.wav` e `surge.wav` formam a trilha adaptativa.
- `radio.wav`, `install.wav`, `jump.wav`, `dash.wav` e `reserve.wav` sinalizam, respectivamente, uma transmissão, a instalação de tecnologia, um salto de setor, o impulso e a entrada na reserva.

## Músicas (CC0)

| Arquivo | Obra | Autor | Origem |
| --- | --- | --- | --- |
| `sfx/stateGame.ogg` | "Space Music: Out There" | yd | opengameart.org/content/space-music-out-there |
| `sfx/stateMenu.ogg` | "Space Echo" | Centurion_of_war | opengameart.org/content/space-echo |
| `sfx/stateWin.ogg` | "Victory" | celestialghost8 | opengameart.org/content/victory (reencodado de MP3 para OGG) |
| `sfx/stateLose.ogg` | "Lose Game Short Music Clip" | Robin Lamb | opengameart.org/content/lose-game-short-music-clip |

## Fontes

| Arquivo | Fonte | Licença |
| --- | --- | --- |
| `ttf/PirataOne-Regular.ttf` | "Pirata One" (Rodrigo Fuenzalida e Nicolas Massi, 2012) | SIL Open Font License 1.1 — texto em `lib/LICENSES/OFL-PirataOne.txt` |
| `ttf/SpaceAge.ttf` | "Space Age" (Justin Callaghan, 2002) | distribuição livre ("Distribute freely") |
| `ttf/DejaVuSans-Bold.ttf` | DejaVu Sans Bold | Bitstream Vera e alterações DejaVu em domínio público. [Licença](ttf/DejaVu-LICENSE.txt) |

## Imagens

| Arquivo | Origem | Licença |
| --- | --- | --- |
| `img/PlanetaTerra.png` | foto "Blue Marble" (NASA) | imagens da NASA são de uso livre, sem royalties |

## Bibliotecas

- SDL 1.2 e SDL_image/gfx/ttf/mixer, DLLs de runtime e MinGW (baixado pelo
  bootstrap): licenças e avisos em [`lib/LICENSES/`](lib/LICENSES/NOTICE.md).
