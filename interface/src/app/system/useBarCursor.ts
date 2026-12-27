import { type PointerEvent, useRef, useState } from 'react';

// Which bar of a chart is pointed at or tapped; its values go in one line under the chart (.sys-bar-readout).
// Spread `on(i)` on every bar. A tapped bar stays chosen, as a finger leaves it right away.
export const useBarCursor = () => {
  const [cursor, setCursor] = useState<number | null>(null);
  const firstTap = useRef(false);
  const on = (i: number) => ({
    onPointerEnter: (e: PointerEvent) => {
      firstTap.current = e.pointerType !== 'mouse' && cursor !== i;
      setCursor(i);
    },
    onPointerLeave: (e: PointerEvent) => {
      if (e.pointerType === 'mouse') setCursor(null);
    }
  });
  /** in a bar's onClick: this tap only chose the bar, so don't act on it yet */
  const isFirstTap = () => {
    const first = firstTap.current;
    firstTap.current = false; // a hovering pen doesn't enter the bar again
    return first;
  };
  return { cursor, setCursor, on, isFirstTap };
};
