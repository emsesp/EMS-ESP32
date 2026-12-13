import { Icon, type IconName, cx } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';
import type { TranslationFunctions } from 'i18n/i18n-types';

import { DeviceEntityMask } from './types';
import type { DeviceEntity } from './types';

export interface MaskOption {
  bit: DeviceEntityMask;
  icon: IconName;
  label: (LL: TranslationFunctions, plural?: boolean) => string;
  help: (LL: TranslationFunctions) => string;
}

export const MASKS: MaskOption[] = [
  {
    bit: DeviceEntityMask.DV_FAVORITE,
    icon: 'star',
    label: (LL) => LL.MASK_FAVORITE(),
    help: (LL) => LL.CUSTOMIZATIONS_HELP_2()
  },
  {
    bit: DeviceEntityMask.DV_READONLY,
    icon: 'edit_off',
    label: (LL) => LL.MASK_READONLY(),
    help: (LL) => LL.CUSTOMIZATIONS_HELP_3()
  },
  {
    bit: DeviceEntityMask.DV_API_MQTT_EXCLUDE,
    icon: 'comments_disabled',
    label: (LL) => LL.MASK_NO_API(),
    help: (LL) => LL.CUSTOMIZATIONS_HELP_4()
  },
  {
    bit: DeviceEntityMask.DV_WEB_EXCLUDE,
    icon: 'visibility_off',
    label: (LL, plural) => LL.MASK_HIDDEN(plural ? 1 : 0),
    help: (LL) => LL.CUSTOMIZATIONS_HELP_5()
  },
  {
    bit: DeviceEntityMask.DV_DELETED,
    icon: 'delete_forever',
    label: (LL, plural) => LL.MASK_REMOVED(plural ? 1 : 0),
    help: (LL) => LL.CUSTOMIZATIONS_HELP_6()
  }
];

const has = (m: number, bit: number) => (m & bit) === bit;

// whether the flag can be switched for this entity with its current mask
export const maskAllowed = (de: DeviceEntity, m: number, bit: DeviceEntityMask) => {
  switch (bit) {
    case DeviceEntityMask.DV_FAVORITE:
      return de.n !== undefined && !has(m, DeviceEntityMask.DV_WEB_EXCLUDE);
    case DeviceEntityMask.DV_READONLY:
      return de.w;
    case DeviceEntityMask.DV_API_MQTT_EXCLUDE:
      return de.n !== '' && !has(m, DeviceEntityMask.DV_DELETED);
    case DeviceEntityMask.DV_WEB_EXCLUDE:
      return de.n !== undefined && !has(m, DeviceEntityMask.DV_DELETED);
    default:
      return true;
  }
};

// the mask with one flag set or cleared; an entity without a name that can't be written
// is also hidden, and a hidden entity can't be a favorite
export const withMask = (de: DeviceEntity, m: number, bit: number, on: boolean) => {
  let next = on ? m | bit : m & ~bit;
  if (de.n === '' && has(next, DeviceEntityMask.DV_READONLY)) {
    next |= DeviceEntityMask.DV_WEB_EXCLUDE;
  }
  if (has(next, DeviceEntityMask.DV_WEB_EXCLUDE)) {
    next &= ~DeviceEntityMask.DV_FAVORITE;
  }
  return next;
};

// the entry the firmware expects in the customization list: mask, short name and custom values
export const createMaskedEntityId = (de: DeviceEntity): string => {
  const maskHex = de.m.toString(16).padStart(2, '0');
  // mi/ma are the effective limits; only the custom ones are written back
  const mi = (de.cl ?? 0) & 1 ? de.mi : undefined;
  const ma = (de.cl ?? 0) & 2 ? de.ma : undefined;
  const hasMi = typeof mi === 'number';
  const hasMa = typeof ma === 'number';
  const hasCustomizations = !!de.cn || hasMi || hasMa;
  const customizations = [de.cn || '', hasMi ? `>${mi}` : '', hasMa ? `<${ma}` : '']
    .filter(Boolean)
    .join('');

  return `${maskHex}${de.id}${hasCustomizations ? `|${customizations}` : ''}`;
};

interface EntityMaskToggleProps {
  de: DeviceEntity;
  // the mask shown, defaults to de.m
  mask?: number;
  onChange: (mask: number) => void;
}

// one toggle per mask flag, as in the customizations table
const EntityMaskToggle = ({ de, mask = de.m, onChange }: EntityMaskToggleProps) => {
  const { LL } = useI18nContext();

  return (
    <span className="cz-toggles" role="group" aria-label={LL.OPTIONS()}>
      {MASKS.map((o) => {
        const on = has(mask, o.bit);
        return (
          <button
            key={o.bit}
            type="button"
            className={cx('cz-tog', `b${o.bit}`, on && 'on')}
            aria-pressed={on}
            aria-label={o.label(LL)}
            title={o.label(LL)}
            disabled={!maskAllowed(de, mask, o.bit)}
            onClick={() => onChange(withMask(de, mask, o.bit, !on))}
          >
            <Icon name={o.icon} size="sm" />
          </button>
        );
      })}
    </span>
  );
};

export default EntityMaskToggle;
