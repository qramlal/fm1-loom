#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Orchestr8: CoralFlower's own chord and theory tests (tests/cf/, unchanged from CoralFlower 0.7.1 46790b9) against
# the copies in app/cf/, built as strictly as the firmware's DSP tests.
set -eu
cd "$(dirname "$0")/../.."
mkdir -p build/host
for t in cf_theory cf_chord; do
    ${CC:-cc} -O2 -std=c99 -Wall -Wextra -Wdouble-promotion -Werror -Iapp/cf \
        -o build/host/${t}_test tests/cf/${t}_test.c app/cf/cf_chord.c app/cf/cf_theory.c
    build/host/${t}_test
done
