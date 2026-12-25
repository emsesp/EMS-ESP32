import { useCallback, useRef } from 'react';

// must match .sys-tiles-masonry in System.css
const MASONRY_ROW = 4;
const MASONRY_GAP = 12;

// masonry like Home Assistant: every card spans as many small grid rows as it is tall and goes into
// the column that is shortest so far, in the order of the cards, so the columns end about level.
// (The grid's own dense placement takes the first gap that fits, which can leave one column far longer.)
// Once the user clicks or types in a card the cards keep their column, or the ones after a card that got
// shorter or taller would jump around. They are spread again when cards are added, moved or hidden, or the
// number of columns changes; before the first click too, as the cards still grow while they load.
// A callback ref, so it follows a grid that mounts later or is replaced when the page changes.
export const useMasonry = () => {
  const stop = useRef<(() => void) | null>(null);
  return useCallback((grid: HTMLDivElement | null) => {
    stop.current?.();
    stop.current = null;
    if (!grid) return;
    let timer: ReturnType<typeof setTimeout> | undefined;
    let used = false;
    let placed: HTMLElement[] = [];
    let placedCols: number[] = [];
    let lastCols = 0;
    const layout = () => {
      timer = undefined;
      // not the dialogs some cards render next to themselves: closed they would take a gap each,
      // open they float above the page
      const cards = (Array.from(grid.children) as HTMLElement[]).filter((el) => {
        const css = getComputedStyle(el);
        return (
          css.display !== 'none' &&
          css.position !== 'fixed' &&
          css.position !== 'absolute'
        );
      });
      // without their rows the cards shrink the grid for a moment; the page would be shorter than the
      // scroll position and the browser would jump up, so hold the height while placing them again
      grid.style.minHeight = `${grid.offsetHeight}px`;
      // a card placed in a column the grid no longer has (it got narrower) would add that column back,
      // and cards keeping their old overlapping rows would add narrow implicit columns to fit side by side
      for (const el of cards) {
        el.style.gridColumn = '';
        el.style.gridRowStart = '';
        el.style.gridRowEnd = '';
      }
      const cols = Math.max(
        1,
        getComputedStyle(grid).gridTemplateColumns.split(' ').filter(Boolean).length
      );
      const keep =
        used &&
        cols === lastCols &&
        cards.length === placed.length &&
        cards.every((el, i) => el === placed[i]);
      const heights = new Array<number>(cols).fill(0);
      placedCols = cards.map((el, i) => {
        const span = Math.ceil(
          (el.getBoundingClientRect().height + MASONRY_GAP) / MASONRY_ROW
        );
        const shortest = heights.indexOf(Math.min(...heights));
        const col = keep ? (placedCols[i] ?? shortest) : shortest;
        el.style.gridColumn = String(col + 1);
        el.style.gridRowStart = String((heights[col] ?? 0) + 1);
        el.style.gridRowEnd = `span ${span}`;
        heights[col] = (heights[col] ?? 0) + span;
        return col;
      });
      placed = cards;
      lastCols = cols;
      grid.style.minHeight = '';
    };
    // Placing the cards changes the size of the grid, so not inside the observer's callback (that is the
    // "ResizeObserver loop" error). A timeout, not an animation frame, so it also runs in a hidden tab.
    // The observer also calls it for every element it starts to observe, so a new card is placed too.
    const schedule = () => {
      timer ??= setTimeout(layout, 0);
    };
    const resize = new ResizeObserver(schedule);
    const watch = () => {
      resize.disconnect();
      resize.observe(grid);
      for (const el of Array.from(grid.children)) resize.observe(el);
    };
    watch();
    const cards = new MutationObserver(watch);
    cards.observe(grid, { childList: true });
    const onUse = () => {
      used = true;
    };
    grid.addEventListener('pointerdown', onUse);
    grid.addEventListener('keydown', onUse);
    stop.current = () => {
      grid.removeEventListener('pointerdown', onUse);
      grid.removeEventListener('keydown', onUse);
      resize.disconnect();
      cards.disconnect();
      clearTimeout(timer);
    };
  }, []);
};
