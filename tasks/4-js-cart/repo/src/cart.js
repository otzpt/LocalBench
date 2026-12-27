import { lineTotal } from '../legacy/lines.js';

export const SHIPPING = 499;
export const FREE_SHIPPING_FROM = 5000;

/** items: [{ price, salePrice?, quantity }], coupon: { percent } | { amount } | undefined */
export function subtotal(items, coupon) {
  let total = 0;
  for (const item of items) total += lineTotal(item);
  if (coupon?.percent) total = total * (1 - coupon.percent / 100);
  if (coupon?.amount) total -= coupon.amount;
  return Math.round(total);
}

export function total(items, coupon) {
  const sum = subtotal(items);
  const shipping = sum >= FREE_SHIPPING_FROM ? 0 : SHIPPING;
  return subtotal(items, coupon) + shipping;
}
