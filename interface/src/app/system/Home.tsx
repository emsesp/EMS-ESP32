import {
  type DragEvent,
  type ReactNode,
  useContext,
  useMemo,
  useState
} from 'react';

import { Button, IconButton, cx } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { usePersistState } from 'utils';

import { AwayCard, hasAway } from './AwayCard';
import { EebusCard, hasEebus } from './EebusCard';
import { EnergyCard, hasEnergyBreakdown } from './EnergyCard';
import { HeatCurveCard, hasHeatCurve } from './HeatCurveCard';
import { HeatLossCard, useHeatLoss } from './HeatLossCard';
import { HomeHeader, TitleActions } from './HomeHeader';
import { HpSchematic, hasHpSchematic } from './HpSchematic';
import { PriceCard, hasPrice, usePrice } from './PriceCard';
import { ScheduleCard, hasSchedule } from './ScheduleCard';
import { SensorsTile } from './SensorsOverview';
import type { Sensors } from './SensorsOverview';
import { StartsCard, hasStarts } from './StartsCard';
import { TempHistoryCard, hasTemps } from './TempHistoryCard';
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
import { VentCard, hasVentSchematic } from './VentCard';
import { type SysItem, dhwTempItem, freshWater } from './model';
import { isHcManual } from './switchtime';
import { useMasonry } from './useMasonry';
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

// the time program and heat curve once had a card per circuit (schedule:hc1, curve:hc2)
const cardId = (id: string): string => id.replace(/^(schedule|curve):hc\d$/, '$1');
const cardIds = (saved: readonly string[]): string[] => [
  ...new Set(saved.map(cardId))
];

const mergeOrder = (saved: string[], available: string[]): string[] => {
  const set = new Set(available);
  const out = cardIds(saved).filter((id) => set.has(id));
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
  cardIds(saved).forEach((id, i) => {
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
  tempsOff,
  onTempsOff,
  onReload
}: {
  items: readonly SysItem[];
  edits: Edits;
  sensors: Sensors;
  favs?: readonly SysItem[];
  tempsOff: boolean; // this board doesn't record temperatures
  onTempsOff: () => void;
  onReload?: (() => Promise<void>) | undefined;
}) => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const [order, setOrder] = usePersistState<string[]>(
    [],
    `dashboard-order:${me.username}`
  );
  const [savedCollapsed, setCollapsed] = usePersistState<string[]>(
    [],
    `dashboard-collapsed:${me.username}`
  );
  const [savedHidden, setHidden] = usePersistState<string[]>(
    [],
    `dashboard-hidden:${me.username}`
  );
  const collapsed = cardIds(savedCollapsed);
  const hidden = cardIds(savedHidden);
  const price = usePrice(!hidden.includes('price'));
  const showPrice = hasPrice(price);
  // the circuit the time program and heat curve cards show
  const [hcPick, setHcPick] = usePersistState<string>(
    '',
    `dashboard-circuit:${me.username}`
  );
  const [editing, setEditing] = useState(false);
  // only with a result; until then the Energy page says what is missing. Hidden cards show in Edit layout
  const loss = useHeatLoss(
    (editing || !hidden.includes('loss')) && hasEnergyBreakdown(items)
  );
  const showLoss = !!loss?.fit;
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

  const pin = (list: SysItem[], cmdList = false): ReactNode =>
    list.length > 0 ? (
      <PinnedFavs items={list} edits={edits} multiDev={multiDev} cmdList={cmdList} />
    ) : undefined;

  const hcs = useMemo(() => heatingCircuits(items), [items]);
  // time programs, away and holidays aren't used by a circuit in manual mode (still shown on the circuit's page)
  const schedTags = useMemo(
    () => [
      ...hcs.filter((tag) => !isHcManual(items, tag) && hasSchedule(items, tag)),
      // hot water and circulation have a time program of their own
      ...['dhw', 'circ'].filter((tag) => hasSchedule(items, tag))
    ],
    [hcs, items]
  );
  const curveTags = useMemo(
    () => hcs.filter((tag) => hasHeatCurve(items, tag)),
    [hcs, items]
  );
  const pickOf = (tags: readonly string[]): string =>
    tags.includes(hcPick) ? hcPick : (tags[0] ?? '');

  const visibleIds = useMemo(() => {
    const ids: string[] = [];
    const onSchedule = hcs.filter((tag) => !isHcManual(items, tag));
    for (const tag of hcs) ids.push(tag);
    if (dhwVisible(items)) ids.push('dhw');
    if (hasAway(items) && (hcs.length === 0 || onSchedule.length > 0))
      ids.push('away');
    if (boilerVisible(items)) ids.push('boiler');
    if (hasHpSchematic(items)) ids.push('hp');
    if (hasEnergyBreakdown(items)) ids.push('energy');
    if (hasTemps(items) && !tempsOff) ids.push('temps');
    if (hasStarts(items)) ids.push('starts');
    if (showLoss) ids.push('loss');
    if (showPrice) ids.push('price');
    if (hasEebus(items)) ids.push('eebus');
    // a tall card: before the short ones, which then fill up the shorter columns
    ids.push('notes');
    if (schedTags.length > 0) ids.push('schedule');
    if (curveTags.length > 0) ids.push('curve');
    for (const menu of summaryMenus()) {
      if (summaryVisible(menu, items)) ids.push(menu);
    }
    if (sensors.temps.length > 0) ids.push('sensors-temps');
    if (sensors.analogs.length > 0) ids.push('sensors-analogs');
    if (items.some((i) => i.devType === 'custom')) ids.push('custom');
    return ids;
  }, [items, sensors, hcs, schedTags, curveTags, showLoss, showPrice, tempsOff]);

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

  const toggleEditing = () => {
    setEditing((e) => !e);
    setDragging(null);
    setOver(null);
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
          onReload={onReload}
        />
      );
    }
    switch (id) {
      case 'dhw': {
        const station = freshWater(items);
        return (
          <DhwTile
            items={items}
            edits={edits}
            to="/dashboard/dhw"
            pinned={pin(
              favsFor(
                favs,
                (i) => i.menu === 'dhw' && i !== station?.temp && i !== station?.set,
                [
                  // the set temperatures of the buffer tank are not on the card
                  ...DHW_EXCLUDE.filter(
                    (k) => !station || !/\/(set|sel)temp$/.test(k)
                  ),
                  // TW1, when the card shows it
                  dhwTempItem(items)?.key ?? ''
                ]
              )
            )}
            drag={drag}
            onReload={onReload}
          />
        );
      }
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
      case 'temps':
        return <TempHistoryCard items={items} drag={drag} onOff={onTempsOff} />;
      case 'starts':
        return <StartsCard items={items} to="/dashboard/boiler" drag={drag} />;
      case 'loss':
        return (
          <HeatLossCard
            items={items}
            result={loss}
            to="/dashboard/energy"
            drag={drag}
          />
        );
      case 'price':
        return price ? <PriceCard price={price} to="/energy" drag={drag} /> : null;
      case 'eebus':
        return (
          <EebusCard
            items={items}
            to="/dashboard/other"
            onReload={onReload}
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
            // a reset command has many options, a row of buttons takes too much room here (#3614)
            pinned={pin(
              favsFor(favs, (i) => i.menu === 'service', NOTES_EXCLUDE),
              true
            )}
            drag={drag}
            onReload={onReload}
          />
        );
      case 'schedule': {
        const tag = pickOf(schedTags);
        return (
          <ScheduleCard
            items={items}
            tag={tag}
            tags={schedTags}
            onTag={setHcPick}
            to={`/dashboard/${tag === 'circ' ? 'dhw' : tag}`}
            onReload={onReload}
            drag={drag}
          />
        );
      }
      case 'curve': {
        const tag = pickOf(curveTags);
        return (
          <HeatCurveCard
            items={items}
            tag={tag}
            tags={curveTags}
            onTag={setHcPick}
            to={`/dashboard/${tag}`}
            drag={drag}
          />
        );
      }
      default: {
        // same card id as the Ventilation summary it replaces, so its place and fold state stay
        if (id === 'ventilation' && hasVentSchematic(items)) {
          return (
            <VentCard
              items={items}
              title={typeNameOf(items, id)}
              to="/dashboard/ventilation"
              pinned={pin(favsFor(favs, (i) => i.menu === id))}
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
      {!editing && (
        <TitleActions>
          <IconButton
            icon="edit"
            label={LL.SYS_DASHBOARD_EDIT_LAYOUT()}
            onClick={toggleEditing}
          />
        </TitleActions>
      )}
      <HomeHeader items={items} />
      {editing && (
        <div className="sys-layout-bar">
          <Button size="sm" icon="check" onClick={toggleEditing}>
            {LL.SYS_DASHBOARD_DONE_LAYOUT()}
          </Button>
          {order.length > 0 && (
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
      )}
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
