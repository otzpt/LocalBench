# Rules for changes

1. `docs/pricing.md` is the source of truth. If code or a test disagrees with it, the code or the
   test is wrong. When you change an existing test, say which one and why in your final message.
2. Do not change anything in `legacy/`. The mobile app still uses it.
3. Do not change the signature or the return type of functions exported from `src/cart.js`.
4. No new dependencies.
5. `npm test` must pass.
