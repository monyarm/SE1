#!/usr/bin/env python3
"""Report on corpus integration status.

Run directly or via update_corpus.py.
Reads docs/corpus.jsonl and prints:
  * projects that HAVE a current_commit but are NOT up to date
  * number of non-implemented projects/forks (current_commit == null)
"""
import json, os, sys, collections

HERE = os.path.dirname(os.path.abspath(__file__))
CORPUS = os.path.join(HERE, "corpus.jsonl")


def load():
    with open(CORPUS) as f:
        return [json.loads(l) for l in f if l.strip()]


def main(argv):
    recs = load()
    forks = [r for r in recs if r.get("kind") == "fork"]
    integrated = [r for r in recs if r.get("current_commit")]
    not_uptodate = [r for r in integrated
                    if r.get("latest_commit") and r["latest_commit"] != r["current_commit"]]
    nonimpl = [r for r in recs if not r.get("current_commit")]
    nonimpl_forks = [r for r in forks if not r.get("current_commit")]

    out = []
    out.append("# Corpus integration report\n")
    out.append(f"Total projects: **{len(recs)}** (forks: {len(forks)}, independent: {len(recs) - len(forks)})\n")
    out.append(f"Integrated (current_commit set): **{len(integrated)}**\n")
    out.append(f"Non-implemented projects (current_commit null): **{len(nonimpl)}**\n")
    out.append(f"Non-implemented forks: **{len(nonimpl_forks)}**\n")

    out.append("\n## Integrated but NOT up to date\n")
    if not_uptodate:
        for r in not_uptodate:
            out.append(f"- {r['name']}: current `{r['current_commit']}` -> latest `{r['latest_commit']}`"
                       + (f" (behind {r['latest_commit_date']})" if r.get("latest_commit_date") else ""))
    else:
        out.append("- (none)\n")

    out.append("\n## Non-implemented by category\n")
    bycat = collections.Counter(r["category"] for r in nonimpl)
    for cat, n in sorted(bycat.items(), key=lambda x: -x[1]):
        out.append(f"- {cat}: {n}")
    out.append("")

    text = "\n".join(out)
    print(text)
    rp = os.path.join(HERE, "REPORT.md")
    with open(rp, "w") as f:
        f.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
