import { useContext, useState } from 'react';
import { Link } from 'react-router';

import { noConfirmKey } from 'app/system/useConfirmWrite';
import {
  Button,
  Icon,
  LanguageGrid,
  LinkList,
  Listbox,
  Section,
  Tag
} from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import {
  IDLE_LOGOUT_OPTIONS,
  getIdleLogoutMinutes,
  setIdleLogoutMinutes,
  usePersistState
} from 'utils';

import './UserProfile.css';

const UserProfile = () => {
  const { LL } = useI18nContext();
  const { me, signOut } = useContext(AuthenticatedContext);
  const [idleMinutes, setIdleMinutes] = useState(getIdleLogoutMinutes);
  const [dashOrder, setDashOrder] = usePersistState<string[]>(
    [],
    `dashboard-order:${me.username}`
  );
  const [noConfirm, setNoConfirm] = usePersistState<boolean>(
    false,
    noConfirmKey(me.username)
  );

  const idleOptions = IDLE_LOGOUT_OPTIONS.map((m) => ({
    value: String(m),
    label:
      m === 0
        ? LL.OFF()
        : m < 60
          ? LL.NUM_MINUTES({ num: m })
          : LL.NUM_HOURS({ num: m / 60 })
  }));

  return (
    <>
      <Section>
        <div className="profile">
          <span className="avatar big">
            <Icon name="person" />
          </span>
          <div className="grow">
            <div className="h6 profile-name">{me.username}</div>
            <div className="row wrap">
              <Tag
                kind={me.admin ? 'warn' : 'ok'}
                icon={me.admin ? 'admin_panel_settings' : 'group'}
              >
                {me.admin ? LL.ADMINISTRATOR() : LL.GUEST()}
              </Tag>
              <span className="cap">
                {me.admin ? LL.ADMIN_ACCESS_TEXT() : LL.GUEST_ACCESS_TEXT()}
              </span>
            </div>
          </div>
          <Button icon="logout" onClick={() => signOut(true)}>
            {LL.SIGN_OUT()}
          </Button>
        </div>
      </Section>

      <Section
        title={LL.LANGUAGE()}
        icon="translate"
        desc={LL.LANGUAGE_BROWSER_ONLY()}
      >
        <LanguageGrid />
        {me.admin && (
          <p className="cap profile-note">
            {LL.LANGUAGE_ENTITIES_HINT()}{' '}
            <Link to="/settings/application">{LL.APPLICATION()}</Link>
          </p>
        )}
      </Section>

      <Section
        title={LL.IDLE_TIMEOUT()}
        icon="timer"
        desc={LL.LANGUAGE_BROWSER_ONLY()}
      >
        <Listbox
          label={LL.IDLE_TIMEOUT()}
          hideLabel
          name="idle_logout"
          fullWidth
          options={idleOptions}
          value={String(idleMinutes)}
          onChange={(v) => {
            const minutes = Number(v);
            setIdleLogoutMinutes(minutes);
            setIdleMinutes(minutes);
          }}
        />
      </Section>

      <Section
        title={LL.DASHBOARD()}
        icon="assessment"
        desc={LL.LANGUAGE_BROWSER_ONLY()}
      >
        <p className="cap profile-note before-btn">
          {LL.SYS_DASHBOARD_ORDER_HELP()}
        </p>
        <Button
          color="neutral"
          icon="settings_backup_restore"
          disabled={dashOrder.length === 0}
          onClick={() => setDashOrder([])}
        >
          {LL.SYS_DASHBOARD_ORDER_RESET()}
        </Button>
        {me.admin && (
          <>
            <p className="cap profile-note before-btn">{LL.SYS_CONFIRM_HELP()}</p>
            <Button
              color="neutral"
              icon="warning"
              disabled={!noConfirm}
              onClick={() => setNoConfirm(false)}
            >
              {LL.SYS_CONFIRM_RESET()}
            </Button>
          </>
        )}
      </Section>

      {me.admin && (
        <Section title={LL.ADMINISTRATION()} icon="admin_panel_settings">
          <LinkList
            items={[
              {
                to: '/settings/security/users',
                icon: 'group',
                title: LL.MANAGE_USERS(),
                text: LL.SECURITY_1()
              },
              {
                to: '/settings/security/apikeys',
                icon: 'key',
                title: LL.API_KEYS(),
                text: LL.API_KEYS_SHORT()
              }
            ]}
          />
        </Section>
      )}
    </>
  );
};

export default UserProfile;
