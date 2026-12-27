// the Schematic on a wall tablet; on any other page ?kiosk means nothing
export const isKiosk = (pathname: string, search: string): boolean =>
  pathname === '/dashboard/plant' && new URLSearchParams(search).has('kiosk');
