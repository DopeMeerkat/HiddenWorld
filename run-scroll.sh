#!/bin/bash
# Renders the scrolling-water animation: FRAMES images, one per time step.
# Run from the project root (proj6-suesuee), after building projects_ray:
#     ./run-scroll.sh                      # 12 frames of template_inis/forest/forest.ini
#     ./run-scroll.sh other.ini 6 name     # another ini, 6 frames, files name_00.png ...
# Each frame is the same scene with a different "time" in the ini (the water
# texture slides a little further every frame). Frame 12 = frame 0 for the
# default pond, so the sequence loops.
INI=${1:-template_inis/forest/forest.ini}
FRAMES=${2:-12}
NAME=${3:-water}
BIN=$(ls -d build/*Release*/projects_ray 2>/dev/null | head -1)
OUTDIR=student_outputs/scroll
mkdir -p "$OUTDIR"
TMP=$(mktemp -d)
for ((i = 0; i < FRAMES; i++)); do
  FRAME=$(printf "%02d" "$i")
  # copy the ini, set the output file and the animation time for this frame
  sed -e "s#^\( *output *= *\).*#\1$OUTDIR/${NAME}_$FRAME.png#" \
      -e "/^ *time *=/d" \
      -e "s#^\[Settings\]#[Settings]\n    time = $i#" "$INI" > "$TMP/frame.ini"
  "$BIN" "$TMP/frame.ini" > /dev/null && echo "frame $FRAME (time = $i)"
done
rm -rf "$TMP"
