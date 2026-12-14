import { useState } from 'react';

import { callAction, readProfiles, writeProfiles } from 'api/app';

import { useRequest } from 'alova/client';
import {
  Button,
  IconButton,
  Section,
  SortHeader,
  Switch,
  Table,
  Tag,
  TextField,
  byNumber,
  byText,
  cx,
  rowAction,
  toast,
  useTableSort
} from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';
import { usePendingList } from 'utils';
import type { PendingState } from 'utils';

import EntityDialog from './EntityDialog';
import ListPage, { PendingTag, pendingClass } from './ListPage';
import type { ProfileItem, ProfileStep } from './types';
import { profileItemValidation } from './validators';

const MIN_ID = -100;
const MAX_ID = 100;
const MAX_STEPS = 8;

const newId = (items: ProfileItem[]) => {
  let id: number;
  do {
    id = Math.floor(Math.random() * (MAX_ID - MIN_ID) + MIN_ID);
  } while (items.some((pi) => pi.id === id));
  return id;
};

const emptyStep = (): ProfileStep => ({ cmd: '', value: '' });

interface Editing {
  key?: string;
  state?: PendingState;
  item: ProfileItem;
}

const Profiles = () => {
  const { LL } = useI18nContext();
  const [editing, setEditing] = useState<Editing>();

  const list = usePendingList<ProfileItem>({
    read: readProfiles,
    write: (items) =>
      writeProfiles({
        profiles: items.map(({ id, name, guest, steps }) => ({
          id,
          name,
          guest,
          steps
        }))
      }),
    pollMs: 30000,
    savedText: LL.PROFILES_UPDATED()
  });

  const { send: execute } = useRequest(
    (name: string) => callAction({ action: 'executeProfile', param: name }),
    { immediate: false }
  )
    .onSuccess(() => toast.success(LL.PROFILE_EXECUTED()))
    .onError((e) => toast.error(String(e.error?.message || e.error)));

  const add = () =>
    setEditing({
      item: {
        id: newId(list.items),
        name: '',
        guest: false,
        steps: [emptyStep()]
      }
    });

  const save = (item: ProfileItem) => {
    if (editing?.key) list.update(editing.key, item);
    else list.add(item);
    setEditing(undefined);
  };

  const rows = list.rows;
  const sort = useTableSort(rows, {
    name: byText((r) => r.item.name),
    steps: byNumber((r) => r.item.steps.length),
    guest: byNumber((r) => r.item.guest)
  });

  return (
    <ListPage list={list}>
      <Section
        desc={`${LL.PROFILES_HELP_1()}.`}
        actions={
          <Button icon="add" onClick={add}>
            {LL.ADD(0)}
          </Button>
        }
      >
        <div className="tbl-wrap">
          <Table stack>
            <thead>
              <tr>
                <SortHeader {...sort.header('name')}>{LL.NAME(0)}</SortHeader>
                <SortHeader {...sort.header('steps')}>
                  {LL.PROFILE_STEPS()}
                </SortHeader>
                <SortHeader {...sort.header('guest')}>{LL.WHO_CAN_RUN()}</SortHeader>
                <th />
              </tr>
            </thead>
            <tbody>
              {sort.rows.map(({ key, item, state }) => (
                <tr
                  key={key}
                  {...(state !== 'del' &&
                    rowAction(
                      () => setEditing({ key, state, item }),
                      `${LL.EDIT()} ${item.name}`
                    ))}
                  className={cx(state !== 'del' && 'click', pendingClass(state))}
                >
                  <td>
                    {item.name}
                    <PendingTag state={state} />
                  </td>
                  <td data-label={LL.PROFILE_STEPS()}>{item.steps.length}</td>
                  <td data-label={LL.WHO_CAN_RUN()}>
                    {item.guest ? (
                      <Tag kind="ok" icon="group">
                        {LL.ROLE_GUEST()}
                      </Tag>
                    ) : (
                      <Tag kind="warn" icon="admin_panel_settings">
                        {LL.ROLE_ADMIN()}
                      </Tag>
                    )}
                  </td>
                  <td className="act">
                    {state === 'del' ? (
                      <Button
                        size="sm"
                        color="neutral"
                        icon="undo"
                        onClick={() => list.undo(key)}
                      >
                        {LL.UNDO()}
                      </Button>
                    ) : (
                      !state &&
                      item.steps.length > 0 && (
                        <IconButton
                          icon="play_arrow"
                          label={`${LL.RUN()} ${item.name}`}
                          onClick={(e) => {
                            e.stopPropagation();
                            void execute(item.name);
                          }}
                        />
                      )
                    )}
                  </td>
                </tr>
              ))}
              {rows.length === 0 && (
                <tr>
                  <td colSpan={4} className="tbl-empty">
                    {LL.PROFILE_NONE()}
                  </td>
                </tr>
              )}
            </tbody>
          </Table>
        </div>
      </Section>

      {editing && (
        <EntityDialog
          title={editing.key ? LL.EDIT_PROFILE() : LL.ADD_PROFILE()}
          item={editing.item}
          creating={!editing.key}
          validator={() =>
            profileItemValidation(
              list.items,
              editing.key ? editing.item.name : undefined
            )
          }
          onClose={() => setEditing(undefined)}
          onSave={save}
          onRemove={
            editing.key
              ? () => {
                  list.remove(editing.key!);
                  setEditing(undefined);
                }
              : undefined
          }
          extraActions={(v) =>
            editing.key &&
            !editing.state &&
            v.steps.length > 0 &&
            JSON.stringify(v) === JSON.stringify(editing.item) && (
              <Button icon="play_arrow" onClick={() => void execute(v.name)}>
                {LL.RUN()}
              </Button>
            )
          }
          size="md"
        >
          {(f) => {
            const steps = f.values.steps ?? [];
            const stepsError = f.errors?.steps?.[0]?.message;
            const setSteps = (next: ProfileStep[]) => f.set({ steps: next });

            const move = (index: number, dir: -1 | 1) => {
              const j = index + dir;
              const a = steps[index];
              const b = steps[j];
              if (!a || !b) return;
              const next = [...steps];
              next[index] = b;
              next[j] = a;
              setSteps(next);
            };

            return (
              <>
                <TextField label={LL.NAME(0)} mono fullWidth {...f.text('name')} />
                <Switch label={LL.PROFILE_GUEST()} {...f.check('guest')} />
                {steps.map((step, index) => (
                  <div key={index} className="field full">
                    <span className="seg-label">
                      {LL.PROFILE_STEP_N({ num: index + 1 })}
                    </span>
                    <div className="row wrap end">
                      <TextField
                        label={LL.COMMAND(0)}
                        name={`step_cmd_${index}`}
                        mono
                        className="grow"
                        placeholder="thermostat/hc1/seltemp"
                        value={step.cmd}
                        error={!step.cmd.trim() ? stepsError : undefined}
                        onChange={(e) => {
                          const next = [...steps];
                          next[index] = { cmd: e.target.value, value: step.value };
                          setSteps(next);
                        }}
                      />
                      <TextField
                        label={LL.VALUE()}
                        name={`step_val_${index}`}
                        mono
                        className="grow"
                        value={step.value}
                        onChange={(e) => {
                          const next = [...steps];
                          next[index] = { cmd: step.cmd, value: e.target.value };
                          setSteps(next);
                        }}
                      />
                      <IconButton
                        icon="arrow_upward"
                        label={LL.MOVE_UP()}
                        disabled={index === 0}
                        onClick={() => move(index, -1)}
                      />
                      <IconButton
                        icon="arrow_downward"
                        label={LL.MOVE_DOWN()}
                        disabled={index >= steps.length - 1}
                        onClick={() => move(index, 1)}
                      />
                      <IconButton
                        icon="delete"
                        label={LL.REMOVE()}
                        disabled={steps.length <= 1}
                        onClick={() => setSteps(steps.filter((_, i) => i !== index))}
                      />
                    </div>
                  </div>
                ))}
                <div className="full">
                  {stepsError && steps.every((s) => s.cmd.trim()) && (
                    <p className="cap err">{stepsError}</p>
                  )}
                  <Button
                    size="sm"
                    icon="add"
                    disabled={steps.length >= MAX_STEPS}
                    onClick={() => setSteps([...steps, emptyStep()])}
                  >
                    {LL.ADD(0)}
                  </Button>
                </div>
              </>
            );
          }}
        </EntityDialog>
      )}
    </ListPage>
  );
};

export default Profiles;
