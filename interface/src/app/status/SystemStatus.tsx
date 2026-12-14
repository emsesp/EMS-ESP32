import { useContext, useState } from 'react';

import { API } from 'api/app';
import { readSystemStatus } from 'api/system';

import { useRequest } from 'alova/client';
import { type APIcall, boardProfileName } from 'app/main/types';
import {
  Hero,
  IconButton,
  Loader,
  Meter,
  Section,
  Tile,
  Tiles,
  toast
} from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { type LogLastMessage, NTPSyncStatus } from 'types';
import { formatDateTime, formatNumber, updateAvailable, useInterval } from 'utils';

import './Status.css';
import SystemConfirmDialog from './SystemConfirmDialog';
import SystemMonitor from './SystemMonitor';
import {
  STATE_COLORS,
  busInfo,
  formatDuration,
  formatResetReason,
  formatTemperature,
  mqttInfo,
  networkIcon,
  networkInfo,
  ntpInfo,
  systemInfo
} from './status';

/** An error or warning younger than this colours the System Log dot. */
const LOG_RECENT_S = 24 * 3600;

/** When a message was logged, from its age in seconds: the time today, else date and time. */
const formatAgo = (age: number, locale: string): string => {
  const when = new Date(Date.now() - age * 1000);
  const today = new Date().toDateString() === when.toDateString();
  return when.toLocaleString(
    locale,
    today
      ? { hour: '2-digit', minute: '2-digit' }
      : { day: 'numeric', month: 'short', hour: '2-digit', minute: '2-digit' }
  );
};

const SystemStatus = () => {
  const { LL, locale } = useI18nContext();
  const { me, versions } = useContext(AuthenticatedContext);
  const [confirm, setConfirm] = useState<'restart'>();
  const [restarting, setRestarting] = useState(false);

  const { data, send: loadData, error } = useRequest(readSystemStatus);
  const { send: sendAPI, loading: sending } = useRequest(
    (call: APIcall) => API(call),
    { immediate: false }
  );

  useInterval(() => {
    if (!restarting) void loadData();
  });

  if (restarting) {
    return <SystemMonitor />;
  }

  if (!data) {
    return <Loader error={error?.message} onRetry={() => void loadData()} />;
  }

  const run = async (cmd: 'restart' | 'format') => {
    try {
      await sendAPI({ device: 'system', cmd, id: 0 });
      setConfirm(undefined);
      setRestarting(true);
    } catch (e) {
      toast.error((e as Error).message);
    }
  };

  const system = systemInfo(data.status, LL);
  const bus = busInfo(data.bus_status, data.bus_uptime, LL);
  const network = networkInfo(data.network_status, LL);
  const mqtt = mqttInfo(
    { enabled: !!data.mqtt_host || data.mqtt_status, connected: data.mqtt_status },
    LL
  );
  const ntp = ntpInfo(data.ntp_status, LL);
  const update = updateAvailable(versions);
  const errors = data.log_errors ?? 0;
  const warnings = data.log_warnings ?? 0;
  const hasLogCounts = data.log_errors !== undefined;
  // the dot shows what happened lately; the counts cover the whole time since the restart
  const recent = (m?: LogLastMessage) => m !== undefined && m.age < LOG_RECENT_S;
  const logState = recent(data.log_last_error)
    ? 'err'
    : recent(data.log_last_warning)
      ? 'warn'
      : 'ok';
  const latest = [data.log_last_error, data.log_last_warning]
    .filter((m): m is LogLastMessage => m !== undefined)
    .sort((a, b) => a.age - b.age)[0];
  const latestText =
    latest &&
    LL.LOG_LATEST({
      time: formatAgo(latest.age, locale),
      text: latest.text
    });
  const join = (...parts: (string | false | undefined)[]) =>
    parts.filter(Boolean).join(' · ');

  return (
    <>
      <Hero
        className="st-hero"
        state={system.state}
        icon={system.state === 'ok' ? 'check_circle' : 'warning'}
        title={system.text}
        text={join(
          data.model || boardProfileName(data.board),
          `${LL.UPTIME()} ${formatDuration(data.uptime, LL)}`,
          !!data.reset_reason &&
            `${LL.LAST_RESTART()}: ${formatResetReason(data.reset_reason, LL)}`
        )}
        actions={
          me.admin && (
            <IconButton
              icon="power_settings_new"
              label={LL.RESTART()}
              onClick={() => setConfirm('restart')}
            />
          )
        }
      />

      <Section>
        <Tiles>
          <Tile
            to="/settings/version"
            icon="new_releases"
            color="#c5572c"
            title={LL.EMSESP_FIRMWARE()}
            text={join(
              versions?.current?.version && `v${versions.current.version}`,
              update && LL.UPDATE_AVAILABLE()
            )}
            state={update ? 'warn' : 'ok'}
          />
          <Tile
            to="/status/hardwarestatus"
            icon="memory"
            color="#72caf9"
            title={LL.HARDWARE()}
            text={join(
              `${formatNumber(data.free_heap, locale)} KB ${LL.FREE_MEMORY(1)}`,
              data.temperature !== undefined &&
                formatTemperature(data.temperature, locale)
            )}
            state="ok"
          />
          <Tile
            to="/status/activity"
            icon="swap_horiz"
            color="#68374d"
            title={LL.DATA_TRAFFIC()}
            text={bus.text}
            state={bus.state}
          />
          <Tile
            to="/status/network"
            icon={networkIcon(data.network_status)}
            color={STATE_COLORS[network.state]}
            title={LL.NETWORK(1)}
            text={join(
              network.text,
              data.network_ip,
              data.wifi_rssi < 0 && `${data.wifi_rssi} dBm`
            )}
            state={network.state}
          />
          <Tile
            to="/status/mqtt"
            icon="device_hub"
            color={STATE_COLORS[mqtt.state]}
            title="MQTT"
            text={join(
              mqtt.text,
              data.mqtt_host && `${data.mqtt_host}:${data.mqtt_port}`
            )}
            state={mqtt.state}
          />
          <Tile
            to="/status/ntp"
            icon="schedule"
            color={STATE_COLORS[ntp.state]}
            title="NTP"
            text={join(
              ntp.text,
              data.ntp_status === NTPSyncStatus.NTP_ACTIVE &&
                data.ntp_time &&
                formatDateTime(data.ntp_time, locale)
            )}
            state={ntp.state}
          />
          <Tile
            to="/status/ap"
            icon={data.ap_status ? 'wifi_tethering' : 'wifi_tethering_off'}
            color={STATE_COLORS[data.ap_status ? 'ok' : 'off']}
            title={LL.ACCESS_POINT(0)}
            text={data.ap_status ? LL.ACTIVE(1) : LL.INACTIVE(2)}
            state={data.ap_status ? 'ok' : 'off'}
          />
          <Tile
            to="/status/log"
            icon="list_alt"
            color="#40828f"
            title={LL.SYSTEM_LOG()}
            text={
              hasLogCounts ? (
                <>
                  <span className="log-line">{LL.LOG_SINCE_START()}</span>
                  <span className="log-line">
                    {join(
                      LL.NUM_ERRORS({ num: errors }),
                      LL.NUM_WARNINGS({ num: warnings })
                    )}
                  </span>
                  {latestText && (
                    <span className="log-latest" title={latestText}>
                      {latestText}
                    </span>
                  )}
                </>
              ) : (
                LL.VIEW_LOG()
              )
            }
            state={hasLogCounts ? logState : undefined}
          />
        </Tiles>
      </Section>

      <Section>
        <div className="meters">
          {data.heap_size !== undefined && (
            <Meter
              label={LL.HEAP()}
              used={data.heap_size - data.free_heap}
              total={data.heap_size}
              unit="KB"
            />
          )}
          {data.psram_size !== undefined && data.free_psram !== undefined && (
            <Meter
              label="PSRAM"
              used={data.psram_size - data.free_psram}
              total={data.psram_size}
              unit="KB"
            />
          )}
          <Meter
            label={LL.FILE_SYSTEM()}
            used={data.fs_used}
            total={data.fs_used + data.fs_free}
            unit="KB"
          />
        </div>
      </Section>

      <SystemConfirmDialog
        confirm={confirm}
        disabled={sending}
        onClose={() => setConfirm(undefined)}
        onConfirm={run}
      />
    </>
  );
};

export default SystemStatus;
