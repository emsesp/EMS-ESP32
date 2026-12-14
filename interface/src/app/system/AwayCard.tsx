import { type ReactNode, useContext, useMemo, useState } from 'react';

import { writeDeviceValue } from 'api/app';

import { Button, Dialog, toast } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import { Tile, type TileDrag } from './Tiles';
import { useFormat } from './ValueRow';
import { findItem, str } from './model';
import type { SysItem } from './model';
import { useConfirmWrite } from './useConfirmWrite';

// Away / holiday card: one-tap absent, and the vacation/holiday date slots as dd.mm.yyyy-dd.mm.yyyy.

const EMPTY = '01.01.2000-01.01.2000';

const pad2 = (n: number): string => String(n).padStart(2, '0');

const toIso = (d: Date): string =>
  `${d.getFullYear()}-${pad2(d.getMonth() + 1)}-${pad2(d.getDate())}`;

const fromIso = (iso: string): Date | null => {
  const m = /^(\d{4})-(\d{2})-(\d{2})$/.exec(iso);
  if (!m) return null;
  return new Date(Number(m[1]), Number(m[2]) - 1, Number(m[3]));
};

export const fmtRange = (from: Date, to: Date): string => {
  const f = (d: Date) =>
    `${pad2(d.getDate())}.${pad2(d.getMonth() + 1)}.${d.getFullYear()}`;
  return `${f(from)}-${f(to)}`;
};

export const parseRange = (value: unknown): { from: Date; to: Date } | null => {
  const m = /^(\d{2})\.(\d{2})\.(\d{4})-(\d{2})\.(\d{2})\.(\d{4})$/.exec(
    str(value).trim()
  );
  if (!m) return null;
  const from = new Date(Number(m[3]), Number(m[2]) - 1, Number(m[1]));
  const to = new Date(Number(m[6]), Number(m[5]) - 1, Number(m[4]));
  if (Number.isNaN(from.getTime()) || Number.isNaN(to.getTime())) return null;
  return { from, to };
};

export const isEmptyRange = (value: unknown): boolean => {
  const s = str(value).trim();
  if (!s) return true;
  const p = parseRange(s);
  if (!p) return true;
  return p.from.getTime() === p.to.getTime() && p.from.getFullYear() === 2000;
};

const displayRange = (value: unknown): string => {
  const p = parseRange(value);
  if (!p || isEmptyRange(value)) return '';
  const f = (d: Date) =>
    `${pad2(d.getDate())}.${pad2(d.getMonth() + 1)}.${d.getFullYear()}`;
  return `${f(p.from)} – ${f(p.to)}`;
};

// Prefer vacations1…8; else a single vacations string. Holidays only when there are no vacation entities.
const dateSlots = (items: readonly SysItem[]): SysItem[] => {
  const numbered: SysItem[] = [];
  for (let n = 1; n <= 8; n++) {
    const i =
      findItem(items, `thermostat:vacations${n}`) ??
      items.find(
        (x) =>
          x.devType === 'thermostat' &&
          (x.key === `thermostat:hc/vacations${n}` ||
            x.key.endsWith(`/vacations${n}`))
      );
    if (i) numbered.push(i);
  }
  if (numbered.length > 0) return numbered;

  const single = items.filter(
    (i) =>
      i.devType === 'thermostat' &&
      (i.key === 'thermostat:hc/vacations' ||
        i.key === 'thermostat:dhw/vacations' ||
        (i.key.endsWith('/vacations') && !/vacations\d/.test(i.key)))
  );
  if (single.length > 0) return single;

  return items.filter(
    (i) =>
      i.devType === 'thermostat' &&
      (i.key === 'thermostat:hc/holidays' ||
        i.key === 'thermostat:dhw/holidays' ||
        i.key.endsWith('/holidays'))
  );
};

export const hasAway = (items: readonly SysItem[]): boolean =>
  !!findItem(items, 'thermostat:absent') || dateSlots(items).length > 0;

const isOn = (item: SysItem | undefined): boolean => {
  if (!item) return false;
  const v = item.dv.v;
  if (typeof v === 'boolean') return v;
  const s = str(v).trim().toLowerCase();
  return s === 'on' || s === '1' || s === 'true' || s === 'an' || s === 'aan';
};

export const AwayCard = ({
  items,
  to,
  drag,
  onReload
}: {
  items: readonly SysItem[];
  to?: string | undefined;
  drag?: TileDrag | undefined;
  onReload?: (() => Promise<void>) | undefined;
}) => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const [busy, setBusy] = useState(false);
  const [edit, setEdit] = useState<SysItem | null>(null);
  const [fromIsoVal, setFromIsoVal] = useState('');
  const [toIsoVal, setToIsoVal] = useState('');
  const format = useFormat();
  const { ask, dialog } = useConfirmWrite();

  const absent = findItem(items, 'thermostat:absent');
  const slots = useMemo(() => dateSlots(items), [items]);
  if (!absent && slots.length === 0) return null;

  const canWrite = me.admin;

  const writeNow = async (item: SysItem, v: unknown) => {
    if (!item.dv.c) return;
    setBusy(true);
    try {
      await writeDeviceValue({ id: item.devId, c: item.dv.c, v });
      toast.success(LL.WRITE_CMD_SENT());
      await onReload?.();
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    } finally {
      setBusy(false);
    }
  };

  const openEdit = (item: SysItem) => {
    const p = parseRange(item.dv.v);
    const today = new Date();
    const week = new Date(today);
    week.setDate(week.getDate() + 7);
    setFromIsoVal(toIso(p && !isEmptyRange(item.dv.v) ? p.from : today));
    setToIsoVal(toIso(p && !isEmptyRange(item.dv.v) ? p.to : week));
    setEdit(item);
  };

  const saveEdit = async () => {
    if (!edit) return;
    const from = fromIso(fromIsoVal);
    const to = fromIso(toIsoVal);
    if (!from || !to) return;
    if (to < from) {
      toast.error(LL.SYS_AWAY_DATE_ORDER());
      return;
    }
    await writeNow(edit, fmtRange(from, to));
    setEdit(null);
  };

  const clearEdit = async () => {
    if (!edit) return;
    await writeNow(edit, EMPTY);
    setEdit(null);
  };

  // only the periods that are set are listed; "Add" fills the first free slot
  const used = slots.filter((s) => !isEmptyRange(s.dv.v));
  const free = slots.find((s) => isEmptyRange(s.dv.v) && s.dv.c);
  let slotBody: ReactNode = null;
  if (used.length > 0) {
    slotBody = (
      <div className="sys-away-slots">
        {used.map((item, idx) => {
          const num = /vacations(\d+)/.exec(item.key)?.[1] ?? String(idx + 1);
          const label =
            slots.length === 1 ? LL.SYS_VACATION() : LL.SYS_VACATION_N(num);
          return (
            <button
              key={item.uid}
              type="button"
              className="sys-away-slot"
              disabled={!canWrite || busy || !item.dv.c}
              onClick={() => openEdit(item)}
            >
              <span className="lab">{label}</span>
              <span className="val">{displayRange(item.dv.v)}</span>
            </button>
          );
        })}
      </div>
    );
  }

  return (
    <>
      <Tile
        icon="calendar_month"
        title={LL.SYS_AWAY()}
        link={to ? { to, label: LL.SYS_AWAY() } : undefined}
        drag={drag}
        sub={
          isOn(absent)
            ? LL.SYS_AWAY_ACTIVE()
            : slots.some((s) => !isEmptyRange(s.dv.v))
              ? LL.SYS_AWAY_PLANNED()
              : LL.SYS_AWAY_NONE()
        }
        actions={
          absent?.dv.c || (free && canWrite) ? (
            <>
              {free && canWrite && (
                <Button
                  color="neutral"
                  icon="add"
                  disabled={busy}
                  onClick={() => openEdit(free)}
                >
                  {LL.ADD(0)}
                </Button>
              )}
              {absent?.dv.c && (
                <Button
                  color={isOn(absent) ? 'warning' : 'neutral'}
                  icon={isOn(absent) ? 'login' : 'logout'}
                  disabled={!canWrite || busy}
                  onClick={() => {
                    const v = !isOn(absent);
                    ask({
                      item: absent,
                      from: format(absent.dv.v, absent.dv.u),
                      to: format(v, absent.dv.u),
                      send: () => writeNow(absent, v)
                    });
                  }}
                >
                  {isOn(absent) ? LL.SYS_AWAY_BACK() : LL.SYS_AWAY_SET()}
                </Button>
              )}
            </>
          ) : undefined
        }
      >
        {slotBody}
      </Tile>

      <Dialog
        open={!!edit}
        title={
          edit
            ? (() => {
                const n = /vacations(\d+)/.exec(edit.key)?.[1];
                return n ? LL.SYS_VACATION_N(n) : LL.SYS_VACATION();
              })()
            : LL.SYS_VACATION()
        }
        onClose={() => setEdit(null)}
        size="sm"
        actions={
          <>
            {edit && !isEmptyRange(edit.dv.v) && (
              <Button
                color="error"
                icon="delete"
                disabled={busy}
                onClick={() => void clearEdit()}
              >
                {LL.SYS_AWAY_CLEAR()}
              </Button>
            )}
            <span className="grow" />
            <Button color="neutral" icon="cancel" onClick={() => setEdit(null)}>
              {LL.CANCEL()}
            </Button>
            <Button icon="check" disabled={busy} onClick={() => void saveEdit()}>
              {LL.UPDATE()}
            </Button>
          </>
        }
      >
        <div className="sys-away-edit">
          <label>
            <span>{LL.SYS_AWAY_FROM()}</span>
            <input
              type="date"
              className="input"
              value={fromIsoVal}
              onChange={(e) => setFromIsoVal(e.currentTarget.value)}
            />
          </label>
          <label>
            <span>{LL.SYS_AWAY_TO()}</span>
            <input
              type="date"
              className="input"
              value={toIsoVal}
              onChange={(e) => setToIsoVal(e.currentTarget.value)}
            />
          </label>
          <p className="cap">{LL.SYS_AWAY_HINT()}</p>
        </div>
      </Dialog>
      {dialog}
    </>
  );
};
