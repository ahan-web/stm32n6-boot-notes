# When can the reader use a saved grid?

## Context

The fictional display stores five bytes in order, a family tag G, layout 2, rows, columns and the low byte of their preceding sum. Dimensions must be positive and fit 48 cells. Any error must leave the entire default grid of three rows and four columns in RAM.

In the settings record behind this exercise, adding one field raised the layout version and made the reader reject every earlier record. A save writes the complete active structure. Leaving rejected bytes in place therefore preserves them only until the next save.

## Decision Drivers

A readable record may have incompatible units or impossible dimensions. Boot must remain deterministic with short input, and diagnosis must survive fallback.

## Considered Options

1. Read fields individually. This salvages plausible values but can combine dimensions that never belonged together.
2. Migrate known layouts. This preserves user settings but requires conversion rules and fixtures for each supported version.
3. Accept one complete layout. This limits code and mixed states but discards unsupported preferences at runtime.

## Decision & rationale

Choose complete acceptance. Set defaults on entry, check extent before access, distinguish family and version, then evaluate the sum and grid constraints. Publish both fields together only on success. Leave stored bytes untouched.

## Consequences

Every rejection yields usable dimensions and a reason. The toy sum misses compensating changes. Add a migration when preserving old settings becomes a requirement and review storage protection before deployment.
