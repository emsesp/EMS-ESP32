import { useState } from 'react';

import { API } from 'api/app';

import { useRequest } from 'alova/client';
import type { APIcall } from 'app/main/types';
import { Button, Dialog, KeyValueList, TextArea, toast } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

interface GatewayCertificateDialogProps {
  mac: string | undefined;
  onClose: () => void;
  onSaved: () => void;
}

const GatewayCertificateDialog = ({
  mac,
  onClose,
  onSaved
}: GatewayCertificateDialogProps) => {
  const { LL } = useI18nContext();
  const [certificate, setCertificate] = useState('');
  const [refused, setRefused] = useState(false);
  const { send, loading } = useRequest((call: APIcall) => API(call), {
    immediate: false
  });

  // a pasted certificate may be wrapped over several lines
  const data = certificate.replace(/\s/g, '');

  const save = async () => {
    try {
      await send({ device: 'system', cmd: 'gatewaycert', data, id: 0 });
    } catch {
      setRefused(true); // the System Log has the reason
      return;
    }
    toast.success(LL.SETTINGS_UPDATED());
    onSaved();
  };

  return (
    <Dialog
      open
      title={LL.GATEWAY_CERTIFICATE()}
      onClose={onClose}
      onSubmit={() => void save()}
      actions={
        <>
          <Button icon="cancel" color="neutral" onClick={onClose}>
            {LL.CANCEL()}
          </Button>
          <Button type="submit" icon="check" disabled={!data || loading}>
            {LL.SAVE()}
          </Button>
        </>
      }
    >
      <KeyValueList rows={[!!mac && { label: LL.MAC_ADDRESS(), value: mac }]} />
      <TextArea
        label={LL.GATEWAY_CERTIFICATE()}
        name="certificate"
        value={certificate}
        error={refused ? LL.GATEWAY_CERTIFICATE_REFUSED() : undefined}
        onChange={(e) => {
          setCertificate(e.currentTarget.value);
          setRefused(false);
        }}
      />
    </Dialog>
  );
};

export default GatewayCertificateDialog;
