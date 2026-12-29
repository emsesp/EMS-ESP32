import {
  type ReactNode,
  useCallback,
  useContext,
  useEffect,
  useRef,
  useState
} from 'react';

import { readSwitchProgram, writeDeviceValue } from 'api/app';

import {
  Button,
  Dialog,
  IconButton,
  Listbox,
  Segmented,
  toast
} from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import { ScheduleBar, ScheduleHours, SwitchTimes } from './ScheduleBar';
import { CircuitSwitch, Tile, type TileDrag } from './Tiles';
import { findItem, str } from './model';
import type { SysItem } from './model';
import {
  DAY_CODES,
  type DayCode,
  type SwitchDay,
  type SwitchPoint,
  type SwitchSlots,
  addPeriod,
  canAddPeriod,
  findSwitchItem,
  isHcManual,
  isRc300Switchtime,
  isRc300Thermostat,
  modeLabel,
  removePeriod,
  slotsAscend,
  slotsOf,
  todayCode,
  writeOrder,
  writePointCmd
} from './switchtime';
import { useBarCursor } from './useBarCursor';
import { useConfirmWrite } from './useConfirmWrite';

const LEVEL_MODES = ['off', 'eco', 'eco+', 'comfort', 'on'] as const;

export const hasSchedule = (items: readonly SysItem[], tag?: string): boolean => {
  // hot water and circulation: only with a program from the thermostat
  if (tag === 'dhw' || tag === 'circ') {
    const dhw = findSwitchItem(items, tag);
    return !!dhw && isRc300Switchtime(dhw.dv.v);
  }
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

// 1 = A, 2 = B
const progName = (n: number): string => (n === 2 ? 'B' : 'A');

const targetOf = (tag: string | undefined): 'dhw' | 'circ' | undefined =>
  tag === 'dhw' || tag === 'circ' ? tag : undefined;

interface ProgramMeta {
  active?: number;
  programs?: number;
  complete?: boolean;
  loaded?: number;
  own?: boolean;
}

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
  sorted: SwitchSlots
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
  const target = targetOf(tag);
  const modeAbsolute =
    !target &&
    /absolute|temperature/i.test(
      str(findItem(items, 'thermostat:hc/switchprogmode', tag)?.dv.v)
    );
  const { ask, dialog: confirmDialog } = useConfirmWrite();
  // A or B: the one picked here, else the one the thermostat follows. Only heating circuits have both
  const [pick, setPick] = useState<number | null>(null);
  const [meta, setMeta] = useState<ProgramMeta>({});
  const shown = target ? 1 : (pick ?? meta.active ?? 1);
  const programItem = target
    ? undefined
    : findItem(items, 'thermostat:hc/program', tag);
  const modeItem = target
    ? findItem(
        items,
        target === 'dhw' ? 'thermostat:dhw/mode' : 'thermostat:dhw/circmode'
      )
    : undefined;

  const [cache, setCache] = useState<Partial<Record<DayCode, SwitchDay>>>({});
  const [absolute, setAbsolute] = useState(modeAbsolute);
  const [rc300, setRc300] = useState(true); // firmware flag from /rest/switchProgram
  const [timesOnly, setTimesOnly] = useState(false); // fixed heating/setback pattern (CR50)
  const [loading, setLoading] = useState(false);
  const [editDay, setEditDay] = useState<DayCode | null>(null);
  const [draft, setDraft] = useState<SwitchPoint[]>([]);
  const [saving, setSaving] = useState(false);
  const today = todayCode();
  const { cursor, setCursor, on } = useBarCursor();
  const [pointed, setPointed] = useState<DayCode>(today);
  const tagRef = useRef(tag);
  tagRef.current = tag;
  const shownRef = useRef(shown);
  shownRef.current = shown;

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

  const loadWeek = useCallback(
    async (quiet = false) => {
      if (!quiet) setLoading(true);
      try {
        const wanted = target ? undefined : shown;
        const data = await readSwitchProgram(hcNumOf(tag), {
          ...(wanted !== undefined && pick !== null ? { program: wanted } : {}),
          ...(target ? { target } : {})
        });
        // switched to another circuit or program while this one loaded
        if (
          tagRef.current !== tag ||
          (!target && pick !== null && shownRef.current !== wanted)
        )
          return;
        setMeta({
          ...(typeof data.active === 'number' ? { active: data.active } : {}),
          ...(typeof data.programs === 'number' ? { programs: data.programs } : {}),
          ...(typeof data.complete === 'boolean' ? { complete: data.complete } : {}),
          ...(typeof data.loaded === 'number' ? { loaded: data.loaded } : {}),
          ...(typeof data.own === 'boolean' ? { own: data.own } : {})
        });
        if (typeof data.rc300 === 'boolean') setRc300(data.rc300);
        setTimesOnly(!!data.times_only);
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
        if (!quiet) toast.error(e instanceof Error ? e.message : String(e));
      } finally {
        if (!quiet) setLoading(false);
      }
    },
    [tag, target, shown, pick, modeAbsolute]
  );

  // another circuit: don't show the days of the previous one while its own load
  useEffect(() => {
    setCache({});
    setPick(null);
    setMeta({});
  }, [tag]);
  // the other program: same
  useEffect(() => setCache({}), [pick]);

  // there is no program B: back to the one in use
  useEffect(() => {
    if (meta.programs === 1) setPick(null);
  }, [meta.programs]);

  // the gateway reads the programs from the thermostat one after the other after a start: ask again until they are all here
  useEffect(() => {
    if (!item || meta.complete !== false) return;
    const t = setInterval(() => void loadWeek(true), 5000);
    return () => clearInterval(t);
  }, [item?.devId, meta.complete, loadWeek]);

  // hot water and circulation only follow their program in the mode "own program"; otherwise it is shown, not edited
  const editable =
    canWrite &&
    (rc300 || timesOnly) &&
    meta.complete !== false &&
    (!target || meta.own === true);

  // also reload when the thermostat publishes a new switchtime (MQTT / poll)
  const switchValue = item?.dv?.v;
  useEffect(() => {
    if (!item || !tag) return;
    void loadWeek();
  }, [item?.devId, tag, loadWeek, switchValue]);

  // also for a program that can't be edited: the dialog then only shows the times
  const openDay = (day: DayCode) => {
    setDraft(
      (cache[day]?.points ?? [])
        .slice()
        .sort((a, b) => a.minutes - b.minutes)
        .map((p) => ({ ...p }))
    );
    setEditDay(day);
    setCursor(null); // a tap opens the day, it doesn't stay chosen
  };

  // the day as it goes to the thermostat, by slot
  const slotsToWrite = (points: readonly SwitchPoint[]): SwitchSlots =>
    timesOnly
      ? slotsOf(points)
      : points.slice().sort((a, b) => a.minutes - b.minutes);

  const validateDraft = (points: readonly SwitchPoint[]): string | null => {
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
    if (timesOnly && !slotsAscend(slotsOf(points))) return LL.SYS_SCHEDULE_INVALID();
    return null;
  };

  const saveEdit = async () => {
    if (!item?.dv.c || !editDay || !editable) return;
    const previous = cache[editDay]?.points ?? [];
    const next = slotsToWrite(draft);
    const invalid = validateDraft(draft);
    if (invalid) {
      toast.error(invalid);
      return;
    }
    setSaving(true);
    try {
      const changed = changedSlots(previous, next);
      for (const slot of timesOnly
        ? writeOrder(changed, slotsOf(previous), next)
        : changed) {
        await writeDeviceValue({
          id: item.devId,
          c: item.dv.c,
          v: writePointCmd(
            editDay,
            slot,
            next[slot] ?? null,
            target ? undefined : shown
          )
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

  const tagLabel = (t: string): string =>
    t === 'dhw'
      ? LL.SYS_DHW()
      : t === 'circ'
        ? LL.SYS_SCHEDULE_CIRC()
        : LL.SYS_HC(t.slice(2));

  // make the program that is shown the one the thermostat follows
  const activate = () => {
    if (!programItem?.dv.c || !canWrite) return;
    const idx = shown - 1;
    const send = async () => {
      try {
        await writeDeviceValue({
          id: programItem.devId,
          c: programItem.dv.c as string,
          v: programItem.dv.l?.[idx] ?? idx
        });
        toast.success(LL.WRITE_CMD_SENT());
        await onReload?.();
        await loadWeek(true);
      } catch (e) {
        toast.error(e instanceof Error ? e.message : String(e));
      }
    };
    ask({
      item: programItem,
      from: progName(meta.active ?? 1),
      to: progName(shown),
      send
    });
  };

  // only for the program that is running now
  const now = new Date();
  const nowMinutes =
    shown === (meta.active ?? 1) && meta.own !== false && !isHcManual(items, tag)
      ? now.getHours() * 60 + now.getMinutes()
      : undefined;

  // the part pointed at on any day, else the running one
  const atDay = cursor === null ? today : pointed;
  const at = cursor ?? nowMinutes ?? null;

  const changes = editDay
    ? changedSlots(cache[editDay]?.points ?? [], slotsToWrite(draft)).length
    : 0;

  return (
    <>
      <Tile
        icon="more_time"
        title={LL.SYS_SCHEDULE()}
        link={to ? { to, label: tagLabel(tag) } : undefined}
        sub={
          isHcManual(items, tag)
            ? `${tagLabel(tag)} · ${LL.SYS_SCHEDULE_UNUSED()}`
            : tagLabel(tag)
        }
        pinned={pinned}
        drag={drag}
      >
        {onTag && <CircuitSwitch short tags={tags} value={tag} onChange={onTag} />}
        {!target && meta.programs !== 1 && (
          <div className="sys-hc-switch">
            <Segmented
              hideLabel
              fullWidth
              label={LL.SYS_SCHEDULE_PROGRAM()}
              options={[1, 2].map((n) => ({
                value: String(n),
                label:
                  meta.active === n
                    ? `${LL.SYS_SCHEDULE_PROGRAM_N({ name: progName(n) })} · ${LL.SYS_SCHEDULE_ACTIVE()}`
                    : LL.SYS_SCHEDULE_PROGRAM_N({ name: progName(n) })
              }))}
              value={String(shown)}
              onChange={(v) => setPick(Number(v))}
            />
          </div>
        )}
        {!target &&
          meta.active !== undefined &&
          shown !== meta.active &&
          programItem &&
          canWrite && (
            <>
              <p className="sys-energy-note">
                {LL.SYS_SCHEDULE_NOT_ACTIVE({ name: progName(shown) })}
              </p>
              <Button icon="check" onClick={activate}>
                {LL.SYS_SCHEDULE_ACTIVATE({ name: progName(shown) })}
              </Button>
            </>
          )}
        {target && meta.own === false && (
          <p className="sys-energy-note">
            {LL.SYS_SCHEDULE_FOREIGN({ mode: str(modeItem?.dv.v) || '-' })}
          </p>
        )}
        {meta.complete === false && (
          <p className="sys-energy-note">
            {LL.SYS_SCHEDULE_LOADING({ done: meta.loaded ?? 0 })}
          </p>
        )}
        <div className="sys-sched-week">
          {DAY_CODES.map((code) => {
            const d = cache[code];
            const isToday = code === today;
            return (
              <button
                key={code}
                type="button"
                aria-label={
                  editable
                    ? LL.SYS_SCHEDULE_EDIT_DAY({
                        day: dayName(code),
                        circuit: tagLabel(tag)
                      })
                    : `${dayName(code)}, ${tagLabel(tag)}`
                }
                className={`sys-sched-row${isToday ? ' today' : ''}`}
                onPointerMove={() => setPointed(code)}
                onPointerDown={() => setPointed(code)}
                onClick={() => openDay(code)}
                disabled={!d || meta.complete === false}
              >
                <span className="day">{dayName(code)}</span>
                {d ? (
                  <ScheduleBar
                    day={d}
                    nowMinutes={isToday ? nowMinutes : undefined}
                    at={code === atDay ? at : null}
                    on={on(1440)}
                  />
                ) : (
                  <span className="sys-sched-load">
                    {loading ? '…' : LL.SYS_SCHEDULE_LOAD()}
                  </span>
                )}
              </button>
            );
          })}
          <ScheduleHours />
        </div>
        <SwitchTimes day={cache[atDay]} at={at} name={dayName(atDay)} />
        <p className="sys-energy-note">
          {editable ? LL.SYS_SCHEDULE_HINT() : LL.SYS_SCHEDULE_HINT_VIEW()}
        </p>
      </Tile>

      {confirmDialog}
      <Dialog
        open={!!editDay}
        title={
          editDay
            ? `${LL.SYS_SCHEDULE()} · ${target ? tagLabel(tag) : LL.SYS_SCHEDULE_PROGRAM_N({ name: progName(shown) })} · ${dayName(editDay)}`
            : LL.SYS_SCHEDULE()
        }
        onClose={() => setEditDay(null)}
        size="md"
        actions={
          <>
            <Button
              color="neutral"
              icon={editable ? 'cancel' : 'close'}
              onClick={() => setEditDay(null)}
            >
              {editable ? LL.CANCEL() : LL.CLOSE()}
            </Button>
            {editable && (
              <Button
                icon="check"
                onClick={() => void saveEdit()}
                disabled={saving || changes === 0}
              >
                {LL.APPLY_CHANGES(changes)}
              </Button>
            )}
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
            {!editable &&
              draft.map((p) => (
                <div key={p.minutes} className="sys-sched-point">
                  <span>{p.time}</span>
                  <span>{absolute ? `${p.mode} °C` : modeLabel(p.mode, LL)}</span>
                </div>
              ))}
            {editable &&
              draft.map((p, i) => (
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
                  {timesOnly ? (
                    <span>{modeLabel(p.mode, LL)}</span>
                  ) : absolute ? (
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
                  {/* fixed pattern: a heating period goes with its setback */}
                  {(!timesOnly || (p.no ?? 0) % 2 === 0) && (
                    <IconButton
                      icon="delete"
                      label={LL.REMOVE()}
                      onClick={() =>
                        setDraft((prev) =>
                          timesOnly
                            ? removePeriod(prev, p.no ?? 0)
                            : prev.filter((_, j) => j !== i)
                        )
                      }
                    />
                  )}
                </div>
              ))}
            {editable && (timesOnly ? canAddPeriod(draft) : draft.length < 6) && (
              <Button
                icon="add"
                onClick={() =>
                  setDraft((prev) =>
                    timesOnly
                      ? addPeriod(prev)
                      : [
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
