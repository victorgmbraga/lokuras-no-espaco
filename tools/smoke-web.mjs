#!/usr/bin/env node
/*
 * smoke-web.mjs
 *
 *  Created on: 19/10/2026
 *      Author: Victor
 *
 *  Teste de fumaca do build web: abre bin/web/index.html?selftest=1 em um
 *  navegador headless, espera o jogo desenhar quadros (o shell publica
 *  "LOKURAS_SELFTEST_PASS frames=N" no titulo) e, opcionalmente, salva um
 *  screenshot.
 *
 *  Uso:
 *    node tools/smoke-web.mjs [url]
 *
 *  Variaveis de ambiente:
 *    BROWSER / CHROME_PATH  caminho do navegador (padrao: Edge/Chrome comuns)
 *    SMOKE_TIMEOUT_MS       tempo maximo de espera (padrao: 60000)
 *    SMOKE_SCREENSHOT       caminho do PNG do screenshot (opcional)
 *
 *  Sai com codigo 0 se o jogo rodar e desenhar quadros; 1 caso contrario.
 */

import { spawn } from "node:child_process";
import { existsSync } from "node:fs";
import { mkdtemp, rm, writeFile } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join } from "node:path";

const url = process.argv[2] || "http://127.0.0.1:8000/index.html?selftest=1";
const timeoutMs = Number(process.env.SMOKE_TIMEOUT_MS || 60000);
const screenshotPath = process.env.SMOKE_SCREENSHOT || "";

// --- Navegador --------------------------------------------------------------

function acharNavegador() {
  const candidatos = [
    process.env.BROWSER,
    process.env.CHROME_PATH,
    "C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe",
    "C:\\Program Files\\Microsoft\\Edge\\Application\\msedge.exe",
    "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
    "C:\\Program Files (x86)\\Google\\Chrome\\Application\\chrome.exe",
    "/usr/bin/google-chrome",
    "/usr/bin/google-chrome-stable",
    "/usr/bin/chromium",
    "/usr/bin/chromium-browser",
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
  ];

  for (const caminho of candidatos) {
    if (caminho && existsSync(caminho)) return caminho;
  }
  return "";
}

const navegador = acharNavegador();
if (!navegador) {
  console.error("Navegador nao encontrado. Defina BROWSER ou CHROME_PATH.");
  process.exit(1);
}

// --- CDP (DevTools) ---------------------------------------------------------

class DevTools {
  constructor(ws) {
    this.ws = ws;
    this.proximoId = 1;
    this.pendentes = new Map();
    this.console = [];
    this.excecoes = [];

    // O Chromium pode sair antes de confirmar Browser.close. Encerra
    // também as demais chamadas pendentes se a conexão cair durante o teste.
    ws.addEventListener("close", () => {
      for (const { rejeitar } of this.pendentes.values()) {
        rejeitar(new Error("conexão com o navegador encerrada"));
      }
      this.pendentes.clear();
    });
    ws.addEventListener("message", (evento) => {
      const mensagem = JSON.parse(String(evento.data));
      if (mensagem.id && this.pendentes.has(mensagem.id)) {
        const { resolver, rejeitar } = this.pendentes.get(mensagem.id);
        this.pendentes.delete(mensagem.id);
        if (mensagem.error) rejeitar(new Error(mensagem.error.message));
        else resolver(mensagem.result);
        return;
      }

      if (mensagem.method === "Runtime.consoleAPICalled") {
        const texto = (mensagem.params.args || [])
          .map((arg) => arg.value ?? arg.description ?? "")
          .join(" ");
        this.console.push({ tipo: mensagem.params.type, texto });
      } else if (mensagem.method === "Runtime.exceptionThrown") {
        this.excecoes.push(
          mensagem.params.exceptionDetails?.exception?.description ||
            mensagem.params.exceptionDetails?.text ||
            "excecao sem descricao",
        );
      }
    });
  }

  enviar(metodo, parametros = {}) {
    const id = this.proximoId++;
    return new Promise((resolver, rejeitar) => {
      this.pendentes.set(id, { resolver, rejeitar });
      this.ws.send(JSON.stringify({ id, method: metodo, params: parametros }));
    });
  }
}

function conectar(wsUrl) {
  return new Promise((resolver, rejeitar) => {
    const ws = new WebSocket(wsUrl);
    ws.addEventListener("open", () => resolver(new DevTools(ws)), { once: true });
    ws.addEventListener("error", () => rejeitar(new Error("falha no WebSocket do CDP")), { once: true });
  });
}

const dormir = (ms) => new Promise((resolver) => setTimeout(resolver, ms));

// Le a pagina usando CDP. Devolve { titulo, quadros, estado }.
async function lerPagina(devtools) {
  const resultado = await devtools.enviar("Runtime.evaluate", {
    expression: `JSON.stringify({
      titulo: document.title,
      quadros: window.__lokuras_frames | 0,
      estado: document.getElementById('estado')?.textContent || '',
      save: window.__lokuras_save || '',
      erro: window.__lokuras_erro || ''
    })`,
    returnByValue: true,
  });
  return JSON.parse(resultado.result.value);
}

// --- Execucao ---------------------------------------------------------------

const perfil = await mkdtemp(join(tmpdir(), "lokuras-smoke-"));
const argumentos = [
  "--headless=new",
  "--remote-debugging-port=0",
  `--user-data-dir=${perfil}`,
  "--no-sandbox",
  "--no-first-run",
  "--no-default-browser-check",
  "--disable-extensions",
  "--disable-background-networking",
  "--enable-unsafe-swiftshader",
  "--autoplay-policy=no-user-gesture-required",
  "--window-size=960,540",
  url,
];

console.log(`Navegador: ${navegador}`);
console.log(`Abrindo:   ${url}`);

const processo = spawn(navegador, argumentos, { stdio: ["ignore", "ignore", "pipe"] });

let saidaErro = "";
const portas = new Promise((resolver, rejeitar) => {
  // O Chrome do runner pode demorar para subir em maquinas carregadas.
  const prazo = setTimeout(() => rejeitar(new Error("o navegador nao abriu o CDP")), 45000);
  processo.stderr.on("data", (pedaco) => {
    saidaErro += pedaco;
    const encontrado = /DevTools listening on ws:\/\/127\.0\.0\.1:(\d+)\//.exec(saidaErro);
    if (encontrado) {
      clearTimeout(prazo);
      resolver(Number(encontrado[1]));
    }
  });
  processo.on("exit", (codigo) => {
    clearTimeout(prazo);
    rejeitar(new Error(`o navegador saiu antes do teste (codigo ${codigo})\n${saidaErro}`));
  });
});

let devtools = null;
let codigo = 1;

try {
  const porta = await portas;

  // Espera a aba da URL pedida aparecer na lista de alvos.
  let alvo = null;
  for (let tentativa = 0; tentativa < 40 && !alvo; tentativa++) {
    const alvos = await (await fetch(`http://127.0.0.1:${porta}/json/list`)).json();
    alvo = alvos.find((item) => item.type === "page" && item.url.startsWith("http"));
    if (!alvo) await dormir(250);
  }
  if (!alvo) throw new Error("a pagina do jogo nao apareceu no navegador");

  devtools = await conectar(alvo.webSocketDebuggerUrl);
  await devtools.enviar("Runtime.enable");
  await devtools.enviar("Page.enable");

  const inicio = Date.now();
  let ultimo = { titulo: "", quadros: 0, estado: "" };

  while (Date.now() - inicio < timeoutMs) {
    ultimo = await lerPagina(devtools);

    if (ultimo.titulo.startsWith("LOKURAS_SELFTEST_PASS")) {
      codigo = 0;
      break;
    }
    if (ultimo.titulo.startsWith("LOKURAS_SELFTEST_FAIL") || ultimo.erro) {
      break;
    }
    await dormir(250);
  }

  if (codigo === 0) {
    console.log(`OK: ${ultimo.titulo}`);
  } else {
    console.error(`FALHOU: ${ultimo.titulo || "(sem resultado)"} frames=${ultimo.quadros}`);
    console.error(`Estado da pagina: ${ultimo.estado}`);
  }

  // Alem do selftest: esconde a sobreposicao, aperta ENTER (comeca a partida)
  // e confirma que o jogo continua desenhando quadros - cobre teclado,
  // foco do canvas e a troca de estado menu -> jogo.
  if (codigo === 0) {
    // Retrato do menu antes de comecar (util para diagnostico visual).
    if (screenshotPath) {
      const menu = await devtools.enviar("Page.captureScreenshot", { format: "png" });
      const caminhoMenu = screenshotPath.replace(/\.png$/i, "-menu.png");
      await writeFile(caminhoMenu, Buffer.from(menu.data, "base64"));
      console.log(`Screenshot: ${caminhoMenu}`);
    }

    await devtools.enviar("Runtime.evaluate", {
      expression: "document.getElementById('comecar').click()",
    });
    // Abrir o hangar, inspecionar outra nave e voltar ao menu.
    const tocar = async (key, code, vk) => {
      for (const type of ["rawKeyDown", "keyUp"]) {
        await devtools.enviar("Input.dispatchKeyEvent", {
          type, key, code, windowsVirtualKeyCode: vk, nativeVirtualKeyCode: vk,
        });
      }
      await dormir(180);
    };
    const avaliar = async (expression) =>
      (await devtools.enviar("Runtime.evaluate", { expression, returnByValue: true })).result.value;
    await tocar("p", "KeyP", 80);
    await tocar("5", "Digit5", 53);
    if (screenshotPath) {
      const goals = await devtools.enviar("Page.captureScreenshot", { format: "png" });
      await writeFile(screenshotPath.replace(/\.png$/i, "-desafios.png"), Buffer.from(goals.data, "base64"));
    }
    await tocar("Escape", "Escape", 27);
    await tocar("r", "KeyR", 82);
    if (!await avaliar('document.getElementById("ranking").open')) throw new Error("ranking não abriu");
    await avaliar('document.getElementById("fechar-ranking").click()');
    await dormir(100);
    // O CI aponta para uma base descartável. Nunca publicar marcas de teste fora dela.
    if (process.env.LOKURAS_TEST_RANKING === "1" && ["127.0.0.1","localhost"].includes(new URL(url).hostname)) {
      await avaliar("window.__lokuras_selftest=false; Module.lokurasRanking('L120-42-89',0,1,0,0,0,0,0)");
      if (await avaliar('document.getElementById("publicar").getClientRects().length'))
        throw new Error("o convite permite publicar antes da chegada");
      await avaliar('document.getElementById("fechar-ranking").click()');
      await dormir(100);
      await avaliar("Module.lokurasRanking('L120-42-89',0,1,1,500,5200,0,1)");
      if (!await avaliar('document.getElementById("publicar").getClientRects().length'))
        throw new Error("a vitória não permite publicar");
      const aguardarPlacar = async () => {
        for (let i = 0; i < 80 && await avaliar('document.getElementById("publicar").disabled'); ++i) await dormir(75);
      };
      await aguardarPlacar();
      await avaliar('document.getElementById("apelido").value="Lia";document.getElementById("publicar").click()');
      await aguardarPlacar();
      if (!await avaliar('Array.from(document.querySelectorAll("#marcas a")).some(a=>a.href.endsWith("?voo=L120-42-89&meta=5200"))'))
        throw new Error("publicação do convite falhou");
      if (screenshotPath) {
        const ranking = await devtools.enviar("Page.captureScreenshot", { format: "png" });
        await writeFile(screenshotPath.replace(/\.png$/i, "-ranking.png"), Buffer.from(ranking.data, "base64"));
      }
      await avaliar('document.getElementById("fechar-ranking").click();window.__lokuras_selftest=true');
      await dormir(100);
      console.log("OK: publicação, consulta e link do convite no ranking local");
    }
    await tocar("g", "KeyG", 71);
    await tocar("ArrowDown", "ArrowDown", 40);
    if (screenshotPath) {
      const hangar = await devtools.enviar("Page.captureScreenshot", { format: "png" });
      await writeFile(screenshotPath.replace(/\.png$/i, "-hangar.png"), Buffer.from(hangar.data, "base64"));
    }
    await tocar("Escape", "Escape", 27);
    const tecla = {
      key: "Enter",
      code: "Enter",
      windowsVirtualKeyCode: 13,
      nativeVirtualKeyCode: 13,
    };
    await devtools.enviar("Input.dispatchKeyEvent", { type: "keyDown", ...tecla });
    await devtools.enviar("Input.dispatchKeyEvent", { type: "keyUp", ...tecla });

    const antes = ultimo.quadros;

    // Segura A por ~1 s: alem de mover a nave, forca a rotacao do sprite, que
    // passa pelo rotozoomSurfaceXY da camada de compatibilidade.
    const girar = {
      key: "a",
      code: "KeyA",
      windowsVirtualKeyCode: 65,
      nativeVirtualKeyCode: 65,
      text: "a",
    };
    await devtools.enviar("Input.dispatchKeyEvent", { type: "rawKeyDown", ...girar });
    await dormir(1200);
    await devtools.enviar("Input.dispatchKeyEvent", {
      type: "keyUp",
      key: "a",
      code: "KeyA",
      windowsVirtualKeyCode: 65,
      nativeVirtualKeyCode: 65,
    });
    await dormir(800);

    const feixe = { key: "e", code: "KeyE", windowsVirtualKeyCode: 69, nativeVirtualKeyCode: 69 };
    await devtools.enviar("Input.dispatchKeyEvent", { type: "rawKeyDown", ...feixe });
    await dormir(650);
    const leituraFeixe = await devtools.enviar("Runtime.evaluate", {
      expression: "window.__lokuras_debug", returnByValue: true,
    });
    await devtools.enviar("Input.dispatchKeyEvent", { type: "keyUp", ...feixe });
    if (!(JSON.parse(leituraFeixe.result.value || "{}").heat > 0)) {
      codigo = 1;
      console.error("FALHOU: a tecla E nao ativou o feixe");
    } else {
      console.log("OK: feixe gravitacional");
    }

    // Simula um controle com motor. A rejeição de playEffect não deve
    // interromper o voo quando o navegador não autoriza a vibração.
    await avaliar(`(() => {
      window.__pulsos = [];
      const pad = {
        connected: true, index: 0, id: 'Teste', mapping: 'standard', axes: [0,0,0,0],
        buttons: [], timestamp: 1, vibrationActuator: {
          playEffect(tipo, efeitos) {
            window.__pulsos.push({tipo, ...efeitos});
            return Promise.reject(new Error('Controle simulado'));
          }
        }
      };
      Object.defineProperty(navigator, 'getGamepads', {configurable: true, value: () => [pad]});
    })()`);
    // A camera deve abrir durante o impulso, mesmo sem segurar W.
    for (const [key, code, vk] of [["c", "KeyC", 67], ["Shift", "ShiftLeft", 16]]) {
      for (const type of ["rawKeyDown", "keyUp"]) {
        await devtools.enviar("Input.dispatchKeyEvent", {
          type, key, code, windowsVirtualKeyCode: vk, nativeVirtualKeyCode: vk,
        });
      }
    }
    let voo;
    for (let tentativa = 0; tentativa < 30; tentativa++) {
      await dormir(75);
      const leitura = await devtools.enviar("Runtime.evaluate", {
        expression: "window.__lokuras_debug", returnByValue: true,
      });
      voo = JSON.parse(leitura.result.value || "{}");
      if (voo.dash > 0 && voo.assist === 0 && voo.view > 1280) break;
    }
    if (!(voo.dash > 0 && voo.assist === 0 && voo.view > 1280)) {
      codigo = 1;
      console.error("FALHOU: impulso, voo livre ou zoom", voo);
    } else {
      console.log("OK: Shift, voo livre e zoom");
    }

    if (!await avaliar("window.__pulsos.some(p => p.tipo === 'dual-rumble' && p.duration === 65 && p.strongMagnitude > 0)"))
      throw new Error("o impulso não acionou a vibração do controle");
    console.log("OK: vibração do impulso no controle simulado");

    // Dispara por ~0,4 s: cobre a criacao, atualizacao e render dos tiros.
    const atirar = {
      key: " ",
      code: "Space",
      windowsVirtualKeyCode: 32,
      nativeVirtualKeyCode: 32,
      text: " ",
    };
    await devtools.enviar("Input.dispatchKeyEvent", { type: "rawKeyDown", ...atirar });
    await dormir(400);
    await devtools.enviar("Input.dispatchKeyEvent", {
      type: "keyUp",
      key: " ",
      code: "Space",
      windowsVirtualKeyCode: 32,
      nativeVirtualKeyCode: 32,
    });
    await dormir(200);

    // Botao 1 do mouse tambem atira: usa o centro do canvas.
    const centro = await devtools.enviar("Runtime.evaluate", {
      expression: `(() => {
        const r = document.getElementById('canvas').getBoundingClientRect();
        return JSON.stringify({ x: r.x + r.width / 2, y: r.y + r.height / 2 });
      })()`,
      returnByValue: true,
    });
    const ponto = JSON.parse(centro.result.value);
    await devtools.enviar("Input.dispatchMouseEvent", {
      type: "mousePressed",
      x: ponto.x,
      y: ponto.y,
      button: "left",
      buttons: 1,
      clickCount: 1,
    });
    await dormir(400);
    await devtools.enviar("Input.dispatchMouseEvent", {
      type: "mouseReleased",
      x: ponto.x,
      y: ponto.y,
      button: "left",
      buttons: 0,
      clickCount: 1,
    });
    await dormir(200);

    ultimo = await lerPagina(devtools);
    if (ultimo.quadros < antes + 30) {
      codigo = 1;
      console.error(
        `FALHOU: o jogo parou depois do ENTER/A/ESPACO/MOUSE1 (frames ${antes} -> ${ultimo.quadros})`,
      );
    } else {
      console.log(
        `OK: jogo rodando apos ENTER/A/ESPACO/MOUSE1 (frames ${antes} -> ${ultimo.quadros})`,
      );
    }

    // Usa a derrota do chefe pelo gancho existente. A escolha congela
    // o relogio ate que o jogador instale um modulo.
    await tocar("f", "KeyF", 70);
    await avaliar("window.__pulsos.length = 0; window.__lokuras_killBoss = 1");
    for (let i = 0; i < 60 && await avaliar("window.__lokuras_killBoss"); ++i) await dormir(75);
    const congelado = await avaliar("window.__lokuras_debug");
    await dormir(400);
    if (await avaliar("window.__lokuras_killBoss") || congelado !== await avaliar("window.__lokuras_debug"))
      throw new Error("a escolha de tecnologia nao pausou o jogo");
    if (await avaliar("window.__pulsos.some(p => p.duration > 0)"))
      throw new Error("vibração ativada com efeitos reduzidos");
    await avaliar("delete navigator.getGamepads; delete window.__pulsos");
    await tocar("f", "KeyF", 70);
    for (const type of ["rawKeyDown", "keyUp"]) {
      await devtools.enviar("Input.dispatchKeyEvent", {
        type, key: "2", code: "Digit2", windowsVirtualKeyCode: 50, nativeVirtualKeyCode: 50,
      });
    }
    let progresso;
    for (let i = 0; i < 60; ++i) {
      await dormir(75);
      progresso = JSON.parse(await avaliar("window.__lokuras_debug") || "{}");
      if (progresso.modules === 1) break;
    }
    if (progresso.sector !== 1 || progresso.k !== 1 || progresso.modules !== 1)
      throw new Error("falha na Jornada ou na instalacao de tecnologia");
    if (progresso.techCount !== 24 || progresso.wanted < 1 || progresso.alert < 3)
      throw new Error("falha no catalogo de tecnologias ou no alerta da frota");
    console.log("OK: Jornada, 24 tecnologias, alerta da frota e retomada do voo");

    if (progresso.musicLayers !== 3)
      throw new Error("a trilha adaptativa nao iniciou os tres canais");
    for (const estado of [0, 1]) {
      await tocar("b", "KeyB", 66);
      for (let i = 0; i < 30; ++i) {
        progresso = JSON.parse(await avaliar("window.__lokuras_debug") || "{}");
        if (progresso.radio === estado) break;
        await dormir(75);
      }
      if (progresso.radio !== estado) throw new Error("a tecla B nao alternou o radio");
    }
    console.log("OK: radio de bordo e tres camadas da trilha");

    // O /save (IDBFS/IndexedDB) guarda o recorde: se a montagem falhou, o
    // navegador nao consegue persistir nada entre visitas.
    if (String(ultimo.save).startsWith("erro")) {
      codigo = 1;
      console.error(`FALHOU: /save indisponivel (${ultimo.save})`);
    } else {
      console.log(`OK: /save (IDBFS) ${ultimo.save || "montando"}`);
    }
  }

  const avisos = devtools.console.filter((item) => item.tipo === "warning" || item.tipo === "error");
  for (const aviso of avisos.slice(0, 20)) {
    console.error(`[console.${aviso.tipo}] ${aviso.texto}`);
  }
  for (const excecao of devtools.excecoes.slice(0, 10)) {
    console.error(`[excecao] ${excecao}`);
  }

  if (screenshotPath) {
    const captura = await devtools.enviar("Page.captureScreenshot", { format: "png" });
    await writeFile(screenshotPath, Buffer.from(captura.data, "base64"));
    console.log(`Screenshot: ${screenshotPath}`);
  }
} catch (erro) {
  codigo = 1;
  console.error(`Erro no smoke test: ${erro.message}`);
} finally {
  if (devtools) {
    try {
      await devtools.enviar("Browser.close");
    } catch {
      // o navegador pode ja ter fechado
    }
  }
  if (!processo.killed) processo.kill();
  await rm(perfil, { recursive: true, force: true }).catch(() => {});
}

process.exit(codigo);
