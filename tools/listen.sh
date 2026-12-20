#!/bin/sh
# Ask Codex (an audio-capable model) for a qualitative listening judgment.
# Its ear is fair on timbre and timing, unreliable on pitch: measure pitch and
# spectra with code (analysis/), and the final judgment stays with a person.
#
#   tools/listen.sh "question about the sound" render.wav [other.wav ...]
#
# Large 24-bit stereo files make the audio tool fail, so each file is first
# converted to 16-bit mono 24 kHz (macOS afconvert) next to the original.
set -eu
[ $# -ge 2 ] || { echo "usage: $0 QUESTION FILE.wav [FILE.wav ...]" >&2; exit 2; }
question=$1; shift
dir=$(cd "$(dirname "$1")" && pwd)
names=""
for f in "$@"; do
  base=$(basename "$f" .wav)
  afconvert -f WAVE -d LEI16@24000 -c 1 "$f" "$dir/$base.listen.wav"
  names="$names ./$base.listen.wav"
done
cd "$dir"
codex exec --skip-git-repo-check --enable file_backed_tool_audio -s read-only \
  "Use your audio tool to load$names and listen natively. Do not run shell commands or analyze samples numerically. $question" </dev/null
