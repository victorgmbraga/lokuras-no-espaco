# Game design de Lokuras no Espaço

## Pilotagem e apresentação

A nave mantém a velocidade ao girar, o que permite virar para o UFO enquanto se afasta. No voo assistido, a deriva perde força mais rápido e o motor corrige o desvio lateral ao acelerar. No livre, a nave conserva o movimento por mais tempo. A tecla `C` troca a assistência nos três modos.

O impulso de `Shift` soma 115,2 px de deslocamento em 160 ms. A direção fica definida no toque e a recarga leva 2,2 s. A nave continua vulnerável. Nas rasantes, a velocidade tangencial precisa ultrapassar 260 px/s a uma distância de 88 a 175 px do centro de um planeta móvel. O limite de velocidade sobe em até 80 px/s e volta ao normal em 600 ms depois da passagem. A Terra só atrai a nave após o portal da Travessia ou com a carga completa no Sistema Solar.

A câmera amplia a área visível de 1280 × 720 até 1440 × 810 conforme a velocidade e o espaço no mapa. Textos e indicadores continuam em resolução de tela. A nebulosa, as estrelas, a estação e os destroços se deslocam em planos distintos. Só os painéis que interceptam tiros aparecem como blocos. A opção `F` reduz os efeitos e desativa o tremor de tela. As partículas usam um gerador separado, com limite de 320 partículas simultâneas.

## Rádio, narrativa e trilha adaptativa

O desaparecimento do farol da Terra conecta os seis setores. Cada um tem duas transmissões principais, programadas a partir de 4,2 e 24,5 segundos de voo. A partir dos 40 segundos, uma proposta aceita na rota desconhecida também pode gerar um comentário. A cena final retoma o sinal do rádio. A tela de rota aponta o próximo setor e a de resultado mostra até onde o piloto chegou.

Uma fala fica visível por 5,2 segundos. O intervalo normal entre inícios é de 14,5 segundos. As reações a manobras expiram após 3,5 segundos de espera e cada tipo aparece no máximo uma vez por tentativa. A derrota do Regente tem prioridade. A posição do painel acompanha a nave para deixar o voo visível. Durante a pausa ou uma escolha, o relógio das transmissões fica parado. As variações de texto usam bits da semente sem avançar o gerador de mapas.

A música tem três camadas a 120 BPM. A base de 32 segundos segue tocando durante toda a partida. O arpejo e a percussão têm 16 segundos cada. A aproximação de um UFO, a reserva de combustível, a rota perigosa ou a perda de metade da vida trazem o arpejo. A percussão entra com o Regente, a investida do chefe, os disparos próximos, o drone armado, a tempestade sobre a nave ou a vida em 25% ou menos. A mixagem sustenta a intensidade por 1,8 segundo entre ameaças. Nas escolhas e na pausa, reduz o volume a 28% sem reiniciar a música.

Os testes verificam mensagens, duração, pausa, preferência salva, separação de volume, liberação dos canais e a coleta única de cada baliza mesmo com a carga cheia no último setor. O teste web confirma os três canais em reprodução e a alternância do rádio. Para testar com pessoas, observe se o rádio desvia a atenção da pilotagem e se os avisos de perigo continuam audíveis com a trilha completa.

## Jornada e tecnologias

O primeiro setor apresenta uma baliza visível. O piloto pode apontar para o UFO e atirar ou circular pelas balizas. No primeiro teste sem pulsos, seguir os objetivos atirando para a frente deixou o piloto sem uma única tecnologia por abate nas 15 partidas. Agora a baliza atinge o perseguidor mesmo fora da tela. Um abate abre três cartas, congela o voo e permite melhorar a nave sem perder tempo, combustível ou combo. Os [sete módulos e suas combinações](../README.md#tecnologias-alienígenas) valem nos três modos.

O salto exige o equivalente a 110 s no Cemitério e 220 s nos demais setores. Um abate comum antecipa o salto em 2 s e o UFO, em 10 s. A baliza vale 3 s de carga e 50 pontos, em dobro no Cinturão a partir de 320 px/s. Também repara 5 de vida e protege por 1,25 s. Na rota perigosa, repara 3 e protege por 0,8 s. Cruzar o portal rende 250 pontos.

A rota desconhecida sorteia os eventos sem repetição. O jogo mostra o custo antes de confirmar e impede trocas sem saldo ou que destruiriam a nave. Os efeitos terminam na saída do setor. A tecnologia adquirida no mercador continua até o fim da partida.

| Evento | Benefício | Custo ou risco |
| --- | --- | --- |
| Posto clandestino | Tanque cheio | 10 de vida |
| Carona alienígena | 600 pontos na saída | Consumo de combustível 40% maior |
| Buraco de minhoca | Começar com 35% da carga | 25% do tanque |
| Planeta perseguidor | 800 pontos na saída | Um planeta segue a nave e causa dano por contato |
| Mercador espacial | Uma escolha de tecnologia | 30% do tanque |

### Adversários e escolhas de pilotagem

A partir do segundo setor, o drone de ruptura ameaça uma área fixa após chegar perto e o atirador tenta manter distância enquanto orbita o alvo. O clone desvia a atenção dos dois, e o vórtice os desloca. Uma patrulha chega a cada 15 s na rota desconhecida. A rota segura limita a dois drones simultâneos e as demais, a quatro. O contrato Cerco dobra a frequência e antecipa a primeira patrulha para o setor 1.

O Aríete exige uma esquiva lateral. A Colmeia cria alvos secundários que dão pontos e podem deixar suprimentos. O Regente exige a derrota do chefe para liberar o pouso. Seus nove disparos formam um anel com uma abertura voltada para o alvo. Com metade da vida, passa a invocar drones e acelera os ataques. As balizas continuam disponíveis até a derrota dele, mesmo com a carga completa.

### Economia do hangar

Uma partida concluída rende uma unidade de sucata, mais uma a cada 30 segundos de voo (até 6), uma por UFO abatido (até 8) e três pela vitória. Na Jornada, cada salto vale mais duas e chegar à Terra acrescenta outras cinco. O bônus de 50% do contrato é aplicado uma vez ao total, arredondado para baixo. Cada uma das 13 vitórias simuladas rendeu 33 de sucata, o suficiente para comprar as duas naves e uma tecnologia inicial. Os atributos têm contrapartidas e a dificuldade padrão continua acessível desde o início.

Os sinais equipados substituem uma única carta da rota desconhecida por uma destas propostas. O relé orbital custa 15 de vida por 50% de carga e as docas de resgate cobram 20% do tanque para reparar até 35 de vida. A semente determina a posição da carta. O desafio diário ignora sinais, tecnologias de largada, contratos e atributos das naves.

### Simulação da Jornada no Normal

O piloto usa a Hyperion sem equipamentos extras e as sementes de 1 a 5, mantém a mesma rota nos cinco saltos, aceita os eventos quando pode pagar e escolhe sempre a primeira carta. Corrige a direção a cada 16 ms mirando na baliza, no portal ou na Terra. Procura combustível abaixo de 22%, mantém o disparo e usa impulso em linha reta. Conhece a posição exata dos objetivos e ignora ameaças, inclusive na névoa.

| Rota | Chegadas à Terra | Mediana de voo nas vitórias | UFOs abatidos nas vitórias |
| --- | ---: | ---: | ---: |
| Segura | 5/5 | 8 min 07 s | 14 |
| Desconhecida | 5/5 | 7 min 38 s | 12–13 |
| Perigosa | 3/5 | 7 min 37 s | 12–14 |

Essas 15 tentativas verificam o percurso. O tempo exclui a leitura das cartas. A duração de uma partida humana e a dificuldade ainda precisam de testes com jogadores. Vale observar quando entendem que a baliza ataca, o que os leva a mudar de rota e se as últimas melhorias ainda mudam a forma de pilotar.

## Travessia e Pontos

A Travessia virou uma corrida com escolha de rota. Em Pontos, o relógio conta de 3:00 até zero, o combo mostra o tempo até expirar e o losango indica combustível na reserva. Nos dois modos, a nave nasce abaixo do painel, a primeira aceleração aponta para o espaço livre e as quatro bordas limitam o voo. Os comandos e as regras atuais estão no [README](../README.md#o-jogo).

No Linux, repetimos os 114 cenários iniciais e acrescentamos 60 voos guiados. Os pilotos guiados conhecem a posição exata do portal e da Terra, ajustam a direção a cada 16 ms com a assistência ligada e voam sem disparar nem usar o impulso de `Shift`. Os números medem o que as regras permitem, sem estimar a taxa de sucesso de jogadores.

| Cenário no Normal | Vitórias | Tempo mediano das vitórias | Chegadas sem dano |
| --- | ---: | ---: | ---: |
| Direto à Terra, de frente ou de ré, sem portal | 0/60 | — | — |
| Diagonal fixa, sem consultar a posição da Terra | 0/30 | — | — |
| Portal Atalho, com torre | 30/30 | 5,12 s | 5 |
| Portal Escudo, com proteção de 4 s | 30/30 | 5,81 s | 30 |

O primeiro protótipo do desvio colocava o portal longe demais. Só 6 das 30 tentativas guiadas por ele terminaram sem dano. Aproximar a entrada permite que quem vira cedo encadeie o escudo inicial e o do portal. O atalho continuou mais rápido na mediana. O ouro exige até 5,50 s sem dano para incentivar a busca por uma rota eficiente. Vale observar em testes com pessoas se a escolha continua interessante depois de aprender a manobra.

Nenhuma das 174 simulações saiu do mundo. Segurar apenas W em Pontos resultou em derrota nas nove tentativas, incluindo as três no Fácil que antes chegavam ao fim. O mesmo conjunto de números de semente foi usado nas duas versões. A geometria e o gerador mudaram, portanto essa comparação é entre estratégias e regras, sem equivalência exata de cenários.

Os testes isolados cobrem ataques dos chefes e drones, bloqueio do pouso, compras, saldo, troca de equipamentos, migração de saves, regras do desafio diário, deriva, freio, rasante, impulso, recarga durante a pausa, zoom, efeitos, navegação do menu, ré e turbo nas quatro bordas, chegada antes do portal, repetição do mapa, proteção, combustível, combo, pontuação do UFO, conquistas, virada do dia e persistência de recordes.

## Diagnóstico original

Versão `31bf07d`, em 15/12/2026. As observações e propostas a seguir descrevem o jogo antes das mudanças.

### O que vale preservar

- **Pilotar de ré enquanto se mira.** Como a direção do tiro acompanha o bico e a ré alcança a mesma velocidade que o voo à frente, é possível fugir enquanto se enfrenta o perseguidor. Essa habilidade liga movimento, mira e leitura do espaço. O texto “freio” esconde metade da função de `S`.
- **Escolher quando enfrentar o UFO.** Ferir o chefe libera ataques mais perigosos. Derrubá-lo dá uma folga de 6,5 s e pode render escudo e combustível. Isso oferece um motivo concreto para correr risco quando o tanque está baixo.
- **Múltiplas pistas visuais.** Os cristais têm símbolos além das cores. Os tiros têm rastros distintos e há uma opção de flash reduzido. Manter essa redundância ao revisar as setas de objetivo e ameaça.

### O que aconteceu em 114 simulações

#### Travessia no Normal

As três rotas usam as mesmas 30 sementes, sem tiros e sem corrigir a trajetória depois do giro inicial. Os tempos abaixo incluem o giro e consideram apenas vitórias.

| Manobra inicial | Vitórias em até 8 s | Mediana | Vitórias sem dano |
| --- | ---: | ---: | ---: |
| Girar e voar de ré em direção à Terra | 30/30 | 3,31 s | 22 |
| Girar e voar de frente em direção à Terra | 30/30 | 4,05 s | 12 |
| Segurar A por 304 ms e depois S, em qualquer mapa | 19/30 | 3,57 s | 9 |

As duas primeiras rotas usam a posição exata da Terra. A terceira testa quanto o mapa muda a decisão de pilotagem sem essa informação. Nos outros 11 mapas, a nave saiu dos limites e o teste parou aos 8 s. Essas tentativas ficaram em aberto.

O escudo inicial dura 3 s. Nas 30 trajetórias de ré direcionadas, a chegada mais lenta levou 4,19 s e todas renderam os mesmos 500 pontos. O primeiro item programado só aparece por volta dos 15 s. A partida pode terminar sem que o jogador precise mirar, buscar recursos ou escolher entre rotas. Mesmo uma chegada mais rápida e sem dano empata no recorde com uma chegada mais lenta e com dano.

#### Pontos nas três dificuldades

| Entrada | Fácil | Normal | Difícil |
| --- | ---: | ---: | ---: |
| Nenhuma, mediana até a derrota, 5 sementes por nível | 9,10 s | 7,60 s | 6,13 s |
| Apenas W desde a largada, 3 sementes por nível | Vitória em 180 s | Derrota em 152,74 s | Derrota em 107,07 s |

Nas nove tentativas com `W`, a nave saiu completamente do mundo aos 464 ms. No Fácil, as três terminaram com 670 pontos e sem dano. Nas demais, o combustível determinou o fim da partida. No Normal, todas as tentativas sem entrada terminaram antes da dica contextual de giro aos 9 s. O rodapé já mostra os comandos desde o início.

### Mudanças em ordem de prioridade

#### 1. Garantir que o jogador veja e controle a nave desde o primeiro quadro

A nave nasce em (0, 0), sob as barras de vida e combustível, apontada para cima. A câmera respeita os limites do mapa, mas a nave continua avançando além deles. O aviso inicial é criado 130 px acima da nave e fica fora da tela. A sobreposição das barras também apareceu na captura do teste web.

- Reservar uma área de partida livre de obstáculos, afastada do HUD, com o bico voltado para dentro do mapa. Aplicar os limites do mundo ao movimento da nave após a gravidade, preservando o deslocamento paralelo à borda. Manter a passagem pelos painéis internos.
- Exibir objetivo e dicas importantes em coordenadas fixas da tela. Mostrar “W acelera · S freia e dá ré · A/D giram”. Dar aos indicadores de Terra e UFO silhuetas diferentes e espaço fora do rodapé.
- **Verificar** se o primeiro impulso sempre move a nave visível, se o escudo inteiro cabe na tela e se nenhuma das quatro bordas permite escapar da partida. Repetir com turbo e ré.

Referências em [StateGame.cpp](../src/StateGame.cpp) nas funções `load`, `toast` e `update`, [AccObject.cpp](../src/AccObject.cpp), [Camera.cpp](../src/Camera.cpp) e [HUD.cpp](../src/HUD.cpp).

#### 2. Fazer cada modo premiar a habilidade que propõe

**Travessia.** Testar um percurso curto com duas opções de aproximação antes da Terra. Por exemplo, uma passagem direta exposta às torres e um desvio com cobertura. Um único portal intermediário, com duas aberturas possíveis, permite testar a escolha sem exigir combate. Mostrar o melhor tempo por mapa e dificuldade, além da chegada sem dano. Se a intenção for manter a corrida de poucos segundos, testar primeiro só o cronômetro com centésimos, o reinício direto e as medalhas. Aumentar a distância por si só prolongaria o voo reto.

**Pontos.** Mostrar o tempo restante até 3:00 e quanto falta para o combo expirar. O tiro atual exige orientar a nave, o que favorece o uso da ré. Reservar a primeira oportunidade de combate para ensinar essa manobra. Ao bloquear um tiro, realçar brevemente a face do painel atingido. A faísca atual é pequena e a nave atravessa a mesma peça.

**Verificar** se jogadores conseguem explicar a escolha de rota e se tentam melhorar o tempo na segunda Travessia. Em Pontos, registrar quando decidiram atacar o UFO e o que esperavam ganhar.

#### 3. Dar ao jogador uma saída previsível quando o combustível acaba

O dano de 3 por segundo começa com o tanque em **5% ou menos**. Sem reposição, isso ocorre perto de 190 s no Fácil, 119 s no Normal e 73 s no Difícil. O Fácil pode terminar antes disso. Para ficar acima de 5% durante os 180 s, o Normal exige pelo menos duas coletas de 40 e o Difícil, quatro, supondo aproveitamento integral e nenhuma outra fonte. Ainda é possível vencer gastando vida.

Os itens programados param de surgir enquanto há dois ou mais itens ativos de qualquer tipo. Com seis itens ativos, até a recompensa do chefe pode faltar. O jogador pode deixar dois itens para trás e perder oportunidades de reabastecimento sem entender por quê.

**Experimento.** Alinhar o aviso de tanque vazio ao nível exibido e indicar a direção de um cristal amarelo quando o tanque entrar na reserva. Se nenhum estiver acessível, substituir um item antigo por combustível ou reservar espaço para a recompensa do UFO. Medir mortes por falta de combustível e quantas ocorreram sem oportunidade visível de coleta.

Referências em [GameSettings.h](../src/GameSettings.h) e [StateGame.cpp](../src/StateGame.cpp) nas funções `updateFuel`, `spawnPowerUp`, `spawnDrop` e `killUfo`.

#### 4. Tornar os recordes comparáveis e os resultados compreensíveis

- O desafio diário inicializa o sorteio uma vez ao abrir o jogo. Repetir a partida consome a sequência seguinte. A semente muda à meia-noite UTC e o recorde usa a data local. Em São Paulo, as datas podem divergir a partir das 21h. Reiniciar o sorteio em cada tentativa diária, adotar uma única referência de data e separar recordes por modo e dificuldade ou fixar uma categoria diária.
- O combo chega a ×3 no 9º abate, mas a conquista é liberada no 8º, quando vale ×2,75. Usar o multiplicador real como critério. O UFO dá 300 pontos de base por onda, embora a descrição prometa 300 multiplicados pela onda.
- A conquista de 5 min exige prolongar a Travessia porque Pontos termina aos 3 min. Associá-la a uma meta compatível com um dos modos. Na tela final, mostrar a causa da derrota e fazer `Enter` repetir a partida conforme anunciado. Hoje tanto `Enter` quanto `Esc` voltam ao menu.

Referências em [StateManager.cpp](../src/StateManager.cpp), [PlayStats.h](../src/PlayStats.h), [StateGame.cpp](../src/StateGame.cpp) e [StateWinLose.cpp](../src/StateWinLose.cpp).

## Como reproduzir os testes da versão atual

No Linux com g++ e SDL 1.2 preparados conforme o [README](../README.md#linux), execute na raiz do projeto.

```sh
mkdir -p dist
./tools/simulate-design.sh --test
./tools/simulate-design.sh > dist/simulacoes-atual.csv
./tools/simulate-design.sh --journey > dist/jornada.csv
```

O [script](../tools/simulate-design.sh) compila um [simulador](../tools/simulate-design.cpp) separado, com acesso ao estado interno apenas nesse executável. Ele usa os recursos do jogo e um diretório temporário para os recordes. O CSV registra uma linha por tentativa. O piloto chamado `impulso` no CSV é o cenário histórico que segura apenas `W`. `fora_ms` é o primeiro instante em que a nave saiu completamente do mundo ou −1 se isso não ocorreu. `limite` indica que o teste atingiu o corte de tempo com a partida em andamento.

O simulador chama `StateGame::update` a cada 16 ms de tempo simulado, com sementes de 1 a 30, 1 a 5 ou 1 a 3, conforme a amostra. Não há renderização contínua, transições de menu ou tempo de reação humano. O tremor de tela e os efeitos de explosão não consomem números do gerador da partida. O limite é 8 s nas três rotas retas, 20 s nos voos guiados e 180 s em Pontos. Os resultados identificam estratégias possíveis e problemas de regra. Para avaliar diversão e aprendizado, observar primeiras partidas sem explicar os comandos e perguntar qual era o objetivo, o que causou dano e o que a pessoa faria diferente.
