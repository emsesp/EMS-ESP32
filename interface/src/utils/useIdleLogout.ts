import { useEffect, useRef } from 'react';

const IDLE_MS = 60 * 60 * 1000; // 1 hour with no user input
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
 * Signs the user out after IDLE_MS with no pointer/keyboard/scroll activity.
 * Uses wall-clock checks so a throttled background tab still logs out once it wakes.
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
      if (idle || Date.now() - lastActivityRef.current < IDLE_MS) {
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
