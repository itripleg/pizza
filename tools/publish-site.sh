#!/bin/sh
# Puts the quick reference page on the workshop haven: the page, the wiring picture and a zip
# of the handoff branch. Run from anywhere, with Docker up.
set -e
cd "$(dirname "$0")/.."
export MSYS_NO_PATHCONV=1
out=$(mktemp -d)
git archive --format=zip --prefix=pizza/ handoff > "$out/pizza-handoff.zip"
sed "s|<!--BUILD-->.*<!--/BUILD-->|$(git rev-parse --short handoff)|" site/index.html > "$out/index.html"
cp docs/wiring.svg "$out/"
image=$(docker inspect -f '{{.Config.Image}}' moha-haven-workshop)
tar -C "$out" -cf - index.html wiring.svg pizza-handoff.zip |
  docker run --rm -i --network none --user 10000:10000 -v moha-haven-workshop:/data --entrypoint sh "$image" -c '
    set -e; cd /data/sites; rm -rf .pizza-new .pizza-old; mkdir .pizza-new; tar -C .pizza-new -xf -
    chmod 644 .pizza-new/*; [ ! -d pizza ] || mv pizza .pizza-old; mv .pizza-new pizza; rm -rf .pizza-old; ls pizza'
rm -rf "$out"
