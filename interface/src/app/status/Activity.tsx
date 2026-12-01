import { useContext } from 'react';

import { readActivity } from 'api/app';
import { readSystemStatus } from 'api/system';

import { useRequest } from 'alova/client';
import {
  ButtonLink,
  Hero,
  Loader,
  ProgressBar,
  Section,
  SortHeader,
  Table,
  byNumber,
  useTableSort
} from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import type { Translation } from 'i18n/i18n-types';
import { formatNumber, useInterval } from 'utils';

import type { Stat } from '../main/types';
import './Status.css';
import { busInfo } from './status';

const qualityColor = (q: number) =>
  q === 100 ? 'success' : q >= 95 ? 'warning' : 'error';

const Activity = () => {
  const { LL, locale } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const { data, send: loadData, error } = useRequest(readActivity);
  const { data: system, send: loadSystem } = useRequest(readSystemStatus);

  useInterval(() => {
    void loadData();
    void loadSystem();
  });

  const sort = useTableSort(data?.stats ?? [], {
    s: byNumber((st) => st.s),
    f: byNumber((st) => st.f),
    q: byNumber((st) => st.q)
  });

  if (!data) {
    return <Loader error={error?.message} onRetry={() => void loadData()} />;
  }

  const name = (id: number) =>
    LL.STATUS_NAMES[id.toString() as keyof Translation['STATUS_NAMES']]();
  const bus = system && busInfo(system.bus_status, system.bus_uptime, LL);

  return (
    <>
      {system && bus && (
        <Hero
          state={bus.state}
          icon="swap_horiz"
          title={bus.text}
          text={LL.NUM_DEVICES({ num: system.num_devices })}
          actions={
            me.admin && (
              <ButtonLink to="/settings/application" color="secondary" icon="tune">
                {LL.EMS_BUS_SETTINGS()}
              </ButtonLink>
            )
          }
        />
      )}
      <Section icon="monitoring" title={LL.DATA_TRAFFIC()}>
        <div className="tbl-wrap">
          <Table className="st-activity">
            <thead>
              <tr>
                <th />
                <SortHeader className="r" {...sort.header('s')}>
                  {LL.SUCCESS()}
                </SortHeader>
                <SortHeader className="r" {...sort.header('f')}>
                  {LL.FAIL()}
                </SortHeader>
                <SortHeader className="r" {...sort.header('q')}>
                  {LL.QUALITY()}
                </SortHeader>
              </tr>
            </thead>
            <tbody>
              {sort.rows.map((stat: Stat) => {
                const active = stat.q !== 0 && stat.s + stat.f !== 0;
                return (
                  <tr key={stat.id}>
                    <td>{name(stat.id)}</td>
                    <td className="r num">{formatNumber(stat.s, locale)}</td>
                    <td className={stat.f ? 'r num warnc' : 'r num muted'}>
                      {formatNumber(stat.f, locale)}
                    </td>
                    <td className="r num">
                      {active && (
                        <span className="st-quality">
                          <ProgressBar
                            value={stat.q}
                            color={qualityColor(stat.q)}
                            label={LL.QUALITY()}
                          />
                          <span>{stat.q}%</span>
                        </span>
                      )}
                    </td>
                  </tr>
                );
              })}
            </tbody>
          </Table>
        </div>
        <p className="cap st-help">{LL.ACTIVITY_HELP()}</p>
      </Section>
    </>
  );
};

export default Activity;
