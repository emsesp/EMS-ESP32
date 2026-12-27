/**
 * Converts a number value to a string for input fields.
 * Returns empty string for undefined or NaN values.
 */
export const numberValue = (value?: number): string =>
  value === undefined || isNaN(value) ? '' : String(value);

/**
 * Extracts the appropriate value from an input event based on input type.
 */
export const extractEventValue = (
  event: React.ChangeEvent<HTMLInputElement>
): string | number | boolean => {
  const { type, checked, value } = event.target;

  if (type === 'number') {
    if (value === '') return NaN;

    const normalizedValue = value.replace(',', '.');

    // For incomplete number entries, keep the raw string to allow smooth typing
    // This includes: "0.", "1.0", "0.00", "-", "-.", "-.5", etc.
    const endsWithDecimalAndZeros = /\.\d*0$/.test(normalizedValue);
    const isIncomplete =
      normalizedValue.endsWith('.') ||
      normalizedValue === '-' ||
      normalizedValue === '-.' ||
      normalizedValue === '-0' ||
      endsWithDecimalAndZeros;

    if (isIncomplete) {
      return normalizedValue;
    }

    const parsedValue = parseFloat(normalizedValue);
    return parsedValue;
  }
  if (type === 'checkbox') return checked;
  return value;
};
