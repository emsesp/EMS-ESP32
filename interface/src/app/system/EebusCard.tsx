import { useContext, useEffect, useState } from 'react';

import { readDeviceData, writeDeviceValue } from 'api/app';

import {
  Button,
  ConfirmDialog,
  KeyValueList,
  Message,
  ProgressBar,
  Tag,
  toast
} from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import { Tile, type TileDrag } from './Tiles';
import { useFormat } from './ValueRow';
import { eebusState, formatSki, isStillFound } from './eebus';
import type { EebusDevice, FoundDevice } from './eebus';
import { capValue, str } from './model';
import type { SysItem } from './model';

// EEBUS card: the paired device and the ones found by the last search, with buttons to search, pair and
// unpair, so nobody has to go to the heat pump for it.

const RELOAD_MS = 5000;
const SEARCH_MS = 45000; // the gateway searches, then EMS-ESP reads the 5 places one after the other
const PAIR_MS = 15000;

interface Request {
  device: EebusDevice;
  pair?: FoundDevice; // not set: unpair
}

// EMS-ESP doesn't tell how far it is, so the bar shows the time
const SearchProgress = () => {
  const { LL } = useI18nContext();
  const [start] = useState(() => Date.now());
  const [now, setNow] = useState(start);
  useEffect(() => {
    const timer = setInterval(() => setNow(Date.now()), 1000);
    return () => clearInterval(timer);
  }, []);

  return (
    <div className="sys-eebus-search">
      <p className="sys-eebus-empty" role="status">
        {LL.SYS_EEBUS_SEARCHING()}
      </p>
      <ProgressBar value={((now - start) / SEARCH_MS) * 100} label={LL.SEARCH()} />
    </div>
  );
};

export const hasEebus = (items: readonly SysItem[]): boolean => !!eebusState(items);

export const EebusCard = ({
  items,
  to,
  drag,
  onReload
}: {
  items: readonly SysItem[];
  to?: string | undefined;
  drag?: TileDrag | undefined;
  onReload?: (() => Promise<void>) | undefined;
}) => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const format = useFormat();
  const [busy, setBusy] = useState(false);
  const [request, setRequest] = useState<Request | null>(null);
  // after a command: how long to reload more often than the page does
  const [wait, setWait] = useState<{ ms: number; search: boolean } | null>(null);

  useEffect(() => {
    if (!wait) return;
    const reload = setInterval(() => void onReload?.(), RELOAD_MS);
    const stop = setTimeout(() => setWait(null), wait.ms);
    return () => {
      clearInterval(reload);
      clearTimeout(stop);
    };
  }, [wait, onReload]);

  const state = eebusState(items);
  if (!state) return null;
  const {
    status,
    isPaired,
    isConnected,
    noTrust,
    paired,
    found,
    lpcState,
    limit,
    since,
    failsafe,
    command
  } = state;

  const canWrite = me.admin && !!command?.dv.c;
  const searching = !!wait?.search;

  // the values are the ones of the firmware, not translated
  const send = async (value: string, pair?: FoundDevice) => {
    if (!command?.dv.c) return;
    setBusy(true);
    try {
      if (pair && !isStillFound((await readDeviceData(command.devId)).nodes, pair)) {
        toast.error(LL.SYS_EEBUS_CHANGED());
        await onReload?.();
        return;
      }
      await writeDeviceValue({ id: command.devId, c: command.dv.c, v: value });
      toast.success(LL.WRITE_CMD_SENT());
      const search = value === 'search';
      setWait({ ms: search ? SEARCH_MS : PAIR_MS, search });
      await onReload?.();
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    } finally {
      setBusy(false);
    }
  };

  const confirm = async () => {
    if (!request) return;
    setRequest(null);
    const { pair } = request;
    await send(pair ? `pair ${pair.place}` : 'unpair', pair);
  };

  const unpair = !request?.pair;
  const statusText = capValue(str(status.dv.v));

  const row = (device: EebusDevice, action: React.ReactNode, key: string) => (
    <li key={key} className="sys-eebus-row">
      <span className="grow">
        <span className="name">{device.name || '–'}</span>
        <span className="ski">{formatSki(device.ski)}</span>
      </span>
      {action}
    </li>
  );

  return (
    <>
      <Tile
        icon="device_hub"
        title="EEBUS"
        link={to ? { to, label: LL.SYS_SEC_OTHER() } : undefined}
        drag={drag}
        sub={isPaired ? undefined : statusText}
        actions={
          canWrite ? (
            <Button
              color="neutral"
              icon="search"
              disabled={busy || searching}
              onClick={() => void send('search')}
            >
              {LL.SEARCH()}
            </Button>
          ) : undefined
        }
      >
        {isPaired && (
          <>
            {/* the bar of the service card: green connected, orange without trust, red disconnected */}
            <div
              className={`sys-note ${isConnected ? 'sys-note-ok' : noTrust ? '' : 'sys-health-err'}`}
            >
              {statusText}
            </div>
            <ul className="sys-eebus-list">
              {row(
                paired,
                canWrite && (
                  <Button
                    size="sm"
                    color="error"
                    icon="link_off"
                    disabled={busy}
                    onClick={() => setRequest({ device: paired })}
                  >
                    {LL.SYS_EEBUS_UNPAIR()}
                  </Button>
                ),
                'paired'
              )}
            </ul>
            <KeyValueList
              rows={[
                lpcState && {
                  label: capValue(lpcState.label),
                  value: capValue(str(lpcState.dv.v))
                },
                limit && {
                  label: capValue(limit.label),
                  value: format(limit.dv.v, limit.dv.u)
                },
                since && {
                  label: capValue(since.label),
                  value: str(since.dv.v)
                },
                ...failsafe.map((item) => ({
                  label: capValue(item.label),
                  value: format(item.dv.v, item.dv.u)
                }))
              ]}
            />
          </>
        )}

        <h4 className="sys-eebus-title">{LL.SYS_EEBUS_FOUND()}</h4>
        {searching && <SearchProgress />}
        {found.length > 0 ? (
          <ul className="sys-eebus-list">
            {found.map((device) =>
              row(
                device,
                isPaired
                  ? device.ski === paired.ski && (
                      <Tag kind={isConnected ? 'ok' : 'warn'}>{statusText}</Tag>
                    )
                  : canWrite && (
                      <Button
                        size="sm"
                        icon="add"
                        disabled={busy}
                        onClick={() => setRequest({ device, pair: device })}
                      >
                        {LL.SYS_EEBUS_PAIR()}
                      </Button>
                    ),
                String(device.place)
              )
            )}
          </ul>
        ) : (
          !searching && (
            <p className="sys-eebus-empty" role="status">
              {LL.SYS_EEBUS_NONE()}
            </p>
          )
        )}
      </Tile>

      <ConfirmDialog
        open={!!request}
        title={unpair ? LL.SYS_EEBUS_UNPAIR() : LL.SYS_EEBUS_PAIR()}
        label={unpair ? LL.SYS_EEBUS_UNPAIR() : LL.SYS_EEBUS_PAIR()}
        icon={unpair ? 'link_off' : 'add'}
        color={unpair ? 'error' : 'primary'}
        onConfirm={confirm}
        onClose={() => setRequest(null)}
      >
        {request && (
          <>
            <Message level="warning">
              {unpair ? LL.SYS_EEBUS_UNPAIR_HINT() : LL.SYS_EEBUS_PAIR_HINT()}
            </Message>
            <KeyValueList
              rows={[
                { label: LL.NAME(0), value: request.device.name || '–' },
                { label: 'SKI', value: formatSki(request.device.ski) }
              ]}
            />
          </>
        )}
      </ConfirmDialog>
    </>
  );
};
