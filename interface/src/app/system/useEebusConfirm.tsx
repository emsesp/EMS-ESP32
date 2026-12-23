import { type ReactNode, useState } from 'react';

import { readDeviceData } from 'api/app';

import { ConfirmDialog, KeyValueList, Message, toast } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import { eebusState, formatSki, isStillFound } from './eebus';
import type { EebusDevice, FoundDevice } from './eebus';
import type { SysItem } from './model';

interface Request {
  device: EebusDevice;
  pair?: FoundDevice | undefined; // not set: unpair
  devId: number;
  send: () => unknown;
}

// Pairing and unpairing ask first and show the SKI, wherever the command is sent from.
// Other values of the command (search) are sent at once.
export const useEebusConfirm = (
  onChanged?: () => unknown
): {
  ask: (items: readonly SysItem[], value: string, send: () => unknown) => void;
  dialog: ReactNode;
} => {
  const { LL } = useI18nContext();
  const [request, setRequest] = useState<Request | null>(null);

  const ask = (items: readonly SysItem[], value: string, send: () => unknown) => {
    const unpair = value === 'unpair';
    if (!unpair && !value.startsWith('pair ')) {
      void send();
      return;
    }
    const state = eebusState(items);
    const pair = state?.found.find((d) => value === `pair ${d.place}`);
    const device = unpair ? state?.paired : pair;
    if (!state || !device) {
      toast.error(LL.SYS_EEBUS_CHANGED()); // nothing at this place
      return;
    }
    setRequest({ device, pair, devId: state.status.devId, send });
  };

  const confirm = async () => {
    if (!request) return;
    setRequest(null);
    const { pair, devId, send } = request;
    try {
      if (pair && !isStillFound((await readDeviceData(devId)).nodes, pair)) {
        toast.error(LL.SYS_EEBUS_CHANGED());
        await onChanged?.();
        return;
      }
      await send();
    } catch (e) {
      toast.error(e instanceof Error ? e.message : String(e));
    }
  };

  const unpair = !request?.pair;
  const dialog = (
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
              { label: 'SKI', value: formatSki(request.device.ski) || '–' }
            ]}
          />
        </>
      )}
    </ConfirmDialog>
  );

  return { ask, dialog };
};
