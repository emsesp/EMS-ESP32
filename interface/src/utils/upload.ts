import { askPassword, passwordCancelledMessage } from 'api/passwordPrompt';
import { readPasswordConfirmed } from 'api/security';

import { toast } from 'components/toast';

export const uploadPercent = ({
  loaded,
  total
}: {
  loaded: number;
  total: number;
}) =>
  total === 0 || loaded === 0
    ? 0
    : loaded <= total
      ? Math.round((loaded * 100) / total)
      : Math.round((total * 100) / loaded);

// asked before sending, otherwise the whole file is sent first and then refused
export const confirmPasswordForUpload = async (): Promise<boolean> => {
  const confirmed = await readPasswordConfirmed()
    .then((state) => state.confirmed || askPassword())
    .catch(() => false);
  if (!confirmed) toast.warning(passwordCancelledMessage());
  return confirmed;
};
