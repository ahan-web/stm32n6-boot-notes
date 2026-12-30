# What can an INT8 reference vector establish?

## Context

The toy layout holds two steps of two signed features in time order. Subtract centers four and ten respectively, divide by two toward zero and clamp to the signed eight bit range. Inputs here are small synthetic integers. No labels are available.

## Decision Drivers

Equal element counts can hide shape changes. A swapped pair can pass a length check. Expected bytes should be independent of the implementation under test.

## Considered Options

1. Compare final classes. This is convenient with a model but many byte errors can leave a class unchanged.
2. Compare every encoded value to hand calculations. This localizes preprocessing differences but covers only selected inputs.
3. Use a labeled evaluation first. This measures a larger system but requires independent data and complicates diagnosis of input errors.
4. Run a small reference network to completion first. This narrows a stalled execution path but says nothing about the input bytes or the compatibility of a different candidate.

## Decision & rationale

Validate shape and signedness, then compare the encoded vector element by element. Include saturation and odd differences of both signs. Deliberately supply an incorrect reference as a negative control.

## Consequences

The fixtures expose selected contract violations without training. They cannot establish predictive quality or general equivalence. Expand the vectors on any layout or rounding change and plan a separate held-out evaluation before making accuracy claims.
