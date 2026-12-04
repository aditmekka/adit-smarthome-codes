// app.js - page controller: demo list, preview controls, language, flashing.

import { DEMOS } from './demos.js';
import { t, pick, setLang, getLang } from './i18n.js';
import { Stage, createPlayer } from './preview.js';
import { serialSupported, requestBoard, flashDemo } from './flash.js';

const $ = (id) => document.getElementById(id);

const state = {
  demo: DEMOS[0],
  port: null,
  flashing: false,
  player: null,
  // The status line is stored as a translation key, so it re-translates on a
  // language switch.
  status: { key: null, kind: '', vars: {}, text: '' },
};

function make(tag, className, text) {
  const node = document.createElement(tag);
  if (className) {
    node.className = className;
  }
  if (text !== undefined) {
    node.textContent = text;
  }
  return node;
}

function setStatus(key, kind = '', vars = {}) {
  state.status = { key, kind, vars };
  renderStatus();
}

function renderStatus() {
  const node = $('status');
  const { key, kind, vars } = state.status;
  node.textContent = key ? t(key, vars) : '';
  node.className = `status ${kind}`.trim();
}

// Text that does not depend on the selected demo.
function applyStaticText() {
  document.documentElement.lang = getLang();
  for (const node of document.querySelectorAll('[data-i18n]')) {
    node.textContent = t(node.dataset.i18n);
  }
  $('subtitle').textContent = t('subtitle', { n: DEMOS.length });
  for (const button of document.querySelectorAll('[data-lang]')) {
    const active = button.dataset.lang === getLang();
    button.classList.toggle('active', active);
    button.setAttribute('aria-pressed', String(active));
  }
  renderStatus();
}

function renderHeader() {
  const connect = $('connect');
  connect.textContent = state.port ? t('changeBoard') : t('connectBoard');
  connect.disabled = !serialSupported() || state.flashing;
  $('port-status').textContent = state.port ? t('portSelected') : t('noPort');
}

function renderList() {
  const list = $('demo-list');
  list.replaceChildren();

  DEMOS.forEach((demo, index) => {
    const card = make('button', 'demo-card');
    card.type = 'button';
    card.classList.toggle('selected', demo.id === state.demo.id);
    card.addEventListener('click', () => selectDemo(demo));

    const head = make('div', 'demo-head');
    head.append(
      make('span', 'demo-index', String(index + 1).padStart(2, '0')),
      make('span', 'demo-title-small', pick(demo.title)),
    );

    const pins = make('div', 'chips');
    for (const pin of demo.pins) {
      pins.append(make('span', 'chip', pin));
    }

    card.append(head, make('p', 'demo-blurb', pick(demo.desc)), pins);
    list.append(card);
  });
}

function renderConnections() {
  const body = $('connections');
  body.replaceChildren();
  state.demo.connections.forEach((row, index) => {
    const tr = make('tr');
    tr.style.setProperty('--i', String(index));
    tr.append(make('td', 'conn-name', pick(row.name)), make('td', 'conn-pins', row.pins));
    body.append(tr);
  });
}

// Restarts a CSS animation by re-adding its class.
function replayEnter(id) {
  const node = $(id);
  node.classList.remove('enter');
  void node.offsetWidth;
  node.classList.add('enter');
}

function renderTime(time) {
  const scrub = $('scrub');
  if (document.activeElement !== scrub) {
    scrub.value = String(Math.round(time));
  }
  const total = state.demo.scenario.duration / 1000;
  $('time').textContent = `${(time / 1000).toFixed(1)} / ${total.toFixed(1)} s`;
}

function renderPlayButton() {
  $('toggle').textContent = state.player?.playing ? t('pause') : t('play');
}

function renderFlashButton() {
  const button = $('flash');
  button.disabled = !state.port || state.flashing || !serialSupported();
  button.textContent = state.flashing ? t('flashing') : t('flash');
}

function renderDemo() {
  const demo = state.demo;

  $('demo-title').textContent = `${String(DEMOS.indexOf(demo) + 1).padStart(2, '0')} · ${pick(demo.title)}`;
  $('demo-desc').textContent = pick(demo.desc);
  replayEnter('demo-title');
  replayEnter('demo-desc');

  state.player?.stop();
  const stage = new Stage($('stage'), demo, (part) => t(`partCaption.${part}`));

  const scrub = $('scrub');
  scrub.max = String(demo.scenario.duration);
  scrub.value = '0';

  state.player = createPlayer(demo.scenario, (frame, time) => {
    stage.render(frame);
    renderTime(time);
  });
  state.player.setSpeed(Number($('speed').value));
  state.player.start();

  renderConnections();
  renderPlayButton();
  renderFlashButton();
  renderList();
}

function selectDemo(demo) {
  if (state.flashing || demo.id === state.demo.id) {
    return;
  }
  state.demo = demo;
  renderDemo();
}

function appendLog(line) {
  const log = $('log');
  log.textContent += `${line}\n`;
  // Keep the log short enough to scroll.
  const lines = log.textContent.split('\n');
  if (lines.length > 200) {
    log.textContent = lines.slice(-200).join('\n');
  }
  log.scrollTop = log.scrollHeight;
}

function setProgress(fraction) {
  const bar = $('progress');
  bar.hidden = false;
  bar.firstElementChild.style.width = `${Math.round(fraction * 100)}%`;
}

async function onConnect() {
  try {
    state.port = await requestBoard();
    setStatus('selectedPort', 'ok');
  } catch (error) {
    // Cancelling the port picker is not an error worth showing.
    if (error?.name !== 'NotFoundError') {
      setStatus('connectFailed', 'error', { error: error?.message ?? String(error) });
    }
  }
  renderHeader();
  renderFlashButton();
}

async function onFlash() {
  if (!state.port || state.flashing) {
    return;
  }
  state.flashing = true;
  $('log').textContent = '';
  setProgress(0);
  renderHeader();
  renderFlashButton();
  setStatus('flashing');

  try {
    await flashDemo(state.port, state.demo.id, {
      onLog: appendLog,
      onProgress: setProgress,
    });
    setStatus('flashDone', 'ok');
  } catch (error) {
    if (error?.code === 'MISSING_FIRMWARE') {
      setStatus('firmwareMissing', 'error');
    } else {
      appendLog(String(error?.message ?? error));
      setStatus('flashFailed', 'error', { error: error?.message ?? String(error) });
    }
  } finally {
    state.flashing = false;
    $('progress').hidden = true;
    renderHeader();
    renderFlashButton();
  }
}

function onLanguage(lang) {
  setLang(lang);
  applyStaticText();
  renderHeader();
  renderDemo();
}

function wire() {
  $('connect').addEventListener('click', onConnect);
  $('flash').addEventListener('click', onFlash);

  $('toggle').addEventListener('click', () => {
    state.player.toggle();
    renderPlayButton();
  });
  $('again').addEventListener('click', () => {
    state.player.restart();
    renderPlayButton();
  });
  $('speed').addEventListener('change', (event) => {
    state.player.setSpeed(Number(event.target.value));
  });
  $('scrub').addEventListener('input', (event) => {
    state.player.seek(Number(event.target.value));
    renderPlayButton();
  });

  for (const button of document.querySelectorAll('[data-lang]')) {
    button.addEventListener('click', () => onLanguage(button.dataset.lang));
  }
}

function init() {
  applyStaticText();
  if (!serialSupported()) {
    const notice = $('unsupported');
    notice.textContent = t('unsupported');
    notice.hidden = false;
  }
  wire();
  renderHeader();
  renderList();
  renderDemo();
  if (!state.port) {
    setStatus('connectFirst');
  }
}

init();
