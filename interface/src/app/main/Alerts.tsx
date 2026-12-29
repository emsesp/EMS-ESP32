import { useCallback, useRef, useState } from 'react';

import * as MqttApi from 'api/mqtt';
import {
  readAlertItems,
  readAlerts,
  readSettings,
  testAlert,
  writeAlerts
} from 'api/app';
import { readSystemStatus } from 'api/system';

import { useRequest } from 'alova/client';
import {
  Button,
  IconButton,
  Listbox,
  Section,
  Segmented,
  SortHeader,
  Switch,
  Table,
  Tag,
  TextField,
  byNumber,
  byText,
  cx,
  rowAction,
  toast,
  useTableSort
} from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';
import { usePendingList } from 'utils';
import type { PendingState } from 'utils';

import EntityDialog from './EntityDialog';
import ListPage, { PendingTag, newId, pendingClass } from './ListPage';
import type { AlertItem, AlertNotifyOn, AlertOp, WebhookType } from './types';
import { alertItemValidation } from './validators';

const OP_OPTIONS: { value: AlertOp; label: string }[] = [
  { value: '<', label: '<' },
  { value: '<=', label: '<=' },
  { value: '>', label: '>' },
  { value: '>=', label: '>=' },
  { value: '==', label: '==' },
  { value: '!=', label: '!=' }
];

const emptyAlert = (id: number, channels: AlertItem['channels']): AlertItem => ({
  id,
  name: '',
  active: true,
  entity: '',
  op: '<',
  threshold: '',
  hysteresis: '0',
  cooldown_min: 15,
  notify_on: 'both',
  channels,
  message_trig: '',
  message_rest: ''
});

interface Webhook {
  url: string;
  enabled: boolean;
  type: WebhookType;
  token: string;
  user: string;
}

const NO_WEBHOOK: Webhook = {
  url: '',
  enabled: false,
  type: 'generic',
  token: '',
  user: ''
};

interface Editing {
  key?: string;
  state?: PendingState;
  item: AlertItem;
}

const AlertsPage = () => {
  const { LL } = useI18nContext();
  const [editing, setEditing] = useState<Editing>();
  const [webhook, setWebhook] = useState<Webhook>(NO_WEBHOOK);
  const [savedWebhook, setSavedWebhook] = useState<Webhook>(NO_WEBHOOK);
  const webhookDirty = JSON.stringify(webhook) !== JSON.stringify(savedWebhook);
  const webhookEnabled = webhook.enabled;
  const setHook = (patch: Partial<Webhook>) =>
    setWebhook((w) => ({ ...w, ...patch }));

  // the alert list and the webhook are written together; until the webhook is known, a save would erase it
  const webhookLoaded = useRef(false);

  const toPayload = useCallback(
    (items: AlertItem[], hook: Webhook) => ({
      alerts: items.map(
        ({
          id,
          name,
          active,
          entity,
          op,
          threshold,
          hysteresis,
          cooldown_min,
          notify_on,
          channels,
          message_trig,
          message_rest
        }) => ({
          id,
          name,
          active,
          entity,
          op,
          threshold,
          hysteresis,
          cooldown_min,
          notify_on,
          channels,
          message_trig,
          message_rest
        })
      ),
      webhook_url: hook.url,
      webhook_enabled: hook.enabled,
      webhook_type: hook.type,
      webhook_token: hook.token,
      webhook_user: hook.user
    }),
    []
  );

  useRequest(readAlerts, { force: true }).onSuccess(({ data }) => {
    const w: Webhook = {
      url: data.webhook_url ?? '',
      enabled: !!data.webhook_enabled,
      type: data.webhook_type ?? 'generic',
      token: data.webhook_token ?? '',
      user: data.webhook_user ?? ''
    };
    setWebhook(w);
    setSavedWebhook(w);
    webhookLoaded.current = true;
  });

  const { data: settings } = useRequest(readSettings, { force: true });
  const { data: mqttSettings } = useRequest(MqttApi.readMqttSettings, {
    force: true
  });
  const { data: status } = useRequest(readSystemStatus);
  // email is left out of some builds (4 MB boards)
  const hasMail = status?.feature_mail !== false;
  const emailReady = !!settings?.email_enabled;
  const mqttReady = !!mqttSettings?.enabled;

  const list = usePendingList<AlertItem>({
    read: readAlertItems,
    // the webhook as saved on the gateway; its own form has its own Update button
    write: (items) => {
      if (!webhookLoaded.current) throw new Error(LL.PROBLEM_LOADING());
      return writeAlerts(toPayload(items, savedWebhook));
    },
    pollMs: 30000,
    savedText: LL.ALERTS_UPDATED()
  });

  const { send: runTest } = useRequest(
    (body: { name?: string; channel?: string }) => testAlert(body),
    { immediate: false }
  )
    .onSuccess(() => toast.success(LL.ALERT_TEST_SENT()))
    .onError((e) => toast.error(String(e.error?.message || e.error)));

  // the alerts as saved on the gateway, not the pending edits, which have their own Save
  const { send: saveWebhook } = useRequest(
    () => writeAlerts(toPayload(list.data ?? [], webhook)),
    { immediate: false }
  )
    .onSuccess(() => {
      setSavedWebhook(webhook);
      toast.success(LL.ALERTS_UPDATED());
    })
    .onError((e) => toast.error(String(e.error?.message || e.error)));

  const add = () =>
    setEditing({
      item: emptyAlert(newId(list.items), {
        email: emailReady,
        mqtt_message: mqttReady,
        webhook: false
      })
    });

  const save = (item: AlertItem) => {
    if (editing?.key) list.update(editing.key, item);
    else list.add(item);
    setEditing(undefined);
  };

  const rows = list.rows;
  const sort = useTableSort(rows, {
    name: byText((r) => r.item.name),
    condition: byText((r) => `${r.item.entity} ${r.item.op} ${r.item.threshold}`),
    state: byText((r) => r.item.state ?? 'ok'),
    active: byNumber((r) => r.item.active)
  });

  const channelsLabel = (a: AlertItem) => {
    const parts: string[] = [];
    if (a.channels.email) parts.push(LL.CHANNEL_EMAIL());
    if (a.channels.mqtt_message) parts.push(LL.CHANNEL_MQTT());
    if (a.channels.webhook) parts.push(LL.CHANNEL_WEBHOOK());
    return parts.join(', ') || '-';
  };

  return (
    <ListPage list={list}>
      <Section
        desc={`${LL.ALERTS_HELP_1()}.`}
        actions={
          <Button icon="add" onClick={add}>
            {LL.ADD(0)}
          </Button>
        }
      >
        <div className="tbl-wrap">
          <Table stack>
            <thead>
              <tr>
                <SortHeader {...sort.header('name')}>{LL.NAME(0)}</SortHeader>
                <SortHeader {...sort.header('condition')}>
                  {LL.CONDITION()}
                </SortHeader>
                <SortHeader {...sort.header('state')}>{LL.ALERT_STATE()}</SortHeader>
                <th>{LL.ALERT_CHANNELS()}</th>
                <th />
              </tr>
            </thead>
            <tbody>
              {sort.rows.map(({ key, item, state }) => (
                <tr
                  key={key}
                  {...(state !== 'del' &&
                    rowAction(
                      () => setEditing({ key, state, item }),
                      `${LL.EDIT()} ${item.name}`
                    ))}
                  className={cx(
                    state !== 'del' && 'click',
                    pendingClass(state),
                    !item.active && state !== 'del' && 'dim'
                  )}
                >
                  <td>
                    {item.name}
                    <PendingTag state={state} />
                  </td>
                  <td data-label={LL.CONDITION()} className="mono">
                    {item.entity} {item.op} {item.threshold}
                  </td>
                  <td data-label={LL.ALERT_STATE()}>
                    {item.state === 'triggered' ? (
                      <Tag kind="err">{LL.ALERT_TRIGGERED()}</Tag>
                    ) : (
                      <Tag kind="ok">{LL.ALERT_OK()}</Tag>
                    )}
                  </td>
                  <td data-label={LL.ALERT_CHANNELS()}>{channelsLabel(item)}</td>
                  <td className="act">
                    {state === 'del' ? (
                      <Button
                        size="sm"
                        color="neutral"
                        icon="undo"
                        onClick={() => list.undo(key)}
                      >
                        {LL.UNDO()}
                      </Button>
                    ) : (
                      !state && (
                        <IconButton
                          icon="play_arrow"
                          label={`${LL.TEST()} ${item.name}`}
                          onClick={(e) => {
                            e.stopPropagation();
                            void runTest({ name: item.name });
                          }}
                        />
                      )
                    )}
                  </td>
                </tr>
              ))}
              {rows.length === 0 && (
                <tr>
                  <td colSpan={5} className="tbl-empty">
                    {LL.ALERT_NONE()}
                  </td>
                </tr>
              )}
            </tbody>
          </Table>
        </div>
      </Section>

      <Section
        title={LL.WEBHOOK()}
        desc={`${LL.WEBHOOK_HELP()}.`}
        actions={
          <>
            <Button
              icon="play_arrow"
              color="neutral"
              disabled={webhookDirty || !savedWebhook.enabled}
              onClick={() => void runTest({ channel: 'webhook' })}
            >
              {LL.TEST()}
            </Button>
            <Button
              icon="check"
              disabled={!webhookDirty || !list.data}
              onClick={() => void saveWebhook()}
            >
              {LL.UPDATE()}
            </Button>
          </>
        }
      >
        <div className="form">
          <Switch
            label={LL.ENABLE_WEBHOOK()}
            checked={webhook.enabled}
            onChange={(enabled) => setHook({ enabled })}
          />
          <Segmented
            label={LL.WEBHOOK_SERVICE()}
            fullWidth
            options={[
              { value: 'generic', label: LL.WEBHOOK_GENERIC() },
              { value: 'ntfy', label: 'ntfy' },
              { value: 'pushover', label: 'Pushover' },
              { value: 'telegram', label: 'Telegram' }
            ]}
            value={webhook.type}
            onChange={(v) => setHook({ type: v as WebhookType })}
            helperText={
              webhook.type === 'ntfy'
                ? LL.WEBHOOK_NTFY_HELP()
                : webhook.type === 'pushover'
                  ? LL.WEBHOOK_PUSHOVER_HELP()
                  : webhook.type === 'telegram'
                    ? LL.WEBHOOK_TELEGRAM_HELP()
                    : LL.WEBHOOK_GENERIC_HELP()
            }
          />
          {(webhook.type === 'generic' || webhook.type === 'ntfy') && (
            <TextField
              label={
                webhook.type === 'ntfy' ? LL.WEBHOOK_TOPIC_URL() : LL.WEBHOOK_URL()
              }
              name="webhook_url"
              mono
              fullWidth
              placeholder={
                webhook.type === 'ntfy' ? 'https://ntfy.sh/my-heating' : undefined
              }
              value={webhook.url}
              disabled={!webhook.enabled}
              onChange={(e) => setHook({ url: e.target.value })}
            />
          )}
          {webhook.type !== 'generic' && (
            <TextField
              label={
                webhook.type === 'ntfy'
                  ? LL.WEBHOOK_ACCESS_TOKEN()
                  : webhook.type === 'telegram'
                    ? LL.WEBHOOK_BOT_TOKEN()
                    : LL.WEBHOOK_APP_TOKEN()
              }
              name="webhook_token"
              type="password"
              autoComplete="new-password"
              mono
              fullWidth
              helperText={LL.PASSWORD_KEEP()}
              value={webhook.token}
              disabled={!webhook.enabled}
              onChange={(e) => setHook({ token: e.target.value })}
            />
          )}
          {(webhook.type === 'pushover' || webhook.type === 'telegram') && (
            <TextField
              label={
                webhook.type === 'telegram'
                  ? LL.WEBHOOK_CHAT_ID()
                  : LL.WEBHOOK_USER_KEY()
              }
              name="webhook_user"
              type={webhook.type === 'telegram' ? 'text' : 'password'}
              autoComplete={webhook.type === 'telegram' ? 'off' : 'new-password'}
              mono
              fullWidth
              placeholder={webhook.type === 'telegram' ? '123456789' : undefined}
              helperText={
                webhook.type === 'pushover' ? LL.PASSWORD_KEEP() : undefined
              }
              value={webhook.user}
              disabled={!webhook.enabled}
              onChange={(e) => setHook({ user: e.target.value })}
            />
          )}
        </div>
      </Section>

      {editing && (
        <EntityDialog
          title={editing.key ? LL.EDIT_ALERT() : LL.ADD_ALERT()}
          item={editing.item}
          creating={!editing.key}
          validator={() =>
            alertItemValidation(
              list.items,
              editing.key ? editing.item.name : undefined
            )
          }
          onClose={() => setEditing(undefined)}
          onSave={save}
          onRemove={
            editing.key
              ? () => {
                  list.remove(editing.key!);
                  setEditing(undefined);
                }
              : undefined
          }
          extraActions={(v) =>
            editing.key &&
            !editing.state &&
            JSON.stringify(v) === JSON.stringify(editing.item) && (
              <Button
                icon="play_arrow"
                onClick={() => void runTest({ name: v.name })}
              >
                {LL.TEST()}
              </Button>
            )
          }
          size="md"
        >
          {(f) => (
            <>
              <TextField label={LL.NAME(0)} mono fullWidth {...f.text('name')} />
              <Switch label={LL.ACTIVE(0)} {...f.check('active')} />
              <TextField
                label={LL.ALERT_ENTITY()}
                mono
                fullWidth
                placeholder="thermostat/hc1/currtemp"
                helperText={LL.ALERT_ENTITY_HELP()}
                {...f.text('entity')}
              />
              <Listbox
                label={LL.CONDITION()}
                options={OP_OPTIONS}
                {...f.select('op')}
              />
              <TextField
                label={LL.THRESHOLD()}
                mono
                fullWidth
                helperText={LL.ALERT_THRESHOLD_HELP()}
                {...f.text('threshold')}
              />
              <TextField
                label={LL.HYSTERESIS()}
                mono
                fullWidth
                {...f.text('hysteresis')}
              />
              <TextField
                label={LL.COOLDOWN_MIN()}
                type="number"
                name="cooldown_min"
                fullWidth
                value={String(f.values.cooldown_min ?? 0)}
                onChange={(e) =>
                  f.set({ cooldown_min: Number(e.target.value) || 0 })
                }
              />
              <Segmented
                label={LL.NOTIFY_ON()}
                fullWidth
                options={[
                  { value: 'both', label: LL.ALERT_BOTH() },
                  { value: 'triggered', label: LL.ALERT_TRIGGERED() },
                  { value: 'restored', label: LL.ALERT_RESTORED() }
                ]}
                value={f.values.notify_on}
                onChange={(v) => f.set({ notify_on: v as AlertNotifyOn })}
              />
              {hasMail && (
                <Switch
                  label={LL.CHANNEL_EMAIL()}
                  checked={f.values.channels.email}
                  disabled={!emailReady}
                  helperText={emailReady ? undefined : LL.ALERT_EMAIL_DISABLED()}
                  onChange={(email) =>
                    f.set({ channels: { ...f.values.channels, email } })
                  }
                />
              )}
              <Switch
                label={LL.CHANNEL_MQTT()}
                checked={f.values.channels.mqtt_message}
                disabled={!mqttReady}
                helperText={mqttReady ? undefined : LL.ALERT_MQTT_DISABLED()}
                onChange={(mqtt_message) =>
                  f.set({ channels: { ...f.values.channels, mqtt_message } })
                }
              />
              <Switch
                label={LL.CHANNEL_WEBHOOK()}
                checked={f.values.channels.webhook}
                disabled={!webhookEnabled}
                helperText={webhookEnabled ? undefined : LL.ALERT_WEBHOOK_DISABLED()}
                onChange={(webhook) =>
                  f.set({ channels: { ...f.values.channels, webhook } })
                }
              />
              <TextField
                label={LL.MESSAGE_TRIG()}
                fullWidth
                {...f.text('message_trig')}
              />
              <TextField
                label={LL.MESSAGE_REST()}
                fullWidth
                {...f.text('message_rest')}
              />
            </>
          )}
        </EntityDialog>
      )}
    </ListPage>
  );
};

export default AlertsPage;
