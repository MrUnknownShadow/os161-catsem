# os161-catsem

Semaphore-based solution to the **cats and mice** synchronization problem in OS/161.

## Problem

- Cats and mice share `NUM_BOWLS` food bowls.
- **Cats and mice may never eat simultaneously.**
- Multiple cats *or* multiple mice may eat at the same time.
- Each bowl can only be used by one animal at a time.

## Approach

| Primitive | Purpose |
|---|---|
| `bowl_mutex[i]` | Per-bowl mutex (binary semaphore) |
| `cat_sem` / `mouse_sem` | Species-level waiting semaphores |
| `turn_mutex` | Protects the `turn` variable |
| `count_mutex` | Protects `cats_eating` / `mice_eating` counters |

A `turn` variable alternates priority between species to prevent starvation.

## File

- `catsem.c` — drop into `kern/synchprobs/` in your OS/161 tree.
