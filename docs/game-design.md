# Game design de Lokuras no Espaço

## Pilotagem e apresentação

A nave mantém a velocidade ao girar, o que permite virar para o UFO enquanto se afasta. No voo assistido, a deriva perde força mais rápido e o motor corrige o desvio lateral ao acelerar. No livre, a nave conserva o movimento por mais tempo. A tecla `C` troca a assistência nos três modos.

O impulso de `Shift` soma 115,2 px de deslocamento em 160 ms. A direção fica definida no toque e a recarga leva 2,2 s. Com o núcleo de fase, o impulso ativa um escudo breve. Nas rasantes, a velocidade tangencial precisa ultrapassar 260 px/s a uma distância de 88 a 175 px do centro de um planeta móvel. O limite de velocidade sobe em até 80 px/s e volta ao normal em 600 ms depois da passagem. A Terra só atrai a nave após o portal da Travessia ou após defender a Terra e derrotar o Regente.

A câmera amplia a área visível de 1280 × 720 até 1440 × 810 conforme a velocidade e o espaço no mapa. Textos e indicadores continuam em resolução de tela. A nebulosa, as estrelas, a estação e os destroços se deslocam em planos distintos. Só os painéis que interceptam tiros aparecem como blocos. A opção `F` reduz os efeitos e desativa o tremor de tela. As partículas usam um gerador separado, com limite de 320 partículas simultâneas.

### Ritmo e leitura de dano

Ao perder um e dois terços da vida, a nave ganha marcas no casco que acompanham a rotação. A frota perde partes da silhueta sem mudar as áreas de colisão. Há até 72 fragmentos em deriva por 4,2 a 6,8 s e até 96 segmentos de rastro por 285 ms. Esses efeitos usam o gerador visual e desaparecem ao trocar de setor.

O impacto final de um chefe congela o voo por 110 ms. As cartas só aceitam entrada depois do impacto. Nos saltos, a transição dura até 760 ms e o comando que a encerra não confirma uma carta. Na chegada da nave-mãe, a câmera abre por 1,5 s e desloca o foco até 215 px na horizontal e 115 px na vertical. O piloto mantém o controle.

A câmera lenta exige uma velocidade de pelo menos 280 px/s e uma folga de até 14 px ao completar uma passagem pela lateral de um planeta móvel ou asteroide. A nave precisa estar sem proteção. Durante 320 ms, o voo avança a 40% da velocidade, inclusive os relógios das missões e o combustível. Há 5,5 s entre ativações. A pausa interrompe os efeitos e a tecla `F` cancela as sequências, a vibração e a câmera lenta. A vibração usa o controle compatível do navegador, a SDL 2 nos pacotes com sdl12-compat e o XInput no Windows.

## Caderneta e desafios

Ao terminar uma partida, o piloto pode rever o resultado, escolher uma montagem e repetir um mapa. A caderneta guarda os dez últimos voos e as cinco melhores montagens da Jornada. Uma montagem é a combinação da nave com os níveis dos 24 módulos. Se a combinação se repetir, fica a maior pontuação. Repetir o mapa preserva a liberdade de escolher outras rotas e instalar outros módulos.

Vitórias e derrotas revelam tecnologias instaladas, evoluções e fichas dos alienígenas encontrados. Voltar ao menu pela pausa descarta a tentativa. Os dados ficam no arquivo local de progresso. Recordes anteriores à caderneta continuam disponíveis, sem inventar detalhes de voos antigos.

A data da largada em Brasília define o mapa diário e uma das três regras. **Propulsores** aumenta a força do motor em 15%. **Retorno rápido** reduz a recarga do impulso em 0,7 s. **Frenesi** encurta o intervalo entre disparos em 25%. O desafio usa equipamento padrão, preserva a pintura e tem recordes próprios de tempo e pontos.

Na segunda-feira, à meia-noite em Brasília, muda o contrato semanal. Os objetivos se alternam entre derrubar cinco UFOs, usar 25 impulsos e vencer três partidas. Todos os modos contam. A recompensa única de oito unidades de sucata entra após o cálculo do bônus do hangar. A semana da largada vale até o fim da tentativa.

Na Travessia, o fantasma reproduz a trajetória do melhor tempo local para aquele mapa, dificuldade e regra diária. O contorno serve de referência visual e não participa das colisões. O jogo amostra posição e rotação a cada 50 ms, reduz a frequência em voos longos e interpola o trajeto entre amostras. O arquivo mantém até oito trajetórias com até 1.024 amostras cada.

## Convites e competição

O código de voo reúne modo, dificuldade, regra diária, semente e dois dígitos de verificação. Um convite pode trazer uma meta de tempo ou pontos. A tela final compara o resultado com essa meta. Abrir o convite deixa intactos o progresso e os recordes de quem o recebeu. Na Jornada comum, equipamentos e escolhas de rota podem mudar o resultado.

Na web, o piloto escolhe se quer publicar a marca com apelido. O ranking exibe até dez pilotos por categoria ou mapa. A Travessia classifica chegadas pelo menor tempo. Pontos e Jornada classificam pela maior pontuação, com desempate pelo menor tempo. O geral exclui desafios diários. O [servidor](../server/README.md) verifica os campos e a coerência básica da marca, sem simular o voo. Por isso, a competição é casual e não concede recompensas.

## Rádio, narrativa e trilha adaptativa

O desaparecimento do farol da Terra conecta os seis setores. Cada um tem duas transmissões principais, programadas a partir de 4,2 e 12,6 segundos de voo. A partir dos 21 segundos, uma proposta aceita na rota desconhecida também pode gerar um comentário. A cena final retoma o sinal do rádio. A tela de rota aponta o próximo setor e a de resultado mostra até onde o piloto chegou.

Uma fala fica visível por 5,2 segundos. O intervalo entre inícios é de 8,4 segundos na Jornada e 14,5 segundos em Pontos. As reações a manobras expiram após 3,5 segundos de espera e cada tipo aparece no máximo uma vez por tentativa. A derrota do Regente tem prioridade. A posição do painel acompanha a nave para deixar o voo visível. Durante a pausa ou uma escolha, o relógio das transmissões fica parado. As variações de texto usam bits da semente sem avançar o gerador de mapas.

A música tem três camadas a 120 BPM. A base de 32 segundos segue tocando durante toda a partida. O arpejo e a percussão têm 16 segundos cada. A aproximação de um UFO, a reserva de combustível, a rota perigosa ou a perda de metade da vida trazem o arpejo. A percussão entra com o Regente, a investida do chefe, os disparos próximos, o drone armado, a tempestade sobre a nave ou a vida em 25% ou menos. A mixagem sustenta a intensidade por 1,8 segundo entre ameaças. Nas escolhas e na pausa, reduz o volume a 28% sem reiniciar a música.

Os testes verificam mensagens, duração, pausa, preferência salva, separação de volume, liberação dos canais e o bloqueio do pouso enquanto houver invasores ou o Regente estiver vivo. O teste web confirma os três canais em reprodução e a alternância do rádio e o acionamento do feixe. Para testar com pessoas, observe se o rádio desvia a atenção da pilotagem e se os avisos de perigo continuam audíveis com a trilha completa.

## Jornada e tecnologias

A [abdução reversa](../README.md#abdução-reversa) oferece uma escolha entre defesa e ataque. O alcance é de 245 px e há 280 ms entre capturas comuns. Um UFO enfraquecido tem prioridade, seguido por drones, destroços e asteroides. Sem pedras o feixe aquece em 10 s. Com uma pedra a taxa triplica e com duas chega a cinco vezes a inicial. Ao soltar, a nave lança a carga e dissipa 40% do calor por segundo. Pedras, calor e aliados ficam no setor. Os núcleos de fase acompanham a nave até o fim da tentativa.

As [seis missões](../README.md#missões-da-jornada) determinam o salto. A carga mede a potência do pulso. Cada etapa soma uma fração igual da carga, 50 pontos, 5 de vida e 1,25 s de proteção. Na rota perigosa o reparo cai para 3 e a proteção para 0,8 s. Um abate comum soma 2 mil unidades de carga e um UFO soma 10 mil, para um total de 110 mil no primeiro setor e 220 mil nos demais. O pulso tira 2 de vida do chefe, ou 4 no Sistema Solar. A carga cheia acrescenta 2 de dano. Completar o desafio opcional rende 300 pontos e até 15% do tanque uma única vez. Cruzar o portal rende 250 pontos.

O Cinturão anuncia a brecha 3,4 s antes de a frente entrar. O piloto precisa estar a até 155 px da altura marcada quando ela passar pela nave. Na Nebulosa, o transmissor só aparece a até 380 px. A sintonia acumula 2,4 s no círculo mesmo se o piloto precisar sair para desviar. No Campo, os portais giram a 230 px dos poços. Na Colônia, cada terminal e o farol exigem 1,6 s de feixe a até 155 px. A estação lança um drone por terminal, respeitando o limite da rota.

O Sistema Solar avisa cada chegada com 3,4 s de antecedência. A primeira aproximação dura até 14,5 s e as seguintes até 6,5 s. Três impactos na Terra encerram a tentativa. Mesmo que o piloto derrote o Regente cedo, precisa interceptar os cinco invasores. Se o chefe sobreviver, há pulsos extras de 4 de dano até a vitória. O pouso continua obrigatório.

Um abate de UFO abre três cartas e congela o voo, inclusive calor, combustível e combo. A Jornada oferece [24 módulos e cinco fusões](../README.md#tecnologias-alienígenas). Os modos curtos mantêm as sete opções e o sorteio original.

### Evoluções e perseguição

Como uma Jornada guiada costuma dar cinco a sete escolhas, sortear três cartas entre 24 a cada abate deixaria as fusões raras demais. A primeira oferta inclui um componente de fusão. Nas duas primeiras vagas, o sorteio favorece o último módulo instalado, o parceiro dele e depois os parceiros dos demais módulos. A terceira vaga é livre. Os três resultados são diferentes e usam o gerador de tecnologias da tentativa.

Cada desafio opcional cumprido guarda um nível extra. Ao instalar um módulo de nível 0 ou 1, o piloto consome um desses bônus para subir dois níveis. O nível 3 continua sendo o limite. As fusões são automáticas e mantêm os efeitos dos dois componentes. A pausa mostra as evoluções ativas e o saldo de níveis extras.

A [perseguição](../README.md#procurado-pela-frota) aumenta com os abates e as capturas. Cada estrela acima da primeira soma 25% aos pontos dos abates. Esse percentual e o bônus de Tudo ou nada se somam após os multiplicadores de rota e combo. Aos 4, 9 e 15 pontos de alerta, há uma resposta especial depois de 0,9 s, renovada a cada 18 s divididos pelo fator de risco da rota. Aos 22 pontos, a nave-mãe aparece após 2,4 s com 22 de vida. Com metade da vida ou menos, o intervalo entre rajadas cai de 3,4 para 2,35 s. Ela só pode ser abatida uma vez por tentativa.

### Encontros e memória

A rota desconhecida sorteia cinco eventos sem repetição. Um personagem oferece dois encontros diferentes e outro oferece um. Duas vagas ficam para propostas clássicas, uma delas substituível pelo sinal do hangar. O sorteio usa um gerador independente das missões e das tecnologias. A rota segura e a perigosa pulam o evento reservado àquele salto.

As cartas mostram custos e impedem uma troca que esgotaria a vida ou excederia o combustível. A última resposta a cada personagem muda a fala do reencontro, mesmo se o piloto recusou. Vitória e derrota salvam essas respostas no perfil. No desafio diário, as lembranças duram uma tentativa. Proteções temporárias e a garantia terminam no salto. O alerta, o ajuste de sucata e a tecnologia do mercador acompanham a viagem.

| Evento | Benefício | Custo ou risco |
| --- | --- | --- |
| Posto clandestino | Tanque cheio | 10 de vida |
| Carona alienígena | 600 pontos na saída | Consumo de combustível 40% maior |
| Buraco de minhoca | Começar com 35% da carga | 25% do tanque |
| Planeta perseguidor | 800 pontos na saída | Um planeta segue a nave e causa dano por contato |
| Mercador espacial | Uma escolha de tecnologia | 30% do tanque |
| Blitz intergaláctica | Reparar até 20 de vida | 15% do tanque ou fugir e somar 4 de alerta |
| Pedágio espacial | Escudo de 12 s ou 25% da carga inicial | 15% do tanque pelo escudo, 10 de vida pela carga ou 4 de alerta ao fugir |
| Alienígena do Pix | 50% de chance de receber duas sucatas | Uma sucata do prêmio final |
| Crise existencial de um planeta | Pluteco bloqueia três tiros que causariam dano | 10% do tanque |
| Mercado Livre Interplanetário | Metade do intervalo entre disparos por 15 s | 10% do tanque |
| Buraco negro de bolso | Absorve tiros inimigos num raio de 119 px por 8 s | 5 de vida |

### Adversários e escolhas de pilotagem

A partir do segundo setor, o drone de ruptura ameaça uma área fixa após chegar perto e o atirador tenta manter distância enquanto orbita o alvo. O clone desvia a atenção dos dois, e o vórtice os desloca. Uma patrulha chega a cada 15 s na rota desconhecida. Os lançamentos comuns ficam limitados a dois drones simultâneos na rota segura e quatro nas demais. Os reforços especiais da perseguição podem ultrapassar esse limite. O contrato Cerco dobra a frequência e antecipa a primeira patrulha para o setor 1.

O Aríete exige uma esquiva lateral. A Colmeia cria alvos secundários que dão pontos e podem deixar suprimentos. O Regente exige a derrota do chefe para liberar o pouso. Seus nove disparos formam um anel com uma abertura voltada para o alvo. Com metade da vida, passa a invocar drones e acelera os ataques.

### Economia do hangar

Uma partida concluída rende uma unidade de sucata, mais uma a cada 30 segundos de voo (até 6), uma por UFO abatido (até 8) e três pela vitória. Na Jornada, cada salto vale mais duas e chegar à Terra acrescenta outras cinco. O bônus de 50% do contrato é aplicado uma vez ao total, arredondado para baixo. O Pix soma ou desconta uma unidade depois do bônus. O resultado da aposta se repete na mesma semente e sequência de rotas. Abandonar pelo menu não altera o saldo. Os atributos têm contrapartidas e a dificuldade padrão continua acessível desde o início.

Os sinais equipados substituem uma única carta da rota desconhecida por uma destas propostas. O relé orbital custa 15 de vida por 50% de carga e as docas de resgate cobram 20% do tanque para reparar até 35 de vida. A semente determina a posição da carta. O desafio diário ignora sinais, tecnologias de largada, contratos do hangar e atributos das naves. O progresso do objetivo semanal continua valendo.

### Simulação da Jornada no Normal

O piloto usa a Hyperion sem equipamentos extras e as sementes de 1 a 5, mantém a mesma rota nos cinco saltos, aceita os eventos quando pode pagar e escolhe sempre a primeira carta. Corrige a direção a cada 16 ms, reduz a aceleração perto de brechas, sinais e terminais e aciona o feixe perto de peças, terminais, farol e invasores. Procura combustível abaixo de 22%, mantém o disparo e usa impulso em linha reta. Conhece a posição exata dos objetivos e ignora ameaças, inclusive na névoa.

| Rota | Chegadas à Terra | Mediana de voo nas vitórias | UFOs abatidos nas vitórias |
| --- | ---: | ---: | ---: |
| Segura | 5/5 | 1 min 51 s | 5–6 |
| Desconhecida | 5/5 | 1 min 54 s | 5 |
| Perigosa | 2/5 | 1 min 54 s | 5–6 |

Nas 12 vitórias, o piloto ativou ao menos uma evolução. Em duas delas, ativou duas. Derrubou a nave-mãe duas vezes e pousou com ela ativa nas outras dez. Duas das três derrotas aconteceram na Nebulosa. Em testes com pessoas, vale observar se os avisos da tempestade continuam legíveis quando o caçador aparece.

Essas 15 tentativas verificam o percurso. O relógio de voo exclui a leitura das cartas, os saltos e o congelamento dos impactos. A duração de uma partida humana e a dificuldade ainda precisam de testes com jogadores. Vale observar se o jogador entende quando soltar as pedras, como encontrar os transmissores e por que o pouso continua bloqueado após derrubar o Regente.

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

Os testes isolados cobrem as ofertas em 500 sementes, as cinco fusões, o alerta da frota, a persistência da nave-mãe, ataques dos chefes e drones, bloqueio do pouso, compras, saldo, troca de equipamentos, migração de saves, regras do desafio diário, deriva, freio, rasante, impulso, recarga durante a pausa, zoom, efeitos, navegação do menu, ré e turbo nas quatro bordas, chegada antes do portal, repetição do mapa, proteção, combustível, combo, pontuação do UFO, conquistas, virada do dia e persistência de recordes.

A suíte também verifica o histórico, as coleções, a troca de semana, o pagamento único, os três modificadores, a gravação do fantasma e a validação de convites. As 174 simulações de Travessia e Pontos e as 15 da Jornada sem modificadores produziram os mesmos resultados antes e depois da inclusão da caderneta e do ranking.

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
