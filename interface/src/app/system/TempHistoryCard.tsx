import { useContext, useEffect, useState } from 'react';

import { type TempHistory, readTempHistory } from 'api/app';

import { useRequest } from 'alova/client';
import { DeviceValueUOM } from 'app/main/types';
import { IconButton, Segmented, toast } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { saveBlob, useInterval, usePersistState } from 'utils';

import { Tile, type TileDrag } from './Tiles';
import { type SysItem, findItem, fittedSeries } from './model';

// Temperatures of the last day, week or month (/rest/tempHistory), one tab per kind of device. Tap a name to
// hide or show its line, tap or point into the chart for the values at that time. The set room temperature is the
// dashed line of its circuit.

type Serie = TempHistory['series'][number];
type Group = 'heating' | 'dhw' | 'hp' | 'solar' | 'vent';
const GROUPS: readonly Group[] = ['heating', 'dhw', 'hp', 'solar', 'vent'];

const HOURS = { day: 24, week: 168, month: 744 } as const;

const NAMES =
  /[:/](outdoortemp|curflowtemp|currtemp|curtemp|flowtemphc|hp(brinein|brineout|tc0|tc1|tl2|tr1)|collectortemp|cylbottomtemp|outfresh|infresh)$/;

export const hasTemps = (items: readonly SysItem[]): boolean =>
  items.some((i) => NAMES.test(i.key));

const idOf = (s: Serie): string => `${s.dev}:${s.tag ?? ''}:${s.name}`;

const isOutdoor = (s: Serie): boolean =>
  s.dev === 'boiler' && s.name === 'outdoortemp';

const isBoilerDhw = (s: Serie): boolean => s.dev === 'boiler' && s.tag === 'dhw1';

const groupOf = (s: Serie): Group => {
  if (s.tag?.startsWith('dhw')) return 'dhw';
  if (s.dev === 'solar') return 'solar';
  if (s.dev === 'ventilation') return 'vent';
  if (s.dev === 'heatpump' || s.name.startsWith('hp')) return 'hp';
  return 'heating';
};

// these swing a lot or are for service, so they start hidden
const HIDDEN_DEFAULT = /^(curflowtemp|rettemp|headertemp|hptc3|hptr\d|hptw1)$/;

/** Pages of the Dashboard menu that show their part of the card, besides the heating circuits (hc1 …). */
export const TEMP_PAGES = [
  'dhw',
  'boiler',
  'heatpump',
  'solar',
  'ventilation',
  'pool'
];

// does the value belong on this page? (the outdoor temperature is added where it helps, see below)
const onPage = (s: Serie, page: string): boolean => {
  if (page.startsWith('hc')) return s.tag === page;
  if (page === 'dhw') return groupOf(s) === 'dhw';
  if (page === 'boiler') return s.dev === 'boiler' && !s.tag;
  return s.dev === page;
};

const PALETTE = [
  '#e53935',
  '#fb8c00',
  '#fdd835',
  '#ec407a',
  '#ab47bc',
  '#8d6e63',
  '#00acc1',
  '#7e57c2',
  '#c0ca33',
  '#26a69a'
];
const OUTDOOR_COLOR = '#43a047';
const DHW_COLOR = '#1e88e5';

const W = 340;
const H = 170;
const LEFT = 24;
const BOTTOM = 14;

// The value the other cards show right now: taken from the data the page has anyway, no extra
// request. The history itself can be up to 15 minutes old.
const liveOf = (items: readonly SysItem[], s: Serie): number | undefined => {
  const item = isOutdoor(s)
    ? // the same sources as the outdoor temperature above the Dashboard
      (findItem(items, 'boiler:outdoortemp') ??
      findItem(items, 'thermostat:dampedoutdoortemp') ??
      findItem(items, 'boiler:hptl2'))
    : items.find((i) =>
        s.tag
          ? i.devType === s.dev &&
            i.key.endsWith(`/${s.name}`) &&
            (i.tag === s.tag || (s.tag === 'dhw1' && i.tag === 'dhw'))
          : i.key === `${s.dev}:${s.name}`
      );
  const v = item?.dv.v;
  return typeof v === 'number' ? Math.round(v * 10) : undefined;
};

// the history is in Celsius, shown in the unit the device values have
const toFahrenheit = (history: TempHistory): TempHistory => ({
  ...history,
  series: (history.series ?? []).map((s) => ({
    ...s,
    v: s.v.map((v) => (v === null ? null : Math.round(v * 1.8 + 320)))
  }))
});

const useSeriesName = (items: readonly SysItem[]) => {
  const { LL } = useI18nContext();
  return (s: Serie): string => {
    const hc = s.tag?.startsWith('hc') ? s.tag.slice(2) : '';
    const nr = s.tag?.startsWith('dhw') && s.tag !== 'dhw1' ? s.tag.slice(3) : '';
    if (isOutdoor(s)) return LL.SYS_TEMPS_OUTDOOR();
    if (s.name === 'currtemp') return LL.SYS_TEMPS_ROOM(hc);
    if (s.dev === 'boiler' && s.name === 'curflowtemp') return LL.SYS_FLOW();
    if (s.dev === 'boiler' && s.name === 'rettemp') return LL.SYS_RETURN();
    if (s.dev === 'boiler' && s.tag?.startsWith('dhw'))
      return nr ? `${LL.SYS_DHW()} ${nr}` : LL.SYS_DHW();
    // everything else has the (translated) name the device gives it
    const item = items.find(
      (i) =>
        i.devType === s.dev &&
        (i.key.endsWith(`:${s.name}`) || i.key.endsWith(`/${s.name}`)) &&
        (!s.tag || i.tag === s.tag)
    );
    const label = (item?.label ?? s.name).replace(/\s*\([A-Z]+\d*\)$/, '');
    return s.tag ? `${s.tag.toUpperCase()} ${label}` : label;
  };
};

const exportCsv = async (
  name: (s: Serie) => string,
  ids: readonly string[],
  fahrenheit: boolean
) => {
  const answer = await readTempHistory(HOURS.month);
  const month = fahrenheit ? toFahrenheit(answer) : answer;
  // the values the card has, so a device page saves only its own
  const data = {
    ...month,
    series: (month.series ?? []).filter((s) => ids.includes(idOf(s)))
  };
  if (!data.end || data.series.length === 0) return false;
  const quote = (v: string) => `"${v.replace(/"/g, '""')}"`;
  const n = Math.max(...data.series.map((s) => s.v.length));
  const rows = Array.from({ length: n }, (_, i) =>
    [
      new Date((data.end - (n - 1 - i) * data.step) * 1000).toISOString(),
      ...data.series.map((s) => {
        const v = s.v[s.v.length - n + i];
        return v === null || v === undefined ? '' : v / 10;
      })
    ].join(',')
  );
  const head = [
    'time_utc',
    ...data.series.map((s) =>
      quote(
        `${name(s)}${s.name === 'seltemp' ? ' (set)' : ''} [${idOf(s)}] ${fahrenheit ? 'F' : 'C'}`
      )
    )
  ];
  saveBlob(
    new Blob([[head.join(','), ...rows].join('\n') + '\n'], { type: 'text/csv' }),
    'emsesp_temperature_history.csv'
  );
  return true;
};

export const TempHistoryCard = ({
  items,
  page,
  drag,
  onOff
}: {
  items: readonly SysItem[];
  page?: string; // on a device page only its values, without it (Dashboard) all of them
  drag?: TileDrag | undefined;
  onOff?: () => void; // this board doesn't record, so there is no card
}) => {
  const { LL, locale } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const [hours, setHours] = useState<number>(HOURS.day);
  const [picked, setPicked] = useState<Group>('heating');
  // lines the user switched, the other way round than they start
  const [switched, setSwitched] = usePersistState<string[]>(
    [],
    `temps-switched:${me.username}`
  );
  const [cursor, setCursor] = useState<number | null>(null);
  const {
    data: answer,
    error,
    send
  } = useRequest((h: number = HOURS.day) => readTempHistory(h), {
    force: true
  });
  useInterval(() => void send(hours), 300000);
  const name = useSeriesName(items);
  const fahrenheit = items.some((i) => i.dv.u === DeviceValueUOM.FAHRENHEIT);
  const data = answer && fahrenheit ? toFahrenheit(answer) : answer;
  useEffect(() => {
    if (data?.off) onOff?.();
  }, [data?.off, onOff]);
  // the range of the data shown: the old one stays until the new one is here
  const shownHours = data?.hours ?? hours;

  const all = fittedSeries(data?.series ?? [], items);
  const series = page
    ? all.filter((s) => onPage(s, page) || (page !== 'dhw' && isOutdoor(s)))
    : all;
  const measured = series.filter((s) => s.name !== 'seltemp');
  const setOf = (s: Serie) =>
    s.name === 'currtemp'
      ? series.find((o) => o.name === 'seltemp' && o.tag === s.tag)
      : undefined;
  const groups = GROUPS.filter((g) =>
    measured.some((s) => !isOutdoor(s) && groupOf(s) === g)
  );
  const group: Group = groups.includes(picked) ? picked : (groups[0] ?? 'heating');
  // the outdoor temperature is worth seeing next to anything but hot water
  const linesOf = (g: Group) =>
    measured.filter((s) => (isOutdoor(s) ? g !== 'dhw' : groupOf(s) === g));
  const lines = linesOf(group);
  // flow and return are what the boiler and heat pump pages are about, so there they
  // start shown, and what the user switches there is kept apart
  const showsFlow = page === 'boiler' || page === 'heatpump';
  const switchId = (s: Serie) => (showsFlow ? `${page}|${idOf(s)}` : idOf(s));
  const isHidden = (s: Serie) =>
    (HIDDEN_DEFAULT.test(s.name) &&
      !(showsFlow && (s.name === 'curflowtemp' || s.name === 'rettemp'))) !==
    switched.includes(switchId(s));
  const shown = lines.filter((s) => !isHidden(s));
  const colorOf = (s: Serie, among = lines): string => {
    if (isOutdoor(s)) return OUTDOOR_COLOR;
    if (isBoilerDhw(s)) return DHW_COLOR;
    // rooms first, so they get the warm colours
    const others = among
      .filter((o) => !isOutdoor(o) && !isBoilerDhw(o))
      .sort((a, b) => Number(b.name === 'currtemp') - Number(a.name === 'currtemp'));
    return PALETTE[others.indexOf(s) % PALETTE.length] ?? DHW_COLOR;
  };

  const groupLabel = (g: Group): string => {
    if (g === 'heating') return LL.SYS_GROUP_HEATING();
    if (g === 'dhw') return LL.SYS_DHW();
    if (g === 'hp') return LL.SYS_HP_OVERVIEW();
    const dev = g === 'solar' ? 'solar' : 'ventilation';
    return items.find((i) => i.devType === dev)?.typeName ?? dev;
  };

  const groupPage = (g: Group): string => {
    if (g === 'dhw') return 'dhw';
    if (g === 'solar') return 'solar';
    if (g === 'vent') return 'ventilation';
    if (g === 'hp' && items.some((i) => i.devType === 'heatpump')) return 'heatpump';
    return 'boiler';
  };

  // the axis always spans the whole day or week, newest value at the right
  const step = data?.step ?? (shownHours === HOURS.month ? 3600 : 900);
  const total = (shownHours * 3600) / step;
  const end = data?.end ?? 0;
  const values = shown
    .flatMap((s) => [...s.v, ...(setOf(s)?.v ?? [])])
    .filter((v): v is number => v !== null);
  const min = values.length ? Math.floor(Math.min(...values) / 100) * 10 : 0;
  const max = values.length ? Math.ceil(Math.max(...values) / 100) * 10 : 30;
  const span = Math.max(10, max - min);
  const tick = span > 40 ? 20 : span > 20 ? 10 : 5;

  const x = (age: number) => W - (age / (total - 1)) * (W - LEFT);
  const y = (deg: number) => 4 + (1 - (deg - min) / span) * (H - BOTTOM - 8);
  const path = (v: (number | null)[]) => {
    let d = '';
    let pen = false;
    v.forEach((value, i) => {
      if (value === null) {
        pen = false;
        return;
      }
      d += `${pen ? 'L' : 'M'}${x(v.length - 1 - i).toFixed(1)} ${y(value / 10).toFixed(1)}`;
      // a single sample still shows as a dot
      if (!pen) d += 'h0.1';
      pen = true;
    });
    return d;
  };

  const timeOf = (age: number) =>
    new Date((end - age * step) * 1000).toLocaleString(locale, {
      ...(shownHours === HOURS.week ? { weekday: 'short' } : {}),
      ...(shownHours === HOURS.month ? { day: 'numeric', month: 'numeric' } : {}),
      hour: '2-digit',
      minute: '2-digit'
    });
  const fmt = (v: number | null | undefined) =>
    v === null || v === undefined
      ? '–'
      : `${(v / 10).toLocaleString(locale, { maximumFractionDigits: 1 })}°`;
  const at = (v: (number | null)[]) => v[v.length - 1 - (cursor ?? 0)];
  // under the chart: the value at the cursor, without a cursor the one of right now
  const valueOf = (s: Serie) =>
    (cursor === null ? liveOf(items, s) : undefined) ?? at(s.v);

  // one mark every 6 hours, every midnight, or every 7th midnight
  const marks: { age: number; label: string }[] = [];
  let midnights = 0;
  for (let age = 0; end && age < total; age++) {
    const t = new Date((end - age * step) * 1000);
    // the first value of an hour or of a day, also when a step covers two hours
    const sinceHour = t.getMinutes() * 60;
    const sinceMidnight = t.getHours() * 3600 + sinceHour;
    if (
      shownHours === HOURS.day
        ? t.getHours() % 6 !== 0 || sinceHour >= step
        : sinceMidnight >= step
    )
      continue;
    if (shownHours === HOURS.month && midnights++ % 7 !== 0) continue;
    marks.push({
      age,
      label:
        shownHours === HOURS.day
          ? `${t.getHours()}:00`
          : t.toLocaleDateString(
              locale,
              shownHours === HOURS.week
                ? { weekday: 'short' }
                : { day: 'numeric', month: 'numeric' }
            )
    });
  }

  const download = () =>
    exportCsv(name, series.map(idOf), fahrenheit)
      .then((saved) => {
        if (!saved) toast.info(LL.SYS_TEMPS_EMPTY());
      })
      .catch((e: Error) => toast.error(e.message));

  const point = (clientX: number, box: DOMRect) => {
    const px = ((clientX - box.left) / box.width) * W;
    const age = Math.round(((W - px) / (W - LEFT)) * (total - 1));
    setCursor(Math.max(0, Math.min(total - 1, age)));
  };

  if (data?.off) return null; // boards with 4 MB flash
  // a device page without a value of its own has no card
  if (page && !measured.some((s) => !isOutdoor(s))) return null;

  return (
    <Tile
      icon="thermostat"
      title={LL.SYS_TEMPS()}
      link={
        page
          ? undefined
          : { to: `/dashboard/${groupPage(group)}`, label: groupLabel(group) }
      }
      drag={drag}
      summary={cursor !== null && end ? timeOf(cursor) : undefined}
    >
      <div className="sys-energy-hist-head">
        <strong>{fahrenheit ? '°F' : '°C'}</strong>
        {series.length > 0 && (
          <IconButton
            icon="download"
            label={LL.SYS_ENERGY_DOWNLOAD()}
            plain
            onClick={() => void download()}
          />
        )}
        <Segmented
          hideLabel
          label={LL.SYS_ENERGY_HISTORY()}
          options={[
            { value: String(HOURS.day), label: LL.SYS_ENERGY_HISTORY_DAY() },
            { value: String(HOURS.week), label: LL.SYS_TEMPS_WEEK() },
            { value: String(HOURS.month), label: LL.SYS_ENERGY_HISTORY_MONTH() }
          ]}
          value={String(hours)}
          onChange={(v) => {
            setHours(Number(v));
            setCursor(null);
            void send(Number(v));
          }}
        />
      </div>
      {groups.length > 1 && (
        <div className="sys-temps-groups">
          <Segmented
            hideLabel
            label={LL.SYS_TEMPS()}
            options={groups.map((g) => ({ value: g, label: groupLabel(g) }))}
            value={group}
            onChange={(v) => setPicked(v as Group)}
          />
        </div>
      )}
      {lines.length === 0 ? (
        <p className="sys-energy-hist-empty">
          {error ? error.message : data && LL.SYS_TEMPS_EMPTY()}
        </p>
      ) : (
        <>
          <svg
            viewBox={`0 0 ${W} ${H}`}
            width="100%"
            style={{ touchAction: 'pan-y' }}
            aria-hidden
            onPointerMove={(e) =>
              point(e.clientX, e.currentTarget.getBoundingClientRect())
            }
            onPointerDown={(e) =>
              point(e.clientX, e.currentTarget.getBoundingClientRect())
            }
            onPointerLeave={(e) => {
              if (e.pointerType === 'mouse') setCursor(null);
            }}
          >
            {Array.from(
              { length: Math.floor(span / tick) + 1 },
              (_, i) => min + i * tick
            ).map((deg) => (
              <g key={deg}>
                <line
                  x1={LEFT}
                  x2={W}
                  y1={y(deg)}
                  y2={y(deg)}
                  stroke="var(--border)"
                />
                <text
                  x={LEFT - 4}
                  y={y(deg) + 3}
                  textAnchor="end"
                  className="sys-temps-lbl"
                >
                  {deg}
                </text>
              </g>
            ))}
            {marks.map((m) => (
              <g key={m.age}>
                <line
                  x1={x(m.age)}
                  x2={x(m.age)}
                  y1={4}
                  y2={H - BOTTOM}
                  stroke="var(--border)"
                />
                <text
                  x={Math.min(W - 14, x(m.age))}
                  y={H - 3}
                  textAnchor="middle"
                  className="sys-temps-lbl"
                >
                  {m.label}
                </text>
              </g>
            ))}
            {shown.map((s) => (
              <g key={idOf(s)} fill="none" stroke={colorOf(s)} strokeLinecap="round">
                <path d={path(s.v)} strokeWidth={hours === HOURS.day ? 1.8 : 1.2} />
                {setOf(s) && (
                  <path
                    d={path(setOf(s)!.v)}
                    strokeWidth="1"
                    strokeDasharray="3 3"
                  />
                )}
              </g>
            ))}
            {cursor !== null && (
              <line
                x1={x(cursor)}
                x2={x(cursor)}
                y1={4}
                y2={H - BOTTOM}
                stroke="var(--text-3)"
              />
            )}
          </svg>
          {error && <p className="sys-energy-hist-summary">{error.message}</p>}
          {/* the names of every tab on top of each other, only this tab's visible: the card is as tall as
              the tallest one, so the cards below don't move when switching */}
          <div className="sys-temps-legends">
            {(groups.length ? groups : [group]).map((g) => {
              const names = linesOf(g);
              return (
                <div key={g} className={g === group ? undefined : 'other'}>
                  <div className="sys-temps-legend">
                    {names.map((s) => {
                      const off = isHidden(s);
                      const id = switchId(s);
                      const set = setOf(s);
                      return (
                        <button
                          key={id}
                          type="button"
                          aria-pressed={!off}
                          className={off ? 'off' : undefined}
                          onClick={() =>
                            setSwitched(
                              switched.includes(id)
                                ? switched.filter((h) => h !== id)
                                : [...switched, id]
                            )
                          }
                        >
                          <i style={{ background: colorOf(s, names) }} />
                          {name(s)} <b>{fmt(valueOf(s))}</b>
                          {set && <small> / {fmt(valueOf(set))}</small>}
                        </button>
                      );
                    })}
                  </div>
                  {names.some((s) => setOf(s)) && (
                    <p className="sys-energy-hist-summary">{LL.SYS_TEMPS_SET()}</p>
                  )}
                </div>
              );
            })}
          </div>
        </>
      )}
    </Tile>
  );
};
