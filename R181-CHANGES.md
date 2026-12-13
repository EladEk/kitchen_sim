# HomeStudio R181

## Default graphics engine is WebGL2 again

R163 upgraded browsers to automatic WebGPU whenever it was available. That made
the heavy engine the everyday default. R181 restores the lighter WebGL2 path as
the stored default while keeping WebGPU fully available.

### Behaviour

- Fresh visits and previous `auto` defaults migrate once to WebGL2.
- An explicit forced-WebGPU preference is preserved.
- Options still offer WebGL2 (light default), automatic WebGPU-when-supported,
  and forced WebGPU (heavy).
- Hebrew labels and help text say WebGL2 is the default and WebGPU is optional.

Public/private separation and saved apartment layouts remain unchanged.
Verification results are recorded in `qa/progress.md`.
