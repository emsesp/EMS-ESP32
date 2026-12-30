import { type AlovaXHRResponse, xhrRequestAdapter } from '@alova/adapter-xhr';
import { createAlova } from 'alova';
import type { AlovaGenerics, Method } from 'alova';
import ReactHook from 'alova/react';

import {
  PASSWORD_REQUIRED,
  askPassword,
  passwordCancelledMessage
} from './passwordPrompt';
import { unpack } from './unpack';

export const ACCESS_TOKEN = 'access_token' as const;

// the error message for a 400 response
export const REQUEST_FAILED = 'Request Failed';

// Cached token to avoid repeated localStorage access
let cachedToken: string | null = null;

const getAccessToken = (): string | null => {
  if (cachedToken === null) {
    cachedToken = localStorage.getItem(ACCESS_TOKEN);
  }
  return cachedToken;
};

// Clear token cache when needed (e.g., on logout)
export const clearTokenCache = (): void => {
  cachedToken = null;
};

const handleResponse = async (
  response: AlovaXHRResponse,
  method: Method<AlovaGenerics>
) => {
  // ask for the password and send the request again
  if (response.status === PASSWORD_REQUIRED) {
    if (await askPassword()) {
      return method.send(true) as Promise<unknown>;
    }
    throw new Error(passwordCancelledMessage());
  }

  // Handle various HTTP status codes
  if (response.status === 205) {
    throw new Error('Reboot required');
  }
  if (response.status === 400) {
    throw new Error(REQUEST_FAILED);
  }
  if (response.status === 429) {
    throw new Error('Too Many Requests');
  }
  // the host name check explains itself in plain text, a proxy's HTML error page isn't shown
  if (
    response.status === 403 &&
    typeof response.data === 'string' &&
    response.data &&
    String(response.headers['content-type']).startsWith('text/plain')
  ) {
    throw new Error(response.data);
  }
  if (response.status >= 400) {
    throw new Error(response.statusText);
  }

  const data = (await response.data) as ArrayBuffer;

  // Unpack MessagePack data if ArrayBuffer
  if (data instanceof ArrayBuffer) {
    return unpack(data) as ArrayBuffer;
  }

  return data;
};

// A request the gateway never answers (it restarted while the request was open) would stay open for good,
// and alova hands the same open request to every further read of that address, so a page that polls would
// stop updating. Requests that can take longer set their own timeout
const REQUEST_TIMEOUT = 30000; // 30 seconds

export const alovaInstance = createAlova({
  statesHook: ReactHook,
  cacheFor: null, // disable cache
  timeout: REQUEST_TIMEOUT,
  requestAdapter: xhrRequestAdapter(),
  beforeRequest(method) {
    const token = getAccessToken();
    if (token) {
      method.config.headers.Authorization = `Bearer ${token}`;
    }
  },
  responded: {
    onSuccess: handleResponse
  }
});
