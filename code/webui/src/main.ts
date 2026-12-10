import './style.css';
import { fetchInfo, type BoardInfo } from './api';
import { fmtUptime } from './format';

const root = document.getElementById('app')!;

function render(info: BoardInfo | null, error?: string): void {
  const rows: [string, string][] = info
    ? [
        ['Board', info.board],
        ['SoC / module', info.soc],
        ['Flash', `${info.flash_mb} MB`],
        ['Firmware', info.firmware],
        ['Zephyr', info.zephyr],
        ['Built', info.built],
        ['Uptime', fmtUptime(info.uptime_s)],
        ['Wi-Fi network', info.ssid],
        ['Address', info.ip],
        ['Valves', String(info.valves)],
      ]
    : [];
  root.innerHTML = `
    <header><h1>Sprinkler controller</h1>
      <span class="badge ${info ? 'ok' : 'err'}">${info ? 'online' : 'offline'}</span></header>
    ${error ? `<p class="error">Cannot reach the board: ${error}</p>` : ''}
    <table>${rows.map(([k, v]) => `<tr><th>${k}</th><td>${v}</td></tr>`).join('')}</table>
    <p class="hint">Bring-up page. Valve control comes with a later firmware step.</p>`;
}

async function refresh(): Promise<void> {
  try {
    render(await fetchInfo());
  } catch (e) {
    render(null, (e as Error).message);
  }
}

void refresh();
setInterval(refresh, 5000);
