import { useI18nContext } from 'i18n/i18n-react';

import {
  type SwitchDay,
  formatTime,
  isAt,
  modeLabel,
  modeStyle,
  segmentAt,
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

// The switch times and the mode of the part at a minute of the day. Also without one, so the card keeps its height.
export const SwitchTimes = ({
  day,
  at,
  name
}: {
  day: SwitchDay | undefined;
  at: number | null;
  name?: string | undefined;
}) => {
  const { LL } = useI18nContext();
  const seg = day && at !== null ? segmentAt(day, at) : undefined;
  return (
    <p className="sys-bar-readout">
      {seg && (
        <>
          {name && <b>{name}</b>}
          <span>
            {formatTime(seg.start)}–
            {seg.end === 1440 ? '24:00' : formatTime(seg.end)}{' '}
            {modeLabel(seg.mode, LL)}
            {Number.isFinite(Number(seg.mode)) && ' °C'}
          </span>
        </>
      )}
    </p>
  );
};

// Horizontal 0–24 h bar of a day's switch program. Optional now-marker and labels. With `at`, only the part at that
// minute is in full colour (null: none), and `on` are the handlers of useBarCursor for its 1440 minutes.

export const ScheduleBar = ({
  day,
  nowMinutes,
  at,
  on,
  tall,
  showLabels
}: {
  day: SwitchDay;
  nowMinutes?: number | undefined;
  at?: number | null | undefined;
  on?: ReturnType<ReturnType<typeof useBarCursor>['on']>;
  tall?: boolean | undefined;
  showLabels?: boolean | undefined;
}) => {
  const { LL } = useI18nContext();
  const segs = segmentsOf(day);
  return (
    <div className={tall ? 'sys-sched-bar tall' : 'sys-sched-bar'} {...on}>
      <div className="sys-sched-track">
        {segs.length === 0 ? (
          <div className="sys-sched-seg empty" style={{ left: 0, width: '100%' }} />
        ) : (
          segs.map((s, i) => {
            const label = modeLabel(s.mode, LL);
            const muted = at !== undefined && (at === null || !isAt(s, at));
            return (
              <div
                key={i}
                className="sys-sched-seg"
                style={{
                  left: `${(s.start / 1440) * 100}%`,
                  width: `${((s.end - s.start) / 1440) * 100}%`,
                  ...modeStyle(s.mode),
                  opacity: muted ? 0.6 : 1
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
    </div>
  );
};

// The program of today on the card of a circuit: the running part, or the one pointed at, with its switch times.
export const TodayBar = ({
  day,
  nowMinutes
}: {
  day: SwitchDay;
  nowMinutes: number;
}) => {
  const { cursor, on } = useBarCursor();
  const at = cursor ?? nowMinutes;
  return (
    <div className="sys-sched-today">
      <ScheduleBar
        day={day}
        nowMinutes={nowMinutes}
        at={at}
        on={on(1440)}
        showLabels
      />
      <SwitchTimes day={day} at={at} />
    </div>
  );
};
