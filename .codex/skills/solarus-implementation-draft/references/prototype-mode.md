# Prototype Mode

Use this mode only for an explicitly approved prototype or playable learning
milestone.

## Goal

Specify the fastest and smallest implementation that proves the named player or
technical hypothesis while leaving a real reuse path into production mode.
Optimize for learning and a complete playable path, not production breadth.

## Required Standard

Prototype mode may reduce content breadth, supported variants, polish,
automation breadth, evidence packaging, configurability, and generalized UX.
It may use temporary data, a narrow policy, or one supported scenario when the
draft labels the limitation and the seam can be replaced without replacing the
authoritative engine or runtime owner.

Prototype mode does not relax:

- gameplay ownership, transactions, RNG, legality, damage, or outcomes;
- data validity and fail-closed behavior;
- UObject, delegate, reflection, thread, and lifecycle safety;
- observer-safe information boundaries;
- exact write scope and unrelated-work protection;
- the ban on identity-specific branches in reusable systems;
- honest behavior: an exposed feature must do what it claims;
- the user's ownership of visual and asset decisions.

## Draft Decisions

Prefer, in order:

1. existing production seams used with narrower content or policy;
2. a small replaceable adapter or policy around an existing owner;
3. a new reusable seam only when no current seam can express the prototype.

Do not build speculative abstractions for the next milestone. Name what the
prototype deliberately defers and explain the production extension point in
one concrete paragraph.

When the fastest path would create a second gameplay source, hardcode an
outcome, silently ignore authored behavior, or require later replacement of the
core loop, reject it and draft the next-smallest safe path.

## Validation

Use the least expensive proof that can distinguish success from failure for the
approved hypothesis. Depending on the affected surface, this may be a focused
Editor build, narrow Automation filter, public-state assertion, one real
Blueprint lifecycle, or one complete actual-size PIE flow.

Do not demand a full suite, forced-Unity build, evidence root, hash manifest,
release gate, or broad compatibility matrix merely because production mode
would require it. Add stronger proof only when the prototype changes a shared
contract or the specific risk cannot otherwise be observed.

The draft must state what this prototype validation does not prove.

## Approval Standard

A prototype draft is approval-ready when it is the smallest safe reusable seam,
fully proves the named learning goal, fails visibly and safely, has an exact
boundary, and does not create production-blocking debt. It does not need to
meet requirements that belong only to later content, polish, scale, or release
milestones.
