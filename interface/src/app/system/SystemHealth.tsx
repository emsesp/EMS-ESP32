import { type ReactNode, useContext } from 'react';
import { Link } from 'react-router';

import { readActivity } from 'api/app';
import { readSystemStatus } from 'api/system';

import { useRequest } from 'alova/client';
import { Loader, Meter, StatusDot, cx } from 'components/ui';
import type { StatusState } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { formatNumber, updateAvailable, useInterval } from 'utils';

import {
  busInfo,
  formatDuration,
  formatResetReason,
  mqttInfo,
  networkInfo,
  ntpInfo
} from '../status/status';
import { TitleActions } from './HomeHeader';
import { Tile } from './Tiles';
import { useMasonry } from './useMasonry';

// the activity ids of the EMS telegrams: received, reads sent, writes sent
const RX = 0;
const TX_READ = 1;
const TX_WRITE = 2;

const CRASHES = ['Crash', 'Interrupt watchdog', 'Task watchdog', 'Watchdog'];

const hex = (n: number) => `0x${n.toString(16).toUpperCase().padStart(2, '0')}`;

const Row = ({
  state,
  label,
  value
}: {
  state: StatusState;
  label: string;
  value: ReactNode;
}) => (
  <>
    <span className="sys-health-lab">
      <StatusDot state={state} />
      {label}
    </span>
    <span>{value}</span>
  </>
);

// the Dashboard page about EMS-ESP itself: memory, the EMS bus and the services, from the same data as Status
const SystemHealth = () => {
  const { LL, locale } = useI18nContext();
  const { me, versions } = useContext(AuthenticatedContext);
  const masonry = useMasonry();
  const { data, send: loadData, error } = useRequest(readSystemStatus);
  const { data: activity, send: loadActivity } = useRequest(readActivity);

  useInterval(() => {
    void loadData();
    void loadActivity();
  });

  if (!data) {
    return <Loader error={error?.message} onRetry={() => void loadData()} />;
  }

  const stat = (id: number) => activity?.stats.find((s) => s.id === id);
  const rx = stat(RX);
  const txs = [stat(TX_READ), stat(TX_WRITE)];
  const sent = txs.reduce((n, s) => n + (s?.s ?? 0), 0);
  const all = [rx, ...txs];
  const fails = all.reduce((n, s) => n + (s?.f ?? 0), 0);
  const total = all.reduce((n, s) => n + (s?.s ?? 0) + (s?.f ?? 0), 0);
  const errPct = total > 0 ? (fails / total) * 100 : 0;
  const errState: StatusState = errPct < 1 ? 'ok' : errPct < 5 ? 'warn' : 'err';

  const bus = busInfo(data.bus_status, data.bus_uptime, LL);
  const network = networkInfo(data.network_status, LL);
  const mqtt = mqttInfo(
    { enabled: !!data.mqtt_host || data.mqtt_status, connected: data.mqtt_status },
    LL
  );
  const ntp = ntpInfo(data.ntp_status, LL);
  const errors = data.log_errors ?? 0;
  const warnings = data.log_warnings ?? 0;
  const logState: StatusState = errors ? 'err' : warnings ? 'warn' : 'ok';
  const last = data.log_last_error ?? data.log_last_warning;
  const update = updateAvailable(versions);
  const reason = data.reset_reason;
  const restartState: StatusState =
    reason && CRASHES.includes(reason)
      ? 'err'
      : reason === 'Brownout'
        ? 'warn'
        : 'ok';
  // 0 is off, or Tx paused
  const txModes = [LL.OFF(), 'EMS', 'EMS+', 'HT3', LL.HARDWARE(), LL.AUTO()];
  const txState: StatusState = data.tx_mode === 0 ? 'warn' : 'ok';
  const problems = [
    bus.state,
    network.state,
    mqtt.state,
    ntp.state,
    errState,
    restartState,
    data.tx_mode === undefined ? 'ok' : txState
  ].filter((st) => st === 'err' || st === 'warn').length;
  const join = (...parts: (string | false | undefined)[]) =>
    parts.filter(Boolean).join(' · ');

  return (
    <div ref={masonry} className="sys-tiles sys-tiles-masonry">
      <TitleActions>
        <Link to="/status" className={cx('sys-home-ok', problems ? 'warn' : 'ok')}>
          <StatusDot state={problems ? 'warn' : 'ok'} />
          {problems ? LL.SYS_HEALTH_PROBLEMS({ num: problems }) : LL.SYS_HEALTH_OK()}
        </Link>
      </TitleActions>

      <Tile
        icon="new_releases"
        title="EMS-ESP"
        link={{ to: '/settings/version', label: LL.EMSESP_FIRMWARE() }}
      >
        <div className="sys-kv">
          <Row
            state={update ? 'warn' : 'ok'}
            label={LL.EMSESP_FIRMWARE()}
            value={join(
              versions?.current?.version && `v${versions.current.version}`,
              update && LL.UPDATE_AVAILABLE()
            )}
          />
          {reason && (
            <Row
              state={restartState}
              label={LL.LAST_RESTART()}
              value={formatResetReason(reason, LL)}
            />
          )}
          <span>{LL.UPTIME()}</span>
          <span>{formatDuration(data.uptime, LL)}</span>
        </div>
        {data.coredump && (
          <div className="sys-note sys-health-err">
            {LL.COREDUMP()}: {data.coredump}
            {me.admin && (
              <div className="sys-note-action">
                <Link to="/settings/downloadUpload">{LL.DOWNLOAD_UPLOAD()}</Link>
              </div>
            )}
          </div>
        )}
      </Tile>

      <Tile
        icon="memory"
        title={LL.HEAP()}
        link={{ to: '/status/hardwarestatus', label: LL.HARDWARE() }}
      >
        <div className="sys-big">
          {formatNumber(data.free_heap, locale)}
          <small>KB</small>
        </div>
        <div className="sys-cap">{LL.FREE_MEMORY(1)}</div>
        <div className="sys-health-meters">
          {data.heap_size !== undefined && (
            <Meter
              label={LL.HEAP()}
              used={data.heap_size - data.free_heap}
              total={data.heap_size}
              unit="KB"
              note={LL.MAX_BLOCK({ num: formatNumber(data.max_alloc_heap, locale) })}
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
        </div>
      </Tile>

      <Tile
        icon="swap_horiz"
        title={LL.EMS_BUS()}
        sub={
          <>
            <StatusDot state={bus.state} />
            {bus.text}
          </>
        }
        link={{ to: '/status/activity', label: LL.DATA_TRAFFIC() }}
      >
        <div className="sys-kv">
          <span>{LL.SYS_BUS_RX()} (Rx)</span>
          <span>{formatNumber(rx?.s ?? 0, locale)}</span>
          <span>{LL.SYS_BUS_TX()} (Tx)</span>
          <span>{formatNumber(sent, locale)}</span>
          <Row
            state={errState}
            label={LL.SYS_BUS_ERRORS()}
            value={`${formatNumber(Math.round(errPct * 10) / 10, locale)} %`}
          />
          {data.tx_mode !== undefined && (
            <Row
              state={txState}
              label={LL.TX_MODE()}
              value={txModes[data.tx_mode] ?? data.tx_mode}
            />
          )}
          {data.bus_id !== undefined && (
            <>
              <span>{LL.EMS_BUS_ID()}</span>
              <span>{hex(data.bus_id)}</span>
            </>
          )}
          <span>{LL.DEVICES()}</span>
          <span>{data.num_devices}</span>
        </div>
      </Tile>

      <Tile
        icon="device_hub"
        title={LL.SERVICES()}
        link={{ to: '/status', label: LL.STATUS() }}
      >
        <div className="sys-kv">
          <Row
            state={network.state}
            label={LL.NETWORK(1)}
            value={join(network.text, data.wifi_rssi < 0 && `${data.wifi_rssi} dBm`)}
          />
          <Row state={mqtt.state} label="MQTT" value={mqtt.text} />
          <Row state={ntp.state} label="NTP" value={ntp.text} />
          <Row
            state={data.ap_status ? 'ok' : 'off'}
            label={LL.ACCESS_POINT(0)}
            value={data.ap_status ? LL.ACTIVE(1) : LL.INACTIVE(2)}
          />
        </div>
      </Tile>

      {data.log_errors !== undefined && (
        <Tile
          icon="list_alt"
          title={LL.SYSTEM_LOG()}
          sub={
            <>
              <StatusDot state={logState} />
              {join(
                LL.NUM_ERRORS({ num: errors }),
                LL.NUM_WARNINGS({ num: warnings })
              )}
            </>
          }
          link={{ to: '/status/log', label: LL.SYSTEM_LOG() }}
        >
          {last && (
            <div
              className={
                data.log_last_error ? 'sys-note sys-health-err' : 'sys-note'
              }
            >
              {last.text}
            </div>
          )}
        </Tile>
      )}
    </div>
  );
};

export default SystemHealth;
