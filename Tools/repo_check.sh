#!/bin/bash
# Refuse files that must not go into Git: secrets, computer paths, Fab files, and large files that are not in Git LFS. Looks at tracked and staged files. Usage: Tools/repo_check.sh
cd "$(dirname "$0")/.." || exit 1; BAD=0; say() { echo "NOT ALLOWED: $1"; BAD=1; }
F="$(mktemp)"; trap 'rm -f "$F"' EXIT; git ls-files -z > "$F"
while IFS= read -r -d '' f; do case "$f" in Content/MS/*|Content/CustomAssets/*|Content/Smart/*|Content/Materials/*|Content/Textures/*|Content/MSPresets/*|Content/StarterContent/*|Content/Fab/*|Content/Megascans/*|DarkRuinsMegascansSample/*) say "Fab file $f";; *kaggle.json|*credentials*.json|.env|*/.env|*.pem|*.p12|*.key|*.mobileprovision|.ue_root) say "private file $f";; esac; done < "$F"
P='(/Users/|/home/|[A-Z]:\\\\Users\\\\)[A-Za-z0-9._-]+'; K='(ghp_|gho_|github_pat_|AKIA)[A-Za-z0-9_]{16,}|-----BEGIN [A-Z ]*PRIVATE KEY-----|"key" *: *"[0-9a-f]{32}"'
H="$(git grep -nIE "$P" -- . ':!Tools/repo_check.sh' ':!.claude' | grep -vE '/Users/Shared|/home/runner' | cut -c1-160)"; [ -n "$H" ] && { echo "$H"; say "a path from someone's computer"; }
H="$(git grep -lIE -e "$K" -- . ':!Tools/repo_check.sh' ':!.claude')"; [ -n "$H" ] && { echo "$H"; say "something that looks like a key"; }
git grep -InE "Co-Authored-By:.*(Claude|Copilot|GPT)" -- . ':!.claude' ':!Tools/repo_check.sh' > /dev/null && say "an AI author line"
while IFS= read -r -d '' f; do [ -f "$f" ] || continue; S=$(wc -c < "$f"); if [ "$S" -gt 20000000 ] && [ "$(git check-attr filter -- "$f" | sed 's/.*: //')" != lfs ]; then say "$f is $((S/1000000)) MB and not in Git LFS"; fi; done < "$F"
[ $BAD = 0 ] && echo "REPOSITORY OK, $(tr -cd '\0' < "$F" | wc -c | tr -d ' ') files"; exit $BAD
