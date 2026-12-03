#!/bin/sh
# Pre-commit hook: block staged files that violate LFS rules.

MAX_MB=50
MAX_BYTES=$((MAX_MB * 1024 * 1024))

NEWLINE='
'

# Whole megabytes rounded up.
# Preventing a file slightly larger than the limit from being reported as sitting exactly on the limit.
megabytes_rounded_up() {
    echo $(( ($1 + 1024 * 1024 - 1) / (1024 * 1024) ))
}

# One entry per offending file, newline separated. Empty means nothing wrong.

# The file is over MAX_MB and is not LFS-tracked.
oversized_files=""

# The file IS LFS-tracked but was staged as a raw blob instead of an LFS pointer.
# This can happen when `git lfs install` was never run on this machine,
# so the LFS clean filter didn't convert it.
raw_lfs_files=""

# The staged blob could not be inspected at all.
uninspectable_files=""

staged_files=$(git -c core.quotePath=false diff --cached --name-only --diff-filter=ACMRT --ignore-submodules=all) || exit 1

while IFS= read -r file
do
    if [ -z "$file" ]
    then
        continue
    fi

    # A file we cannot measure is never assumed to be safe.
    # Anything that fails here is reported as uninspectable and blocks the commit.
    # A failed lookup prints nothing to standard output, which leaves the size empty.
    size=$(git cat-file -s ":$file" 2>/dev/null)

    if [ -z "$size" ]
    then
        uninspectable_files="${uninspectable_files}  ${file}${NEWLINE}"
        continue
    fi

    # Is this file declared LFS by .gitattributes? One line comes back per query, in the form "<path>: filter: <value>".
    # The value is read as the last field rather than the third, because a path may contain spaces.
    lfs_attribute=$(git check-attr --cached filter -- "$file" | awk '{print $NF}')

    if [ "$lfs_attribute" = "lfs" ]
    then
        # It should be an LFS pointer.
        # Verify by reading the first few bytes of the staged blob.
        # LFS pointers always start with this exact line.
        header=$(git cat-file blob ":$file" 2>/dev/null | head -c 50)
        case "$header" in
            ("version https://git-lfs.github.com/spec/v1"*)
                is_pointer=1
                ;;
            (*)
                is_pointer=0
                ;;
        esac

        # No size is reported here.
        # These files are blocked for being raw content rather than for being large,
        # and a raw blob can be any size.
        if [ "$is_pointer" -eq 0 ] && [ "$size" -gt 0 ]
        then
            raw_lfs_files="${raw_lfs_files}  ${file}${NEWLINE}"
        fi

        continue
    fi

    # Not LFS-tracked. Apply size gate.
    if [ "$size" -gt "$MAX_BYTES" ]
    then
        mb=$(megabytes_rounded_up "$size")
        oversized_files="${oversized_files}  ${file}  (${mb} MB)${NEWLINE}"
    fi

# The staged file list is fed in as a here-document rather than piped into the loop.
# A pipe would run the loop body in a subshell,
# and the lists built up above would be thrown away as soon as the loop finished.
done <<staged_file_list
$staged_files
staged_file_list

if [ -z "$oversized_files" ] && [ -z "$raw_lfs_files" ] && [ -z "$uninspectable_files" ]
then
    exit 0
fi

echo "[pre-commit] ERROR: commit blocked. See details below."
echo ""

if [ -n "$oversized_files" ]
then
    echo "Files over ${MAX_MB} MB that are not tracked by Git LFS:"
    printf '%s' "$oversized_files"
    echo "To fix, track the file(s) with LFS, re-stage, and commit again:"
    echo "  git lfs track <file>"
    echo "  git add .gitattributes <file>"
    echo "  git commit ..."
    echo ""
    echo "Do not use glob patterns (e.g. *.uasset)."
    echo "We do NOT want all .uasset files to be sent to LFS."
    echo ""
fi

if [ -n "$raw_lfs_files" ]
then
    echo "The LFS clean filter did not run, is Git LFS installed on this machine?"
    echo "Files declared for LFS by .gitattributes but staged as raw content:"
    printf '%s' "$raw_lfs_files"
    echo "To fix:"
    echo "  git lfs install                # once per machine"
    echo "  git rm --cached <file>"
    echo "  git add <file>                 # re-stages through the LFS filter"
    echo "  git commit ..."
    echo ""
fi

if [ -n "$uninspectable_files" ]
then
    echo "Staged files that could not be inspected, so they were not size-checked:"
    printf '%s' "$uninspectable_files"
    echo "This usually means the path could not be resolved in the index."
    echo "The commit is blocked rather than allowed through unchecked."
    echo "Please report the file name above so the hook can be fixed."
    echo ""
fi

echo "Bypass (last resort): git commit --no-verify"
exit 1
