# Pricing

All prices are integer cents.

- A product on sale has `salePrice`. It is used instead of `price`.
- A percentage coupon applies only to products that are **not** on sale.
- A fixed coupon (`amount`) applies to the whole cart, after sale prices. The total never goes below 0.
- Each line (price x quantity) is discounted and rounded half up to a whole cent, then lines are summed.
- Shipping is 499. It is free when the total after coupons is 5000 or more. An empty cart has no shipping.
