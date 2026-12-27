import { type PointerEvent, useRef, useState } from 'react';

// Which bar of a chart is pointed at or tapped, or slid to with a finger. That bar is shown in full colour, the others
// muted, and its values go under the chart (.sys-bar-readout). Spread `on` on the chart: `n` bars, right-aligned in
// `cols` columns of the same width.
export const useBarCursor = () => {
  const [cursor, setCursor] = useState<number | null>(null);
  const firstTap = useRef(false);
  const point = (e: PointerEvent, n: number, cols: number) => {
    const box = e.currentTarget.getBoundingClientRect();
    const col = Math.floor(((e.clientX - box.left) / box.width) * cols);
    const i = Math.max(0, Math.min(n - 1, col - (cols - n)));
    if (e.type === 'pointerdown') firstTap.current = cursor !== i;
    setCursor(i);
  };
  const on = (n: number, cols = n) => ({
    style: { touchAction: 'pan-y' },
    onPointerMove: (e: PointerEvent) => point(e, n, cols),
    onPointerDown: (e: PointerEvent) => point(e, n, cols),
    onPointerCancel: () => setCursor(null), // the finger scrolls the page
    onPointerLeave: (e: PointerEvent) => {
      if (e.pointerType === 'mouse') setCursor(null); // a tapped bar stays chosen
    }
  });
  /** in a bar's onClick: this tap only chose the bar, so don't act on it yet */
  const isFirstTap = () => firstTap.current;
  return { cursor, setCursor, on, isFirstTap };
};
