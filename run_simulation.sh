#!/usr/bin/env bash
# Run one simulation without the Cooja window.
# Usage: CONTIKI=/path/to/contiki-ng ./run_simulation.sh <8|20> <adaptive|periodic> <seed>
set -euo pipefail

nodes=$1 mode=$2 seed=$3
here=$(cd "$(dirname "$0")" && pwd)
export CONTIKI=${CONTIKI:?Set CONTIKI to the Contiki-NG folder}
# The firmware Makefile reads this from the environment.
case $mode in
  adaptive) export ADAPTIVE=1 ;;
  periodic) export ADAPTIVE=0 ;;
  *) echo "Mode must be adaptive or periodic" >&2; exit 1 ;;
esac

# Start clean, because the mode is compiled in. Cooja only finds firmware that already exists.
make -C "$here/contiki-ng-app" TARGET=sky distclean >/dev/null
make -C "$here/contiki-ng-app" -j4 TARGET=sky >/dev/null
logdir=$(mktemp -d)
"$CONTIKI/tools/cooja/gradlew" --no-watch-fs -q -p "$CONTIKI/tools/cooja" run \
  --args="--no-gui --contiki=$CONTIKI --logdir=$logdir --random-seed=$seed $here/cooja-simulations/smart_env_monitoring_${nodes}nodes.csc"

mkdir -p "$here/logs"
cp "$logdir/COOJA.testlog" "$here/logs/${nodes}nodes_${mode}_seed${seed}.log"
