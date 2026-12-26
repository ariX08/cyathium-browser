import {loadTimeData} from 'chrome://resources/js/load_time_data.js';

const adBlocking = document.querySelector('#adBlocking');
const studyMode = document.querySelector('#studyMode');
const adState = document.querySelector('#adState');
const studyState = document.querySelector('#studyState');
const hostInput = document.querySelector('#hostInput');
const hostList = document.querySelector('#customHosts');
const blockedHostInput = document.querySelector('#blockedHostInput');
const blockedHostList = document.querySelector('#customBlockedHosts');

function updateState(input, state, enabled) {
  input.checked = enabled;
  state.textContent = enabled ? 'ON' : 'OFF';
  state.classList.toggle('quiet', !enabled);
}

updateState(adBlocking, adState, loadTimeData.getBoolean('adBlockingEnabled'));
updateState(studyMode, studyState, loadTimeData.getBoolean('studyModeEnabled'));

adBlocking.addEventListener('change', () => {
  updateState(adBlocking, adState, adBlocking.checked);
  chrome.send('setAdBlockingEnabled', [adBlocking.checked]);
});

studyMode.addEventListener('change', () => {
  updateState(studyMode, studyState, studyMode.checked);
  chrome.send('setStudyModeEnabled', [studyMode.checked]);
});

function renderHosts() {
  const hosts = loadTimeData.getString('studyModeHosts').split('\n').filter(Boolean);
  hostList.replaceChildren();
  for (const host of hosts) {
    const chip = document.createElement('span');
    chip.className = 'host-chip';
    const label = document.createElement('span');
    label.textContent = host;
    const remove = document.createElement('button');
    remove.type = 'button';
    remove.setAttribute('aria-label', 'Remove ' + host);
    remove.textContent = '×';
    remove.addEventListener('click', () => {
      chrome.send('removeStudyModeHost', [host]);
      window.setTimeout(() => window.location.reload(), 180);
    });
    chip.append(label, remove);
    hostList.append(chip);
  }
  if (hosts.length === 0) {
    const empty = document.createElement('span');
    empty.className = 'muted';
    empty.textContent = 'No custom hosts added yet.';
    hostList.append(empty);
  }
}

document.querySelector('#addHostForm').addEventListener('submit', event => {
  event.preventDefault();
  const host = hostInput.value.trim();
  if (!host) return;
  chrome.send('addStudyModeHost', [host]);
  window.setTimeout(() => window.location.reload(), 180);
});

function renderBlockedHosts() {
  const hosts = loadTimeData.getString('customBlockedHosts').split('\\n').filter(Boolean);
  blockedHostList.replaceChildren();
  for (const host of hosts) {
    const chip = document.createElement('span');
    chip.className = 'host-chip';
    const label = document.createElement('span');
    label.textContent = host;
    const remove = document.createElement('button');
    remove.type = 'button';
    remove.setAttribute('aria-label', 'Remove blocked domain ' + host);
    remove.textContent = '×';
    remove.addEventListener('click', () => {
      chrome.send('removeBlockedHost', [host]);
      window.setTimeout(() => window.location.reload(), 180);
    });
    chip.append(label, remove);
    blockedHostList.append(chip);
  }
  if (hosts.length === 0) {
    const empty = document.createElement('span');
    empty.className = 'muted';
    empty.textContent = 'No custom blocked domains yet.';
    blockedHostList.append(empty);
  }
}

document.querySelector('#addBlockedHostForm').addEventListener('submit', event => {
  event.preventDefault();
  const host = blockedHostInput.value.trim();
  if (!host) return;
  chrome.send('addBlockedHost', [host]);
  window.setTimeout(() => window.location.reload(), 180);
});

renderHosts();
renderBlockedHosts();
