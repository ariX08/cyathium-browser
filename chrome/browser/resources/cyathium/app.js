import {loadTimeData} from 'chrome://resources/js/load_time_data.js';

const adBlocking = document.querySelector('#adBlocking');
const studyMode = document.querySelector('#studyMode');
const adState = document.querySelector('#adState');
const studyState = document.querySelector('#studyState');
const hostInput = document.querySelector('#hostInput');
const hostList = document.querySelector('#customHosts');
const blockedHostInput = document.querySelector('#blockedHostInput');
const blockedHostList = document.querySelector('#customBlockedHosts');
const filterRulesInput = document.querySelector('#filterRules');
const filterRuleCount = document.querySelector('#filterRuleCount');
const cosmeticRulesInput = document.querySelector('#cosmeticRules');
const cosmeticRuleCount = document.querySelector('#cosmeticRuleCount');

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
  const hosts = loadTimeData.getString('customBlockedHosts').split('\n').filter(Boolean);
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

function loadFilterRules() {
  const rules = loadTimeData.getString('customFilterRules');
  filterRulesInput.value = rules;
  const count = rules.split('\n').filter(line => line.trim() && !line.trim().startsWith('!')).length;
  filterRuleCount.textContent = count + ' custom rule' + (count === 1 ? '' : 's');
}

document.querySelector('#saveFilterRules').addEventListener('click', () => {
  const lines = filterRulesInput.value.split('\n').map(line => line.trim())
      .filter(line => line && !line.startsWith('!'));
  if (lines.length > 5000 || lines.some(line => line.length > 4096)) {
    filterRuleCount.textContent = 'Limit: 5,000 rules, 4,096 characters each.';
    return;
  }
  chrome.send('setCustomFilterRules', [lines.join('\n')]);
  filterRuleCount.textContent = 'Saved. Rules apply to new requests.';
});

renderHosts();
renderBlockedHosts();
loadFilterRules();

function loadCosmeticRules() {
  const rules = loadTimeData.getString('customCosmeticRules');
  cosmeticRulesInput.value = rules;
  const count = rules.split('\n').filter(line => line.trim() && !line.trim().startsWith('!')).length;
  cosmeticRuleCount.textContent = count + ' CSS rule' + (count === 1 ? '' : 's');
}

document.querySelector('#saveCosmeticRules').addEventListener('click', () => {
  const lines = cosmeticRulesInput.value.split('\n').map(line => line.trim())
      .filter(line => line && !line.startsWith('!'));
  if (lines.length > 5000 || lines.some(line => line.length > 1536)) {
    cosmeticRuleCount.textContent = 'Limit: 5,000 rules, 1,536 characters each.';
    return;
  }
  chrome.send('setCustomCosmeticRules', [lines.join('\n')]);
  cosmeticRuleCount.textContent = 'Saved. CSS rules apply on page navigation.';
});

loadCosmeticRules();

const hasSiteContext = loadTimeData.getBoolean('hasSiteContext');
const siteHost = loadTimeData.getString('siteHost');
if (hasSiteContext && siteHost) {
  const siteControls = document.querySelector('#siteControls');
  siteControls.hidden = false;
  document.querySelector('#siteControlTitle').textContent =
      'Protection for ' + siteHost;
  document.querySelector('#siteNetworkBlocked').textContent =
      loadTimeData.getInteger('siteNetworkBlocked').toLocaleString();
  document.querySelector('#siteStudyModeBlocked').textContent =
      loadTimeData.getInteger('siteStudyModeBlocked').toLocaleString();
  document.querySelector('#siteCosmeticRulesApplied').textContent =
      loadTimeData.getInteger('siteCosmeticRulesApplied').toLocaleString();
  const siteProtection = document.querySelector('#siteProtection');
  siteProtection.checked =
      loadTimeData.getBoolean('siteProtectionEnabled');
  siteProtection.addEventListener('change', () => {
    chrome.send('setSiteProtection', [siteHost, siteProtection.checked]);
  });
}
