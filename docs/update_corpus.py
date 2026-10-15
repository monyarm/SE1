#!/usr/bin/env python3
"""Update docs/corpus.jsonl and regenerate docs/CORPUS.md.

What it does (network):
  1. Detects forks that appeared since the last run (base repo + known hubs)
     and appends them if they actually add commits. Our own fork is excluded.
  2. Refreshes auto fields for every record: latest_commit, latest_commit_date,
     stars, last_push, default_branch.
Manual fields (what_it_adds, relevance, category, engine_version, current_commit)
are never overwritten.

Then it regenerates CORPUS.md and runs report_corpus.py.

Usage: update_corpus.py [--offline]   (--offline skips all network, only
regenerates CORPUS.md and the report)
"""
import json, os, subprocess, sys, time, collections, argparse

HERE = os.path.dirname(os.path.abspath(__file__))
CORPUS = os.path.join(HERE, "corpus.jsonl")
MD = os.path.join(HERE, "CORPUS.md")
REPORT = os.path.join(HERE, "report_corpus.py")

BASE = "Croteam-official/Serious-Engine"
OUR_FORK = "monyarm/SeriousEngine"          # never include our own fork
# repos whose fork networks we watch for new forks
HUBS = [
    BASE,
    # non-fork derivative hubs (uploaded, not GitHub forks) whose own forks
    # would otherwise never be enumerated by walking the base network
    "tx00100xt/SeriousSamClassic",
    "sultim-t/Serious-Engine-RT",
    "sultim-t/Serious-Engine-Vk",
    "aarcangeli/Serious-Sam-Android",
    "arjunkl/SeriousiOS",
]
SEEN = os.path.join(HERE, "seen_forks.txt")  # every fork name ever enumerated
SLEEP = 1.0
# entries in the corpus that are not GitHub repositories (no GraphQL/REST repo)
NOT_REPO = {"zturtleman/SE2-tex-format-gist"}


def load_seen():
    if not os.path.exists(SEEN):
        return set()
    with open(SEEN) as f:
        return {l.strip() for l in f if l.strip()}


def save_seen(seen):
    with open(SEEN, "w") as f:
        f.write("\n".join(sorted(seen)) + "\n")

CAT_TITLES = {
    "engine-fork": "Engine forks (SE1)", "engine-split": "SE1 module-split reorganizations",
    "port": "Platform ports", "patch-suite": "Classics Patch / binary-patching suites",
    "exe-patch-mod": "Executable / runtime-patching mods & tools",
    "mod-engine-build": "Standalone mods shipping an engine build",
    "sdk": "Mod SDKs & API bindings", "tooling": "Tooling / utilities",
    "format-tooling": "File-format tooling & specs", "format-spec": "File-format specs",
    "static-lib-data": "Static-library / symbol analysis (data)",
    "decomp-recomp": "Decompilation / recompilation / RE",
}
ORDER = list(CAT_TITLES)

SKIP_NAMES = {OUR_FORK, BASE}


def gh(*args, check=False):
    r = subprocess.run(["gh", *args], capture_output=True, text=True)
    if r.returncode != 0:
        if check:
            raise RuntimeError(r.stderr.strip())
        return None
    return r.stdout


def load():
    with open(CORPUS) as f:
        return [json.loads(l) for l in f if l.strip()]


def default_branch(repo):
    o = gh("api", f"repos/{repo}", "--jq", ".default_branch")
    return o.strip() if o else None


GFIELD = ('nameWithOwner stargazerCount pushedAt '
          'defaultBranchRef{ name target{ ... on Commit { oid committedDate } } }')


def gql_batch(chunk):
    parts = []
    for j, n in enumerate(chunk):
        owner, rn = n.split("/", 1)
        parts.append(f'r{j}: repository(owner:{json.dumps(owner)}, name:{json.dumps(rn)}) {{ {GFIELD} }}')
    q = "query { " + " ".join(parts) + " }"
    out = gh("api", "graphql", "-f", f"query={q}")
    if out is None:
        return None
    return json.loads(out).get("data")


def gql_resolve(names, res, fails):
    if not names:
        return
    d = gql_batch(names)
    if d is None:
        if len(names) == 1:
            fails.add(names[0]); return
        mid = len(names) // 2
        gql_resolve(names[:mid], res, fails)
        gql_resolve(names[mid:], res, fails)
        return
    for j, n in enumerate(names):
        res[n] = d.get(f"r{j}")


def refresh(recs):
    names = [r["name"] for r in recs
             if r.get("name") and r["name"].count("/") == 1 and r["name"] not in NOT_REPO]
    res, fails = {}, set()
    BATCH = 50
    for i in range(0, len(names), BATCH):
        chunk = names[i:i + BATCH]
        print(f"  graphql {i + len(chunk)}/{len(names)}", flush=True)
        gql_resolve(chunk, res, fails)
        time.sleep(SLEEP)
    for r in recs:
        v = res.get(r.get("name"))
        if not v:
            if r.get("name") in fails:
                print(f"  no data: {r['name']}", flush=True)
            continue
        db = v.get("defaultBranchRef") or {}
        tgt = db.get("target") or {}
        if tgt.get("oid"): r["latest_commit"] = tgt["oid"]
        if tgt.get("committedDate"): r["latest_commit_date"] = tgt["committedDate"]
        if v.get("stargazerCount") is not None: r["stars"] = v["stargazerCount"]
        if v.get("pushedAt"): r["last_push"] = v["pushedAt"]
        if db.get("name"): r["default_branch"] = db["name"]
    return recs


def discover_new(recs, seen):
    have = {r["name"] for r in recs}
    added = []
    for hub in HUBS:
        # collect the hub's forks first (paginated), then only probe unseen ones
        raw = gh("api", "--paginate", f"repos/{hub}/forks?per_page=100",
                 "--jq", '.[] | [.full_name, .default_branch] | @tsv')
        if not raw:
            continue
        candidates = []
        for line in raw.splitlines():
            if "\t" not in line:
                continue
            full, branch = line.split("\t", 1)
            candidates.append((full, branch))
        unseen = [(f, b) for f, b in candidates if f not in seen and f not in SKIP_NAMES]
        print(f"  {hub}: {len(candidates)} forks, {len(unseen)} new since last run", flush=True)
        pb = default_branch(hub)
        for full, branch in unseen:
            seen.add(full)                 # never re-probe a mirror twice
            spec = f"{pb}...{full.split('/')[0]}:{branch}"
            cmp_ = gh("api", f"repos/{hub}/compare/{spec}", "--jq",
                      "[.status,.ahead_by,.behind_by] | @tsv")
            time.sleep(SLEEP)
            if not cmp_:
                continue
            st, ahead, behind = cmp_.strip().split("\t")
            print(f"    new fork {full}: {st} (ahead {ahead})", flush=True)
            if int(ahead) <= 0 or full in have:
                continue
            desc = gh("api", f"repos/{full}", "--jq", ".description // \"\"") or ""
            rec = {
                "name": full, "url": "https://github.com/" + full, "kind": "fork",
                "category": "engine-fork", "engine_version": "SE1", "parent": hub,
                "default_branch": branch, "stars": None, "last_push": None,
                "status": st, "ahead": int(ahead), "behind": int(behind),
                "readme_unique": None, "changed_areas": [], "commit_digest": [],
                "what_it_adds": (desc.strip() or "New fork detected; needs review."),
                "relevance": "", "license": None, "current_commit": None,
                "latest_commit": None, "latest_commit_date": None,
                "needs_review": True,
            }
            recs.append(rec); added.append(full); have.add(full)
    save_seen(seen)
    return added


def render_md(recs):
    bycat = collections.defaultdict(list)
    for r in recs:
        bycat[r["category"]].append(r)
    for k in bycat:
        bycat[k].sort(key=lambda r: r["name"].lower())
    lines = ["# Serious Engine 1 — project corpus", "",
             "Auto-generated by `docs/update_corpus.py`. Fields:",
             "`current_commit` = upstream commit integrated here so far (null = not integrated);",
             "`latest_commit` = project's latest commit (auto-updated); `relevance` = why it matters for integration.",
             "", f"Total projects: **{len(recs)}**.", ""]
    cats = [c for c in ORDER if c in bycat] + [c for c in bycat if c not in ORDER]
    for cat in cats:
        rs = bycat[cat]
        lines.append(f"## {CAT_TITLES.get(cat, cat)} ({len(rs)})")
        lines.append("")
        for r in rs:
            bits = [f"`{r['category']}`", f"engine **{r['engine_version']}**"]
            if r.get("stars") is not None: bits.append(f"★{r['stars']}")
            if r.get("ahead") is not None: bits.append(f"ahead {r['ahead']}/behind {r['behind']}")
            if r.get("license"): bits.append(str(r["license"]))
            lines.append(f"### {r['name']}")
            lines.append(f"- {r['url']}")
            lines.append(f"- {' · '.join(bits)}" + (f" · parent `{r['parent']}`" if r.get("parent") else ""))
            lines.append(f"- **Adds:** {r.get('what_it_adds') or '-'}")
            if r.get("role"): lines.append(f"- **Role:** `{r['role']}`")
            if r.get("relevance"): lines.append(f"- **Relevance:** {r['relevance']}")
            if r.get("changed_areas"):
                lines.append("- **Areas:** " + ", ".join("`"+a+"`" for a in r["changed_areas"]))
            if r.get("commit_digest"):
                lines.append("- **Commits:** " + "; ".join(c[:80] for c in r["commit_digest"][:5]))
            lines.append(f"- **Integration:** current_commit `{r['current_commit']}` · latest_commit `{r['latest_commit']}`")
            lines.append("")
    with open(MD, "w") as f:
        f.write("\n".join(lines))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--offline", action="store_true")
    args = ap.parse_args()

    recs = load()
    if not args.offline:
        print("Refreshing auto fields...", flush=True)
        refresh(recs)
        print("Checking for new forks...", flush=True)
        seen = load_seen()
        discover_new(recs, seen)
        recs.sort(key=lambda x: ((x.get("category") or ""), x["name"].lower()))
        with open(CORPUS, "w") as f:
            for r in recs:
                f.write(json.dumps(r, ensure_ascii=False) + "\n")
    render_md(recs)
    print(f"\nWrote {CORPUS} and {MD} ({len(recs)} projects).\n")
    subprocess.run([sys.executable, REPORT])


if __name__ == "__main__":
    main()
