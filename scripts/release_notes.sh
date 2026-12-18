#!/usr/bin/env bash
#
# Builds the release body for a dev build and writes it to stdout.
#
#   scripts/release_notes.sh <previous release ref> <version>
#
# The previous ref may be empty on the first release from a repository. The
# summary is the set of CHANGELOG_LATEST.md lines added since the previous
# dev release, kept under their own headings. A link to the full changelog follows,
# and the commit list when there is a previous release and it fits in the body.

set -euo pipefail

# empty on a repository that has never published a release
PREV_REF=${1-}
VERSION=${2:?usage: release_notes.sh <previous release ref> <version>}

CHANGELOG=CHANGELOG_LATEST.md
REPO_URL="https://github.com/${GITHUB_REPOSITORY:-emsesp/EMS-ESP32}"
MAX_COMMITS=250
MAX_BODY=120000

prev_version=
summary=
if [ -n "${PREV_REF}" ]; then
    prev_version=$(git show "${PREV_REF}:src/emsesp_version.h" 2>/dev/null |
        awk -F'"' '/EMSESP_APP_VERSION/ { print $2 }')

    added=$(mktemp)
    trap 'rm -f "${added}"' EXIT
    git diff -U0 "${PREV_REF}..HEAD" -- "${CHANGELOG}" |
        sed -n 's/^+\([^+].*\)/\1/p' >"${added}"

    # walk the changelog so the added lines keep the order and headings they have there
    summary=$(awk '
        NR == FNR { if (NF) wanted[$0] = 1; next }
        /^#+ / { sub(/^#+ /, ""); heading = $0; next }
        $0 in wanted && !seen[$0]++ {
            if (heading != shown) { printf "\n### %s\n\n", heading; shown = heading }
            print
        }
    ' "${added}" "${CHANGELOG}")
fi

echo "Development build of EMS-ESP v${VERSION}"
echo

if [ -z "${PREV_REF}" ]; then
    echo "First development build from this repository."
    echo
elif [ -n "${summary}" ]; then
    echo "## Changes since ${prev_version:-the previous dev build}"
    echo "${summary}"
    echo
elif [ -n "${prev_version}" ]; then
    echo "No changelog entries were added since ${prev_version}, see the commits below."
    echo
fi

# the changelog is attached to the release, so link to it rather than repeat it
echo "[Full v${VERSION%%-*} changelog](${REPO_URL}/blob/$(git rev-parse HEAD)/${CHANGELOG})"
echo

if [ -n "${PREV_REF}" ]; then
    count=$(git rev-list --no-merges --count "${PREV_REF}..HEAD")
    commits=$(
        echo "<details>"
        echo "<summary>Commits (${count})</summary>"
        echo
        git log --no-merges --max-count="${MAX_COMMITS}" \
            --pretty=format:"- [\`%h\`](${REPO_URL}/commit/%H) %s (%an)" "${PREV_REF}..HEAD"
        echo
        if [ "${count}" -gt "${MAX_COMMITS}" ]; then
            echo
            echo "... and $((count - MAX_COMMITS)) more."
        fi
        echo
        echo "</details>"
    )
    # GitHub refuses a release body over 125000 characters, the compare link lists the commits too
    if [ $((${#summary} + ${#commits})) -lt "${MAX_BODY}" ]; then
        echo "${commits}"
        echo
    fi
    echo "[Compare all changes](${REPO_URL}/compare/${PREV_REF}...$(git rev-parse HEAD))"
fi
