import { useContext, useMemo } from 'react';

import { toast } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import { writeCustomizationEntities } from '../../api/app';
import {
  createMaskedEntityId,
  maskAllowed,
  withMask
} from '../main/EntityMaskToggle';
import { DeviceEntityMask } from '../main/types';
import type { DeviceEntity } from '../main/types';
import { isFavorite } from './model';
import type { SysItem } from './model';
import type { SystemData } from './useSystemData';

export interface Favorites {
  items: SysItem[];
  // undefined when the star cannot be changed (not an administrator, no entity info)
  toggle: ((item: SysItem) => void) | undefined;
  canToggle: (item: SysItem) => boolean;
}

const maskOf = (i: SysItem): number => parseInt(i.dv.id.slice(0, 2), 16);

// entity list when present; otherwise the write command of the value is enough to favorite it
const entityOf = (i: SysItem): DeviceEntity | undefined => {
  if (i.ent) return i.ent;
  if (!i.dv.c) return undefined;
  return {
    id: i.dv.c,
    n: i.dv.id.slice(2),
    m: maskOf(i),
    w: true,
    ...(i.dv.m !== undefined ? { mi: i.dv.m } : {}),
    ...(i.dv.x !== undefined ? { ma: i.dv.x } : {})
  };
};

// The star sets the favorite flag of the entity on the device, the same flag the
// Devices page and the Dashboard use. Only administrators can change it.
export const useFavorites = (data: SystemData): Favorites => {
  const { me } = useContext(AuthenticatedContext);
  const { LL } = useI18nContext();
  const items = useMemo(() => data.items.filter(isFavorite), [data.items]);

  const canToggle = (i: SysItem): boolean => {
    if (!me.admin) return false;
    const ent = entityOf(i);
    return !!ent && maskAllowed(ent, maskOf(i), DeviceEntityMask.DV_FAVORITE);
  };

  const setFavorite = async (i: SysItem, on: boolean) => {
    const ent = entityOf(i);
    if (!ent) return;
    const mask = withMask(ent, maskOf(i), DeviceEntityMask.DV_FAVORITE, on);
    try {
      await writeCustomizationEntities({
        id: i.devId,
        entity_ids: [createMaskedEntityId({ ...ent, m: mask })]
      });
      // the entity list has the new mask and name now; the next star click needs it
      data.refreshEntities(i.devId);
      await data.reload();
      // removing is not asked about; it can be undone for a while instead
      if (!on) {
        toast.info(LL.SYS_FAV_REMOVED(), {
          label: LL.UNDO(),
          onClick: () => void setFavorite(i, true)
        });
      }
    } catch (error) {
      toast.error(error instanceof Error ? error.message : String(error));
    }
  };

  const toggle = (i: SysItem) => void setFavorite(i, !isFavorite(i));

  return {
    items,
    toggle: me.admin ? toggle : undefined,
    canToggle
  };
};
