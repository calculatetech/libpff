# PSTForge libpff fork

This branch maintains the dynamically linked libpff runtime distributed with
PSTForge. It remains LGPL-3.0-or-later and is kept separate from PSTForge's
application code.

The fork starts from upstream libpff commit
`e9b304c79a8dcdff7b11529022b2dfd8bf64a20f` (version 20260625). Recovery
compatibility is measured against Debian's libpff 20180714 source, whose
`libpff_recover.c` matches upstream commit `96f8b36`. The Debian original
source archive used as the oracle has SHA-256
`d9657aa592e2e155a5dbb49a019f99988e2347a8c7b939c21883e8be3003695b`.

## Recovery corrections

Upstream refactor commit `33258b9` moved parsed index values into
`libpff_index_value_t` but left the recovered-offset allocation check reading
three obsolete local variables that remained zero. Consequently, valid
recovered offset entries were rejected as allocated and deleted-item recovery
could return no messages. The fork validates and reports the fields on the
parsed index value itself.

The same refactor introduced a second field-copy defect in
`libpff_offsets_index_get_index_value_by_identifier`: after selecting a
recovered value, its offset, size, and reference count were copied from the
empty lookup object instead of the selected value. Recovered local-descriptor
blocks therefore appeared to start at offset zero and were rejected as
unreadable. The fork copies the selected fields and tests selection from a
multi-value recovered identifier.

The parallel recovered-descriptor lookup contained the same self-assignment
for its data, local-descriptor, and parent identifiers. The fork copies those
fields from the selected value and tests the recovered lookup directly. Both
lookup paths also release their temporary key on a not-found result, and
recovery resets selected-value indexes before evaluating each descriptor.

Finally, the refactor moved recovery of remnant values in the active descriptor
index until after the unallocated-page scan. The fork restores the legacy
ordering so that duplicate identifiers retain the same recovery precedence,
and it passes the selected recovered-value index through local-descriptor
validation instead of repeatedly validating entry zero.

On the 31,761,408-byte public damaged Enron corpus case, the maintained code
and the 20180714 oracle produce the same ordered 24-entry recovered identifier
inventory with no orphan entries. The full native test suite also passes.

On the private 50 GB damaged acceptance case, the fork contains all 39,836
unique 20180714 descriptor identities and adds seven. The legacy-only
occurrence surplus consists solely of exact duplicate identities; its stored
selected-value indexes are not stable content identifiers and at least one
cannot be resolved through the legacy lookup after recovery. The fork resolves
every selected data and local-descriptor block. Detailed identifiers and
evidence remain outside the repository.

Debug-output builds also exposed an unrelated conditional declaration error in
`libpff_data_block.c`. The declaration now follows debug-output use, allowing
that supported configuration to compile.

Recovery restoration and performance work are intentionally separate.
Correctness changes land first; parser concurrency and scan optimization follow
only after PSTForge has accepted the recovery inventory and generated output.

## Reproducible local support sources

The `synclibs.sh` helper selects the latest remote tags and therefore is not a
reproducible build input. PSTForge builds use the checked-in local support
sources instead. They were synchronized once from these libyal release tags:

| Library | Version | Commit |
| --- | --- | --- |
| libbfio | 20260623 | `9603beb63808f194447cf7529f2e8f558f99b7ae` |
| libcdata | 20260703 | `d8bd16d44110182060c8988e7338b5ee29554d8f` |
| libcerror | 20260703 | `3c27e720a6cfe2a07b2c40a36971249c3479f6de` |
| libcfile | 20260704 | `e2274ecced9f233d4a388d1a8d1666036b1d8cbd` |
| libclocale | 20260703 | `dbcc7ab34e6be8f5ad09d7e12e66999c7e9e0513` |
| libcnotify | 20260703 | `4068933706632dbf5fd77c02300c8c851acee646` |
| libcpath | 20260703 | `6003e68102f4c1b238646b4a1501f287e0891dce` |
| libcsplit | 20260703 | `1d91226e21ef3300f89b61fd1c6f6d6fb96e6071` |
| libcthreads | 20260703 | `0afb2f58f980a52c0e8b660b234c27686683c854` |
| libfcache | 20260520 | `90c637e9ce24b51cdec84f71ec5d2df18486dc28` |
| libfdata | 20260521 | `ac8fc28ad0c9ca7054906e8dfbf0576787bdb130` |
| libfdatetime | 20260521 | `13ef0ac2c66e27349efdec8301d168edefbdfc28` |
| libfguid | 20260521 | `c8f80bf1880ee04052324c58686a00ce1bd591d2` |
| libfmapi | 20260521 | `a142937f8002a6997b5ab2624471f94221229a90` |
| libfvalue | 20260531 | `8a8ee0ecf04cae0e7dbe1720f3c97bae9188a6bb` |
| libfwnt | 20260602 | `3762e6a56a1615f94b136c21c7b9625e59571bbc` |
| libuna | 20260602 | `ce9d128085a2637a2a2a568b5b8a8f9ad95a9687` |

The vendored files retain their upstream copyright and LGPL notices. Run the
ordinary Autotools sequence without `synclibs.sh`:

```sh
./autogen.sh
./configure --disable-static --disable-nls
make
make check
```
