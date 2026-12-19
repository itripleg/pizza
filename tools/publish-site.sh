#!/bin/sh
# Builds the dashboard and puts it on the workshop haven. Run from anywhere, with Docker up.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
node tools/build-site.mjs "$out"
export MSYS_NO_PATHCONV=1
image=$(docker inspect -f '{{.Config.Image}}' moha-haven-workshop)
tar -C "$out" -cf - index.html pizza-handoff.zip |
  docker run --rm -i --network none --user 10000:10000 -v moha-haven-workshop:/data --entrypoint sh "$image" -c '
    set -e; cd /data/sites; rm -rf .pizza-new .pizza-old; mkdir .pizza-new; tar -C .pizza-new -xf -
    chmod 644 .pizza-new/*; [ ! -d pizza ] || mv pizza .pizza-old; mv .pizza-new pizza; rm -rf .pizza-old; ls pizza'
rm -rf "$out"
