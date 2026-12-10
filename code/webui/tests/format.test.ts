import { describe, expect, it } from 'vitest';
import { fmtUptime } from '../src/format';

describe('fmtUptime', () => {
  it('formats seconds, minutes and hours', () => {
    expect(fmtUptime(0)).toBe('0h 0m 0s');
    expect(fmtUptime(59)).toBe('0h 0m 59s');
    expect(fmtUptime(754)).toBe('0h 12m 34s');
    expect(fmtUptime(3600)).toBe('1h 0m 0s');
    expect(fmtUptime(90061)).toBe('25h 1m 1s');
  });
});
