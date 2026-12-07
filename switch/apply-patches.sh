#!/bin/bash
# Applies the Switch changes to the submodules: switch/patches/<path>.patch,
# with "/" in the submodule path written as "__".
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
for patch in "$ROOT"/switch/patches/*.patch; do
    name=$(basename "$patch" .patch)
    sub=${name//__//}
    echo "== $sub"
    git -C "$ROOT/$sub" apply --whitespace=nowarn "$patch"
done
