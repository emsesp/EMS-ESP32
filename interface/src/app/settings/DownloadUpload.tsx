import { useState } from 'react';
import { Link, useBlocker } from 'react-router';

import * as SystemApi from 'api/system';
import { API, callAction } from 'api/app';

import { useRequest } from 'alova/client';
import type { APIcall } from 'app/main/types';
import SystemMonitor from 'app/status/SystemMonitor';
import { FaultPackHelp, brandName } from 'app/system/FaultPackManager';
import {
  NoDeviceForPackError,
  installPackFile,
  isPackFile,
  useFaultPacks
} from 'app/system/faultPacks';
import type { UnbrandedDevice } from 'app/system/faultPacks';
import BlockNavigation from 'components/routing/BlockNavigation';
import {
  Button,
  ButtonLink,
  Checkbox,
  ConfirmDialog,
  FileUpload,
  Message,
  Section,
  toast
} from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';
import { confirmPasswordForUpload, saveBlob, saveFile, uploadPercent } from 'utils';

import './DownloadUpload.css';
import HeatingBackupDialog from './HeatingBackupDialog';

const DownloadUpload = () => {
  const { LL, locale } = useI18nContext();
  // the gateway reports a max_size of 0 when its file system is too small for packs (4MB boards)
  const { info: packInfo } = useFaultPacks([], locale);
  const packsUnsupported = !!packInfo && packInfo.max_size === 0;

  const [confirmBackup, setConfirmBackup] = useState(false);
  const [includeSecrets, setIncludeSecrets] = useState(false);
  const [confirmEraseCoreDump, setConfirmEraseCoreDump] = useState(false);
  const [heatingBackup, setHeatingBackup] = useState(false);
  const [restarting, setRestarting] = useState(false);
  // a device without a brand that kept a pack from being installed, with a link to set its brand
  const [unbranded, setUnbranded] = useState<UnbrandedDevice>();

  const { send: sendExportData } = useRequest(
    (type: string, secrets = false) =>
      callAction({ action: 'export', param: type, secrets }),
    { immediate: false }
  )
    .onSuccess((event) => {
      saveFile(event.data, event.args[0], '.json');
      toast.success(LL.DOWNLOAD_SUCCESSFUL());
    })
    .onError((error) => {
      toast.error(String(error.error?.message || LL.ERROR()));
    });

  const { send: sendCoreDump } = useRequest(SystemApi.readCoreDump, {
    immediate: false
  })
    .onSuccess((event) => {
      saveBlob(event.data, 'emsesp_coredump.bin');
      toast.success(LL.DOWNLOAD_SUCCESSFUL());
    })
    .onError((error) => {
      toast.error(String(error.error?.message || LL.ERROR()));
    });

  const { send: sendAPI } = useRequest((data: APIcall) => API(data), {
    immediate: false
  });

  const { data, send: loadStatus } = useRequest(SystemApi.readSystemStatus);

  const {
    loading: uploading,
    uploading: uploadProgress,
    send: sendUpload,
    abort: cancelUpload
  } = useRequest(SystemApi.uploadFile, { immediate: false });
  const blocker = useBlocker(uploading);

  const doRestart = async () => {
    setRestarting(true);
    try {
      await sendAPI({ device: 'system', cmd: 'restart', id: 0 });
    } catch (error) {
      toast.error((error as Error).message);
      setRestarting(false);
    }
  };

  const eraseCoreDump = async () => {
    try {
      await sendAPI({ device: 'system', cmd: 'coredump', id: 0 });
      await loadStatus();
    } catch (error) {
      toast.error((error as Error).message);
    }
    setConfirmEraseCoreDump(false);
  };

  // a fault code pack is stored on the gateway, without a restart
  const uploadPack = async (file: File) => {
    if (packsUnsupported) {
      toast.error(LL.SYS_FAULT_PACK_UNSUPPORTED());
      return;
    }
    if (!(await confirmPasswordForUpload())) return;
    setUnbranded(undefined);
    try {
      await installPackFile(file);
      toast.success(LL.SYS_FAULT_PACK_INSTALLED());
    } catch (error) {
      if (error instanceof NoDeviceForPackError) {
        const device = error.unbranded[0];
        setUnbranded(device);
        toast.error(
          device
            ? LL.SYS_FAULT_PACK_NO_BRAND(device.name)
            : LL.SYS_FAULT_PACK_NO_DEVICE(brandName(error.brand))
        );
      } else {
        toast.error((error as Error).message);
      }
    }
  };

  const upload = async (file: File) => {
    // a pack that was dropped here is not a settings file
    if (await isPackFile(file)) {
      await uploadPack(file);
      return;
    }
    if (!(await confirmPasswordForUpload())) return;
    try {
      await sendUpload(file);
      toast.success(LL.UPLOAD_SUCCESSFUL());
      await doRestart();
    } catch (error) {
      const message = (error as Error).message;
      if (message.includes('The user aborted a request')) {
        toast.warning(LL.UPLOAD_ABORTED());
      } else {
        toast.error(message);
      }
    }
  };

  const closeBackup = () => {
    setConfirmBackup(false);
    setIncludeSecrets(false);
  };

  const downloadBackup = () => {
    void sendExportData('systembackup', includeSecrets);
    closeBackup();
  };

  if (restarting) {
    return <SystemMonitor />;
  }

  return (
    <>
      <Section
        desc={LL.DU_SETTINGS_TEXT()}
        title={LL.DU_SETTINGS()}
        icon="settings_applications"
      >
        <div className="du-actions">
          <Button icon="download" onClick={() => setConfirmBackup(true)}>
            {LL.DOWNLOAD_SYSTEM_BACKUP()}
          </Button>
        </div>
        <div className="du-upload">
          <FileUpload
            text={LL.UPLOAD_BACKUP_TEXT()}
            accept={['.json']}
            onUpload={(file) => void upload(file)}
            progress={uploading ? uploadPercent(uploadProgress) : undefined}
            onCancel={cancelUpload}
          />
        </div>
      </Section>

      <Section
        desc={LL.SYS_FAULT_PACK_UPLOAD_HINT()}
        title={LL.SYS_FAULT_PACK_TITLE()}
        icon="menu_book"
      >
        {packsUnsupported ? (
          <Message level="warning">{LL.SYS_FAULT_PACK_UNSUPPORTED()}</Message>
        ) : (
          <div className="du-upload">
            <FileUpload
              text={LL.SYS_FAULT_PACK_UPLOAD_TEXT()}
              accept={['.json']}
              onUpload={(file) => void uploadPack(file)}
            />
          </div>
        )}
        {unbranded && (
          <p className="du-hint" style={{ margin: '8px 0 0' }}>
            {LL.SYS_FAULT_PACK_NO_BRAND(unbranded.name)}{' '}
            <Link to="/customizations" state={unbranded.id}>
              {LL.SYS_FAULT_SET_BRAND()}
            </Link>
          </p>
        )}
        <FaultPackHelp className="du-hint" />
      </Section>

      <Section desc={LL.HB_TEXT()} title={LL.HB_TITLE()} icon="thermostat">
        <div className="du-actions">
          <Button icon="download" onClick={() => setHeatingBackup(true)}>
            {LL.HB_BACKUP()}
          </Button>
          <ButtonLink
            to="/settings/downloadUpload/restore"
            color="secondary"
            icon="settings_backup_restore"
          >
            {LL.HB_RESTORE()}
          </ButtonLink>
        </div>
      </Section>

      <Section
        desc={LL.DATA_EXPORT_TEXT()}
        title={LL.DATA_EXPORT()}
        icon="data_object"
      >
        <div className="du-actions">
          <Button icon="download" onClick={() => void sendExportData('allvalues')}>
            {LL.ALLVALUES()}
          </Button>
          {data?.coredump && (
            <>
              <Button icon="download" onClick={() => void sendCoreDump()}>
                {LL.COREDUMP()}
              </Button>
              <Button
                icon="delete"
                color="error"
                onClick={() => setConfirmEraseCoreDump(true)}
              >
                {LL.COREDUMP()}: {LL.REMOVE()}
              </Button>
            </>
          )}
        </div>
      </Section>

      <ConfirmDialog
        open={confirmBackup}
        title={LL.DOWNLOAD_SYSTEM_BACKUP()}
        label={LL.DOWNLOAD()}
        icon="download"
        onClose={closeBackup}
        onConfirm={downloadBackup}
      >
        <p>{LL.WARNING_SYSTEM_BACKUP()}</p>
        <Checkbox
          className="du-secrets"
          label={LL.BACKUP_INCLUDE_SECRETS()}
          checked={includeSecrets}
          onChange={setIncludeSecrets}
        />
      </ConfirmDialog>

      <ConfirmDialog
        open={confirmEraseCoreDump}
        title={LL.COREDUMP()}
        label={LL.REMOVE()}
        icon="delete"
        color="error"
        onClose={() => setConfirmEraseCoreDump(false)}
        onConfirm={eraseCoreDump}
      >
        {LL.SYS_CONFIRM_IRREVERSIBLE()}
      </ConfirmDialog>

      <HeatingBackupDialog
        open={heatingBackup}
        onClose={() => setHeatingBackup(false)}
      />

      <BlockNavigation blocker={blocker} busy />
    </>
  );
};

export default DownloadUpload;
