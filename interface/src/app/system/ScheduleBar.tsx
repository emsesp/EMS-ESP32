import { useI18nContext } from 'i18n/i18n-react';

import {
  type SwitchDay,
  formatTime,
  modeLabel,
  modeStyle,
  segmentsOf
} from './switchtime';
import { useBarCursor } from './useBarCursor';

export const ScheduleHours = () => (
  <div className="sys-sched-hours">
    <span>0</span>
    <span>6</span>
    <span>12</span>
    <span>18</span>
    <span>24</span>
  </div>
);

// Horizontal 0–24 h bar of a day's switch program. Optional labels. With the time now, that part is shown in full
// colour with its switch times below; pointing at another part shows that one.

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
  const { cursor, on } = useBarCursor();
  const segs = segmentsOf(day);
  const at = nowMinutes === undefined ? undefined : (cursor ?? nowMinutes);
  const chosen = segs.find((s) => at !== undefined && at >= s.start && at < s.end);
  return (
    <div className={tall ? 'sys-sched-bar tall' : 'sys-sched-bar'}>
      <div className="sys-sched-track" {...(at !== undefined && on(1440))}>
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
                  ...modeStyle(s.mode),
                  opacity: at === undefined || s === chosen ? 1 : 0.6
                }}
                title={at === undefined ? label : undefined}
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
      {tall && <ScheduleHours />}
      {chosen && (
        <span className="sys-bar-readout">
          {formatTime(chosen.start)}–
          {chosen.end === 1440 ? '24:00' : formatTime(chosen.end)}{' '}
          {modeLabel(chosen.mode, LL)}
          {Number.isFinite(Number(chosen.mode)) && ' °C'}
        </span>
      )}
    </div>
  );
};
