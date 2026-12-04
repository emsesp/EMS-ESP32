export const IDLE_LOGOUT_KEY = 'idle_logout_minutes';
export const IDLE_LOGOUT_DEFAULT = 60; // minutes; matches the previous hard-coded hour

// 0 = never. Kept short so a wall tablet / always-open tab can stay signed in.
export const IDLE_LOGOUT_OPTIONS = [0, 15, 30, 60, 120, 240, 480] as const;

export type IdleLogoutMinutes = (typeof IDLE_LOGOUT_OPTIONS)[number];

export const getIdleLogoutMinutes = (): number => {
  const raw = localStorage.getItem(IDLE_LOGOUT_KEY);
  if (raw === null) {
    return IDLE_LOGOUT_DEFAULT;
  }
  const n = Math.floor(Number(raw));
  if ((IDLE_LOGOUT_OPTIONS as readonly number[]).includes(n)) {
    return n;
  }
  return IDLE_LOGOUT_DEFAULT;
};

export const setIdleLogoutMinutes = (minutes: number) => {
  localStorage.setItem(IDLE_LOGOUT_KEY, String(Math.max(0, Math.floor(minutes))));
};
