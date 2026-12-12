import { useCallback, useRef } from 'react';

// must match .sys-tiles-masonry in System.css
const MASONRY_ROW = 4;
const MASONRY_GAP = 12;

// masonry like Home Assistant: every card spans as many small grid rows as it is tall and goes into
// the column that is shortest so far, in the order of the cards, so the columns end about level.
// (The grid's own dense placement takes the first gap that fits, which can leave one column far longer.)
// A callback ref, so it follows a grid that mounts later or is replaced when the page changes.
export const useMasonry = () => {
  const stop = useRef<(() => void) | null>(null);
  return useCallback((grid: HTMLDivElement | null) => {
    stop.current?.();
    stop.current = null;
    if (!grid) return;
    const layout = () => {
      const cards = Array.from(grid.children) as HTMLElement[];
      // a card placed in a column the grid no longer has (it got narrower) would add that column back
      for (const el of cards) el.style.gridColumn = '';
      const cols = Math.max(
        1,
        getComputedStyle(grid).gridTemplateColumns.split(' ').filter(Boolean).length
      );
      const heights = new Array<number>(cols).fill(0);
      for (const el of cards) {
        const span = Math.ceil(
          (el.getBoundingClientRect().height + MASONRY_GAP) / MASONRY_ROW
        );
        const col = heights.indexOf(Math.min(...heights));
        el.style.gridColumn = String(col + 1);
        el.style.gridRowStart = String((heights[col] ?? 0) + 1);
        el.style.gridRowEnd = `span ${span}`;
        heights[col] = (heights[col] ?? 0) + span;
      }
    };
    // also called for every element it starts to observe, so a new card is placed too
    const resize = new ResizeObserver(layout);
    const watch = () => {
      resize.disconnect();
      resize.observe(grid);
      for (const el of Array.from(grid.children)) resize.observe(el);
    };
    watch();
    const cards = new MutationObserver(watch);
    cards.observe(grid, { childList: true });
    stop.current = () => {
      resize.disconnect();
      cards.disconnect();
    };
  }, []);
};
