import { useContext, useEffect, useState } from 'react';

import { writeDeviceValue } from 'api/app';

import {
  Button,
  ConfirmDialog,
  KeyValueList,
  Message,
  Tag,
  toast
} from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import { Tile, type TileDrag } from './Tiles';
import { useFormat } from './ValueRow';
import { eebusState, formatSki } from './eebus';
import type { EebusDevice } from './eebus';
import { capValue, str } from './model';
import type { SysItem } from './model';

// EEBUS card: the paired device and the ones found by the last search, with buttons to search, pair and
// unpair, so nobody has to go to the heat pump for it.

const RELOAD_MS = 5000;
const SEARCH_MS = 45000; // the gateway searches, then EMS-ESP reads the 5 places one after the other
const PAIR_MS = 15000;

interface Request {
  device: EebusDevice;
  value: string; // command value, not translated in the firmware
}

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
  const { status, isPaired, paired, found, lpcState, limit, command } = state;

  const canWrite = me.admin && !!command?.dv.c;
  const searching = !!wait?.search && found.length === 0;

  const send = async (value: string) => {
    if (!command?.dv.c) return;
    setBusy(true);
    try {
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
    await send(request.value);
  };

  const unpair = request?.value === 'unpair';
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
        sub={statusText}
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
            <ul className="sys-eebus-list">
              {row(
                paired,
                canWrite && (
                  <Button
                    size="sm"
                    color="error"
                    icon="link_off"
                    disabled={busy}
                    onClick={() => setRequest({ device: paired, value: 'unpair' })}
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
                }
              ]}
            />
          </>
        )}

        <h4 className="sys-eebus-title">{LL.SYS_EEBUS_FOUND()}</h4>
        {found.length > 0 ? (
          <ul className="sys-eebus-list">
            {found.map((device) =>
              row(
                device,
                isPaired
                  ? device.ski === paired.ski && <Tag kind="ok">{statusText}</Tag>
                  : canWrite && (
                      <Button
                        size="sm"
                        icon="add"
                        disabled={busy}
                        onClick={() =>
                          setRequest({ device, value: `pair ${device.place}` })
                        }
                      >
                        {LL.SYS_EEBUS_PAIR()}
                      </Button>
                    ),
                String(device.place)
              )
            )}
          </ul>
        ) : (
          <p className="sys-eebus-empty" role="status">
            {searching ? LL.SYS_EEBUS_SEARCHING() : LL.SYS_EEBUS_NONE()}
          </p>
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
