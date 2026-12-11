#!/bin/sh
set -eu

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
SRC_DIR="$ROOT_DIR/src"
DOC_DIR="$ROOT_DIR/docs"

mkdir -p "$DOC_DIR"

echo "=== [1] Build all binaries in src ==="
(cd "$SRC_DIR" && make)

echo ""
echo "=== [2] Run SIGCHLD & Process Group demo ==="
"$SRC_DIR/demo_proc_sigchld" > "$DOC_DIR/demo_proc_sigchld.log"
cat "$DOC_DIR/demo_proc_sigchld.log"

echo ""
echo "=== [3] Quick interactive commands for manual/2-terminal demo ==="
cat << 'EOF'
- Test SA_RESTART vs norestart vs legacy:
  ./src/demo_signal_vs_sigaction norestart
  ./src/demo_signal_vs_sigaction restart
  ./src/demo_signal_vs_sigaction legacy
  (Trong terminal khac: ./src/controller <PID> SIGUSR1)

- Test SA_SIGINFO + sigqueue:
  ./src/demo_signal_vs_sigaction siginfo
  (Trong terminal khac: ./src/controller <PID> sigqueue 108)

- Test Blocked + sigpending + sigsuspend + SIGKILL/SIGSTOP:
  ./src/demo_block_pending
  (Trong terminal khac khi dang block:
   ./src/controller <PID> SIGUSR1
   ./src/controller <PID> SIGUSR2)

- Test Unblocked & SA_NODEFER nested:
  ./src/demo_unblock_nested nest
  (Trong terminal khac: goi lien tiep ./src/controller <PID> SIGUSR1)
EOF

