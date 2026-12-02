import { useContext, useState } from 'react';
import { Link } from 'react-router';

import { Icon, Message } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';

import { FAULT_PACK_LIST_URL, removePack, useFaultPacks } from './faultPacks';

export const brandName = (brand: string): string =>
  brand.charAt(0).toUpperCase() + brand.slice(1);

// the disclaimer, and where to get a pack; shown on the page where a pack is installed
export const FaultPackHelp = ({ className }: { className: string }) => {
  const { LL } = useI18nContext();
  return (
    <>
      <p className={className} style={{ margin: '8px 0 0' }}>
        {LL.SYS_FAULT_PACK_DISCLAIMER()}
      </p>
      <p className={className} style={{ margin: '8px 0 0' }}>
        {LL.SYS_FAULT_PACK_HELP()}{' '}
        <a href={FAULT_PACK_LIST_URL} target="_blank" rel="noopener noreferrer">
          {LL.SYS_FAULT_PACK_DOWNLOAD()}
        </a>
      </p>
    </>
  );
};

// The fault code packs that are stored on the gateway. A pack is installed on the Download/Upload page.
export const FaultPackManager = ({ missing }: { missing: readonly string[] }) => {
  const { LL, locale } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const { info } = useFaultPacks([], locale);
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState('');

  const supported = !!info && info.max_size > 0;
  const run = async (action: () => Promise<void>) => {
    setBusy(true);
    setError('');
    try {
      await action();
    } catch (e) {
      setError(e instanceof Error ? e.message : String(e));
    } finally {
      setBusy(false);
    }
  };

  return (
    <div className="sys-fault">
      <div className="sys-fault-head">
        {LL.SYS_FAULT_PACK_TITLE()}
        {me.admin && supported && (
          <Link
            to="/settings/downloadUpload"
            className="sys-sec-link"
            aria-label={LL.SYS_FAULT_PACK_FILE()}
            title={LL.SYS_FAULT_PACK_FILE()}
          >
            <Icon name="open_in_new" size="xs" />
          </Link>
        )}
      </div>

      {missing.map((b) => (
        <p key={b}>{LL.SYS_FAULT_PACK_MISSING(brandName(b))}</p>
      ))}

      {info && !supported && (
        <Message level="warning">{LL.SYS_FAULT_PACK_UNSUPPORTED()}</Message>
      )}

      {info?.packs.map((p) => (
        <p
          key={`${p.brand}.${p.lang}`}
          className="sys-sub"
          style={{ margin: '4px 0' }}
        >
          {LL.SYS_FAULT_SOURCE(
            brandName(p.brand),
            p.lang.toUpperCase(),
            p.version ?? '',
            p.entries ?? 0
          )}
          {me.admin && !busy && (
            <>
              {' · '}
              <a
                href="#"
                onClick={(e) => {
                  e.preventDefault();
                  void run(() => removePack(p.brand, p.lang));
                }}
              >
                {LL.SYS_FAULT_PACK_REMOVE()}
              </a>
            </>
          )}
        </p>
      ))}

      {error && <p>{LL.SYS_FAULT_PACK_ERROR(error)}</p>}
    </div>
  );
};
