import {
  type DragEvent,
  type ReactNode,
  useContext,
  useEffect,
  useMemo,
  useRef,
  useState
} from 'react';

import { Button, IconButton, cx } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { usePersistState } from 'utils';

import { AwayCard, hasAway } from './AwayCard';
import { EnergyCard, hasEnergyBreakdown } from './EnergyCard';
import { HomeHeader } from './HomeHeader';
import { HpSchematic, hasHpSchematic } from './HpSchematic';
import { ScheduleCard, hasSchedule } from './ScheduleCard';
import { SensorsTile } from './SensorsOverview';
import type { Sensors } from './SensorsOverview';
import {
  BoilerTile,
  CustomTile,
  DhwTile,
  HcTile,
  NotesTile,
  PinnedFavs,
  SummaryTile,
  type TileDrag,
  TileFoldContext,
  boilerVisible,
  dhwVisible,
  favsFor,
  heatingCircuits,
  summaryMenus,
  summaryVisible,
  typeNameOf
} from './Tiles';
import type { SysItem } from './model';
import { isHcManual } from './switchtime';
import type { Edits } from './useSystemData';

const HC_EXCLUDE = [
  'thermostat:hc/currtemp',
  'thermostat:hc/seltemp',
  'thermostat:hc/mode',
  'thermostat:hc/modetype',
  'thermostat:hc/tempautotemp',
  'thermostat:hc/switchtime',
  'thermostat:hc/switchtime1',
  'thermostat:hc/switchtime2'
];

const DHW_EXCLUDE = [
  'boiler:dhw/curtemp',
  'thermostat:dhw/settemp',
  'boiler:dhw/seltemp',
  'thermostat:dhw/mode',
  'thermostat:dhw/charge',
  'thermostat:dhw/onetime',
  'boiler:dhw/onetime'
];

const BOILER_EXCLUDE = [
  'boiler:outdoortemp',
  'boiler:curflowtemp',
  'boiler:rettemp',
  'boiler:syspress',
  'boiler:curburnpow',
  'boiler:burngas'
];

// the rows NotesTile always shows; a favorite among them would be listed twice
const NOTES_EXCLUDE = [
  'boiler:lastcode',
  'thermostat:lastcode',
  'boiler:servicecode',
  'boiler:maintenancemessage',
  'boiler:maintenance',
  'boiler:maintenancetime',
  'boiler:maintenancedate'
];

// must match .sys-tiles-masonry in System.css
const MASONRY_ROW = 4;
const MASONRY_GAP = 12;

// masonry like Home Assistant: every card spans as many small grid rows as it is tall, and dense
// placement puts it in the column with the most room left, keeping the order of the cards
const useMasonry = () => {
  const ref = useRef<HTMLDivElement>(null);
  useEffect(() => {
    const grid = ref.current;
    if (!grid) return;
    const fit = (el: HTMLElement) => {
      const h = el.getBoundingClientRect().height;
      el.style.gridRowEnd = `span ${Math.ceil((h + MASONRY_GAP) / MASONRY_ROW)}`;
    };
    const resize = new ResizeObserver((entries) => {
      for (const e of entries) fit(e.target as HTMLElement);
    });
    const watch = () => {
      resize.disconnect();
      for (const el of Array.from(grid.children)) resize.observe(el);
    };
    watch();
    const cards = new MutationObserver(watch);
    cards.observe(grid, { childList: true });
    return () => {
      resize.disconnect();
      cards.disconnect();
    };
  }, []);
  return ref;
};

const mergeOrder = (saved: string[], available: string[]): string[] => {
  const set = new Set(available);
  const out = saved.filter((id) => set.has(id));
  for (const id of available) {
    if (!out.includes(id)) out.push(id);
  }
  return out;
};

// a reordered list of the shown cards, with the saved cards that aren't shown right now (a time program
// in manual mode, a device that is offline) kept at their place, so they come back where they were
const keepUnshown = (saved: string[], next: string[]): string[] => {
  const shown = new Set(next);
  const out = [...next];
  saved.forEach((id, i) => {
    if (!shown.has(id)) out.splice(Math.min(i, out.length), 0, id);
  });
  return out;
};

// Home, the first page of the Dashboard: the most important things as tiles, easy to operate.
// Card order and folded cards are kept per user in this browser. Phones use "Edit layout" + up/down;
// desktop can also drag.
const Home = ({
  items,
  edits,
  sensors,
  favs = [],
  onReload
}: {
  items: readonly SysItem[];
  edits: Edits;
  sensors: Sensors;
  favs?: readonly SysItem[];
  onReload?: (() => Promise<void>) | undefined;
}) => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const [order, setOrder] = usePersistState<string[]>(
    [],
    `dashboard-order:${me.username}`
  );
  const [collapsed, setCollapsed] = usePersistState<string[]>(
    [],
    `dashboard-collapsed:${me.username}`
  );
  const [hidden, setHidden] = usePersistState<string[]>(
    [],
    `dashboard-hidden:${me.username}`
  );
  const [editing, setEditing] = useState(false);
  const masonry = useMasonry();
  const [dragging, setDragging] = useState<string | null>(null);
  const [over, setOver] = useState<string | null>(null);

  const dragOf = (id: string): TileDrag | undefined => {
    if (editing) return undefined; // buttons handle reorder in edit mode
    return {
      id,
      onDragStart: (e: DragEvent) => {
        e.dataTransfer.setData('text/plain', id);
        e.dataTransfer.effectAllowed = 'move';
        setDragging(id);
      },
      onDragEnd: () => {
        setDragging(null);
        setOver(null);
      }
    };
  };

  const multiDev = useMemo(() => {
    const devs = new Map<string, Set<number>>();
    for (const i of items) {
      if (!devs.has(i.devType)) devs.set(i.devType, new Set());
      devs.get(i.devType)?.add(i.devId);
    }
    return new Set([...devs].filter(([, ids]) => ids.size > 1).map(([t]) => t));
  }, [items]);

  const pin = (list: SysItem[]): ReactNode =>
    list.length > 0 ? (
      <PinnedFavs items={list} edits={edits} multiDev={multiDev} />
    ) : undefined;

  const visibleIds = useMemo(() => {
    const ids: string[] = [];
    const hcs = heatingCircuits(items);
    // time programs, away and holidays aren't used by a circuit in manual mode (still shown on the circuit's page)
    const onSchedule = hcs.filter((tag) => !isHcManual(items, tag));
    for (const tag of hcs) ids.push(tag);
    if (dhwVisible(items)) ids.push('dhw');
    if (hasAway(items) && (hcs.length === 0 || onSchedule.length > 0))
      ids.push('away');
    if (boilerVisible(items)) ids.push('boiler');
    if (hasHpSchematic(items)) ids.push('hp');
    if (hasEnergyBreakdown(items)) ids.push('energy');
    for (const tag of onSchedule) {
      if (hasSchedule(items, tag)) ids.push(`schedule:${tag}`);
    }
    for (const menu of summaryMenus()) {
      if (summaryVisible(menu, items)) ids.push(menu);
    }
    if (sensors.temps.length > 0) ids.push('sensors-temps');
    if (sensors.analogs.length > 0) ids.push('sensors-analogs');
    if (items.some((i) => i.devType === 'custom')) ids.push('custom');
    ids.push('notes');
    return ids;
  }, [items, sensors]);

  const orderedIds = mergeOrder(order, visibleIds);
  // hidden cards stay in Edit layout, dimmed, so they can be shown again
  const shownIds = editing
    ? orderedIds
    : orderedIds.filter((id) => !hidden.includes(id));

  const move = (fromId: string, toId: string) => {
    if (!fromId || fromId === toId) return;
    const base = mergeOrder(order, visibleIds);
    const from = base.indexOf(fromId);
    const to = base.indexOf(toId);
    if (from < 0 || to < 0) return;
    const next = [...base];
    next.splice(from, 1);
    next.splice(to, 0, fromId);
    setOrder(keepUnshown(order, next));
  };

  const moveBy = (id: string, delta: -1 | 1) => {
    const base = mergeOrder(order, visibleIds);
    const from = base.indexOf(id);
    const to = from + delta;
    if (from < 0 || to < 0 || to >= base.length) return;
    const next = [...base];
    next.splice(from, 1);
    next.splice(to, 0, id);
    setOrder(keepUnshown(order, next));
  };

  const toggleHidden = (id: string) =>
    setHidden(
      hidden.includes(id) ? hidden.filter((h) => h !== id) : [...hidden, id]
    );

  const toggleFold = (id: string) =>
    setCollapsed(
      collapsed.includes(id) ? collapsed.filter((c) => c !== id) : [...collapsed, id]
    );

  const renderCard = (id: string): ReactNode => {
    const drag = dragOf(id);
    if (/^hc\d$/.test(id)) {
      return (
        <HcTile
          tag={id}
          items={items}
          edits={edits}
          to={`/dashboard/${id}`}
          pinned={pin(favsFor(favs, (i) => i.tag === id, HC_EXCLUDE))}
          drag={drag}
          onReload={onReload}
        />
      );
    }
    switch (id) {
      case 'dhw':
        return (
          <DhwTile
            items={items}
            edits={edits}
            to="/dashboard/dhw"
            pinned={pin(favsFor(favs, (i) => i.menu === 'dhw', DHW_EXCLUDE))}
            drag={drag}
          />
        );
      case 'away':
        return (
          <AwayCard
            items={items}
            to="/dashboard/thermostat"
            onReload={onReload}
            drag={drag}
          />
        );
      case 'boiler':
        return (
          <BoilerTile
            items={items}
            to="/dashboard/boiler"
            pinned={pin(
              favsFor(
                favs,
                (i) => i.menu === 'boiler' && !i.key.includes(':hp'),
                BOILER_EXCLUDE
              )
            )}
            drag={drag}
          />
        );
      case 'hp':
        return (
          <HpSchematic
            items={items}
            to="/dashboard/boiler"
            pinned={pin(
              favsFor(favs, (i) => i.menu === 'boiler' && i.key.includes(':hp'))
            )}
            drag={drag}
          />
        );
      case 'energy':
        return (
          <EnergyCard
            items={items}
            to="/dashboard/energy"
            pinned={pin(favsFor(favs, (i) => i.menu === 'energy'))}
            drag={drag}
          />
        );
      case 'sensors-temps':
        return (
          <SensorsTile
            sensors={sensors}
            kind="temps"
            to="/dashboard/sensors"
            drag={drag}
          />
        );
      case 'sensors-analogs':
        return (
          <SensorsTile
            sensors={sensors}
            kind="analogs"
            to="/dashboard/sensors"
            drag={drag}
          />
        );
      case 'custom':
        return <CustomTile items={items} to="/dashboard/custom" drag={drag} />;
      case 'notes':
        return (
          <NotesTile
            items={items}
            pinned={pin(favsFor(favs, (i) => i.menu === 'service', NOTES_EXCLUDE))}
            drag={drag}
            onReload={onReload}
          />
        );
      default: {
        const sched = /^schedule:(hc\d)$/.exec(id);
        if (sched) {
          const tag = sched[1]!;
          return (
            <ScheduleCard
              items={items}
              tag={tag}
              to={`/dashboard/${tag}`}
              onReload={onReload}
              drag={drag}
            />
          );
        }
        if (summaryMenus().includes(id)) {
          return (
            <SummaryTile
              menu={id}
              title={typeNameOf(items, id)}
              items={items}
              to={`/dashboard/${id}`}
              pinned={pin(favsFor(favs, (i) => i.menu === id))}
              drag={drag}
            />
          );
        }
        return null;
      }
    }
  };

  return (
    <>
      <HomeHeader items={items} />
      <div className="sys-layout-bar">
        <Button
          size="sm"
          color={editing ? 'primary' : 'neutral'}
          icon={editing ? 'check' : 'edit'}
          onClick={() => {
            setEditing((e) => !e);
            setDragging(null);
            setOver(null);
          }}
        >
          {editing ? LL.SYS_DASHBOARD_DONE_LAYOUT() : LL.SYS_DASHBOARD_EDIT_LAYOUT()}
        </Button>
        {editing && order.length > 0 && (
          <Button
            size="sm"
            color="neutral"
            icon="settings_backup_restore"
            onClick={() => setOrder([])}
          >
            {LL.SYS_DASHBOARD_ORDER_RESET()}
          </Button>
        )}
      </div>
      <div
        ref={masonry}
        className={cx('sys-tiles sys-tiles-masonry', editing && 'sys-tiles-editing')}
      >
        {shownIds.map((id, index) => {
          const node = renderCard(id);
          if (!node) return null;
          const folded = collapsed.includes(id);
          const isHidden = hidden.includes(id);
          return (
            <div
              key={id}
              className={cx(
                'sys-card',
                editing && 'sys-card-editing',
                editing && isHidden && 'sys-card-hidden',
                dragging === id && 'dragging',
                over === id && dragging && dragging !== id && 'drag-over'
              )}
              onDragOver={
                editing
                  ? undefined
                  : (e) => {
                      e.preventDefault();
                      e.dataTransfer.dropEffect = 'move';
                      if (over !== id) setOver(id);
                    }
              }
              onDragLeave={
                editing ? undefined : () => setOver((o) => (o === id ? null : o))
              }
              onDrop={
                editing
                  ? undefined
                  : (e) => {
                      e.preventDefault();
                      const from = e.dataTransfer.getData('text/plain') || dragging;
                      if (from) move(from, id);
                      setDragging(null);
                      setOver(null);
                    }
              }
            >
              {editing && (
                <div className="sys-card-reorder">
                  <IconButton
                    icon={isHidden ? 'visibility' : 'visibility_off'}
                    label={
                      isHidden
                        ? LL.SYS_DASHBOARD_SHOW_CARD()
                        : LL.SYS_DASHBOARD_HIDE_CARD()
                    }
                    plain
                    onClick={() => toggleHidden(id)}
                  />
                  <IconButton
                    icon="arrow_upward"
                    label={LL.MOVE_UP()}
                    plain
                    disabled={index === 0}
                    onClick={() => moveBy(id, -1)}
                  />
                  <IconButton
                    icon="arrow_downward"
                    label={LL.MOVE_DOWN()}
                    plain
                    disabled={index === shownIds.length - 1}
                    onClick={() => moveBy(id, 1)}
                  />
                </div>
              )}
              <TileFoldContext.Provider
                value={{ collapsed: folded, toggle: () => toggleFold(id) }}
              >
                {node}
              </TileFoldContext.Provider>
            </div>
          );
        })}
      </div>
    </>
  );
};

export default Home;
