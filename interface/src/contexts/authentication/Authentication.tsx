import { useCallback, useEffect, useRef, useState } from 'react';
import type { FC } from 'react';
import { useLocation, useNavigate } from 'react-router';

import { callAction } from 'api/app';
import { ACCESS_TOKEN, clearTokenCache } from 'api/endpoints';

import * as AuthenticationApi from 'components/routing/authentication';
import { useRequest } from 'alova/client';
import { verifyAuthorization } from 'components/routing/authentication';
import { toast } from 'components/toast';
import { Loader } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';
import type { Me, VersionsResponse } from 'types';
import { type RequiredChildrenProps, isKiosk, useIdleLogout } from 'utils';

import { AuthenticationContext } from './context';

const Authentication: FC<RequiredChildrenProps> = ({ children }) => {
  const { LL } = useI18nContext();
  const navigate = useNavigate();
  const { pathname, search } = useLocation();

  const [initialized, setInitialized] = useState<boolean>(false);
  const [me, setMe] = useState<Me>();
  const [versions, setVersions] = useState<VersionsResponse>();
  const [systemName, setSystemName] = useState<string>();

  const { send: sendVerifyAuthorization } = useRequest(verifyAuthorization(), {
    immediate: false
  });

  const { send: sendGetVersions } = useRequest(
    () => callAction({ action: 'getVersions' }),
    { immediate: false }
  )
    .onSuccess((event) => {
      const response = event.data as VersionsResponse;
      setVersions(response);
      setSystemName(response.system_name);
    })
    .onError(() => {
      setVersions(undefined);
    });

  const refreshVersions = useCallback(async () => {
    await sendGetVersions().catch(() => undefined);
  }, []);

  const signIn = (accessToken: string) => {
    try {
      AuthenticationApi.getStorage().setItem(ACCESS_TOKEN, accessToken);
      clearTokenCache();
      const decodedMe = AuthenticationApi.decodeMeJWT(accessToken);
      setMe(decodedMe);
      toast.success(LL.LOGGED_IN({ name: decodedMe.username }));
      void refreshVersions();
    } catch {
      setMe(undefined);
      throw new Error('Failed to parse JWT');
    }
  };

  const signOut = useCallback(
    (doRedirect: boolean) => {
      AuthenticationApi.clearAccessToken();
      clearTokenCache();
      setMe(undefined);
      setVersions(undefined);
      setSystemName(undefined);
      if (doRedirect) {
        void navigate('/', { replace: true });
      }
    },
    [navigate]
  );

  // Guests stay signed in on the kiosk page, and go back to it when they left it and are idle.
  // Admins are signed out as usual: anyone at the tablet could leave the page and change settings.
  const guestKiosk = !!me && !me.admin && isKiosk(pathname, search);
  const fromKiosk = useRef(false);
  useEffect(() => {
    if (!me) fromKiosk.current = false;
    else if (guestKiosk) fromKiosk.current = true;
  }, [me, guestKiosk]);

  const onIdleLogout = useCallback(() => {
    if (fromKiosk.current) {
      void navigate('/dashboard/plant?kiosk', { replace: true });
      return;
    }
    toast.info(LL.IDLE_LOGOUT());
    signOut(true);
  }, [LL, navigate, signOut]);

  useIdleLogout(!!me && !guestKiosk, onIdleLogout);

  const refresh = useCallback(async () => {
    const accessToken = AuthenticationApi.getStorage().getItem(ACCESS_TOKEN);
    if (accessToken) {
      await sendVerifyAuthorization()
        .then(async () => {
          setMe(AuthenticationApi.decodeMeJWT(accessToken));
          await refreshVersions();
          setInitialized(true);
        })
        .catch(() => {
          setMe(undefined);
          setInitialized(true);
        });
    } else {
      setMe(undefined);
      setInitialized(true);
    }
  }, []);

  useEffect(() => {
    void refresh();
  }, [refresh]);

  useEffect(() => {
    document.title = systemName ? `EMS-ESP ${systemName}` : 'EMS-ESP';
  }, [systemName]);

  if (initialized) {
    return (
      <AuthenticationContext.Provider
        value={{
          signIn,
          signOut,
          refresh,
          refreshVersions,
          setSystemName,
          ...(me && { me }),
          ...(versions && { versions }),
          ...(systemName !== undefined && { systemName })
        }}
      >
        {children}
      </AuthenticationContext.Provider>
    );
  }

  return <Loader page />;
};

export default Authentication;
