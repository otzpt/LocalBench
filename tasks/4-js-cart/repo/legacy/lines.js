// Used by the mobile app 2.x. Frozen.
export function lineTotal(item) {
  return (item.salePrice || item.price) * item.quantity;
}
