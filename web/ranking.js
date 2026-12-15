// Ponte entre o placar no navegador e o resultado fechado pelo jogo.
// Não envia resultados até a confirmação explícita do piloto.
(function () {
  const el = id => document.getElementById(id);
  const dialog = el('ranking');
  const names = ['Travessia', 'Pontos', 'Jornada'];
  const grades = ['Fácil', 'Normal', 'Difícil'];
  let flight, identity, generation = 0, request;
  const endpoint = () => new URL('api/v1/ranking', window.location.href).href;
  const config = async () => {
    if (!location.hostname.endsWith('.github.io')) return endpoint();
    const response = await fetch('ranking.json', { cache: 'no-store', signal: request.signal });
    if (!response.ok) throw Error();
    const url = new URL((await response.json()).url);
    if (url.protocol !== 'https:') throw Error();
    return url.href;
  };

  const race = ms => (ms / 1000).toFixed(3).replace('.', ',') + ' s';
  const shareLink = (code, target) => {
    const url = new URL(location.href);
    url.search = '';
    url.hash = '';
    url.searchParams.set('voo', code);
    if (target > 0) url.searchParams.set('meta', target);
    return url.href;
  };
  const address = (code, target) => {
    const a = document.createElement('a');
    a.textContent = code;
    a.href = shareLink(code, target);
    a.title = 'Jogar neste mapa';
    return a;
  };

  function render(entries) {
    const body = el('marcas');
    body.replaceChildren();
    for (const [index, row] of entries.entries()) {
      const tr = document.createElement('tr');
      const cells = [String(index+1).padStart(2, '0'), row.nick,
        flight.mode === 0 ? race(row.ms) : row.points + ' pts', address(row.code, flight.mode === 0 ? row.ms : row.points)];
      for (const value of cells) {
        const td = document.createElement('td');
        td.append(value);
        tr.append(td);
      }
      body.append(tr);
    }
  }

  function playerKey() {
    if (identity) return identity;
    try { identity = localStorage.getItem('lokuras-pilot-id'); } catch (_) {}
    if (!/^[a-f0-9]{32}$/.test(identity || '')) {
      identity = Array.from(crypto.getRandomValues(new Uint8Array(16)), n => n.toString(16).padStart(2, '0')).join('');
      try { localStorage.setItem('lokuras-pilot-id', identity); } catch (_) {}
    }
    return identity;
  }

  async function refresh(post) {
    if (request) request.abort();
    const seq = ++generation;
    request = new AbortController();
    const signal = request.signal;
    const requestForFetch = request;
    const timeout = setTimeout(() => requestForFetch.abort(), 8000);
    const status = el('aviso-ranking');
    el('publicar').disabled = true;
    el('escopo').disabled = !!post;
    el('atualizar').disabled = true;
    status.textContent = post ? 'Enviando marca…' : 'Consultando o ranking…';
    render([]);
    let feedback = '';
    try {
      const url = new URL(await config());
      if (post) {
        const { code, points, ms, sector, won } = flight;
        const nick = el('apelido').value.trim();
        const result = await fetch(url, {
          method: 'POST', signal, credentials: 'omit',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ code, points, ms, sector, won, nick, token: playerKey() })
        });
        const data = await result.json();
        if (seq !== generation) return;
        if (!result.ok) { status.textContent = data.error || 'Envio recusado.'; return; }
        try { localStorage.setItem('lokuras-nick', nick); } catch (_) {}
        feedback = data.improved ? 'Marca publicada!' : 'Sua melhor marca foi mantida.';
        el('escopo').value = 'map';
      }
      if (el('escopo').value === 'map') url.searchParams.set('code', flight.code);
      else {
        url.searchParams.set('mode', flight.mode);
        url.searchParams.set('difficulty', flight.difficulty);
      }
      const response = await fetch(url, {signal, credentials:'omit', cache:'no-store'});
      const data = await response.json();
      if (seq !== generation) return;
      if (!response.ok) { status.textContent = data.error || 'Não foi possível consultar.'; return; }
      render(data.entries);
      status.textContent = feedback || (data.entries.length ? 'Escolha um código para disputar o mesmo mapa.' : 'Ainda não há marcas nesta categoria.');
    } catch (_) {
      if (seq === generation) status.textContent = feedback + ' Ranking indisponível. Você pode jogar e compartilhar códigos offline.';
    } finally {
      clearTimeout(timeout);
      if (seq === generation) {
        el('publicar').disabled = el('escopo').disabled = el('atualizar').disabled = false;
      }
    }
  }

  Module.lokurasRanking = function (code, mode, difficulty, finished, points, ms, sector, won) {
    if (dialog.open) return;
    flight = { code, mode, difficulty, points, ms, sector, won: !!won };
    const daily = code[3] === '1';
    const label = names[mode] + '   /   ' + grades[difficulty];
    el('categoria').textContent = label + (daily ? '   /   Desafio diário' : '');
    el('escopo').options[1].disabled = !code;
    el('escopo').options[1].textContent = daily ? 'Desafio de hoje' : 'Neste mapa';
    el('escopo').options[0].textContent = daily ? 'Geral sem modificadores' : 'Geral';
    el('escopo').value = code ? 'map' : 'all';
    el('meu-voo').hidden = !code;
    const value = mode === 0 && won ? race(ms) : points + ' pts';
    el('meu-codigo').textContent = code + (finished ? '   /   ' + value : '');
    el('enviar-marca').hidden = !finished || (mode === 0 && !won) || !!window.__lokuras_selftest;
    el('compartilhar').hidden = !navigator.share;
    el('copiar').textContent = 'Copiar convite';
    el('manual').hidden = true;
    if (code) {
      const target = finished && (mode !== 0 || won) ? (mode === 0 ? ms : points) : 0;
      const link = shareLink(code, target);
      const title = 'Lokuras no Espaço';
      const text = label + (target ? ' • Fiz ' + value + '.' : '.') + ' Consegue me superar?';
      el('copiar').onclick = async () => {
        try {
          await navigator.clipboard.writeText(text + ' ' + link);
          el('copiar').textContent = 'Copiado!';
        } catch (_) {
          el('manual').hidden = false;
          el('manual').value = link;
          el('manual').select();
        }
      };
      el('compartilhar').onclick = () => navigator.share({ title, text, url:link }).catch(() => {});
    }
    try { el('apelido').value = localStorage.getItem('lokuras-nick') || ''; } catch (_) {}
    Module.lokurasRankingAberto = true;
    dialog.showModal();
    refresh(false);
  };

  el('escopo').onchange = el('atualizar').onclick = () => refresh(false);
  el('enviar-marca').onsubmit = event => {
    event.preventDefault();
    if (dialog.open && !event.currentTarget.hidden && !el('publicar').disabled) refresh(true);
  };
  el('fechar-ranking').onclick = () => dialog.close();
  dialog.addEventListener('close', () => {
    ++generation;
    if (request) request.abort();
    Module.lokurasRankingAberto = false;
    Module.canvas.focus();
  });
  // SDL registra os eventos na janela. Mantenha o teclado do formulário
  // isolado do jogo para que digitar ou confirmar não inicie outro voo.
  for (const type of ['keydown','keypress','keyup','mousedown','mouseup','wheel']) {
    window.addEventListener(type, event => {
      if (dialog.open) event.stopImmediatePropagation();
    }, true);
  }
})();
