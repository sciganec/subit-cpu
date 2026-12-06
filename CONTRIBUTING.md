# Contributing to SUBIT-CPU

## Working principles
- Preserve the distinction between specification, prototype, tested implementation, and verified property.
- Prefer small changes with explicit contracts.
- Correctness and reproducibility precede performance claims.
- Keep context, provenance, domain values, and execution policy distinct.
- Experimental backends must not become core dependencies without evidence.

## Before implementation
1. Read README and the v0.2 specification.
2. Identify the relevant transition and IR contracts.
3. Define invariants, observable outputs, error behavior, and resource limits.
4. Provide an independent reference approach for nontrivial optimizations.

## Tests
Add unit, contract, property, differential, boundary, and regression tests as appropriate. Include seeds and reproducible input generators. Verify results before collecting benchmark timings.

## Performance claims
Document hardware, software, input distribution, baseline, measurement boundaries, repetitions, and whether numbers are measured or estimated. Include compile, planning, conversion, synchronization, and validation costs when relevant.

## Pull requests
A change should explain:
- Problem and scope.
- Contract/API changes.
- Correctness evidence.
- Performance evidence, if claimed.
- Limitations and unsupported cases.
- Documentation updates.

## Documentation status
Use precise labels: Specified, Prototyped, Tested, Verified, and Benchmarked. These labels apply only to the named component and version.

