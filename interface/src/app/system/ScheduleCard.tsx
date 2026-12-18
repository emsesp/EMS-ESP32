import {
  type ReactNode,
  useCallback,
  useContext,
  useEffect,
  useRef,
  useState
} from 'react';

import { readSwitchProgram, writeDeviceValue } from 'api/app';

import { Button, Dialog, IconButton, Listbox, toast } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import { ScheduleBar } from './ScheduleBar';
import { CircuitSwitch, Tile, type TileDrag } from './Tiles';
import { findItem, str } from './model';
import type { SysItem } from './model';
import {
  DAY_CODES,
  type DayCode,
  type SwitchDay,
  type SwitchPoint,
  findSwitchItem,
  isHcManual,
  isRc300Switchtime,
  isRc300Thermostat,
  modeLabel,
  todayCode,
  writePointCmd
} from './switchtime';

const LEVEL_MODES = ['off', 'eco', 'eco+', 'comfort', 'on'] as const;

export const hasSchedule = (items: readonly SysItem[], tag?: string): boolean => {
  // editor is RC300-only (writes 6-point day programs)
  if (tag) {
    const item = findSwitchItem(items, tag);
    return !!item && (isRc300Switchtime(item.dv.v) || isRc300Thermostat(items));
  }
  if (!isRc300Thermostat(items)) return false;
  for (let i = 1; i <= 4; i++) {
    if (findSwitchItem(items, `hc${i}`)) return true;
  }
  return items.some(
    (it) =>
      it.key.startsWith('thermostat:hc/switchtime') && isRc300Switchtime(it.dv.v)
  );
};

const firstHcTag = (items: readonly SysItem[]): string | undefined => {
  for (let i = 1; i <= 4; i++) {
    const tag = `hc${i}`;
    if (findSwitchItem(items, tag)) return tag;
  }
  return items.find((it) => it.key.startsWith('thermostat:hc/switchtime'))?.tag;
};

const hcNumOf = (tag: string | undefined): number | undefined => {
  if (!tag) return undefined;
  const m = /^hc(\d+)$/i.exec(tag);
  return m ? Number(m[1]) : undefined;
};

const samePoint = (
  a: SwitchPoint | undefined,
  b: SwitchPoint | undefined
): boolean =>
  !!a &&
  !!b &&
  a.minutes === b.minutes &&
  a.mode.toLowerCase() === b.mode.toLowerCase();

// Pack into slots 0..n-1. Compare/clear by raw slot number from the API so a
// mid-list gap on the thermostat is wiped (dense index alone left duplicates).
const changedSlots = (
  previous: readonly SwitchPoint[],
  sorted: readonly SwitchPoint[]
): number[] => {
  const prevBySlot = new Map<number, SwitchPoint>();
  for (const p of previous) {
    if (typeof p.no === 'number' && p.no >= 0 && p.no <= 5) {
      prevBySlot.set(p.no, p);
    }
  }
  const slots: number[] = [];
  for (let slot = 0; slot < 6; slot++) {
    const next = sorted[slot];
    const prev = prevBySlot.size > 0 ? prevBySlot.get(slot) : previous[slot];
    if (next && samePoint(next, prev)) continue;
    if (!next && !prev) continue;
    slots.push(slot);
  }
  return slots;
};

export const ScheduleCard = ({
  items,
  tag: tagProp,
  tags = [],
  onTag,
  to,
  onReload,
  pinned,
  drag
}: {
  items: readonly SysItem[];
  tag?: string | undefined;
  // the circuits to switch between (Home has one card for all)
  tags?: readonly string[];
  onTag?: ((tag: string) => void) | undefined;
  to?: string | undefined;
  onReload?: (() => Promise<void>) | undefined;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}) => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const canWrite = me.admin;
  const tag = tagProp ?? firstHcTag(items);
  const item = tag ? findSwitchItem(items, tag) : undefined;
  const modeAbsolute = /absolute|temperature/i.test(
    str(findItem(items, 'thermostat:hc/switchprogmode', tag)?.dv.v)
  );

  const [cache, setCache] = useState<Partial<Record<DayCode, SwitchDay>>>({});
  const [absolute, setAbsolute] = useState(modeAbsolute);
  const [rc300, setRc300] = useState(true); // firmware flag from /rest/switchProgram
  const [loading, setLoading] = useState(false);
  const [editDay, setEditDay] = useState<DayCode | null>(null);
  const [draft, setDraft] = useState<SwitchPoint[]>([]);
  const [saving, setSaving] = useState(false);
  const today = todayCode();
  const tagRef = useRef(tag);
  tagRef.current = tag;

  const dayName = (code: DayCode): string => {
    switch (code) {
      case 'mo':
        return LL.SYS_DAY_MO();
      case 'tu':
        return LL.SYS_DAY_TU();
      case 'we':
        return LL.SYS_DAY_WE();
      case 'th':
        return LL.SYS_DAY_TH();
      case 'fr':
        return LL.SYS_DAY_FR();
      case 'sa':
        return LL.SYS_DAY_SA();
      case 'su':
        return LL.SYS_DAY_SU();
    }
  };

  const loadWeek = useCallback(async () => {
    setLoading(true);
    try {
      const data = await readSwitchProgram(hcNumOf(tag));
      // switched to another circuit while this one loaded
      if (tagRef.current !== tag) return;
      if (typeof data.rc300 === 'boolean') setRc300(data.rc300);
      if (typeof data.absolute === 'boolean') setAbsolute(data.absolute);
      else setAbsolute(modeAbsolute);
      const next: Partial<Record<DayCode, SwitchDay>> = {};
      for (const d of data.days ?? []) {
        const code = d.day?.toLowerCase();
        if (!DAY_CODES.includes(code as DayCode)) continue;
        next[code as DayCode] = {
          day: code as DayCode,
          points: (d.points ?? []).map((p) => ({
            time: p.time,
            minutes: p.minutes,
            mode: p.mode,
            ...(typeof p.no === 'number' ? { no: p.no } : {})
          })),
          empty: !!d.empty
        };
      }
      setCache(next);
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    } finally {
      setLoading(false);
    }
  }, [tag, modeAbsolute]);

  // another circuit: don't show the days of the previous one while its own load
  useEffect(() => setCache({}), [tag]);

  // also reload when the thermostat publishes a new switchtime (MQTT / poll)
  const switchValue = item?.dv?.v;
  useEffect(() => {
    if (!item || !tag) return;
    void loadWeek();
  }, [item?.devId, tag, loadWeek, switchValue]);

  const openEdit = (day: DayCode) => {
    if (!canWrite || !rc300) return;
    setDraft(
      (cache[day]?.points ?? [])
        .slice()
        .sort((a, b) => a.minutes - b.minutes)
        .map((p) => ({ ...p }))
    );
    setEditDay(day);
  };

  const validateDraft = (points: SwitchPoint[]): string | null => {
    const seen = new Set<number>();
    for (const p of points) {
      if (!p.time || !/^\d{1,2}:\d{2}$/.test(p.time)) {
        return LL.SYS_SCHEDULE_INVALID();
      }
      if (
        !Number.isFinite(p.minutes) ||
        p.minutes < 0 ||
        p.minutes > 1440 ||
        p.minutes % 15 !== 0
      ) {
        return LL.SYS_SCHEDULE_INVALID();
      }
      if (seen.has(p.minutes)) return LL.SYS_SCHEDULE_INVALID();
      seen.add(p.minutes);
      if (!String(p.mode ?? '').trim()) return LL.SYS_SCHEDULE_INVALID();
    }
    return null;
  };

  const saveEdit = async () => {
    if (!item?.dv.c || !editDay || !canWrite || !rc300) return;
    const sorted = draft.slice().sort((a, b) => a.minutes - b.minutes);
    const invalid = validateDraft(sorted);
    if (invalid) {
      toast.error(invalid);
      return;
    }
    setSaving(true);
    try {
      for (const slot of changedSlots(cache[editDay]?.points ?? [], sorted)) {
        await writeDeviceValue({
          id: item.devId,
          c: item.dv.c,
          v: writePointCmd(editDay, slot, sorted[slot] ?? null)
        });
      }
      toast.success(LL.WRITE_CMD_SENT());
      setEditDay(null);
      await onReload?.();
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    } finally {
      setSaving(false);
      // always refresh - a mid-loop failure can leave the day half-written
      try {
        await loadWeek();
      } catch {
        /* loadWeek already toasts */
      }
    }
  };

  if (!item || !tag) return null;

  const changes = editDay
    ? changedSlots(
        cache[editDay]?.points ?? [],
        draft.slice().sort((a, b) => a.minutes - b.minutes)
      ).length
    : 0;

  return (
    <>
      <Tile
        icon="more_time"
        title={LL.SYS_SCHEDULE()}
        link={to ? { to, label: LL.SYS_HC(tag.slice(2)) } : undefined}
        sub={
          isHcManual(items, tag)
            ? `${LL.SYS_HC(tag.slice(2))} · ${LL.SYS_SCHEDULE_UNUSED()}`
            : LL.SYS_HC(tag.slice(2))
        }
        pinned={pinned}
        drag={drag}
      >
        {onTag && <CircuitSwitch tags={tags} value={tag} onChange={onTag} />}
        <div className="sys-sched-week">
          {DAY_CODES.map((code) => {
            const d = cache[code];
            const isToday = code === today;
            return (
              <button
                key={code}
                type="button"
                aria-label={LL.SYS_SCHEDULE_EDIT_DAY({
                  day: dayName(code),
                  circuit: LL.SYS_HC(tag.slice(2))
                })}
                className={`sys-sched-row${isToday ? ' today' : ''}`}
                onClick={() => openEdit(code)}
                disabled={(loading && !d) || !canWrite || !rc300}
              >
                <span className="day">{dayName(code)}</span>
                {d ? (
                  <ScheduleBar day={d} />
                ) : (
                  <span className="sys-sched-load">
                    {loading ? '…' : LL.SYS_SCHEDULE_LOAD()}
                  </span>
                )}
              </button>
            );
          })}
        </div>
        <p className="sys-energy-note">{LL.SYS_SCHEDULE_HINT()}</p>
      </Tile>

      <Dialog
        open={!!editDay}
        title={
          editDay ? `${LL.SYS_SCHEDULE()} · ${dayName(editDay)}` : LL.SYS_SCHEDULE()
        }
        onClose={() => setEditDay(null)}
        size="md"
        actions={
          <>
            <Button color="neutral" icon="cancel" onClick={() => setEditDay(null)}>
              {LL.CANCEL()}
            </Button>
            <Button
              icon="check"
              onClick={() => void saveEdit()}
              disabled={saving || !canWrite || changes === 0}
            >
              {LL.APPLY_CHANGES(changes)}
            </Button>
          </>
        }
      >
        {editDay && (
          <div className="sys-sched-edit">
            <ScheduleBar
              day={{ day: editDay, points: draft, empty: draft.length === 0 }}
              tall
              showLabels
            />
            {draft.map((p, i) => (
              <div key={i} className="sys-sched-point">
                <input
                  type="time"
                  className="input"
                  step={900}
                  value={p.time}
                  onChange={(e) => {
                    const time = e.currentTarget.value;
                    setDraft((prev) =>
                      prev.map((x, j) =>
                        j === i
                          ? {
                              ...x,
                              time,
                              minutes:
                                Number(time.slice(0, 2)) * 60 +
                                Number(time.slice(3, 5))
                            }
                          : x
                      )
                    );
                  }}
                />
                {absolute ? (
                  <input
                    type="number"
                    className="input"
                    min={5}
                    max={30}
                    step={0.5}
                    value={p.mode}
                    onChange={(e) => {
                      const mode = e.currentTarget.value;
                      setDraft((prev) =>
                        prev.map((x, j) => (j === i ? { ...x, mode } : x))
                      );
                    }}
                  />
                ) : (
                  <Listbox
                    hideLabel
                    fullWidth
                    label={LL.SYS_SEC_MODE()}
                    value={p.mode}
                    options={LEVEL_MODES.map((m) => ({
                      value: m,
                      label: modeLabel(m, LL)
                    }))}
                    onChange={(mode) =>
                      setDraft((prev) =>
                        prev.map((x, j) => (j === i ? { ...x, mode } : x))
                      )
                    }
                  />
                )}
                <IconButton
                  icon="delete"
                  label={LL.REMOVE()}
                  onClick={() => setDraft((prev) => prev.filter((_, j) => j !== i))}
                />
              </div>
            ))}
            {draft.length < 6 && (
              <Button
                icon="add"
                onClick={() =>
                  setDraft((prev) =>
                    [
                      ...prev,
                      {
                        time: '06:00',
                        minutes: 360,
                        mode: absolute ? '20.0' : 'comfort'
                      }
                    ].sort((a, b) => a.minutes - b.minutes)
                  )
                }
              >
                {LL.ADD(0)}
              </Button>
            )}
          </div>
        )}
      </Dialog>
    </>
  );
};
