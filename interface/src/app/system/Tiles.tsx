import {
  type DragEvent,
  Fragment,
  type KeyboardEvent,
  type MouseEvent,
  type ReactNode,
  createContext,
  useContext,
  useState
} from 'react';
import { Link } from 'react-router';

import { writeDeviceValue } from 'api/app';

import { Button, Icon, Segmented, StatusDot, Tag, cx, toast } from 'components/ui';
import type { IconName, StatusState } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import {
  activeFaultText,
  faultSummary,
  maintenanceReminder,
  useFaultCards
} from './Faults';
import { TodayBar } from './ScheduleBar';
import { ValueControl, useFormat } from './ValueRow';
import {
  cap1,
  capLabel,
  capValue,
  compSpdItem,
  dhwTempItem,
  findItem,
  freshWater,
  hasMixingValve,
  isOn,
  rangeOf,
  str
} from './model';
import type { SysItem } from './model';
import {
  canStopAutoTemp,
  findSwitchItem,
  isHcManual,
  nextPoint,
  parseSwitchDay,
  todayCode
} from './switchtime';
import { useConfirmWrite } from './useConfirmWrite';
import type { Edits } from './useSystemData';

// The tiles: the most important things of a heating circuit, hot water, the boiler and the notes. They are
// shown on the Dashboard overview and at the top of the page of the same name in the menu.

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

// set by Home around each card: tapping the title folds the tile to one line with its summary
export interface TileFold {
  collapsed: boolean;
  toggle: () => void;
}

export const TileFoldContext = createContext<TileFold | null>(null);

export const Tile = ({
  icon,
  title,
  sub,
  summary,
  link,
  actions,
  pinned,
  drag,
  children
}: {
  icon: IconName;
  title: string;
  sub?: ReactNode;
  // shown in the header when folded, falls back to `sub`
  summary?: ReactNode;
  link?: TileLink | undefined;
  // buttons at the bottom of the card
  actions?: ReactNode;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
  children: ReactNode;
}) => {
  const { LL } = useI18nContext();
  const fold = useContext(TileFoldContext);
  const collapsed = !!fold?.collapsed;
  const foldLabel = collapsed ? LL.SYS_TILE_EXPAND() : LL.SYS_TILE_COLLAPSE();
  const onKey = (e: KeyboardEvent) => {
    if (e.key === 'Enter' || e.key === ' ') {
      e.preventDefault();
      fold?.toggle();
    }
  };
  // the whole header folds, except the page link
  const onHeadClick = (e: MouseEvent) => {
    if ((e.target as HTMLElement).closest('a, button')) return;
    fold?.toggle();
  };
  return (
    <section className={cx('sys-tile', collapsed && 'sys-tile-collapsed')}>
      <div
        className={cx('sys-tile-head', fold && 'sys-tile-foldable')}
        onClick={fold ? onHeadClick : undefined}
      >
        <span
          className={cx('sys-tile-title', drag && 'sys-tile-handle')}
          draggable={!!drag}
          title={fold ? foldLabel : drag ? LL.SYS_DASHBOARD_DRAG() : undefined}
          onDragStart={drag?.onDragStart}
          onDragEnd={drag?.onDragEnd}
          {...(fold && {
            role: 'button',
            tabIndex: 0,
            'aria-expanded': !collapsed,
            onKeyDown: onKey
          })}
        >
          <Icon name={icon} />
          <span className="grow">{title}</span>
        </span>
        {collapsed && <span className="sys-tile-summary">{summary ?? sub}</span>}
        {fold && (
          <Icon name="chevron_right" size="xs" className="sys-tile-chevron" />
        )}
        {link && !collapsed && (
          <Link
            to={link.to}
            className="sys-sec-link"
            aria-label={
              link.label === title
                ? LL.SYS_OPEN_PAGE(link.label)
                : LL.SYS_OPEN_PAGE_FROM({ page: link.label, card: title })
            }
            title={link.label}
          >
            <Icon name="open_in_new" size="xs" />
          </Link>
        )}
      </div>
      {!collapsed && (
        <>
          <div className="sys-tile-sub">{sub}</div>
          {children}
          {pinned}
          {actions && <div className="sys-tile-actions">{actions}</div>}
        </>
      )}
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

export const Kv = ({
  label,
  item,
  dev
}: {
  label: string;
  item: SysItem | undefined;
  dev?: boolean | undefined;
}) => {
  const format = useFormat();
  const { LL } = useI18nContext();
  if (!item) return null;
  const text = cap1(format(item.dv.v, item.dv.u)) || '–';
  return (
    <>
      <span>
        {label === item.label ? capLabel(item) : label}
        {dev && <small className="sys-kv-dev">{item.devName}</small>}
      </span>
      <span>{text.replace(/\s*-\s*now$/i, ` ${LL.SYS_FAULT_UNTIL_NOW()}`)}</span>
    </>
  );
};

// a command such as reset: writable, but nothing to read back
const isCommand = (i: SysItem): boolean =>
  !!i.dv.c && (i.dv.v === undefined || i.dv.v === '');

// multiDev: device types the system has more than one of, e.g. a gas boiler and a heat pump. A pinned
// value names its device only when another pinned value of that type has the same label
export const PinnedFavs = ({
  items,
  edits,
  multiDev,
  cmdList
}: {
  items: readonly SysItem[];
  edits?: Edits | undefined;
  multiDev?: ReadonlySet<string> | undefined;
  // a command's options as a dropdown, not as buttons
  cmdList?: boolean | undefined;
}) => {
  const { me } = useContext(AuthenticatedContext);
  // commands get their control (options or Run); without write access they show nothing useful
  const canRun = me.admin && !!edits;
  const shown = items.filter((i) => canRun || !isCommand(i));
  if (shown.length === 0) return null;
  const labelCount = new Map<string, number>();
  for (const i of shown) {
    const k = `${i.devType}|${i.label}`;
    labelCount.set(k, (labelCount.get(k) ?? 0) + 1);
  }
  const showDev = (i: SysItem): boolean =>
    !!multiDev?.has(i.devType) &&
    (labelCount.get(`${i.devType}|${i.label}`) ?? 0) > 1;
  return (
    <div className="sys-pinned">
      <div className="sys-kv">
        {shown.map((i) =>
          edits && isCommand(i) ? (
            <Fragment key={i.uid}>
              <span>
                {capLabel(i)}
                {showDev(i) && <small className="sys-kv-dev">{i.devName}</small>}
              </span>
              <span>
                <Control
                  item={i}
                  edits={edits}
                  name={showDev(i) ? `${capLabel(i)} · ${i.devName}` : undefined}
                  cmdList={cmdList}
                />
              </span>
            </Fragment>
          ) : (
            <Kv key={i.uid} label={i.label} item={i} dev={showDev(i)} />
          )
        )}
      </div>
    </div>
  );
};

const Control = ({
  item,
  edits,
  name,
  cmdList
}: {
  item: SysItem | undefined;
  edits: Edits;
  name?: string | undefined;
  cmdList?: boolean | undefined;
}) => {
  const { LL } = useI18nContext();
  return item ? (
    <ValueControl
      variant="tile"
      item={item}
      name={name}
      cmdList={cmdList}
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

// picks the circuit of a card that shows one circuit at a time (time program, heat curve)
export const CircuitSwitch = ({
  tags,
  value,
  onChange,
  short
}: {
  tags: readonly string[];
  value: string;
  onChange: (tag: string) => void;
  // short names (HC 1, DHW, Circ.) when many circuits share one card
  short?: boolean;
}) => {
  const { LL } = useI18nContext();
  if (tags.length < 2) return null;
  const options = tags.map((t) => ({
    value: t,
    label:
      t === 'dhw'
        ? short
          ? LL.SYS_DHW_SHORT()
          : LL.SYS_DHW()
        : t === 'circ'
          ? short
            ? LL.SYS_SCHEDULE_CIRC_SHORT()
            : LL.SYS_SCHEDULE_CIRC()
          : short
            ? LL.SYS_HC_SHORT(t.slice(2))
            : LL.SYS_HC(t.slice(2))
  }));
  return (
    <div className="sys-hc-switch">
      <Segmented
        hideLabel
        fullWidth
        label={LL.SYS_HC('').trim()}
        options={options}
        value={value}
        onChange={onChange}
      />
    </div>
  );
};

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
  const { ask, dialog } = useConfirmWrite();
  const f = (key: string) => findItem(items, key, tag);
  const modeType = f('thermostat:hc/modetype');
  const eco = /eco/i.test(str(modeType?.dv.v));
  const sel = f('thermostat:hc/seltemp');
  const autoTemp = f('thermostat:hc/tempautotemp');
  const switchItem = findSwitchItem(items, tag);
  const schedule = isHcManual(items, tag) ? null : parseSwitchDay(switchItem?.dv.v);
  const today = todayCode();
  const now = new Date();
  const nowMinutes = now.getHours() * 60 + now.getMinutes();
  // RC300: tempautotemp min is −1 (cancel). RC20/RC30/RC35 have min 0, and writing 0 there is
  // unverified, so only this circuit's own minimum decides (a mixed system has both).
  const autoRange = autoTemp ? rangeOf(autoTemp) : null;
  const rc300 = canStopAutoTemp(autoTemp);
  const autoVal =
    typeof autoTemp?.dv.v === 'number' ? autoTemp.dv.v : Number(str(autoTemp?.dv.v));
  const overrideOn =
    rc300 &&
    !!autoTemp &&
    Number.isFinite(autoVal) &&
    Math.round(autoVal) > (autoRange?.min ?? -1); // off is 30.2 with min 30 in °F
  const until =
    schedule?.day === today ? nextPoint(schedule, nowMinutes) : undefined;
  const canStop = me.admin && !!autoTemp?.dv.c;
  // a mixer on this circuit
  const mixer = (
    hasMixingValve(f('mixer:hc/activated'))
      ? ['flowtemphc', 'valvestatus', 'pumpstatus']
      : ['pumpstatus']
  )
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
    format(autoVal, autoTemp?.dv.u).replace(/\s*°[CF]?$/, '') || String(autoVal);
  const room = f('thermostat:hc/currtemp');
  // some thermostats have no room sensor, then the folded card shows the wish temperature
  const headTemp = [room, sel]
    .map((i) => (i ? format(i.dv.v, i.dv.u) : ''))
    .find((t) => t !== '');

  return (
    <>
      <Tile
        icon="device_thermostat"
        link={to ? { to, label: LL.SYS_HC(tag.slice(2)) } : undefined}
        title={LL.SYS_HC(tag.slice(2))}
        pinned={pinned}
        drag={drag}
        summary={headTemp && <Status state={eco ? 'off' : 'on'}>{headTemp}</Status>}
        sub={
          modeType && (
            <Status state={eco ? 'off' : 'on'}>{cap1(str(modeType.dv.v))}</Status>
          )
        }
      >
        {overrideOn && (
          <div className="sys-override">
            <span>
              {until
                ? LL.SYS_OVERRIDE_UNTIL({ temp: overrideTemp, time: until.time })
                : LL.SYS_OVERRIDE_NEXT({ temp: overrideTemp })}
            </span>
            {canStop && (
              <Button
                color="neutral"
                icon="close"
                disabled={stopping}
                onClick={() =>
                  autoTemp &&
                  ask({
                    item: autoTemp,
                    setting: `${LL.SYS_HC(tag.slice(2))} · ${autoTemp.label}`,
                    from: `${overrideTemp}°`,
                    to: LL.SYS_OVERRIDE_STOP(),
                    send: stopOverride
                  })
                }
              >
                {LL.SYS_OVERRIDE_STOP()}
              </Button>
            )}
          </div>
        )}
        <Big item={room} />
        <div className="sys-cap">{LL.SYS_ROOM_TEMP()}</div>
        {sel && (
          <Line label={LL.SYS_WISH()}>
            <Control
              item={sel}
              edits={edits}
              name={`${LL.SYS_HC(tag.slice(2))} · ${LL.SYS_WISH()}`}
            />
          </Line>
        )}
        <Control
          item={f('thermostat:hc/mode')}
          edits={edits}
          name={`${LL.SYS_HC(tag.slice(2))} · ${LL.SYS_SEC_MODE()}`}
        />
        {schedule && schedule.day === today && schedule.points.length > 0 && (
          <TodayBar day={schedule} nowMinutes={nowMinutes} />
        )}
        {mixer.length > 0 && (
          <div className="sys-kv" style={{ marginTop: 10 }}>
            {mixer.map((i) => (
              <Kv key={i.uid} label={i.label} item={i} />
            ))}
          </div>
        )}
      </Tile>
      {dialog}
    </>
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

export const DhwTile = ({
  items,
  edits,
  to,
  pinned,
  drag,
  onReload
}: TileProps & { onReload?: (() => Promise<void>) | undefined }) => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const format = useFormat();
  const [busy, setBusy] = useState(false);
  const { ask, dialog } = useConfirmWrite();
  const f = (key: string) => findItem(items, key);
  const tankCur = dhwTempItem(items);
  // a fresh water station makes the hot water, the boiler only heats its buffer tank (#3680)
  const station = freshWater(items);
  const dhwCur = station?.temp ?? tankCur;
  // with TW1 as the main value, the device's own curtemp is shown below it (#3672)
  const curtemp = f('boiler:dhw/curtemp');
  const dhwIntern =
    curtemp !== tankCur && typeof curtemp?.dv.v === 'number' ? curtemp : undefined;
  // the controller has no target temperature on some systems, then the boiler's counts
  const dhwSet = station
    ? station.set
    : (f('thermostat:dhw/settemp') ?? f('boiler:dhw/seltemp'));
  const dhwMode = f('thermostat:dhw/mode');
  const dhwCharge =
    f('thermostat:dhw/charge') ??
    f('thermostat:dhw/onetime') ??
    f('boiler:dhw/onetime');
  if (!(dhwMode ?? dhwCur)) return null;
  // Which program applies depends on the mode. With 6 modes (RC300: off, normal, comfort, auto, own program, eco+) "auto"
  // follows the program of heating circuit 1, "own program" is the hot water program. With 5 modes (BC400, UI800, HMC310)
  // "auto" is the hot water program. All other modes (off, permanent comfort or eco) use no time program.
  const modeCount = dhwMode?.dv.l?.length ?? 0;
  const modeNo = dhwMode?.dv.n;
  const dhwOwn = modeNo === 4 && (modeCount === 5 || modeCount === 6);
  const dhwFollowsHc = modeCount === 6 && modeNo === 3;
  const dhwSchedule = dhwOwn
    ? parseSwitchDay(findSwitchItem(items, 'dhw')?.dv.v)
    : dhwFollowsHc
      ? parseSwitchDay(findSwitchItem(items, 'hc1')?.dv.v)
      : null;

  const charging = isOn(dhwCharge);
  const heating = isOn(f('boiler:tapwateractive')) || charging;
  const canWrite = me.admin;
  const shown = dhwCur ?? dhwSet;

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

  const askWrite = (item: SysItem, v: unknown) =>
    ask({
      item,
      setting: `${LL.SYS_DHW()} · ${item.label}`,
      from: format(item.dv.v, item.dv.u),
      to: format(v, item.dv.u),
      send: () => writeNow(item, v)
    });

  return (
    <>
      <Tile
        icon="water_drop"
        link={to ? { to, label: LL.SYS_DHW() } : undefined}
        title={LL.SYS_DHW()}
        pinned={pinned}
        drag={drag}
        actions={
          dhwCharge?.dv.c ? (
            <Button
              color={charging ? 'warning' : 'neutral'}
              icon={charging ? 'hourglass_top' : 'water_drop'}
              disabled={!canWrite || busy}
              onClick={() =>
                askWrite(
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
          heating ? (
            <Status state="on">
              {charging ? LL.SYS_DHW_CHARGING() : LL.SYS_DHW_HEATING()}
            </Status>
          ) : (
            <Status state="ok">{LL.SYS_READY()}</Status>
          )
        }
        summary={
          shown && (
            <Status state={heating ? 'on' : 'ok'}>
              {format(shown.dv.v, shown.dv.u)}
            </Status>
          )
        }
      >
        <Big item={shown} />
        <div className="sys-cap">{LL.SYS_CURRENT()}</div>
        {station && tankCur && (
          <div className="sys-kv">
            <Kv label={LL.SYS_BUFFER_TANK()} item={tankCur} />
          </div>
        )}
        {dhwIntern && (
          <div className="sys-kv">
            <Kv label={dhwIntern.label} item={dhwIntern} />
          </div>
        )}
        {dhwSet && (
          <Line label={LL.SYS_WISH()}>
            <Control
              item={dhwSet}
              edits={edits}
              name={`${LL.SYS_DHW()} · ${LL.SYS_WISH()}`}
            />
          </Line>
        )}
        <Control
          item={dhwMode}
          edits={edits}
          name={`${LL.SYS_DHW()} · ${LL.SYS_SEC_MODE()}`}
        />
        {dhwMode && !dhwOwn && !dhwFollowsHc && modeCount > 0 && (
          <p className="sys-energy-note">
            {LL.SYS_DHW_NO_PROGRAM({ mode: str(dhwMode.dv.v) })}
          </p>
        )}
        {dhwFollowsHc && (
          <p className="sys-energy-note">{LL.SYS_DHW_FOLLOWS_HC()}</p>
        )}
        {dhwSchedule &&
          dhwSchedule.day === todayCode() &&
          dhwSchedule.points.length > 0 && (
            <TodayBar
              day={dhwSchedule}
              nowMinutes={new Date().getHours() * 60 + new Date().getMinutes()}
            />
          )}
      </Tile>
      {dialog}
    </>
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
  const format = useFormat();
  const f = (key: string) => findItem(items, key);
  const flow = f('boiler:curflowtemp');
  if (!flow) return null;
  // heat pumps and HIUs have no burner, so the firmware doesn't send burngas
  const burner = f('boiler:burngas');
  const burning = isOn(burner);
  // the name of its page in the menu
  const name = typeNameOf(items, 'boiler') || LL.SYS_GROUP_HEATING();
  return (
    <Tile
      icon="local_fire_department"
      link={to ? { to, label: name } : undefined}
      title={name}
      pinned={pinned}
      drag={drag}
      sub={
        burner && (
          <Status state={burning ? 'on' : 'ok'}>
            {burning ? LL.SYS_BURNER_ON() : LL.SYS_BURNER_OFF()}
          </Status>
        )
      }
      summary={
        <Status state={burning ? 'on' : 'ok'}>
          {LL.SYS_FLOW()} {format(flow.dv.v, flow.dv.u)}
        </Status>
      }
    >
      {/* no outdoor temperature: Home has it in its header */}
      <div className="sys-kv">
        <Kv label={LL.SYS_FLOW()} item={flow} />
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

// options of the boiler's `reset` command (enum_reset in the firmware). A gas boiler clears its active
// fault with "error" (0x05 offset 0). On a heat pump H-warnings clear with "hp error" (0x05 offset 50,
// as the HPC400 does) and locking alarms (e.g. 5141) with "message" (0x05 offset 8), so both are sent
const RESET_ERROR = 2;
const RESET_MESSAGE = 4;
const RESET_HP_ERROR = 5;
// clears the fault memory (3), the burner starts (6) or all settings of the boiler (7): no way back
const RESET_IRREVERSIBLE = [3, 6, 7];

// a pending boiler reset, which is asked about before it is sent. A system can have two boilers
// (gas and heat pump), each with its own reset; one that can't be undone is asked about first
export const pendingReset = (
  items: readonly SysItem[],
  pending: ReadonlyMap<string, unknown>
): { item: SysItem; to: string; irreversible: boolean } | undefined => {
  const resets = items
    .filter((i) => i.key === 'boiler:reset' && pending.has(i.uid))
    .map((item) => {
      const to = str(pending.get(item.uid));
      const option = item.dv.l?.indexOf(to) ?? -1;
      const irreversible = RESET_IRREVERSIBLE.includes(option);
      return { item, to: capValue(to), option, irreversible };
    })
    // option 0 is the dash, the firmware does nothing with it
    .filter((r) => r.option !== 0);
  return resets.find((r) => r.irreversible) ?? resets[0];
};

export const NotesTile = ({
  items,
  pinned,
  drag,
  onReload
}: {
  items: readonly SysItem[];
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
  onReload?: (() => Promise<void>) | undefined;
}) => {
  const { LL, locale } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const [resetting, setResetting] = useState(false);
  const { ask, dialog } = useConfirmWrite();
  const { cards } = useFaultCards(items);
  const f = (key: string) => findItem(items, key);
  const { time: maintTime, date: maintDate } = maintenanceReminder(items);
  const maintenance = [f('boiler:maintenance'), maintTime];
  const last = faultSummary(cards, items);
  // with fault data but no active fault, keep the place of the highlighted fault and say so,
  // so a finished "last fault" below is not read as an active one. An active errorcode that
  // isn't in the history yet has no card, so it must not be reported as "no active faults"
  const noActiveFault =
    !last &&
    !!(f('boiler:lastcode') || f('thermostat:lastcode')) &&
    activeFaultText(items) === null;
  // only the boiler / heat pump fault can be reset, a controller fault (thermostat) has no reset command
  const resetItem = f('boiler:reset');
  const canReset = me.admin && last?.kind === 'last' && !!resetItem?.dv.c;
  const heatPump = !!(
    f('boiler:hpcompon') ??
    f('boiler:hpactivity') ??
    f('boiler:hpcompspd')
  );
  const resetOptions = heatPump ? [RESET_HP_ERROR, RESET_MESSAGE] : [RESET_ERROR];
  const lastText = last ? `${last.code}${last.add ? `(${last.add})` : ''}` : '';

  const resetFault = async () => {
    if (!resetItem?.dv.c) return;
    setResetting(true);
    try {
      for (const v of resetOptions) {
        await writeDeviceValue({ id: resetItem.devId, c: resetItem.dv.c, v });
      }
      toast.success(LL.SYS_FAULT_RESET_SENT());
      await onReload?.();
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    } finally {
      setResetting(false);
    }
  };

  return (
    <>
      <Tile
        icon="build"
        title={LL.SYS_NOTES()}
        sub={LL.SYS_NOTES_SUB()}
        summary={
          last ? (
            <Status state={last.entry?.severity === 'error' ? 'err' : 'warn'}>
              {last.code}
              {last.add ? `(${last.add})` : ''}
            </Status>
          ) : (
            noActiveFault && <Status state="ok">{LL.SYS_NO_ACTIVE_FAULTS()}</Status>
          )
        }
        link={{ to: '/dashboard/service', label: LL.SYS_SERVICE() }}
        pinned={pinned}
        drag={drag}
      >
        {noActiveFault && (
          <div className="sys-note sys-note-ok">
            <div className="t">{LL.SYS_NO_ACTIVE_FAULTS()}</div>
          </div>
        )}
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
            {canReset && resetItem && (
              <Button
                className="sys-note-action"
                color="neutral"
                size="sm"
                icon="refresh"
                disabled={resetting}
                onClick={() =>
                  ask({
                    item: resetItem,
                    title: LL.SYS_CONFIRM_TITLE_RESET(),
                    setting: `${LL.SYS_LAST_FAULT()} · ${resetItem.label}`,
                    from: lastText,
                    to: resetOptions
                      .map((o) => resetItem.dv.l?.[o] ?? LL.SYS_FAULT_RESET())
                      .join(' + '),
                    send: resetFault
                  })
                }
              >
                {LL.SYS_FAULT_RESET()}
              </Button>
            )}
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
              label={cap1(formatMaintenanceLabel(i?.label ?? '', locale))}
              item={i}
            />
          ))}
          <Kv label={LL.SYS_NEXT_MAINT()} item={maintDate} />
        </div>
      </Tile>
      {dialog}
    </>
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
  const rows = def.rows
    .map((k) => (k === 'heatpump:hpcompspd' ? compSpdItem(items) : f(k)))
    .filter((i): i is SysItem => !!i);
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
          <Status state={isOn(status) ? 'on' : 'off'}>
            {capLabel(status)}: {cap1(format(status.dv.v, status.dv.u))}
          </Status>
        )
      }
      summary={big && format(big.dv.v, big.dv.u)}
    >
      {big && (
        <>
          <Big item={big} />
          <div className="sys-cap">{capLabel(big)}</div>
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
