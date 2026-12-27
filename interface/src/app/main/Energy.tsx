import { useEffect, useMemo, useRef, useState } from 'react';
import { useBlocker } from 'react-router';

import {
  fetchPrice,
  previewScenarios,
  readPrice,
  readPriceSettings,
  readProfiles,
  readScenarios,
  runScenarios,
  writePriceSettings,
  writeScenarios
} from 'api/app';

import { useRequest } from 'alova/client';
import { priceWarnings } from 'app/system/price';
import BlockNavigation from 'components/routing/BlockNavigation';
import {
  Button,
  IconButton,
  Listbox,
  Loader,
  ProgressBar,
  Section,
  Stat,
  Switch,
  Table,
  Tag,
  TextField,
  toast
} from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';
import { formFields, formatDateTimeMinutes } from 'utils';

import { ChangesBar } from './ChangesBar';
import './Energy.css';
import EntityDialog from './EntityDialog';
import { newId } from './ListPage';
import type {
  PricePreview,
  PriceSettings,
  ScenarioCondition,
  ScenarioItem
} from './types';
import { scenarioItemValidation } from './validators';

const REGIONS = [
  'AT',
  'BE',
  'DE-LU',
  'DK1',
  'DK2',
  'EE',
  'FI',
  'FR',
  'LT',
  'LV',
  'NL',
  'NO1',
  'NO2',
  'NO3',
  'NO4',
  'NO5',
  'PL',
  'SE1',
  'SE2',
  'SE3',
  'SE4'
];

const OP_OPTIONS = [
  { value: '<', label: '<' },
  { value: '<=', label: '<=' },
  { value: '>', label: '>' },
  { value: '>=', label: '>=' },
  { value: '==', label: '==' },
  { value: '!=', label: '!=' }
];

const DAYS_OPTIONS = [
  { value: 'always', labelKey: 'SCENARIO_DAYS_ALWAYS' as const },
  { value: 'weekdays', labelKey: 'SCENARIO_DAYS_WEEKDAYS' as const },
  { value: 'weekend', labelKey: 'SCENARIO_DAYS_WEEKEND' as const }
];

const emptyCondition = (): ScenarioCondition => ({
  entity: '',
  op: '>=',
  value: ''
});

const emptyScenario = (id: number, priority: number): ScenarioItem => ({
  id,
  name: '',
  active: true,
  priority,
  on_match: 'stop',
  days: 'always',
  hours: [],
  price_under: null,
  price_over: null,
  pct_over_avg: null,
  pct_under_avg: null,
  among_lowest_n: null,
  among_highest_n: null,
  conditions: [],
  profile: ''
});

type OptKey =
  | 'price_under'
  | 'price_over'
  | 'pct_over_avg'
  | 'pct_under_avg'
  | 'among_lowest_n'
  | 'among_highest_n';

// the input stays open while its text is empty or mid-edit (e.g. "-"); empty is saved as unset
const OptField = ({
  label,
  name,
  value,
  onChange
}: {
  label: string;
  name: string;
  value: string | number | null | undefined;
  onChange: (v: string | null) => void;
}) => {
  const text = value === null || value === undefined ? '' : String(value);
  const [enabled, setEnabled] = useState(text !== '');
  return (
    <>
      <Switch
        label={label}
        checked={enabled}
        onChange={(on) => {
          setEnabled(on);
          onChange(on ? text || '0' : null);
        }}
      />
      {enabled && (
        <TextField
          label={label}
          name={name}
          type="number"
          fullWidth
          value={text}
          onChange={(e) => onChange(e.target.value)}
        />
      )}
    </>
  );
};

// hour rows with a bar scaled to the day's price range (matches the wireframe)
const PreviewBars = ({ preview }: { preview: PricePreview }) => {
  const prices = preview.hours.map((h) => Number(h.price));
  const min = Math.min(...prices);
  const max = Math.max(...prices);
  const span = Math.max(max - min, 0.001);
  const avg = prices.reduce((a, b) => a + b, 0) / (prices.length || 1);

  return (
    <div className="price-prev">
      {preview.hours.map((h) => {
        const p = Number(h.price);
        const pct = Math.max(0, Math.min(100, ((p - min) / span) * 100));
        const who = [h.scenario, h.profile].filter(Boolean).join(' / ') || '-';
        return (
          <div className="price-prev-row" key={h.hour}>
            <span className="price-prev-h">{String(h.hour).padStart(2, '0')}</span>
            <span className="price-prev-sc" title={who}>
              {who}
            </span>
            <ProgressBar
              className="price-prev-bar"
              value={pct}
              color={p > avg ? 'warning' : 'primary'}
              label={`${String(h.hour).padStart(2, '0')} ${who} ${h.price}`}
            />
            <span className="price-prev-p">{h.price}</span>
          </div>
        );
      })}
    </div>
  );
};

const Energy = () => {
  const { LL, locale } = useI18nContext();
  const [settings, setSettings] = useState<PriceSettings>();
  const [scenarios, setScenarios] = useState<ScenarioItem[]>([]);
  const [editing, setEditing] = useState<ScenarioItem>();
  const [preview, setPreview] = useState<PricePreview>();
  const [dirtySettings, setDirtySettings] = useState(false);
  const [dirtyScenarios, setDirtyScenarios] = useState(false);

  const { send: doPreview } = useRequest(previewScenarios, { immediate: false })
    .onSuccess(({ data }) => setPreview(data))
    .onError((e) => toast.error(String(e.error?.message || e.error)));

  // the hourly prices are loaded with every price update, so they follow a fetch and saved changes
  const wasFetching = useRef(false);
  const { data: price, send: reloadPrice } = useRequest(readPrice, {
    force: true
  }).onSuccess(({ data }) => {
    if (
      wasFetching.current &&
      !data.fetching &&
      (data.error || data.status === 'error')
    ) {
      toast.error(LL.PRICE_FETCH_FAILED());
    }
    wasFetching.current = !!data.fetching;
    if (!data.enabled || !data.hours) {
      setPreview(undefined);
    } else if (!data.fetching) {
      void doPreview();
    }
  });

  // the gateway fetches in the background, ask again until it is done
  useEffect(() => {
    if (!price?.fetching) return;
    const timer = setInterval(() => void reloadPrice(), 3000);
    return () => clearInterval(timer);
  }, [price?.fetching, reloadPrice]);

  const lastFetch =
    price?.fetched_at && price.fetched_at > 0
      ? formatDateTimeMinutes(new Date(price.fetched_at * 1000), locale)
      : undefined;

  const { send: reloadSettings, loading: loadingSettings } = useRequest(
    readPriceSettings,
    { force: true }
  ).onSuccess(({ data }) => {
    setSettings(data);
    setDirtySettings(false);
  });

  const { send: reloadScenariosList, loading: loadingScenarios } = useRequest(
    readScenarios,
    { force: true }
  ).onSuccess(({ data }) => {
    setScenarios([...data.scenarios].sort((a, b) => a.priority - b.priority));
    setDirtyScenarios(false);
  });

  const dirtyCount = (dirtySettings ? 1 : 0) + (dirtyScenarios ? 1 : 0);
  const blocker = useBlocker(dirtyCount > 0);

  const { data: profiles } = useRequest(readProfiles, { force: true });
  const profileOptions = useMemo(
    () =>
      (profiles ?? []).map((p) => ({
        value: p.name,
        label: `${p.name} (${p.steps.length})`
      })),
    [profiles]
  );

  const { send: saveSettings, loading: savingSettings } = useRequest(
    (body: PriceSettings) => writePriceSettings(body),
    { immediate: false }
  )
    .onSuccess(() => {
      setDirtySettings(false);
      toast.success(LL.PRICE_SETTINGS_UPDATED());
      void reloadPrice();
    })
    .onError((e) => toast.error(String(e.error?.message || e.error)));

  const { send: saveScenarios, loading: savingScenarios } = useRequest(
    (items: ScenarioItem[]) =>
      writeScenarios({
        scenarios: items.map((s, i) => ({ ...s, priority: i, id: s.id || i + 1 }))
      }),
    { immediate: false }
  )
    .onSuccess(() => {
      setDirtyScenarios(false);
      toast.success(LL.SCENARIOS_UPDATED());
      void reloadPrice();
    })
    .onError((e) => toast.error(String(e.error?.message || e.error)));

  const saving = savingSettings || savingScenarios;
  const discarding = loadingSettings || loadingScenarios;

  const discard = () => {
    void reloadSettings();
    void reloadScenariosList();
    setEditing(undefined);
  };

  const save = () => {
    void (async () => {
      if (dirtySettings && settings) {
        // number fields can hold partly typed text like "0." or NaN when empty
        await saveSettings({
          ...settings,
          vat_percent: Number(settings.vat_percent) || 0,
          markup: Number(settings.markup) || 0
        });
      }
      if (dirtyScenarios) {
        await saveScenarios(scenarios);
      }
    })();
  };

  const { send: doFetch } = useRequest(fetchPrice, { immediate: false })
    .onSuccess(() => {
      toast.success(LL.PRICE_FETCH_QUEUED());
      void reloadPrice();
    })
    .onError((e) => toast.error(String(e.error?.message || e.error)));

  const { send: doRun } = useRequest((force: boolean) => runScenarios({ force }), {
    immediate: false
  })
    .onSuccess(() => toast.success(LL.SCENARIO_RUN_OK()))
    .onError((e) => toast.error(String(e.error?.message || e.error)));

  const patchSettings = (patch: Partial<PriceSettings>) => {
    setSettings((s) => (s ? { ...s, ...patch } : s));
    setDirtySettings(true);
  };
  const priceFields = formFields(settings, patchSettings);

  const move = (index: number, dir: -1 | 1) => {
    const next = [...scenarios];
    const j = index + dir;
    if (j < 0 || j >= next.length) return;
    [next[index], next[j]] = [next[j]!, next[index]!];
    setScenarios(next.map((s, i) => ({ ...s, priority: i })));
    setDirtyScenarios(true);
  };

  const saveEditing = (item: ScenarioItem) => {
    setScenarios((list) => {
      const exists = list.some((s) => s.id === item.id);
      const next = exists
        ? list.map((s) => (s.id === item.id ? item : s))
        : [...list, item];
      return next.map((s, i) => ({ ...s, priority: i }));
    });
    setDirtyScenarios(true);
    setEditing(undefined);
  };

  const removeEditing = () => {
    if (!editing) return;
    setScenarios((list) =>
      list.filter((s) => s.id !== editing.id).map((s, i) => ({ ...s, priority: i }))
    );
    setDirtyScenarios(true);
    setEditing(undefined);
  };

  const optField = (
    label: string,
    key: OptKey,
    values: ScenarioItem,
    set: (patch: Partial<ScenarioItem>) => void
  ) => (
    <OptField
      label={label}
      name={key}
      value={values[key]}
      onChange={(v) => set({ [key]: v })}
    />
  );

  return (
    <>
      <Section
        desc={`${LL.SPOT_PRICE_HELP()}. ${LL.SPOT_PRICE_DISCLAIMER()}.`}
        actions={
          <Button
            icon="refresh"
            onClick={() => void doFetch()}
            disabled={!price?.enabled || price.fetching}
          >
            {LL.PRICE_FETCH_NOW()}
          </Button>
        }
      >
        {settings && (
          <>
            <div style={{ marginBottom: 8 }}>
              <Switch
                label={LL.ENABLE_SPOT_PRICE()}
                checked={settings.enabled}
                onChange={(enabled) => patchSettings({ enabled })}
              />
            </div>
            <div className="price-fields">
              <Listbox
                label={LL.PRICE_REGION()}
                options={REGIONS.map((r) => ({ value: r, label: r }))}
                value={settings.region}
                onChange={(region) => patchSettings({ region })}
              />
              <TextField
                label={LL.PRICE_VAT()}
                {...priceFields.number('vat_percent')}
              />
              <TextField
                label={LL.PRICE_MARKUP()}
                {...priceFields.number('markup')}
              />
              <Listbox
                className="field-provider"
                label={LL.PRICE_PROVIDER()}
                options={[{ value: 'energy-charts', label: 'energy-charts' }]}
                value={
                  settings.provider === 'energy_charts'
                    ? 'energy-charts'
                    : settings.provider
                }
                onChange={(provider) => patchSettings({ provider })}
              />
            </div>
            <p className="cap price-provider-meta">
              {LL.PRICE_PROVIDER_URL({ region: settings.region })}
              <br />
              {LL.PRICE_PROVIDER_FORMAT()}
            </p>
            <div style={{ marginTop: 12 }}>
              <Switch
                label={LL.PRICE_SHADOW()}
                checked={settings.shadow}
                helperText={LL.PRICE_SHADOW_HELP()}
                onChange={(shadow) => patchSettings({ shadow })}
              />
            </div>
          </>
        )}

        <div
          aria-disabled={!settings?.enabled}
          style={{
            display: 'grid',
            gridTemplateColumns: 'repeat(auto-fill, minmax(140px, 1fr))',
            gap: 8,
            marginTop: 12,
            opacity: settings?.enabled ? 1 : 0.45
          }}
        >
          <Stat
            value={
              price?.current != null ? `${price.current} ${price.currency}/kWh` : '-'
            }
            label={LL.PRICE_CURRENT()}
          />
          <Stat
            value={price?.average != null ? String(price.average) : '-'}
            label={LL.PRICE_AVERAGE()}
          />
          <Stat
            value={price?.min != null ? String(price.min) : '-'}
            label={LL.PRICE_MIN()}
          />
          <Stat
            value={price?.max != null ? String(price.max) : '-'}
            label={LL.PRICE_MAX()}
          />
          <Stat
            value={price?.rank != null ? `${price.rank}/24` : '-'}
            label={LL.PRICE_RANK()}
          />
        </div>
        {price?.enabled &&
          priceWarnings(price, LL).map((w) => (
            <p
              key={w}
              className="cap"
              style={{ margin: '8px 0 0', color: 'var(--warning)' }}
            >
              {w}
            </p>
          ))}
        {lastFetch && (
          <p className="cap" style={{ margin: '8px 0 0' }}>
            {LL.PRICE_LAST_FETCH()}: {lastFetch}
          </p>
        )}
      </Section>

      <Section
        title={LL.SCENARIOS()}
        desc={`${LL.SCENARIOS_HELP()}.`}
        actions={
          <>
            <Button icon="play_arrow" onClick={() => void doRun(false)}>
              {LL.RUN()}
            </Button>
            <Button
              icon="add"
              onClick={() =>
                setEditing(emptyScenario(newId(scenarios), scenarios.length))
              }
            >
              {LL.ADD(0)}
            </Button>
          </>
        }
      >
        <div className="tbl-wrap">
          <Table stack>
            <thead>
              <tr>
                <th />
                <th>{LL.NAME(0)}</th>
                <th>{LL.PROFILE()}</th>
                <th />
              </tr>
            </thead>
            <tbody>
              {scenarios.map((s, i) => (
                <tr key={s.id} onClick={() => setEditing({ ...s })}>
                  <td>
                    <IconButton
                      icon="arrow_upward"
                      label={LL.MOVE_UP()}
                      onClick={(e) => {
                        e.stopPropagation();
                        move(i, -1);
                      }}
                    />
                    <IconButton
                      icon="arrow_downward"
                      label={LL.MOVE_DOWN()}
                      onClick={(e) => {
                        e.stopPropagation();
                        move(i, 1);
                      }}
                    />
                  </td>
                  <td>
                    {s.name}
                    {!s.active && <Tag kind="muted">{LL.INACTIVE(0)}</Tag>}
                  </td>
                  <td>{s.profile || '-'}</td>
                  <td />
                </tr>
              ))}
              {scenarios.length === 0 && (
                <tr>
                  <td colSpan={4} className="tbl-empty">
                    {LL.SCENARIO_NONE()}
                  </td>
                </tr>
              )}
            </tbody>
          </Table>
        </div>
      </Section>

      {!preview && price?.fetching && (
        <Section>
          <Loader />
        </Section>
      )}
      {preview && (
        <Section title={LL.SCENARIO_PREVIEW_TITLE({ date: preview.date })}>
          <PreviewBars preview={preview} />
        </Section>
      )}

      {editing && (
        <EntityDialog
          title={
            scenarios.some((s) => s.id === editing.id)
              ? LL.EDIT_SCENARIO()
              : LL.ADD_SCENARIO()
          }
          item={editing}
          creating={!scenarios.some((s) => s.id === editing.id)}
          validator={() =>
            scenarioItemValidation(
              scenarios,
              scenarios.some((s) => s.id === editing.id) ? editing.name : undefined
            )
          }
          onClose={() => setEditing(undefined)}
          onSave={saveEditing}
          onRemove={
            scenarios.some((s) => s.id === editing.id) ? removeEditing : undefined
          }
          saveDisabled={() => !profileOptions.length}
          size="md"
        >
          {(f) => (
            <>
              <TextField
                label={LL.NAME(0)}
                mono
                fullWidth
                required
                {...f.text('name')}
              />
              <Switch
                label={LL.ACTIVE(0)}
                checked={f.values.active}
                onChange={(active) => f.set({ active })}
              />
              <Listbox
                label={LL.SCENARIO_DAYS()}
                options={DAYS_OPTIONS.map((d) => ({
                  value: d.value,
                  label: LL[d.labelKey]()
                }))}
                value={f.values.days}
                onChange={(days) => f.set({ days: days as ScenarioItem['days'] })}
              />
              <Listbox
                label={LL.PROFILE()}
                fullWidth
                options={
                  profileOptions.length
                    ? profileOptions
                    : [{ value: '', label: LL.SCHEDULER_NO_PROFILES() }]
                }
                value={f.values.profile}
                onChange={(profile) => f.set({ profile })}
                error={f.errors?.profile?.[0]?.message}
                disabled={!profileOptions.length}
              />
              {optField(LL.PRICE_UNDER(), 'price_under', f.values, f.set)}
              {optField(LL.PRICE_OVER(), 'price_over', f.values, f.set)}
              {optField(LL.PCT_OVER_AVG(), 'pct_over_avg', f.values, f.set)}
              {optField(LL.PCT_UNDER_AVG(), 'pct_under_avg', f.values, f.set)}
              {optField(LL.AMONG_LOWEST_N(), 'among_lowest_n', f.values, f.set)}
              {optField(LL.AMONG_HIGHEST_N(), 'among_highest_n', f.values, f.set)}

              <div className="full field">
                <label>{LL.CONDITIONS()}</label>
              </div>
              {f.values.conditions.map((c, i) => (
                <div key={i} className="full form">
                  <TextField
                    label={LL.ALERT_ENTITY()}
                    name={`cond_entity_${i}`}
                    mono
                    fullWidth
                    value={c.entity}
                    error={
                      !c.entity.trim()
                        ? f.errors?.conditions?.[0]?.message
                        : undefined
                    }
                    onChange={(e) => {
                      const conditions = [...f.values.conditions];
                      conditions[i] = { ...c, entity: e.target.value };
                      f.set({ conditions });
                    }}
                  />
                  <Listbox
                    label={LL.CONDITION()}
                    options={OP_OPTIONS}
                    value={c.op}
                    onChange={(op) => {
                      const conditions = [...f.values.conditions];
                      conditions[i] = { ...c, op };
                      f.set({ conditions });
                    }}
                  />
                  <TextField
                    label={LL.VALUE()}
                    name={`cond_value_${i}`}
                    fullWidth
                    value={c.value}
                    onChange={(e) => {
                      const conditions = [...f.values.conditions];
                      conditions[i] = { ...c, value: e.target.value };
                      f.set({ conditions });
                    }}
                  />
                  <div className="row">
                    <IconButton
                      icon="delete"
                      label={LL.REMOVE()}
                      onClick={() =>
                        f.set({
                          conditions: f.values.conditions.filter((_, j) => j !== i)
                        })
                      }
                    />
                  </div>
                </div>
              ))}
              {f.values.conditions.length < 4 && (
                <div className="full">
                  <Button
                    size="sm"
                    icon="add"
                    onClick={() =>
                      f.set({
                        conditions: [...f.values.conditions, emptyCondition()]
                      })
                    }
                  >
                    {LL.ADD_CONDITION()}
                  </Button>
                </div>
              )}
            </>
          )}
        </EntityDialog>
      )}

      {blocker && <BlockNavigation blocker={blocker} />}
      {dirtyCount > 0 && (
        <ChangesBar
          message={LL.UNSAVED_CHANGES({ num: dirtyCount })}
          saving={saving || discarding}
          onDiscard={discard}
          onSave={save}
        />
      )}
    </>
  );
};

export default Energy;
