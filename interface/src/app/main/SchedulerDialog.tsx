import { useMemo } from 'react';

import {
  Button,
  ButtonLink,
  Listbox,
  Message,
  Segmented,
  Switch,
  TextArea,
  TextField,
  ToggleButton,
  ToggleGroup,
  cx
} from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import EntityDialog from './EntityDialog';
import './Scheduler.css';
import {
  ALL_DAYS,
  ALL_MONTHS,
  DAY_FLAGS,
  SCHEDULE_TYPES,
  WORK_DAYS,
  monthNames,
  scheduleType,
  weekdayNames
} from './schedule';
import { ScheduleFlag } from './types';
import type {
  CommandItem,
  ProfileItem,
  ScheduleItem,
  ScheduleTarget
} from './types';
import { schedulerItemValidation } from './validators';

interface SchedulerDialogProps {
  creating: boolean;
  item: ScheduleItem;
  // the list without deleted rows, for the duplicate name check
  items: ScheduleItem[];
  commands: CommandItem[];
  profiles: ProfileItem[];
  onClose: () => void;
  onSave: (item: ScheduleItem) => void;
  onRemove?: (() => void) | undefined;
}

const DEFAULT_TIME = '00:00';

const SchedulerDialog = ({
  creating,
  item,
  items,
  commands,
  profiles,
  onClose,
  onSave,
  onRemove
}: SchedulerDialogProps) => {
  const { LL, locale } = useI18nContext();
  const days = useMemo(() => weekdayNames(locale, 'short'), [locale]);
  const months = useMemo(() => monthNames(locale), [locale]);
  const mdayOptions = useMemo(
    () => [
      { value: '0', label: LL.EVERY_DAY() },
      ...Array.from({ length: 31 }, (_, i) => ({
        value: String(i + 1),
        label: String(i + 1)
      }))
    ],
    [LL]
  );

  const commandOptions = commands.map((c) => ({
    value: c.name,
    label: `${c.name} (${c.cmd}${c.value ? ` = ${c.value}` : ''})`
  }));

  const profileOptions = profiles.map((p) => ({
    value: p.name,
    label: `${p.name} (${p.steps.length})`
  }));

  return (
    <EntityDialog
      title={creating ? LL.ADD_SCHEDULE() : LL.EDIT_SCHEDULE()}
      item={item}
      creating={creating}
      validator={(v) =>
        schedulerItemValidation(items, v, creating ? undefined : item.name)
      }
      onClose={onClose}
      onSave={onSave}
      onRemove={onRemove}
      saveDisabled={(v) =>
        !v.cmd_name && (v.target === 'profile' ? !profiles.length : !commands.length)
      }
      size="md"
    >
      {(f) => {
        const { flags, time, cmd_name, target } = f.values;
        const type = scheduleType(flags);
        const daysError = f.errors?.flags?.[0]?.message;
        const toggleDay = (flag: number) => f.set({ flags: flags ^ flag });
        // 0 = every month, so all months show on and the last one can't be turned off
        const monthMask = f.values.months || ALL_MONTHS;
        const toggleMonth = (bit: number) => {
          const next = monthMask ^ bit;
          if (next) f.set({ months: next === ALL_MONTHS ? 0 : next });
        };
        const isProfile = target === 'profile';
        const options = isProfile
          ? cmd_name && !profiles.some((p) => p.name === cmd_name)
            ? [...profileOptions, { value: cmd_name, label: cmd_name }]
            : profileOptions
          : cmd_name && !commands.some((c) => c.name === cmd_name)
            ? [...commandOptions, { value: cmd_name, label: cmd_name }]
            : commandOptions;

        const setTarget = (next: ScheduleTarget) => {
          if ((next === 'profile') === isProfile) return;
          f.set({
            target: next,
            cmd_name:
              next === 'profile'
                ? (profiles[0]?.name ?? '')
                : (commands[0]?.name ?? '')
          });
        };

        return (
          <>
            <Segmented
              label={LL.TYPE(0)}
              fullWidth
              options={SCHEDULE_TYPES.map((t) => ({
                value: String(t.flag),
                label: t.label(LL)
              }))}
              value={String(type)}
              onChange={(s) => {
                const t = Number(s) as ScheduleFlag;
                if (t === type) return;
                f.set(
                  t === ScheduleFlag.SCHEDULE_DAY
                    ? { flags: ALL_DAYS, time: DEFAULT_TIME }
                    : { flags: t, time: '', months: 0, mday: 0 }
                );
              }}
            />

            {type === ScheduleFlag.SCHEDULE_DAY && (
              <div className={cx('field', 'full', daysError && 'invalid')}>
                <div className="row sch-seg-head">
                  <span className="seg-label">{LL.SCHEDULE(1)}</span>
                  <span className="grow" />
                  <Button
                    size="sm"
                    color="secondary"
                    onClick={() => f.set({ flags: WORK_DAYS })}
                  >
                    {`${days[0]}–${days[4]}`}
                  </Button>
                  <Button
                    size="sm"
                    color="secondary"
                    onClick={() => f.set({ flags: ALL_DAYS })}
                  >
                    {LL.EVERY_DAY()}
                  </Button>
                </div>
                <div className="sch-seg sch-seg-7">
                  <ToggleGroup label={LL.SCHEDULE(1)}>
                    {DAY_FLAGS.map((flag, i) => (
                      <ToggleButton
                        key={flag}
                        on={(flags & flag) === flag}
                        onClick={() => toggleDay(flag)}
                      >
                        {days[i]}
                      </ToggleButton>
                    ))}
                  </ToggleGroup>
                </div>
                {daysError && <span className="cap err">{daysError}</span>}
              </div>
            )}

            {type === ScheduleFlag.SCHEDULE_DAY && (
              <div className="field full">
                <div className="row sch-seg-head">
                  <span className="seg-label">{LL.SCHEDULE_MONTHS()}</span>
                  <span className="grow" />
                  <Button
                    size="sm"
                    color="secondary"
                    onClick={() => f.set({ months: 0 })}
                  >
                    {LL.EVERY_MONTH()}
                  </Button>
                </div>
                {[0, 6].map((start) => (
                  <div key={start} className="sch-seg sch-seg-6">
                    <ToggleGroup label={LL.SCHEDULE_MONTHS()}>
                      {months.slice(start, start + 6).map((m, j) => {
                        const bit = 1 << (start + j);
                        return (
                          <ToggleButton
                            key={m}
                            on={(monthMask & bit) !== 0}
                            onClick={() => toggleMonth(bit)}
                          >
                            {m}
                          </ToggleButton>
                        );
                      })}
                    </ToggleGroup>
                  </div>
                ))}
              </div>
            )}

            {type === ScheduleFlag.SCHEDULE_DAY && (
              <Listbox
                label={LL.SCHEDULE_MDAY()}
                options={mdayOptions}
                value={String(f.values.mday ?? 0)}
                onChange={(v) => f.set({ mday: Number(v) })}
              />
            )}

            {type === ScheduleFlag.SCHEDULE_DAY && (
              <TextField
                label={LL.TIME(1)}
                type="time"
                {...f.text('time')}
                value={time || DEFAULT_TIME}
              />
            )}
            {type === ScheduleFlag.SCHEDULE_TIMER && (
              <TextField
                label={LL.TIMER(1)}
                type="time"
                helperText={`${DEFAULT_TIME} = ${LL.SCHEDULER_HELP_2()}`}
                {...f.text('time')}
                value={time || DEFAULT_TIME}
              />
            )}
            {type === ScheduleFlag.SCHEDULE_ONCHANGE && (
              <TextField
                label={LL.ONCHANGE()}
                mono
                fullWidth
                placeholder="boiler/outdoortemp"
                {...f.text('time')}
              />
            )}
            {type === ScheduleFlag.SCHEDULE_CONDITION && (
              <TextArea
                label={LL.CONDITION()}
                rows={2}
                placeholder="boiler/outdoortemp < 0"
                {...f.text('time')}
              />
            )}

            <Segmented
              label={LL.TARGET()}
              fullWidth
              options={[
                { value: 'command', label: LL.COMMAND(0) },
                { value: 'profile', label: LL.PROFILE() }
              ]}
              value={isProfile ? 'profile' : 'command'}
              onChange={(v) => setTarget(v as ScheduleTarget)}
            />

            {!isProfile && commands.length === 0 && (
              <Message
                level="warning"
                className="full"
                actions={
                  <ButtonLink to="/commands" size="sm" icon="playlist_play">
                    {LL.COMMANDS()}
                  </ButtonLink>
                }
              >
                {LL.SCHEDULER_NO_COMMANDS()}
              </Message>
            )}
            {isProfile && profiles.length === 0 && (
              <Message
                level="warning"
                className="full"
                actions={
                  <ButtonLink to="/profiles" size="sm" icon="list_alt">
                    {LL.PROFILES()}
                  </ButtonLink>
                }
              >
                {LL.SCHEDULER_NO_PROFILES()}
              </Message>
            )}
            <Listbox
              label={isProfile ? LL.PROFILE() : LL.COMMAND(0)}
              fullWidth
              options={options}
              {...f.select('cmd_name')}
            />
            <TextField label={LL.NAME(0)} mono {...f.text('name')} />
            <Switch label={LL.ACTIVE(0)} {...f.check('active')} />
          </>
        );
      }}
    </EntityDialog>
  );
};

export default SchedulerDialog;
