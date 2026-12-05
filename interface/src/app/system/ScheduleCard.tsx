import { type ReactNode, useCallback, useEffect, useMemo, useState } from 'react';

import { writeDeviceValue } from 'api/app';

import { Button, Dialog, Listbox, toast } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import { ScheduleBar } from './ScheduleBar';
import { Tile, type TileDrag } from './Tiles';
import { findItem, str } from './model';
import type { SysItem } from './model';
import {
  DAY_CODES,
  type DayCode,
  type SwitchDay,
  type SwitchPoint,
  findSwitchItem,
  parseSwitchDay,
  todayCode,
  writePointCmd
} from './switchtime';

const LEVEL_MODES = ['off', 'eco', 'eco+', 'comfort', 'on'];

export const hasSchedule = (items: readonly SysItem[], tag?: string): boolean => {
  if (tag) return !!findSwitchItem(items, tag);
  return items.some((it) => it.key.startsWith('thermostat:hc/switchtime'));
};

const firstHcTag = (items: readonly SysItem[]): string | undefined => {
  for (let i = 1; i <= 4; i++) {
    const tag = `hc${i}`;
    if (findSwitchItem(items, tag)) return tag;
  }
  return items.find((it) => it.key.startsWith('thermostat:hc/switchtime'))?.tag;
};

export const ScheduleCard = ({
  items,
  tag: tagProp,
  to,
  onReload,
  pinned,
  drag
}: {
  items: readonly SysItem[];
  tag?: string | undefined;
  to?: string | undefined;
  onReload?: (() => Promise<void>) | undefined;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}) => {
  const { LL } = useI18nContext();
  const tag = tagProp ?? firstHcTag(items);
  const item = tag ? findSwitchItem(items, tag) : undefined;
  const absolute =
    /absolute|temperature/i.test(
      str(findItem(items, 'thermostat:hc/switchprogmode', tag)?.dv.v)
    ) || /\d+\.\d/.test(str(item?.dv.v));

  const [cache, setCache] = useState<Partial<Record<DayCode, SwitchDay>>>({});
  const [loadingDay, setLoadingDay] = useState<DayCode | null>(null);
  const [editDay, setEditDay] = useState<DayCode | null>(null);
  const [draft, setDraft] = useState<SwitchPoint[]>([]);
  const [saving, setSaving] = useState(false);

  const today = todayCode();
  const parsed = useMemo(() => parseSwitchDay(item?.dv.v), [item?.dv.v]);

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

  useEffect(() => {
    if (!parsed?.day) return;
    setCache((prev) => ({ ...prev, [parsed.day!]: parsed }));
  }, [parsed]);

  const loadDay = useCallback(
    async (day: DayCode) => {
      if (!item?.dv.c) return;
      setLoadingDay(day);
      try {
        await writeDeviceValue({ id: item.devId, c: item.dv.c, v: day });
        await onReload?.();
      } catch (e) {
        toast.error(e instanceof Error ? e.message : String(e));
      } finally {
        setLoadingDay(null);
      }
    },
    [item, onReload]
  );

  const openEdit = async (day: DayCode) => {
    if (!cache[day]) await loadDay(day);
    setDraft(
      (cache[day] ?? parseSwitchDay(item?.dv.v))?.points.map((p) => ({ ...p })) ?? []
    );
    setEditDay(day);
  };

  useEffect(() => {
    if (!editDay) return;
    const d = cache[editDay];
    if (d) setDraft(d.points.map((p) => ({ ...p })));
  }, [editDay, cache]);

  const saveEdit = async () => {
    if (!item?.dv.c || !editDay) return;
    setSaving(true);
    try {
      for (let i = 0; i < 6; i++) {
        await writeDeviceValue({
          id: item.devId,
          c: item.dv.c,
          v: writePointCmd(editDay, i, draft[i] ?? null)
        });
      }
      toast.success(LL.WRITE_CMD_SENT());
      setEditDay(null);
      await onReload?.();
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    } finally {
      setSaving(false);
    }
  };

  if (!item || !tag) return null;

  return (
    <>
      <Tile
        icon="more_time"
        title={LL.SYS_SCHEDULE()}
        link={to ? { to, label: LL.SYS_HC(tag.slice(2)) } : undefined}
        sub={LL.SYS_HC(tag.slice(2))}
        pinned={pinned}
        drag={drag}
      >
        <div className="sys-sched-week">
          {DAY_CODES.map((code) => {
            const d = cache[code];
            const isToday = code === today;
            return (
              <button
                key={code}
                type="button"
                className={`sys-sched-row${isToday ? ' today' : ''}`}
                onClick={() => void openEdit(code)}
                disabled={loadingDay === code}
              >
                <span className="day">{dayName(code)}</span>
                {d ? (
                  <ScheduleBar day={d} />
                ) : (
                  <span className="sys-sched-load">
                    {loadingDay === code ? '…' : LL.SYS_SCHEDULE_LOAD()}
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
            <Button color="neutral" onClick={() => setEditDay(null)}>
              {LL.CANCEL()}
            </Button>
            <Button onClick={() => void saveEdit()} disabled={saving}>
              {LL.APPLY_CHANGES(draft.length)}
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
                    label={LL.SYS_SEC_MODE()}
                    value={p.mode}
                    options={LEVEL_MODES.map((m) => ({ value: m, label: m }))}
                    onChange={(mode) =>
                      setDraft((prev) =>
                        prev.map((x, j) => (j === i ? { ...x, mode } : x))
                      )
                    }
                  />
                )}
                <Button
                  color="neutral"
                  onClick={() => setDraft((prev) => prev.filter((_, j) => j !== i))}
                >
                  {LL.REMOVE()}
                </Button>
              </div>
            ))}
            {draft.length < 6 && (
              <Button
                color="neutral"
                onClick={() =>
                  setDraft((prev) => [
                    ...prev,
                    {
                      time: '06:00',
                      minutes: 360,
                      mode: absolute ? '20.0' : 'comfort'
                    }
                  ])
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
