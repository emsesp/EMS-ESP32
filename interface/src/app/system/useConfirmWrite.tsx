import { type ReactNode, useContext, useState } from 'react';

import { Checkbox, ConfirmDialog, KeyValueList, Message } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import type { SysItem } from './model';

export interface WriteRequest {
  item: SysItem;
  // the question, defaults to "Change heating setting?"
  title?: string;
  // defaults to the label of the value
  setting?: string;
  from: string;
  to: string;
  // can't be undone: a stronger warning, and always asked, also after "Don't ask again"
  irreversible?: boolean;
  send: () => unknown;
}

// same key format as usePersistState, so User Profile can switch the question back on
export const noConfirmKey = (username: string) => `dashboard-noconfirm:${username}`;

// Home buttons that write to the heating system straight away ask first, showing the device, the
// setting and the old and new value. "Don't ask again" is kept per user in this browser.
export const useConfirmWrite = (): {
  ask: (req: WriteRequest) => void;
  dialog: ReactNode;
} => {
  const { LL } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const [req, setReq] = useState<WriteRequest | null>(null);
  const [noAsk, setNoAsk] = useState(false);
  const key = `state:${noConfirmKey(me.username)}`;

  const ask = (r: WriteRequest) => {
    // read on every tap: another card may have just switched it off
    if (!r.irreversible && localStorage.getItem(key) === 'true') {
      void r.send();
      return;
    }
    setNoAsk(false);
    setReq(r);
  };

  const confirm = async () => {
    if (!req) return;
    if (noAsk) localStorage.setItem(key, 'true');
    setReq(null);
    await req.send();
  };

  const dialog = (
    <ConfirmDialog
      open={!!req}
      title={req?.title ?? LL.SYS_CONFIRM_TITLE()}
      label={LL.SYS_CONFIRM_SEND()}
      icon="send"
      color={req?.irreversible ? 'error' : 'primary'}
      onConfirm={confirm}
      onClose={() => setReq(null)}
    >
      {req && (
        <>
          <Message level={req.irreversible ? 'error' : 'warning'}>
            {LL.SYS_CONFIRM_TEXT()}
            {req.irreversible && ` ${LL.SYS_CONFIRM_IRREVERSIBLE()}`}
          </Message>
          <KeyValueList
            rows={[
              {
                label: LL.DEVICE(),
                value: req.item.devName || req.item.typeName
              },
              {
                label: LL.SYS_CONFIRM_SETTING(),
                value: req.setting ?? req.item.label
              },
              {
                label: LL.SYS_CONFIRM_CHANGE(),
                value: `${req.from || '–'} → ${req.to || '–'}`
              }
            ]}
          />
          {!req.irreversible && (
            <Checkbox
              className="sys-confirm-noask"
              label={LL.SYS_CONFIRM_NO_ASK()}
              checked={noAsk}
              onChange={setNoAsk}
            />
          )}
        </>
      )}
    </ConfirmDialog>
  );

  return { ask, dialog };
};
