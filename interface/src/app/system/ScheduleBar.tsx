import { useI18nContext } from 'i18n/i18n-react';

import { type SwitchDay, modeColor, modeLabel, segmentsOf } from './switchtime';

// Horizontal 0–24 h bar of a day's switch program. Optional now-marker and labels.

export const ScheduleBar = ({
  day,
  nowMinutes,
  tall,
  showLabels
}: {
  day: SwitchDay;
  nowMinutes?: number | undefined;
  tall?: boolean | undefined;
  showLabels?: boolean | undefined;
}) => {
  const { LL } = useI18nContext();
  const segs = segmentsOf(day);
  return (
    <div className={tall ? 'sys-sched-bar tall' : 'sys-sched-bar'}>
      <div className="sys-sched-track">
        {segs.length === 0 ? (
          <div className="sys-sched-seg empty" style={{ left: 0, width: '100%' }} />
        ) : (
          segs.map((s, i) => {
            const label = modeLabel(s.mode, LL);
            return (
              <div
                key={`${s.start}-${i}`}
                className="sys-sched-seg"
                style={{
                  left: `${(s.start / 1440) * 100}%`,
                  width: `${((s.end - s.start) / 1440) * 100}%`,
                  background: modeColor(s.mode)
                }}
                title={label}
              >
                {showLabels && s.end - s.start >= 90 && <span>{label}</span>}
              </div>
            );
          })
        )}
        {nowMinutes !== undefined && (
          <div
            className="sys-sched-now"
            style={{ left: `${(nowMinutes / 1440) * 100}%` }}
          />
        )}
      </div>
      {tall && (
        <div className="sys-sched-hours">
          <span>0</span>
          <span>6</span>
          <span>12</span>
          <span>18</span>
          <span>24</span>
        </div>
      )}
    </div>
  );
};
