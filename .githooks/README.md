# Git hooks

Checks that run on your machine before each commit. They live in `.githooks/` so everyone gets them with the repository.

## Setup

Run this once in every new clone, from the repository folder:

```
git config core.hooksPath .githooks
```

To confirm it is set, run `git config core.hooksPath`. It should print `.githooks`.

Until you do this, nothing is checked on your machine.

## What gets blocked

`pre-commit` runs three scripts. All of them run even if one fails, so you see every problem at once.

| Script | Stops the commit when |
|---|---|
| `check-filenames.sh` | A new file name uses characters outside plain English letters, digits and punctuation |
| | Merge conflict markers are left in a staged change |
| | A staged change has whitespace errors, such as trailing spaces |
| `check-lfs-filesize.sh` | A file over 50 megabytes is not tracked by Git Large File Storage |
| | A file that `.gitattributes` assigns to Large File Storage was staged as its raw content |
| | Git cannot read the size of a staged file |
| `check-block-commit.sh` | A staged code or shader file contains a "do not commit" comment |

## Fixing a blocked commit

### File name

Rename the file. If the name really has to stay, run `git config hooks.allownonascii true`.

### Conflict markers or whitespace

Fix the lines listed in the output, stage the file again and commit.

### Large file

Track that file, stage it again and commit:

```
git lfs track <file>
git add .gitattributes <file>
```

Track the specific file, not a pattern such as `*.uasset`. Not every asset belongs in Large File Storage.

### Raw content staged for Large File Storage

This usually means Git Large File Storage was never set up on your machine:

```
git lfs install
git rm --cached <file>
git add <file>
```

### File size cannot be read

This is not expected. Send the file name to whoever looks after the hooks.

### "Do not commit" comment

Put a comment like `// NOCOMMIT` on temporary code that must not reach the repository.

* Recognized wording: `no commit`, `stop commit`, `do not commit`, `don't commit` and `block commit`
* Capitals do not matter. The words can be joined, or separated by spaces, hyphens or underscores
* The wording must come straight after `//` or `/*`, with an optional `@` in front
* Checked file types: `.h`, `.hpp`, `.inl`, `.c`, `.cpp`, `.cs`, `.usf`, `.ush`

The whole file is searched, not only the lines you changed. Remove the comment before committing that file.

## Changing the size limit

Edit `MAX_MB` near the top of `check-lfs-filesize.sh` and commit the change. The limit counts 1 megabyte as 1,048,576 bytes.

## Skipping the checks

```
git commit --no-verify
```

This skips all of them for that one commit, so look over what you have staged first.# Git hooks

Checks that run on your machine before each commit. They live in `.githooks/` so everyone gets them with the repository.

## Setup

Run this once in every new clone, from the repository folder:

```
git config core.hooksPath .githooks
```

To confirm it is set, run `git config core.hooksPath`. It should print `.githooks`.

Until you do this, nothing is checked on your machine.

## What gets blocked

`pre-commit` runs three scripts. All of them run even if one fails, so you see every problem at once.

| Script | Stops the commit when |
|---|---|
| `check-filenames.sh` | A new file name uses characters outside plain English letters, digits and punctuation |
| | Merge conflict markers are left in a staged change |
| | A staged change has whitespace errors, such as trailing spaces |
| `check-lfs-filesize.sh` | A file over 50 megabytes is not tracked by Git Large File Storage |
| | A file that `.gitattributes` assigns to Large File Storage was staged as its raw content |
| | Git cannot read the size of a staged file |
| `check-block-commit.sh` | A staged code or shader file contains a "do not commit" comment |

## Fixing a blocked commit

### File name

Rename the file. If the name really has to stay, run `git config hooks.allownonascii true`.

### Conflict markers or whitespace

Fix the lines listed in the output, stage the file again and commit.

### Large file

Track that file, stage it again and commit:

```
git lfs track <file>
git add .gitattributes <file>
```

Track the specific file, not a pattern such as `*.uasset`. Not every asset belongs in Large File Storage.

### Raw content staged for Large File Storage

This usually means Git Large File Storage was never set up on your machine:

```
git lfs install
git rm --cached <file>
git add <file>
```

### File size cannot be read

This is not expected. Send the file name to whoever looks after the hooks.

### "Do not commit" comment

Put a comment like `// NOCOMMIT` on temporary code that must not reach the repository.

* Recognized wording: `no commit`, `stop commit`, `do not commit`, `don't commit` and `block commit`
* Capitals do not matter. The words can be joined, or separated by spaces, hyphens or underscores
* The wording must come straight after `//` or `/*`, with an optional `@` in front
* Checked file types: `.h`, `.hpp`, `.inl`, `.c`, `.cpp`, `.cs`, `.usf`, `.ush`

The whole file is searched, not only the lines you changed. Remove the comment before committing that file.

## Changing the size limit

Edit `MAX_MB` near the top of `check-lfs-filesize.sh` and commit the change. The limit counts 1 megabyte as 1,048,576 bytes.

## Skipping the checks

```
git commit --no-verify
```

This skips all of them for that one commit, so look over what you have staged first.