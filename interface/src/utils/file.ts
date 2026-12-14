export const saveBlob = (blob: Blob, filename: string): void => {
  try {
    const url = URL.createObjectURL(blob);
    const anchor = document.createElement('a');
    anchor.href = url;
    anchor.download = filename;

    // Trigger download
    document.body.appendChild(anchor);
    anchor.click();
    document.body.removeChild(anchor);

    // Delay revocation to ensure download starts properly
    setTimeout(() => {
      URL.revokeObjectURL(url);
    }, 100);
  } catch (error) {
    console.error('Failed to save file:', error);
    throw new Error(`Unable to save file: ${filename}`, {
      cause: error
    });
  }
};

export const saveFile = (
  json: unknown,
  filename: string,
  extension: string
): void => {
  const blob = new Blob([JSON.stringify(json, null, 2)], {
    type: 'application/json'
  });
  saveBlob(blob, `emsesp_${filename}${extension}`);
};

// navigator.clipboard only exists on https/localhost; the device is served over plain http,
// so fall back to execCommand. The textarea goes inside the open modal <dialog>, as the rest of the page is inert.
export const copyText = (text: string): Promise<void> => {
  if (navigator.clipboard) return navigator.clipboard.writeText(text);
  const area = document.createElement('textarea');
  area.value = text;
  area.style.position = 'fixed';
  area.style.opacity = '0';
  (document.querySelector('dialog[open]') ?? document.body).appendChild(area);
  area.select();
  const ok = document.execCommand('copy');
  area.remove();
  return ok ? Promise.resolve() : Promise.reject(new Error('copy failed'));
};
