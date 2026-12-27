import { useContext, useEffect } from 'react';

import { readPrice } from 'api/app';
import { readSystemStatus } from 'api/system';

import { useRequest } from 'alova/client';
import type { PriceStatusPayload } from 'app/main/types';
import { cx } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { useInterval } from 'utils';

import { Tile, type TileDrag } from './Tiles';
import {
  currentHour,
  fmtPrice,
  levelOfRank,
  msToNextHour,
  priceBars,
  priceNum,
  priceWarnings,
  trendOf
} from './price';
import { useBarCursor } from './useBarCursor';

// Spot Price at a glance: the price now, the next hour, today's 24 hours and the scenario
// in use. Read-only; setting up scenarios stays on the Spot Price page (helpers: ./price).

const POLL_MS = 60000;

/**
 * Today's prices for the Spot Price card. Only admins see Spot Price, and 4MB builds have
 * none (`feature_price: false`), so /rest/price isn't requested then. Refreshed every
 * minute while `poll` (the card isn't hidden), and right after the hour turns.
 */
export const usePrice = (poll: boolean): PriceStatusPayload | undefined => {
  const { me } = useContext(AuthenticatedContext);
  const { data: status } = useRequest(readSystemStatus, { immediate: me.admin });
  const allowed = me.admin && !!status && status.feature_price !== false;
  const { data: price, send } = useRequest(readPrice, {
    immediate: false,
    force: true
  });

  useEffect(() => {
    if (allowed) void send();
    // poll: a card shown again was not refreshed while hidden.
    // not send: useRequest returns a new one on every render, so this would request in a loop
  }, [allowed, poll]);

  useInterval(() => {
    if (allowed && poll && document.visibilityState === 'visible') void send();
  }, POLL_MS);

  useEffect(() => {
    if (!allowed || !poll || !price) return;
    const timer = setTimeout(() => void send(), msToNextHour());
    return () => clearTimeout(timer);
  }, [allowed, poll, price]);

  return allowed ? price : undefined;
};

export const hasPrice = (price: PriceStatusPayload | undefined): boolean =>
  price?.enabled === true;

const TREND_ARROW = { up: '↑', down: '↓', flat: '→' } as const;

export const PriceCard = ({
  price,
  to,
  drag
}: {
  price: PriceStatusPayload;
  to?: string | undefined;
  drag?: TileDrag | undefined;
}) => {
  const { LL, locale } = useI18nContext();
  const { cursor, on } = useBarCursor();
  const unit = `${price.currency || 'EUR'}/${(price.unit || 'per_kWh').replace(/^per_/, '')}`;
  const now = priceNum(price.current);
  const next = priceNum(price.next);
  const level = levelOfRank(price.rank);
  const trend = trendOf(now, next);
  const bars = priceBars(price.hours);
  const hour = currentHour();
  const barText = (b: (typeof bars)[number]) =>
    `${String(b.hour).padStart(2, '0')}:00 – ${
      b.price === null ? '–' : `${fmtPrice(b.price, locale)} ${unit}`
    }`;
  // the price under the bars: of the chosen hour, else of the current one
  const chosen = cursor ?? hour;
  const read = bars[chosen];
  const nowText = now === null ? '–' : fmtPrice(now, locale);
  const levelText = {
    cheap: LL.PRICE_CHEAP(),
    normal: LL.PRICE_NORMAL(),
    expensive: LL.PRICE_EXPENSIVE()
  };
  // with today's prices there, a failed refresh changes nothing: only the Spot Price page tells
  const warnings = price.status === 'ok' ? [] : priceWarnings(price, LL);

  return (
    <Tile
      icon="solar_power"
      title={LL.SPOT_PRICE()}
      link={to ? { to, label: LL.SPOT_PRICE() } : undefined}
      drag={drag}
      summary={now === null ? undefined : `${nowText} ${unit}`}
    >
      <div className="sys-price-now">
        <span className={cx('sys-price-val', now !== null && level)}>{nowText}</span>
        <span className="sys-price-unit">{unit}</span>
        {now !== null && price.rank != null && (
          <span className={cx('sys-price-level', level)}>{levelText[level]}</span>
        )}
      </div>
      {next !== null && trend && (
        <div className="sys-price-next">
          {LL.PRICE_NEXT_HOUR()}: {fmtPrice(next, locale)}{' '}
          <span className={trend}>{TREND_ARROW[trend]}</span>
        </div>
      )}
      {bars.length > 0 && (
        <div className="sys-sched-bar tall sys-price-strip">
          <div className="sys-price-bars" {...on(bars.length)}>
            {bars.map((b, i) => (
              <div
                key={b.hour}
                className={cx(
                  'sys-price-bar',
                  b.level,
                  b.hour === hour && 'now',
                  i === chosen && 'chosen'
                )}
                aria-label={barText(b)}
                role="img"
              >
                <i style={{ height: `${b.height * 100}%` }} />
              </div>
            ))}
          </div>
          <div className="sys-sched-hours">
            <span>0</span>
            <span>6</span>
            <span>12</span>
            <span>18</span>
            <span>24</span>
          </div>
          {read && <p className="sys-bar-readout">{barText(read)}</p>}
        </div>
      )}
      <div className="sys-price-scen">
        {price.last_scenario ? (
          <span>
            {LL.SCENARIO()}: {price.last_scenario}
            {price.last_profile && ` → ${price.last_profile}`}
          </span>
        ) : (
          <span>{LL.PRICE_NO_SCENARIO()}</span>
        )}
        {price.shadow && (
          <span className="sys-price-badge" title={LL.PRICE_SHADOW_HELP()}>
            {LL.PRICE_SHADOW_BADGE()}
          </span>
        )}
      </div>
      {warnings.map((w) => (
        <p key={w} className="sys-starts-note warn">
          {w}
        </p>
      ))}
      {price.fetching && <p className="sys-starts-note">{LL.PRICE_FETCHING()}</p>}
    </Tile>
  );
};
