// Which list fits a device: the index of the fault code lists (index.json) names, per brand, the product ids and device
// names of its groups of devices. Used when a device reports no brand, to say which brand to set. The index is read
// from GitHub by the browser; when that is not possible nothing is suggested.
// The gateway's Content-Security-Policy only allows api.github.com (connect-src), so the file is read through the API.
import { inScope } from './faultLookup';

export const FAULT_INDEX_URL =
  'https://api.github.com/repos/emsesp/faultcodes/contents/index.json';

export interface FaultIndexBrand {
  brand: string;
  products?: number[];
  names?: string[];
}

const isBrand = (b: unknown): b is FaultIndexBrand => {
  if (typeof b !== 'object' || b === null) return false;
  const x = b as Record<string, unknown>;
  return (
    typeof x.brand === 'string' &&
    /^[a-z0-9-]{1,24}$/.test(x.brand) &&
    (x.products === undefined ||
      (Array.isArray(x.products) &&
        x.products.every((p) => typeof p === 'number'))) &&
    (x.names === undefined ||
      (Array.isArray(x.names) && x.names.every((n) => typeof n === 'string')))
  );
};

let cached: Promise<FaultIndexBrand[] | null> | null = null;

export const loadFaultIndex = (): Promise<FaultIndexBrand[] | null> => {
  cached ??= fetch(FAULT_INDEX_URL, {
    cache: 'no-store',
    headers: { Accept: 'application/vnd.github.raw' }
  })
    .then((r) => (r.ok ? r.json() : null))
    .then((j: unknown) => {
      const list = (j as { brands?: unknown })?.brands;
      return Array.isArray(list) ? list.filter(isBrand) : null;
    })
    .catch(() => null);
  return cached;
};

// the brands whose groups of devices contain the device (by product id or by a word in its name)
export const suggestBrands = (
  index: readonly FaultIndexBrand[] | null,
  device: { product: number; name: string }
): string[] => {
  if (!index) return [];
  return index.filter((b) => inScope(b, device)).map((b) => b.brand);
};
