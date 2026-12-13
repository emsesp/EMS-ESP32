import { alovaInstance } from 'api/endpoints';

// export type heatingbackup: the writeable values of each EMS device, keyed by command name (e.g. hc1/seltemp)
export type BackupValue = string | number | boolean;

export interface HeatingBackupDevice {
  type: string; // device type for the API, e.g. thermostat
  name: string;
  deviceId: number;
  productId: number;
  version: string;
  values: Record<string, BackupValue>;
}

export interface HeatingBackup {
  type: 'heatingbackup';
  version: string;
  // added by the Web UI when the file is saved
  created?: string;
  note?: string;
  fahrenheit: boolean;
  devices: HeatingBackupDevice[];
}

export const readHeatingBackup = () =>
  alovaInstance.Post<HeatingBackup>('/rest/action', {
    action: 'export',
    param: 'heatingbackup'
  });

const isBackupValue = (v: unknown): v is BackupValue =>
  typeof v === 'string' || typeof v === 'number' || typeof v === 'boolean';

export const isHeatingBackup = (data: unknown): data is HeatingBackup => {
  const b = data as HeatingBackup | null;
  return (
    !!b &&
    b.type === 'heatingbackup' &&
    Array.isArray(b.devices) &&
    b.devices.every(
      (d) =>
        typeof d.type === 'string' &&
        !!d.values &&
        typeof d.values === 'object' &&
        Object.values(d.values).every(isBackupValue)
    )
  );
};

// ambiguous: another connected device of the same type has this command too, and the API
// writes by device type, so the value could land on the other device
export type RowStatus =
  'ok' | 'disconnected' | 'mismatch' | 'unit' | 'missing' | 'ambiguous';

export interface Row {
  key: string;
  device: HeatingBackupDevice;
  cmd: string;
  backup: BackupValue;
  now: BackupValue | undefined;
  status: RowStatus;
}

export const connectedDevice = (current: HeatingBackup, d: HeatingBackupDevice) =>
  current.devices.find((c) => c.type === d.type && c.deviceId === d.deviceId);

const sharedCommand = (
  current: HeatingBackup,
  d: HeatingBackupDevice,
  cmd: string
) =>
  current.devices.some(
    (c) => c.type === d.type && c.deviceId !== d.deviceId && cmd in c.values
  );

export const buildRows = (backup: HeatingBackup, current: HeatingBackup): Row[] =>
  backup.devices.flatMap((d, i) => {
    const connected = connectedDevice(current, d);
    const deviceStatus: RowStatus = !connected
      ? 'disconnected'
      : connected.productId !== d.productId
        ? 'mismatch'
        : !!backup.fahrenheit !== !!current.fahrenheit
          ? 'unit'
          : 'ok';
    return Object.entries(d.values).map(([cmd, backupValue]) => {
      const now = connected?.values[cmd];
      const status: RowStatus =
        deviceStatus !== 'ok'
          ? deviceStatus
          : now === undefined
            ? 'missing'
            : sharedCommand(current, d, cmd)
              ? 'ambiguous'
              : 'ok';
      return {
        key: `${i}/${cmd}`,
        device: d,
        cmd,
        backup: backupValue,
        now,
        status
      };
    });
  });

export const backupText = (v: BackupValue | undefined) =>
  v === undefined ? '-' : String(v);

export const hex = (n: number) =>
  '0x' + n.toString(16).toUpperCase().padStart(2, '0');

// local time, as shown in the restore page
export const timestamp = (d = new Date()) => {
  const p = (n: number) => String(n).padStart(2, '0');
  return `${d.getFullYear()}-${p(d.getMonth() + 1)}-${p(d.getDate())} ${p(d.getHours())}:${p(d.getMinutes())}`;
};
