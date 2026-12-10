import { readFileSync } from 'node:fs';
import { afterEach, describe, expect, it, vi } from 'vitest';
import { fetchInfo, type BoardInfo } from '../src/api';

const fixture = JSON.parse(readFileSync(new URL('./fixtures/info.json', import.meta.url), 'utf8'));
const schema = JSON.parse(
  readFileSync(new URL('../../../docs/api/info.schema.json', import.meta.url), 'utf8'),
);

afterEach(() => vi.unstubAllGlobals());

describe('fetchInfo', () => {
  it('returns the parsed JSON and asks for /api/info without caching', async () => {
    const fetchMock = vi.fn().mockResolvedValue({ ok: true, json: async () => fixture });
    vi.stubGlobal('fetch', fetchMock);
    const info: BoardInfo = await fetchInfo();
    expect(info.ssid).toBe('sprinkler');
    expect(fetchMock).toHaveBeenCalledWith('/api/info', { cache: 'no-store' });
  });

  it('throws on a non-200 answer', async () => {
    vi.stubGlobal('fetch', vi.fn().mockResolvedValue({ ok: false, status: 503 }));
    await expect(fetchInfo()).rejects.toThrow('HTTP 503');
  });
});

describe('contract with the firmware (docs/api/info.schema.json)', () => {
  it('the fixture has exactly the schema keys with the right types', () => {
    expect(Object.keys(fixture).sort()).toEqual([...schema.required].sort());
    for (const [key, def] of Object.entries<{ type: string }>(schema.properties)) {
      const t = def.type === 'integer' ? 'number' : def.type;
      expect(typeof fixture[key], key).toBe(t);
    }
  });

  it('BoardInfo (TypeScript) has no key the schema lacks', () => {
    // compile-time: a fixture that does not satisfy BoardInfo fails `npm run typecheck`
    const typed: BoardInfo = fixture;
    expect(Object.keys(typed).sort()).toEqual(Object.keys(schema.properties).sort());
  });
});
