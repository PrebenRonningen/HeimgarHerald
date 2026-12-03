#!/usr/bin/env bash
set -euo pipefail

pattern="/[/*][/*!]*[[:space:]]*@?(no|stop|do[ _-]*not|don'?t|block)[ _-]*commit([^[:alnum:]_]|$)"
failed=0

while IFS= read -r -d '' path; do
    status=0
    git --literal-pathspecs grep --cached -n -I -i -E -e "$pattern" -- "$path" >&2 || status=$?
    case $status in
        0) failed=1 ;;        # match found
        1) ;;                 # clean
        *) exit "$status" ;;  # grep itself failed
    esac
done < <(git diff --cached --name-only -z --no-renames --diff-filter=AMT -- '*.h' '*.hpp' '*.inl' '*.c' '*.cpp' '*.cs' '*.usf' '*.ush')

if (( failed )); then
    echo "BLOCKED: remove the no-commit markers listed above." >&2
fi
exit "$failed"