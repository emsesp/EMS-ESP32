import { useContext, useState } from 'react';

import { readSystemStatus } from 'api/system';

import { useRequest } from 'alova/client';
import { boardProfileName } from 'app/main/types';
import { Button, KeyValueList, Loader, Meter, Section } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { formatNumber, useInterval } from 'utils';

import GatewayCertificateDialog from './GatewayCertificateDialog';
import './Status.css';
import BBQKeesIcon from './bbqkees.svg';
import { formatDuration, formatResetReason, formatTemperature } from './status';

const CERTIFICATE_HELP_URL = 'https://docs.emsesp.org/Gateway-Certificate';

const HardwareStatus = () => {
  const { LL, locale } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const { data, send: loadData, error } = useRequest(readSystemStatus);
  const [addCertificate, setAddCertificate] = useState(false);

  useInterval(() => {
    void loadData();
  });

  if (!data) {
    return <Loader error={error?.message} onRetry={() => void loadData()} />;
  }

  const gatewayText = {
    verified: LL.GATEWAY_VERIFIED(data.gateway_model ?? ''),
    unregistered: LL.GATEWAY_UNREGISTERED(),
    unverified: LL.GATEWAY_UNVERIFIED()
  };

  const maxBlock = LL.MAX_BLOCK({ num: formatNumber(data.max_alloc_heap, locale) });

  return (
    <div className="grid2">
      <Section icon="developer_board" title={LL.DEVICE()}>
        <KeyValueList
          rows={[
            {
              label: LL.HARDWARE(),
              value: (
                <>
                  {(data.gateway_status
                    ? data.gateway_status !== 'unverified'
                    : data.model) && (
                    <img className="st-bbq" alt="" src={BBQKeesIcon} />
                  )}
                  {data.model || data.cpu_type}
                </>
              )
            },
            !!data.gateway_status && {
              label: LL.GATEWAY_CERTIFICATE(),
              value: (
                <>
                  {gatewayText[data.gateway_status]}
                  {data.gateway_status === 'unverified' && (
                    <span className="cap st-seller">{LL.GATEWAY_SELLER()}</span>
                  )}
                  {me.admin && data.gateway_status !== 'verified' && (
                    <div className="st-add">
                      <Button icon="add" onClick={() => setAddCertificate(true)}>
                        {LL.ADD(0)}
                      </Button>
                      {data.gateway_status === 'unregistered' && (
                        <a
                          href={CERTIFICATE_HELP_URL}
                          target="_blank"
                          rel="noreferrer"
                        >
                          {LL.ONLINE_HELP()}
                        </a>
                      )}
                    </div>
                  )}
                </>
              )
            },
            !!data.board_profile && {
              label: LL.BOARD_PROFILE(),
              value:
                data.board_profile === 'CUSTOM'
                  ? LL.CUSTOM()
                  : boardProfileName(data.board_profile)
            },
            {
              label: 'CPU',
              value: `${data.esp_platform} / ${data.cpu_type} rev ${data.cpu_rev}`,
              extra: `${data.cpu_cores} × ${data.cpu_freq_mhz} MHz`
            },
            data.temperature !== undefined && {
              label: LL.TEMPERATURE(0),
              value: formatTemperature(data.temperature, locale)
            },
            {
              label: 'SDK',
              value: `${data.arduino_version} / ESP-IDF ${data.sdk_version}`
            }
          ]}
        />
        {addCertificate && (
          <GatewayCertificateDialog
            mac={data.gateway_mac}
            onClose={() => setAddCertificate(false)}
            onSaved={() => {
              setAddCertificate(false);
              void loadData();
            }}
          />
        )}
      </Section>

      <Section icon="memory" title={LL.FREE_MEMORY(0)}>
        {data.heap_size !== undefined ? (
          <Meter
            label={LL.HEAP()}
            used={data.heap_size - data.free_heap}
            total={data.heap_size}
            unit="KB"
            note={maxBlock}
            showFree
          />
        ) : (
          <KeyValueList
            rows={[
              {
                label: LL.HEAP(),
                value: `${formatNumber(data.free_heap, locale)} KB`,
                extra: maxBlock
              }
            ]}
          />
        )}
        {data.psram_size !== undefined && data.free_psram !== undefined && (
          <Meter
            label="PSRAM"
            used={data.psram_size - data.free_psram}
            total={data.psram_size}
            unit="KB"
            showFree
          />
        )}
        <p className="cap st-help">{LL.MAX_BLOCK_HELP()}</p>
      </Section>

      <Section icon="sd_storage" title={LL.FLASH_MEMORY()}>
        <KeyValueList
          rows={[
            {
              label: LL.FLASH_CHIP(),
              value: `${formatNumber(data.flash_chip_size, locale)} KB`,
              extra: `${(data.flash_chip_speed / 1000000).toFixed(0)} MHz`
            }
          ]}
        />
        <Meter
          label={`${LL.EMSESP_APP()} (${data.partition})`}
          used={data.app_used}
          total={data.app_used + data.app_free}
          unit="KB"
        />
        <Meter
          label={LL.FILE_SYSTEM()}
          used={data.fs_used}
          total={data.fs_used + data.fs_free}
          unit="KB"
        />
      </Section>

      <Section icon="battery_charging_full" title={LL.POWER_AND_RESET()}>
        <KeyValueList
          rows={[
            !!data.reset_reason && {
              label: LL.LAST_RESTART(),
              value: formatResetReason(data.reset_reason, LL)
            },
            { label: LL.UPTIME(), value: formatDuration(data.uptime, LL) }
          ]}
        />
      </Section>
    </div>
  );
};

export default HardwareStatus;
