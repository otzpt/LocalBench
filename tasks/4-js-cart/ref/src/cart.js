export const SHIPPING = 499;
export const FREE_SHIPPING_FROM = 5000;

/** items: [{ price, salePrice?, quantity }], coupon: { percent } | { amount } | undefined */
export function subtotal(items, coupon) {
  let sum = 0;
  for (const { price, salePrice, quantity } of items) {
    const onSale = salePrice != null;
    const line = (onSale ? salePrice : price) * quantity;
    const percent = onSale ? 0 : coupon?.percent ?? 0;
    sum += Math.round((line * (100 - percent)) / 100);
  }
  return Math.max(0, sum - (coupon?.amount ?? 0));
}

export function total(items, coupon) {
  if (items.length === 0) return 0;
  const sum = subtotal(items, coupon);
  return sum + (sum >= FREE_SHIPPING_FROM ? 0 : SHIPPING);
}
