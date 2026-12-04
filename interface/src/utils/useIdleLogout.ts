import { useEffect, useRef } from 'react';

import { getIdleLogoutMinutes } from './idleLogout';

const CHECK_MS = 15_000;
const ACTIVITY_THROTTLE_MS = 1_000;

const ACTIVITY_EVENTS = [
  'pointerdown',
  'keydown',
  'touchstart',
  'scroll',
  'wheel'
] as const;

/**
 * Signs the user out after the configured idle period (User Profile) with no
 * pointer/keyboard/scroll activity. 0 minutes disables it. Uses wall-clock
 * checks so a throttled background tab still logs out once it wakes.
 */
export const useIdleLogout = (enabled: boolean, onIdle: () => void) => {
  const lastActivityRef = useRef(Date.now());
  const onIdleRef = useRef(onIdle);

  useEffect(() => {
    onIdleRef.current = onIdle;
  }, [onIdle]);

  useEffect(() => {
    if (!enabled) {
      return;
    }

    lastActivityRef.current = Date.now();
    let lastRecorded = 0;

    const markActivity = () => {
      const now = Date.now();
      if (now - lastRecorded < ACTIVITY_THROTTLE_MS) {
        return;
      }
      lastRecorded = now;
      lastActivityRef.current = now;
    };

    let intervalId = 0;
    let idle = false;

    const checkIdle = () => {
      const minutes = getIdleLogoutMinutes();
      if (minutes === 0 || idle) {
        return;
      }
      if (Date.now() - lastActivityRef.current < minutes * 60_000) {
        return;
      }
      idle = true;
      window.clearInterval(intervalId);
      onIdleRef.current();
    };

    for (const event of ACTIVITY_EVENTS) {
      window.addEventListener(event, markActivity, {
        passive: true,
        capture: true
      });
    }
    document.addEventListener('visibilitychange', checkIdle);

    intervalId = window.setInterval(checkIdle, CHECK_MS);

    return () => {
      for (const event of ACTIVITY_EVENTS) {
        window.removeEventListener(event, markActivity, true);
      }
      document.removeEventListener('visibilitychange', checkIdle);
      window.clearInterval(intervalId);
    };
  }, [enabled]);
};
