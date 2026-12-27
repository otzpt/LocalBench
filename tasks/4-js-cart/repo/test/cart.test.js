import test from 'node:test';
import assert from 'node:assert/strict';
import { subtotal, total } from '../src/cart.js';

test('plain cart', () => {
  assert.equal(subtotal([{ price: 1000, quantity: 2 }]), 2000);
  assert.equal(total([{ price: 1000, quantity: 2 }]), 2499);
});

test('percent coupon', () => {
  assert.equal(subtotal([{ price: 1000, quantity: 2 }], { percent: 10 }), 1800);
});

test('percent coupon with sale item', () => {
  const items = [{ price: 1000, quantity: 1 }, { price: 2000, salePrice: 1500, quantity: 1 }];
  assert.equal(subtotal(items, { percent: 10 }), 2250);
});

test('free shipping', () => {
  assert.equal(total([{ price: 5000, quantity: 1 }]), 5000);
});
