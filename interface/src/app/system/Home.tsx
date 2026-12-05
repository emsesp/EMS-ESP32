import {
  type DragEvent,
  type ReactNode,
  useContext,
  useMemo,
  useState
} from 'react';

import { cx } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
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
  boilerVisible,
  dhwVisible,
  favsFor,
  heatingCircuits,
  summaryMenus,
  summaryVisible,
  typeNameOf
} from './Tiles';
import type { SysItem } from './model';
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

const mergeOrder = (saved: string[], available: string[]): string[] => {
  const set = new Set(available);
  const out = saved.filter((id) => set.has(id));
  for (const id of available) {
    if (!out.includes(id)) out.push(id);
  }
  return out;
};

// Home, the first page of the Dashboard: the most important things as tiles, easy to operate. The favorites
// have their own page in the menu. Card order is kept per user in this browser; drag a card title to reorder.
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
  const { me } = useContext(AuthenticatedContext);
  const [order, setOrder] = usePersistState<string[]>(
    [],
    `dashboard-order:${me.username}`
  );
  const [dragging, setDragging] = useState<string | null>(null);
  const [over, setOver] = useState<string | null>(null);

  const dragOf = (id: string): TileDrag => ({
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
  });

  const pin = (list: SysItem[]): ReactNode =>
    list.length > 0 ? <PinnedFavs items={list} /> : undefined;

  const visibleIds = useMemo(() => {
    const ids: string[] = [];
    for (const tag of heatingCircuits(items)) ids.push(tag);
    if (dhwVisible(items)) ids.push('dhw');
    if (hasAway(items)) ids.push('away');
    if (boilerVisible(items)) ids.push('boiler');
    if (hasHpSchematic(items)) ids.push('hp');
    if (hasEnergyBreakdown(items)) ids.push('energy');
    if (hasSchedule(items)) ids.push('schedule');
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

  const move = (fromId: string, toId: string) => {
    if (!fromId || fromId === toId) return;
    const base = mergeOrder(order, visibleIds);
    const from = base.indexOf(fromId);
    const to = base.indexOf(toId);
    if (from < 0 || to < 0) return;
    const next = [...base];
    next.splice(from, 1);
    next.splice(to, 0, fromId);
    setOrder(next);
  };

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
      case 'schedule': {
        const hc0 = heatingCircuits(items)[0] ?? 'hc1';
        return (
          <ScheduleCard
            items={items}
            to={`/dashboard/${hc0}`}
            onReload={onReload}
            drag={drag}
          />
        );
      }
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
            pinned={pin(favsFor(favs, (i) => i.menu === 'service'))}
            drag={drag}
          />
        );
      default:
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
  };

  return (
    <>
      <HomeHeader items={items} />
      <div className="sys-tiles">
        {orderedIds.map((id) => {
          const node = renderCard(id);
          if (!node) return null;
          return (
            <div
              key={id}
              className={cx(
                'sys-card',
                dragging === id && 'dragging',
                over === id && dragging && dragging !== id && 'drag-over'
              )}
              onDragOver={(e) => {
                e.preventDefault();
                e.dataTransfer.dropEffect = 'move';
                if (over !== id) setOver(id);
              }}
              onDragLeave={() => setOver((o) => (o === id ? null : o))}
              onDrop={(e) => {
                e.preventDefault();
                const from = e.dataTransfer.getData('text/plain') || dragging;
                if (from) move(from, id);
                setDragging(null);
                setOver(null);
              }}
            >
              {node}
            </div>
          );
        })}
      </div>
    </>
  );
};

export default Home;
