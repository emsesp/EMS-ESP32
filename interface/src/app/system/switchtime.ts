// Parser for thermostat switch-program strings (RC300/UI800 and RC35).
// RC300 shows one day: "mo 06:00 comfort, 08:00 eco" or compact "mo 06:00c 08:00e".
// RC35 shows one point: "00 mo 05:50 on". Write back with "mo 1 18:00 eco" / "mo 1 not_set".
import { DeviceValueUOM } from '../main/types';
import { type SysItem, findItem, str } from './model';

export const DAY_CODES = ['mo', 'tu', 'we', 'th', 'fr', 'sa', 'su'] as const;
export type DayCode = (typeof DAY_CODES)[number];

export interface SwitchPoint {
  minutes: number; // 0–1440
  time: string; // HH:MM
  mode: string; // off | eco | eco+ | comfort | on | temperature
  /** Raw RC300 slot 0–5 from /rest/switchProgram (gaps possible). */
  no?: number;
}

export interface SwitchDay {
  day: DayCode | null;
  points: SwitchPoint[];
  empty: boolean;
  // RC35 exposes a single slot index; undefined for RC300 day lists
  index?: number;
}

const DAY_SET = new Set<string>(DAY_CODES);

const MODE_ABBR: Record<string, string> = {
  o: 'off',
  e: 'eco',
  '+': 'eco+',
  c: 'comfort',
  n: 'on'
};

export const minutesOf = (hhmm: string): number | undefined => {
  const m = /^(\d{1,2}):(\d{2})$/.exec(hhmm);
  if (!m) return undefined;
  const h = Number(m[1]);
  const min = Number(m[2]);
  if (h > 24 || min > 59 || (h === 24 && min !== 0)) return undefined;
  return h * 60 + min;
};

export const formatTime = (minutes: number): string => {
  const m = ((minutes % 1440) + 1440) % 1440;
  const h = Math.floor(m / 60);
  const mm = m % 60;
  return `${String(h).padStart(2, '0')}:${String(mm).padStart(2, '0')}`;
};

export const todayCode = (now = new Date()): DayCode =>
  DAY_CODES[(now.getDay() + 6) % 7]!; // JS Sunday=0 → su last

export const parseSwitchDay = (raw: unknown): SwitchDay | null => {
  const s = str(raw).trim().replace(/\s+/g, ' ');
  if (!s) return null;

  // RC35: "00 mo 05:50 on"
  const rc35 = /^(\d{2})\s+([a-z]{2})\s+(\d{1,2}:\d{2})\s+(\S+)$/i.exec(s);
  if (rc35) {
    const day = rc35[2]!.toLowerCase();
    const minutes = minutesOf(rc35[3]!);
    if (!DAY_SET.has(day) || minutes === undefined) return null;
    return {
      day: day as DayCode,
      index: Number(rc35[1]),
      empty: false,
      points: [{ minutes, time: formatTime(minutes), mode: rc35[4]!.toLowerCase() }]
    };
  }

  const parts = s.split(' ');
  const dayTok = parts[0]?.toLowerCase() ?? '';
  if (!DAY_SET.has(dayTok)) return null;
  const day = dayTok as DayCode;
  if (parts.length === 2 && /^not_set$/i.test(parts[1]!)) {
    return { day, points: [], empty: true };
  }

  const rest = s.slice(dayTok.length).trim();
  if (!rest) return { day, points: [], empty: true };

  // full: "06:00 comfort, 08:00 eco" or compact: "06:00c 08:00e" / absolute "06:00=21.5"
  const points: SwitchPoint[] = [];
  const tokens = rest.split(/,\s*|\s+/).filter(Boolean);
  for (let i = 0; i < tokens.length; i++) {
    const tok = tokens[i]!;
    const absCompact = /^(\d{1,2}:\d{2})=(\d+(?:\.\d)?)$/.exec(tok);
    if (absCompact) {
      const minutes = minutesOf(absCompact[1]!);
      if (minutes === undefined) continue;
      points.push({ minutes, time: formatTime(minutes), mode: absCompact[2]! });
      continue;
    }
    const compact = /^(\d{1,2}:\d{2})([oe+cn])$/i.exec(tok);
    if (compact) {
      const minutes = minutesOf(compact[1]!);
      if (minutes === undefined) continue;
      const mode = MODE_ABBR[compact[2]!.toLowerCase()] ?? compact[2]!;
      points.push({ minutes, time: formatTime(minutes), mode });
      continue;
    }
    const minutes = minutesOf(tok);
    if (minutes === undefined) continue;
    const modeTok = tokens[i + 1];
    if (!modeTok || minutesOf(modeTok) !== undefined) continue;
    i++;
    points.push({
      minutes,
      time: formatTime(minutes),
      mode: modeTok.toLowerCase()
    });
  }

  points.sort((a, b) => a.minutes - b.minutes);
  return { day, points, empty: points.length === 0 };
};

// expand points into segments covering 0–24 h (mode until next point)
export interface SwitchSegment {
  start: number;
  end: number;
  mode: string;
}

export const segmentsOf = (day: SwitchDay): SwitchSegment[] => {
  if (day.points.length === 0) return [];
  const segs: SwitchSegment[] = [];
  for (let i = 0; i < day.points.length; i++) {
    const p = day.points[i]!;
    const end = day.points[i + 1]?.minutes ?? 1440;
    if (end > p.minutes) segs.push({ start: p.minutes, end, mode: p.mode });
  }
  // wrap from midnight to first point using the last mode of the day
  const first = day.points[0]!;
  if (first.minutes > 0) {
    const last = day.points[day.points.length - 1]!;
    segs.unshift({ start: 0, end: first.minutes, mode: last.mode });
  }
  return segs;
};

export const isAt = (s: SwitchSegment, minute: number): boolean =>
  minute >= s.start && minute < s.end;

export const segmentAt = (
  day: SwitchDay,
  minute: number
): SwitchSegment | undefined => segmentsOf(day).find((s) => isAt(s, minute));

export const nextPoint = (
  day: SwitchDay,
  nowMinutes: number
): SwitchPoint | undefined => day.points.find((p) => p.minutes > nowMinutes);

export interface ModeStyle {
  background: string;
  color: string;
}

// keep clear of the status colours (primary, warning): the starts card next to it uses them for
// compressor and short cycling. White text on these light fills is unreadable
const DARK_TEXT = 'rgba(0, 0, 0, 0.87)';
const OFF: ModeStyle = { background: 'var(--off)', color: 'var(--text)' };
const COOL: ModeStyle = { background: '#81c784', color: DARK_TEXT };
const WARM: ModeStyle = { background: '#9fa8da', color: DARK_TEXT };
// hot water and circulation: the hot water colour of the Starts and Energy cards
const ON: ModeStyle = { background: '#4fc3f7', color: DARK_TEXT };
const OTHER: ModeStyle = { background: '#b0bec5', color: DARK_TEXT };

export const modeStyle = (mode: string): ModeStyle => {
  const m = mode.toLowerCase();
  if (m === 'off' || m === 'nofrost') return OFF;
  if (m === 'eco' || m === 'eco+') return COOL;
  if (m === 'on') return ON;
  if (m === 'comfort' || m === 'heat') return WARM;
  // absolute temperature: below 18 °C counts as lowered (eco), warmer as comfort
  const n = Number(m);
  if (Number.isFinite(n)) {
    return n < 18 ? COOL : WARM;
  }
  return OTHER;
};

/** Translate a switch-program mode for display (keep absolute temps as-is). */
export const modeLabel = (
  mode: string,
  t: {
    OFF: () => string;
    ON: () => string;
    SYS_SCHED_MODE_ECO: () => string;
    SYS_SCHED_MODE_ECOPLUS: () => string;
    SYS_SCHED_MODE_COMFORT: () => string;
  }
): string => {
  const m = mode.toLowerCase();
  if (m === 'off' || m === 'nofrost') return t.OFF();
  if (m === 'on' || m === 'heat') return t.ON();
  if (m === 'eco') return t.SYS_SCHED_MODE_ECO();
  if (m === 'eco+' || m === 'ecoplus') return t.SYS_SCHED_MODE_ECOPLUS();
  if (m === 'comfort') return t.SYS_SCHED_MODE_COMFORT();
  return mode;
};

// with a program (1 = A, 2 = B) the point goes to that program, also when the thermostat is not following it
export const writePointCmd = (
  day: DayCode,
  index: number,
  point: SwitchPoint | null,
  program?: number
): string => {
  if (program === undefined) {
    return point
      ? `${day} ${index} ${point.time} ${point.mode}`
      : `${day} ${index} not_set`;
  }
  return JSON.stringify(
    point
      ? { day, no: index, time: point.time, mode: point.mode, program }
      : { day, no: index, mode: 'not_set', program }
  );
};

// A thermostat with a fixed pattern (CR50): slots 0/1, 2/3 and 4/5 are the start of heating and of setback,
// so a point stays in its slot and the times of a day must go up.
export type SwitchSlots = readonly (SwitchPoint | undefined)[];

export const slotsOf = (points: readonly SwitchPoint[]): SwitchSlots =>
  Array.from({ length: 6 }, (_, no) => points.find((p) => p.no === no));

export const slotsAscend = (slots: SwitchSlots): boolean => {
  const minutes = slots.flatMap((p) => (p ? [p.minutes] : []));
  return minutes.every((m, i) => i === 0 || m > minutes[i - 1]!);
};

// the later periods move up, so no slots stay unused in between
export const removePeriod = (
  points: readonly SwitchPoint[],
  no: number
): SwitchPoint[] => {
  const first = no - (no % 2);
  return points
    .filter((p) => p.no !== first && p.no !== first + 1)
    .map((p) => (p.no! > first ? { ...p, no: p.no! - 2 } : p));
};

export const canAddPeriod = (points: readonly SwitchPoint[]): boolean =>
  points.every((p) => p.no! < 4);

export const addPeriod = (points: readonly SwitchPoint[]): SwitchPoint[] => {
  const last = points.at(-1);
  const no = last ? last.no! - (last.no! % 2) + 2 : 0;
  const start = last ? Math.min(last.minutes + 60, 1410) : 360;
  const end = last ? Math.min(last.minutes + 120, 1425) : 1320;
  return [
    ...points,
    { no, minutes: start, time: formatTime(start), mode: 'comfort' },
    { no: no + 1, minutes: end, time: formatTime(end), mode: 'eco' }
  ];
};

// The slots are written one by one. Points that move later go first, last one first, then the ones that move
// earlier: the times on the thermostat go up after every single write.
export const writeOrder = (
  changed: readonly number[],
  prev: SwitchSlots,
  next: SwitchSlots
): number[] => {
  const at = (p: SwitchPoint | undefined) => p?.minutes ?? Infinity;
  const later = changed.filter((s) => at(next[s]) > at(prev[s]));
  return [...later.reverse(), ...changed.filter((s) => !later.includes(s))];
};

export const findSwitchItem = (
  items: readonly SysItem[],
  tag: string
): SysItem | undefined => {
  // hot water and the circulation pump have a program of their own
  if (tag === 'dhw') return items.find((i) => i.key === 'thermostat:dhw/switchtime');
  if (tag === 'circ')
    return items.find((i) => i.key === 'thermostat:dhw/circswitchtime');
  const keys = [
    'thermostat:hc/switchtime',
    'thermostat:hc/switchtime1',
    'thermostat:hc/switchtime2'
  ];
  for (const key of keys) {
    const item = items.find((i) => i.key === key && i.tag === tag);
    if (item && str(item.dv.v).trim()) return item;
  }
  return undefined;
};

/** RC35 shows one point as "00 mo 05:50 on"; RC300 shows a day list starting with the day code. */
export const isRc300Switchtime = (raw: unknown): boolean => {
  const s = str(raw).trim();
  if (!s) return false;
  if (/^\d{2}\s+[a-z]{2}\s+/i.test(s)) return false;
  return DAY_SET.has(s.slice(0, 2).toLowerCase());
};

/**
 * Fallback name match only - prefer /rest/switchProgram `rc300` or a circuit's
 * tempautotemp min < 0 / RC300-shaped switchtime. Includes CW400/CW800/CR400 etc.
 */
const RC300_NAME =
  /rc300|rc310|rc311|ui800|bc400|cw400|cw800|cr400|cr120|hmc310|r3000|regoplunge|nexus|sense\s*ii|hpc410/i;

/**
 * tempautotemp of an RC300: its minimum -1 °C stops the override. In °F the firmware sends that as 30.
 * RC20/RC30/RC35 have min 0 (32 in °F).
 */
export const canStopAutoTemp = (item: SysItem | undefined): boolean => {
  const min = Number(item?.dv.m);
  return min < 0 || (min === 30 && item?.dv.u === DeviceValueUOM.FAHRENHEIT);
};

export const isRc300Thermostat = (items: readonly SysItem[]): boolean => {
  // any circuit already exposing an RC300-shaped switchtime string (per-value, not global)
  if (
    items.some(
      (i) =>
        i.key.startsWith('thermostat:hc/switchtime') && isRc300Switchtime(i.dv.v)
    )
  ) {
    return true;
  }
  if (
    items.some(
      (i) => i.key.startsWith('thermostat:hc/tempautotemp') && canStopAutoTemp(i)
    )
  ) {
    return true;
  }
  const t = items.find((i) => i.devType === 'thermostat');
  return !!(t && RC300_NAME.test(t.devName));
};

/**
 * RC300-family circuit in manual (or off), so its time program isn't used. The mode options are
 * translated, but on these thermostats auto is always the last one (manual|auto, off|manual|auto).
 */
export const isHcManual = (items: readonly SysItem[], tag: string): boolean => {
  const mode = findItem(items, 'thermostat:hc/mode', tag);
  const opts = mode?.dv.l;
  if (!mode || !opts || opts.length < 2 || !isRc300Thermostat(items)) return false;
  const v = str(mode.dv.v);
  return v !== '' && v !== opts[opts.length - 1];
};
