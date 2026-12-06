import { type DragEvent, type ReactNode, useContext, useState } from 'react';
import { Link } from 'react-router';

import { writeDeviceValue } from 'api/app';

import { Button, Icon, StatusDot, Tag, cx, toast } from 'components/ui';
import type { IconName, StatusState } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import { faultSummary, useFaultCards } from './Faults';
import { ScheduleBar } from './ScheduleBar';
import { ValueControl, useFormat } from './ValueRow';
import { findItem, rangeOf, str } from './model';
import type { SysItem } from './model';
import { findSwitchItem, nextPoint, parseSwitchDay, todayCode } from './switchtime';
import type { Edits } from './useSystemData';

// The tiles: the most important things of a heating circuit, hot water, the boiler and the notes. They are
// shown on the Dashboard overview and at the top of the page of the same name in the menu.

// the "on" rendering of a boolean in every language of the firmware (see BOOL_PAIRS in the old Dashboard)
const ON = new Set([
  'on',
  'an',
  'aan',
  'på',
  'włączono',
  'wł.',
  'açık',
  'zap',
  'be',
  'вкл.',
  'true',
  '1'
]);

const isOn = (item: SysItem | undefined): boolean =>
  !!item && ON.has(str(item.dv.v).trim().toLowerCase());

// a tile; with `link` it has the icon at the top right that leads to the page of its topic (on Home), the same
// icon the sections of the pages have for the Devices page
interface TileLink {
  to: string;
  label: string;
}

export interface TileDrag {
  id: string;
  onDragStart: (e: DragEvent) => void;
  onDragEnd: () => void;
}

export const Tile = ({
  icon,
  title,
  sub,
  link,
  actions,
  pinned,
  drag,
  children
}: {
  icon: IconName;
  title: string;
  sub?: ReactNode;
  link?: TileLink | undefined;
  actions?: ReactNode;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
  children: ReactNode;
}) => {
  const { LL } = useI18nContext();
  return (
    <section className="sys-tile">
      <div className="sys-tile-head">
        <span
          className={cx('sys-tile-title', drag && 'sys-tile-handle')}
          draggable={!!drag}
          title={drag ? LL.SYS_DASHBOARD_DRAG() : undefined}
          onDragStart={drag?.onDragStart}
          onDragEnd={drag?.onDragEnd}
        >
          <Icon name={icon} />
          <span className="grow">{title}</span>
        </span>
        {actions}
        {link && (
          <Link
            to={link.to}
            className="sys-sec-link"
            aria-label={link.label}
            title={link.label}
          >
            <Icon name="open_in_new" size="xs" />
          </Link>
        )}
      </div>
      <div className="sys-tile-sub">{sub}</div>
      {children}
      {pinned}
    </section>
  );
};

// starred values that belong on a Home card (System overview-style)
export const favsFor = (
  favs: readonly SysItem[],
  match: (i: SysItem) => boolean,
  exclude: readonly string[] = []
): SysItem[] => favs.filter((i) => match(i) && !exclude.includes(i.key)).slice(0, 8);

const Status = ({
  state,
  children
}: {
  state: StatusState;
  children: ReactNode;
}) => (
  <>
    <StatusDot state={state} />
    {children}
  </>
);

// big number with a small unit, e.g. 19.4 °C
const Big = ({ item }: { item: SysItem | undefined }) => {
  const format = useFormat();
  const text = item ? format(item.dv.v, item.dv.u) : '';
  const m = /^(.*?)\s+(\S+)$/.exec(text);
  return (
    <div className="sys-big">
      {text === '' ? '–' : m ? m[1] : text}
      {m && <small>{m[2]}</small>}
    </div>
  );
};

const Kv = ({ label, item }: { label: string; item: SysItem | undefined }) => {
  const format = useFormat();
  const { LL } = useI18nContext();
  if (!item) return null;
  const text = format(item.dv.v, item.dv.u) || '–';
  return (
    <>
      <span>{label}</span>
      <span>{text.replace(/\s*-\s*now$/i, ` ${LL.SYS_FAULT_UNTIL_NOW()}`)}</span>
    </>
  );
};

export const PinnedFavs = ({ items }: { items: readonly SysItem[] }) => {
  if (items.length === 0) return null;
  return (
    <div className="sys-pinned">
      <div className="sys-kv">
        {items.map((i) => (
          <Kv key={i.uid} label={i.label} item={i} />
        ))}
      </div>
    </div>
  );
};

const Control = ({ item, edits }: { item: SysItem | undefined; edits: Edits }) => {
  const { LL } = useI18nContext();
  return item ? (
    <ValueControl
      variant="tile"
      item={item}
      value={edits.value(item)}
      onChange={(v) => edits.set(item, v)}
      onRun={() => void edits.run(item, LL.WRITE_CMD_SENT())}
    />
  ) : null;
};

const Line = ({ label, children }: { label: string; children: ReactNode }) => (
  <div className="sys-line">
    <span>{label}</span>
    {children}
  </div>
);

interface TileProps {
  items: readonly SysItem[];
  edits: Edits;
  // the page of the tile's topic, for the link at its end
  to?: string | undefined;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}

// the heating circuits that have a thermostat, e.g. ['hc1', 'hc2']
export const heatingCircuits = (items: readonly SysItem[]): string[] =>
  [
    ...new Set(
      items
        .filter((i) => /^hc\d$/.test(i.tag) && i.key.startsWith('thermostat:hc/'))
        .map((i) => i.tag)
    )
  ].sort();

export const HcTile = ({
  tag,
  items,
  edits,
  to,
  pinned,
  drag,
  onReload
}: TileProps & {
  tag: string;
  onReload?: (() => Promise<void>) | undefined;
}) => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const format = useFormat();
  const [stopping, setStopping] = useState(false);
  const f = (key: string) => findItem(items, key, tag);
  const modeType = f('thermostat:hc/modetype');
  const eco = /eco/i.test(str(modeType?.dv.v));
  const sel = f('thermostat:hc/seltemp');
  const autoTemp = f('thermostat:hc/tempautotemp');
  const switchItem = findSwitchItem(items, tag);
  const schedule = parseSwitchDay(switchItem?.dv.v);
  const today = todayCode();
  const now = new Date();
  const nowMinutes = now.getHours() * 60 + now.getMinutes();
  // RC300: tempautotemp min is −1 (cancel). RC20/RC30/RC35 have min 0, and writing 0 there is
  // unverified, so only this circuit's own minimum decides (a mixed system has both).
  const autoRange = autoTemp ? rangeOf(autoTemp) : null;
  const rc300 = (autoRange?.min ?? 0) < 0;
  const autoVal =
    typeof autoTemp?.dv.v === 'number' ? autoTemp.dv.v : Number(str(autoTemp?.dv.v));
  const overrideOn =
    rc300 &&
    !!autoTemp &&
    Number.isFinite(autoVal) &&
    autoVal > (autoRange?.min ?? -1);
  const until =
    schedule?.day === today ? nextPoint(schedule, nowMinutes) : undefined;
  const canStop = me.admin && !!autoTemp?.dv.c;
  // a mixer on this circuit
  const mixer = ['flowtemphc', 'valvestatus', 'pumpstatus']
    .map((k) => f(`mixer:hc/${k}`))
    .filter((i): i is SysItem => !!i);

  const stopOverride = async () => {
    if (!autoTemp?.dv.c || !canStop) return;
    setStopping(true);
    try {
      await writeDeviceValue({
        id: autoTemp.devId,
        c: autoTemp.dv.c,
        v: autoRange?.min ?? -1
      });
      toast.success(LL.WRITE_CMD_SENT());
      await onReload?.();
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    } finally {
      setStopping(false);
    }
  };

  const overrideTemp =
    format(autoVal, autoTemp?.dv.u).replace(/\s*°C?$/, '') || String(autoVal);

  return (
    <Tile
      icon="device_thermostat"
      link={to ? { to, label: LL.SYS_HC(tag.slice(2)) } : undefined}
      title={LL.SYS_HC(tag.slice(2))}
      pinned={pinned}
      drag={drag}
      sub={
        modeType && (
          <Status state={eco ? 'off' : 'warn'}>{str(modeType.dv.v)}</Status>
        )
      }
    >
      {overrideOn && (
        <div className="sys-override">
          <span>
            {until
              ? LL.SYS_OVERRIDE_UNTIL({ temp: overrideTemp, time: until.time })
              : `${overrideTemp}°`}
          </span>
          {canStop && (
            <Button
              color="neutral"
              icon="close"
              disabled={stopping}
              onClick={() => void stopOverride()}
            >
              {LL.SYS_OVERRIDE_STOP()}
            </Button>
          )}
        </div>
      )}
      <Big item={f('thermostat:hc/currtemp')} />
      <div className="sys-cap">{LL.SYS_ROOM_TEMP()}</div>
      {sel && (
        <Line label={LL.SYS_WISH()}>
          <Control item={sel} edits={edits} />
        </Line>
      )}
      <Control item={f('thermostat:hc/mode')} edits={edits} />
      {schedule && schedule.day === today && schedule.points.length > 0 && (
        <div className="sys-sched-today">
          <ScheduleBar day={schedule} nowMinutes={nowMinutes} showLabels />
        </div>
      )}
      {mixer.length > 0 && (
        <div className="sys-kv" style={{ marginTop: 10 }}>
          {mixer.map((i) => (
            <Kv key={i.uid} label={i.label} item={i} />
          ))}
        </div>
      )}
    </Tile>
  );
};

const chargeOnValue = (item: SysItem): unknown => {
  if (item.dv.l?.includes('on')) return 'on';
  if (typeof item.dv.v === 'boolean') return true;
  return 'on';
};

const chargeOffValue = (item: SysItem): unknown => {
  if (item.dv.l?.includes('off')) return 'off';
  if (typeof item.dv.v === 'boolean') return false;
  return 'off';
};

export const DhwTile = ({ items, edits, to, pinned, drag }: TileProps) => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const [busy, setBusy] = useState(false);
  const f = (key: string) => findItem(items, key);
  const dhwCur = f('boiler:dhw/curtemp');
  // the controller has no target temperature on some systems, then the boiler's counts
  const dhwSet = f('thermostat:dhw/settemp') ?? f('boiler:dhw/seltemp');
  const dhwMode = f('thermostat:dhw/mode');
  const dhwCharge =
    f('thermostat:dhw/charge') ??
    f('thermostat:dhw/onetime') ??
    f('boiler:dhw/onetime');
  if (!(dhwMode ?? dhwCur)) return null;

  const charging = isOn(dhwCharge);
  const canWrite = me.admin;

  const writeNow = async (item: SysItem, v: unknown) => {
    if (!item.dv.c) return;
    setBusy(true);
    try {
      await writeDeviceValue({ id: item.devId, c: item.dv.c, v });
      toast.success(LL.WRITE_CMD_SENT());
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    } finally {
      setBusy(false);
    }
  };

  return (
    <Tile
      icon="water_drop"
      link={to ? { to, label: LL.SYS_DHW() } : undefined}
      title={LL.SYS_DHW()}
      pinned={pinned}
      drag={drag}
      actions={
        dhwCharge?.dv.c ? (
          <Button
            size="sm"
            color={charging ? 'warning' : 'neutral'}
            icon={charging ? 'hourglass_top' : 'water_drop'}
            disabled={!canWrite || busy}
            onClick={() =>
              void writeNow(
                dhwCharge,
                charging ? chargeOffValue(dhwCharge) : chargeOnValue(dhwCharge)
              )
            }
          >
            {charging ? LL.SYS_DHW_CHARGING() : LL.SYS_ONE_TIME()}
          </Button>
        ) : undefined
      }
      sub={
        isOn(f('boiler:tapwateractive')) || charging ? (
          <Status state="warn">
            {charging ? LL.SYS_DHW_CHARGING() : LL.SYS_DHW_HEATING()}
          </Status>
        ) : (
          <Status state="ok">{LL.SYS_READY()}</Status>
        )
      }
    >
      <Big item={dhwCur ?? dhwSet} />
      <div className="sys-cap">{LL.SYS_CURRENT()}</div>
      {dhwSet && (
        <Line label={LL.SYS_WISH()}>
          <Control item={dhwSet} edits={edits} />
        </Line>
      )}
      {dhwMode?.dv.l && dhwMode.dv.l.length > 0 ? (
        <div className="sys-mode-grid" role="group" aria-label={dhwMode.label}>
          {dhwMode.dv.l.map((opt) => {
            const on = str(dhwMode.dv.v) === opt;
            return (
              <button
                key={opt}
                type="button"
                className={cx('sys-mode-tile', on && 'on')}
                disabled={!canWrite || busy || !dhwMode.dv.c}
                onClick={() => {
                  if (on) return;
                  void writeNow(dhwMode, opt);
                }}
              >
                {opt}
              </button>
            );
          })}
        </div>
      ) : (
        <Control item={dhwMode} edits={edits} />
      )}
    </Tile>
  );
};

export const BoilerTile = ({
  items,
  to,
  pinned,
  drag
}: {
  items: readonly SysItem[];
  to?: string | undefined;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}) => {
  const { LL } = useI18nContext();
  const f = (key: string) => findItem(items, key);
  if (!f('boiler:curflowtemp')) return null;
  return (
    <Tile
      icon="local_fire_department"
      link={
        to
          ? {
              to,
              label:
                items.find((i) => i.menu === 'boiler')?.typeName ??
                LL.SYS_GROUP_HEATING()
            }
          : undefined
      }
      title={LL.SYS_GROUP_HEATING()}
      pinned={pinned}
      drag={drag}
      sub={
        isOn(f('boiler:burngas')) ? (
          <Status state="warn">{LL.SYS_BURNER_ON()}</Status>
        ) : (
          <Status state="ok">{LL.SYS_BURNER_OFF()}</Status>
        )
      }
    >
      <div className="sys-kv">
        <Kv label={LL.SYS_OUTDOOR()} item={f('boiler:outdoortemp')} />
        <Kv label={LL.SYS_FLOW()} item={f('boiler:curflowtemp')} />
        <Kv label={LL.SYS_RETURN()} item={f('boiler:rettemp')} />
        <Kv label={LL.SYS_PRESSURE()} item={f('boiler:syspress')} />
        <Kv label={LL.SYS_POWER()} item={f('boiler:curburnpow')} />
      </div>
    </Tile>
  );
};

const formatMaintenanceLabel = (label: string, locale: string): string =>
  locale === 'bg' && label
    ? (label[0]?.toLocaleUpperCase(locale) ?? '') + label.slice(1)
    : label;

export const NotesTile = ({
  items,
  pinned,
  drag
}: {
  items: readonly SysItem[];
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}) => {
  const { LL, locale } = useI18nContext();
  const { cards } = useFaultCards(items);
  const f = (key: string) => findItem(items, key);
  const maintenance = ['boiler:maintenance', 'boiler:maintenancetime'].map((k) =>
    f(k)
  );
  const last = faultSummary(cards, items);
  return (
    <Tile
      icon="build"
      title={LL.SYS_NOTES()}
      sub={LL.SYS_NOTES_SUB()}
      link={{ to: '/dashboard/service', label: LL.SYS_SERVICE() }}
      pinned={pinned}
      drag={drag}
    >
      {last && (
        <div className="sys-note">
          <strong>
            {last.code}
            {last.add ? `(${last.add})` : ''}
          </strong>{' '}
          {last.entry && (
            <Tag kind={last.entry.severity === 'error' ? 'err' : 'warn'}>
              {last.entry.severity === 'info'
                ? LL.SYS_SEV_INFO()
                : last.entry.severity === 'service'
                  ? LL.SYS_SEV_SERVICE()
                  : last.entry.severity === 'error'
                    ? LL.SYS_SEV_ERROR()
                    : last.entry.severity === 'warn'
                      ? LL.SYS_SEV_WARN()
                      : LL.SYS_SEV_UNKNOWN()}
            </Tag>
          )}
          <div className="t">
            {last.entry
              ? last.entry.title
              : last.state === 'unknown'
                ? LL.SYS_FAULT_UNKNOWN()
                : last.state === 'nopack'
                  ? LL.SYS_FAULT_PACK_SHORT()
                  : ''}
          </div>
        </div>
      )}
      <div className="sys-kv">
        <Kv label={LL.SYS_LAST_FAULT()} item={f('boiler:lastcode')} />
        <Kv label={LL.SYS_FAULT_CTRL()} item={f('thermostat:lastcode')} />
        <Kv label={LL.SYS_FAULT_SERVICE()} item={f('boiler:servicecode')} />
        <Kv label={LL.SYS_MAINT_MSG()} item={f('boiler:maintenancemessage')} />
        {maintenance.map((i) => (
          <Kv
            key={i?.uid}
            label={formatMaintenanceLabel(i?.label ?? '', locale)}
            item={i}
          />
        ))}
        <Kv label={LL.SYS_NEXT_MAINT()} item={f('boiler:maintenancedate')} />
      </div>
    </Tile>
  );
};

// the custom entities the user added; they matter to the user, so they have a tile on Home
export const CustomTile = ({
  items,
  to,
  drag
}: {
  items: readonly SysItem[];
  to?: string | undefined;
  drag?: TileDrag | undefined;
}) => {
  const { LL } = useI18nContext();
  const rows = items.filter((i) => i.devType === 'custom').slice(0, 8);
  if (rows.length === 0) return null;
  return (
    <Tile
      icon="playlist_add"
      title={LL.CUSTOM_ENTITIES(0)}
      link={to ? { to, label: LL.CUSTOM_ENTITIES(0) } : undefined}
      drag={drag}
    >
      <div className="sys-kv">
        {rows.map((i) => (
          <Kv key={i.uid} label={i.label} item={i} />
        ))}
      </div>
    </Tile>
  );
};

// Summary tiles of the other pages: the key values of a device type, whatever the device reports
interface SummaryDef {
  icon: IconName;
  big?: string; // the main value
  status?: string; // a state shown under the title
  rows: string[];
}

const SUMMARIES: Record<string, SummaryDef> = {
  solar: {
    icon: 'solar_power',
    big: 'solar:collectortemp',
    status: 'solar:solarpump',
    rows: [
      'solar:cylbottomtemp',
      'solar:solarpumpmod',
      'solar:solarpower',
      'solar:energytoday',
      'solar:energytotal'
    ]
  },
  heatpump: {
    icon: 'heat_pump',
    status: 'heatpump:hpactivity',
    rows: [
      'heatpump:curflowtemp',
      'heatpump:rettemp',
      'heatpump:hpcompspd',
      'heatpump:hpcurrpower',
      'heatpump:heatingpumpmod',
      'heatpump:nrgtotal'
    ]
  },
  ventilation: {
    icon: 'mode_fan',
    big: 'ventilation:infresh',
    rows: [
      'ventilation:outexhaust',
      'ventilation:ventinspeed',
      'ventilation:ventoutspeed',
      'ventilation:airquality',
      'ventilation:airhumidity',
      'ventilation:bypass'
    ]
  }
};

export const hasSummary = (menu: string): boolean => menu in SUMMARIES;

// the name of the device type of a menu entry (Solar module, Ventilation, ...)
export const typeNameOf = (items: readonly SysItem[], menu: string): string =>
  items.find((i) => i.menu === menu && i.devType === menu)?.typeName ??
  items.find((i) => i.menu === menu)?.typeName ??
  '';

// the menu entries that have a summary tile
export const summaryMenus = (): string[] => Object.keys(SUMMARIES);

export const summaryVisible = (menu: string, items: readonly SysItem[]): boolean => {
  const def = SUMMARIES[menu];
  if (!def) return false;
  if (def.big && findItem(items, def.big)) return true;
  if (def.status && findItem(items, def.status)) return true;
  return def.rows.some((k) => !!findItem(items, k));
};

export const dhwVisible = (items: readonly SysItem[]): boolean =>
  !!findItem(items, 'thermostat:dhw/mode') ||
  !!findItem(items, 'boiler:dhw/curtemp');

export const boilerVisible = (items: readonly SysItem[]): boolean =>
  !!findItem(items, 'boiler:curflowtemp');

export const SummaryTile = ({
  menu,
  title,
  items,
  to,
  pinned,
  drag
}: {
  menu: string;
  title: string;
  items: readonly SysItem[];
  to?: string | undefined;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}) => {
  const format = useFormat();
  const def = SUMMARIES[menu];
  if (!def) return null;
  const f = (key?: string) => (key ? findItem(items, key) : undefined);
  const big = f(def.big);
  const status = f(def.status);
  const rows = def.rows.map((k) => f(k)).filter((i): i is SysItem => !!i);
  if (!big && !status && rows.length === 0) return null;
  return (
    <Tile
      icon={def.icon}
      title={title}
      link={to ? { to, label: title } : undefined}
      pinned={pinned}
      drag={drag}
      sub={
        status && (
          <Status state={isOn(status) ? 'warn' : 'off'}>
            {status.label}: {format(status.dv.v, status.dv.u)}
          </Status>
        )
      }
    >
      {big && (
        <>
          <Big item={big} />
          <div className="sys-cap">{big.label}</div>
        </>
      )}
      <div className="sys-kv">
        {rows.map((i) => (
          <Kv key={i.uid} label={i.label} item={i} />
        ))}
      </div>
    </Tile>
  );
};
