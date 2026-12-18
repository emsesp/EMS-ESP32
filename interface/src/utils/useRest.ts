import { useCallback, useState } from 'react';
import { useBlocker } from 'react-router';

import type { AlovaGenerics, Method } from 'alova';
import { useRequest } from 'alova/client';
import { toast } from 'components/toast';
import { useI18nContext } from 'i18n/i18n-react';

export interface RestRequestOptions<D> {
  read: () => Method<AlovaGenerics>;
  update: (value: D) => Method<AlovaGenerics>;
}

const REBOOT_ERROR_MESSAGE = 'Reboot required';

export const useRest = <D>({ read, update }: RestRequestOptions<D>) => {
  const { LL } = useI18nContext();
  const [errorMessage, setErrorMessage] = useState<string>();
  const [restartNeeded, setRestartNeeded] = useState(false);
  const [origData, setOrigData] = useState<D>();
  const [dirtyFlags, setDirtyFlags] = useState<string[]>([]);
  const blocker = useBlocker(dirtyFlags.length !== 0);

  const {
    data,
    send: readData,
    update: updateData
  } = useRequest(read()).onComplete((event) => {
    setOrigData(event.data as D);
  });

  const { loading: saving, send: writeData } = useRequest(
    (newData: D) => update(newData),
    { immediate: false }
  ).onSuccess(() => {
    toast.success(LL.SETTINGS_UPDATED());
    setDirtyFlags([]);
  });

  const updateDataValue = useCallback(
    (new_data: D) => updateData({ data: new_data }),
    [updateData]
  );

  const loadData = useCallback(async () => {
    setDirtyFlags([]);
    setErrorMessage(undefined);
    try {
      await readData();
    } catch (error) {
      setErrorMessage(error instanceof Error ? error.message : String(error));
    }
  }, [readData]);

  // false when the values weren't stored
  const saveData = async (): Promise<boolean> => {
    if (!data) return false;

    setRestartNeeded(false);
    setErrorMessage(undefined);

    try {
      await writeData(data as D);
      setOrigData(data as D);
      return true;
    } catch (error) {
      const message = error instanceof Error ? error.message : String(error);

      if (message === REBOOT_ERROR_MESSAGE) {
        // saved; the new values only apply after a restart
        setOrigData(data as D);
        setDirtyFlags([]);
        setRestartNeeded(true);
        return true;
      }

      // keep the edits so the user can fix them or try again
      toast.error(message);
      return false;
    }
  };

  return {
    loadData,
    saveData,
    saving: !!saving,
    updateDataValue,
    data: data as D,
    origData: origData as D,
    dirtyFlags,
    setDirtyFlags,
    setOrigData,
    blocker,
    errorMessage,
    restartNeeded
  };
};
