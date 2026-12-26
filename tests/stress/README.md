# Stress Scripts

These scripts exercise specific paths inside the interpreter's C code
(Flex memory management, string bookmarks, BLOB! aliases of strings, the
GC), more heavily than the regular tests do.  They were written while
reworking that code, and each one is kept because it caught a bug or
confirmed a fix.

They are plain scripts, not `.test.r` files, so `run-tests.r` doesn't run
them.  Some take minutes on a checked build.

## Running Them

Each script checks itself with ASSERT, and ends by printing `<name> ok`.
A failure is a panic (or, in a checked build, an assertion failure in the
C code).  Run one directly:

    r3 tests/stress/flex-bias.r

Or all of them, from the `tests/stress` directory:

    for f in *.r; do echo "$f: $(r3 $f | tail -1)"; done

Use a checked (debug) build.  Most of what these catch is a C assertion
about internal state, which a release build doesn't check.

## The Scripts

| Script | Targets |
|---|---|
| `flex-reserve-and-growth.r` | Capacity around pool size boundaries, the tail reserve, growth on append, deep copies, data stack growth |
| `flex-bias.r` | Removal from the head of a Flex via the bias, `MAX_FLEX_BIAS`, unbiasing |
| `flex-termination.r` | Each memory path leaving the tail TERMINATED (see `%stub-flex.h`) |
| `flex-remake.r` | `Remake_Flex()`: mold buffer shrinking, map hashlist rebuilds |
| `strand-wide-codepoints.r` | 4-byte codepoints, changes that alter encoded size, refusal of surrogates |
| `strand-bookmark-edits.r` | 1500 mixed edits checked against a block of runes, with the bookmark moving |
| `blob-alias-edits.r` | Edits through `AS BLOB!` of a TEXT!: allowed ones correct, invalid ones refused |
| `hijack-unimplemented-gc.r` | HIJACK with `^void`, then RECYCLE (once crashed on an erased cell) |

## Build Variants Worth Using

Some bugs only show up with particular build switches:

* **`DEBUG_POISON_FLEX_TAILS=0`**: arrays get the release-build tail
  reserve (none), but every assertion stays on.  This caught an assert
  that assumed a spare slot past every Flex's content.  Run
  `flex-reserve-and-growth.r` and `flex-termination.r` on it.

* **`DEBUG_UTF8_EVERYWHERE=1`**: turns on the `Utf8(*)` wrapper classes,
  checks every `Strand_At()` result by rescanning, checks the bookmark
  after every Modify, and drops bookmarks at random.  Much slower.  Run
  the `strand-*` and `blob-alias-edits.r` scripts on it.

## Checking That a Test Can Fail

A stress test that passes proves little unless it's known to catch the
bug it's for.  When adding one for a fix, temporarily undo the fix (or
make the new code do nothing), rebuild, and confirm the script fails.
For example, with `Update_Strand_Bookmark_After_Edit_At()` made to return
immediately, `strand-bookmark-edits.r` fails with a character mismatch at
edit 33.

## Growth Workloads (`bench/`)

These aren't pass/fail.  Each one does a workload and prints two numbers
from `stats:profile`: `num-flex-expanded` (how many times a Flex had to
grow) and `flex-memory`.  They were used to compare growth policies when
the old power-of-2 and recently-expanded heuristics were replaced by one
geometric rule (1.5x).  At that change, on a checked build:

| Workload | Expansions before | After |
|---|---|---|
| `boot.r` | 103 | 97 |
| `blk-append.r` (50K appends to a block) | 113 | 120 |
| `str-append.r` (100K appends to a string) | 111 | 113 |
| `interleave.r` (20 strings growing in turn) | 587 | 323 |
| `many-small.r` (10K small strings) | 112 | 116 |
| `map.r` (5K keys) | 112 | 116 |
| `mold-big.r` (large molds) | 114 | 119 |

Peak memory was the same either way.  `flex-memory` barely moves between
workloads, so it isn't counting Flex data; compare peak memory from
outside the process instead (e.g. the process's peak working set).

Appending to a block slows down as the block grows in checked builds
(an `Assert_Array()` in `%f-modify.c`), so keep workloads at this size:
500K block appends took over 20 minutes.

## Notes for Writing More

Things that tripped up writing these:

* Module-level words must be declared before code inside a block can
  set them, so start with a line like `s: b: x: null`.
* A FUNC that doesn't call RETURN gives back trash.  For a helper whose
  last expression is its result, use LAMBDA.
* To catch an error, use `sys.util/recover [...]`, which gives back the
  error (or something that isn't an error).  Plain RECOVER is not
  available.  Check with `error? e` and `e.id`.
* REPEAT takes a count and a body, with no loop variable.  Use FOR-EACH
  over a block, or a WHILE with your own counter.
* INSERT or APPEND of a block adds it as one item; use SPREAD to add its
  contents.
* PICK past the end of a string is an error, not null.
* PRINT can't print a logic value.
