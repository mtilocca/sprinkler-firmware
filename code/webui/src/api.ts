export interface BoardInfo {
  board: string;
  soc: string;
  flash_mb: number;
  firmware: string;
  zephyr: string;
  built: string;
  uptime_s: number;
  ssid: string;
  ip: string;
  valves: number;
}

export async function fetchInfo(): Promise<BoardInfo> {
  const res = await fetch('/api/info', { cache: 'no-store' });
  if (!res.ok) throw new Error(`HTTP ${res.status}`);
  return (await res.json()) as BoardInfo;
}
