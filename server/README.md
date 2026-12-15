# Ranking de pilotos

O placar atende à versão web. O jogo só envia uma marca quando o piloto escolhe **Publicar marca** na tela de resultado. Cada navegador recebe um identificador aleatório, independente do apelido. O servidor guarda o hash desse identificador. O apelido, código de voo, marca e setor são públicos. Limpar o armazenamento local cria uma identidade nova. Não há cadastro, reserva de apelido ou verificação de replay.

## Testar localmente

Na raiz do projeto, com Python 3.9 ou mais recente e o build web pronto, execute os comandos abaixo. O servidor local entrega tanto a API quanto o jogo. O banco padrão fica fora da pasta pública, em `dist/ranking.sqlite3`.

```sh
python3 -B server/test_ranking.py
python3 server/ranking.py 8000
```

Abra <http://127.0.0.1:8000/?voo=L120-42-89&meta=5200> para disputar a Travessia no mapa 42, dificuldade normal, com meta de 5,200 s. Depois de uma vitória, use **R**, informe um apelido e publique. Abra o mesmo endereço em outro perfil do navegador para competir com uma segunda identidade. Também é possível usar `./run-web.sh` ou `run-web.bat`.

## Usar o GitHub Pages com uma API pública

O Pages serve os arquivos estáticos. A API precisa de um serviço WSGI com HTTPS e disco persistente para SQLite. O servidor de desenvolvimento é destinado ao uso local. Para hospedar com Gunicorn, instale-o no ambiente do serviço e defina o diretório de trabalho como a raiz do projeto. Uma configuração para um proxy HTTPS local é

```sh
export LOKURAS_DB=/var/lib/lokuras/ranking.sqlite3
export LOKURAS_ORIGIN=https://victorgmbraga.github.io
gunicorn --bind 127.0.0.1:8787 --workers 2 server.ranking:application
```

1. Dê ao usuário do serviço acesso de escrita ao diretório do banco. Mantenha o arquivo e seus backups fora do diretório servido pelo site.
2. Encaminhe `/api/v1/ranking` pelo proxy HTTPS. Permita GET, POST e OPTIONS. Configure no proxy limites de requisições por cliente e de tamanho do corpo. A API aceita até 1 KiB e 30 envios válidos por minuto por endereço de conexão. Se o proxy repassar sempre o mesmo endereço, esse limite será compartilhado. A API ignora cabeçalhos de origem IP fornecidos pelos clientes.
3. Configure a variável de repositório **LOKURAS_RANKING_URL** em Actions com a URL HTTPS completa, incluindo `/api/v1/ranking`. O valor será público. Não use credenciais na URL. Acione o workflow CI em `master` para gerar `ranking.json` e atualizar o Pages.
4. Confira a consulta pública com `curl 'https://SEU-DOMINIO/api/v1/ranking?mode=2&difficulty=1'`. Em uma base vazia, o resultado esperado é `{"entries":[]}`. No jogo, pressione **R** para verificar a consulta do navegador.

Sem serviço disponível, o jogo continua com recordes locais, convites e fantasmas. Uma instalação web fora de `github.io` consulta a API na própria origem, relativa à pasta do jogo. O CI usa um banco descartável em localhost, mesmo com a variável de produção configurada.

## Regras

- `GET /api/v1/ranking?mode=2&difficulty=1` consulta o top 10 geral da Jornada normal. Os modos são 0, 1 e 2 para Travessia, Pontos e Jornada. As dificuldades são 0, 1 e 2 para fácil, normal e difícil.
- `GET /api/v1/ranking?code=L120-42-89` consulta o mapa do convite. Marcas diárias ficam separadas e expiram para consulta e envio à meia-noite de Brasília.
- `POST /api/v1/ranking` recebe JSON com `nick`, `token`, `code`, `points`, `ms`, `won` e `sector`. O apelido admite de 2 a 16 letras ASCII, dígitos ou sublinhados. O token contém 32 dígitos hexadecimais aleatórios.
- Cada piloto guarda sua melhor marca por código e ocupa no máximo uma vaga no geral de cada categoria. A Travessia aceita apenas vitórias e ordena pelo menor tempo. Os outros modos ordenam por pontos, com desempate pelo menor tempo.
- A API verifica formato, faixas e coerência básica do resultado. O placar é casual. Um cliente alterado pode informar uma marca falsa. Não atribua prêmios com base nesses dados.
