#!/usr/bin/env python3
"""R4: full-cost comparison vs a tabular SQL baseline. 2026-12-20.

Workload: state of N=1,000,000 propositions; stream of evidence batches;
after each batch, report T/F/B/N counts. Full cost includes initial load,
batch application, and the counts query - not just the kernel.

Paths:
  runtime-planar : numpy uint64 bit-planes (t/f), sparse batch applied via
                   vectorised bit setting, counts via popcount
  sqlite         : table(id INTEGER PRIMARY KEY, t INT, f INT), batch applied
                   with executemany UPDATE in one transaction, counts via
                   GROUP BY t,f with a covering index - a competent tabular
                   baseline, in-memory DB (no disk fsync costs; that favours
                   SQLite)
Both driven from Python, so interpreter overhead is present on both sides;
the C prototype (runtime_proto.c) is the kernel-level reference.
"""
import sqlite3, time
import numpy as np

N = 1_000_000
WORDS = (N + 63) // 64
rng = np.random.default_rng(42)

_POP = np.array([bin(i).count('1') for i in range(256)], dtype=np.int64)
def popcount(a):
    return int(_POP[a.view(np.uint8)].sum())

def make_batches(n_batches, k):
    return [(rng.integers(0, N, size=k, dtype=np.int64),
             rng.integers(1, 4, size=k, dtype=np.int64))
            for _ in range(n_batches)]

def run_runtime(batches):
    t0 = time.perf_counter()
    t = np.zeros(WORDS, dtype=np.uint64)
    f = np.zeros(WORDS, dtype=np.uint64)
    load = time.perf_counter() - t0
    counts = None
    t0 = time.perf_counter()
    for idx, val in batches:
        for plane, bit in ((t, 2), (f, 1)):
            sel = idx[(val & bit) != 0]
            if sel.size:
                np.bitwise_or.at(plane, sel // 64,
                                 (np.uint64(1) << (sel % 64).astype(np.uint64)))
        cB = popcount(t & f); cT = popcount(t & ~f); cF = popcount(~t & f)
        cN = N - cT - cF - cB
        counts = (cT, cF, cB, cN)
    return load, time.perf_counter() - t0, counts

def run_sqlite_trigger(batches):
    """Competent tabular baseline: trigger maintains T/F/B/N counters
    incrementally, counts query is O(1)."""
    con = sqlite3.connect(":memory:")
    cur = con.cursor()
    t0 = time.perf_counter()
    cur.execute("CREATE TABLE s(id INTEGER PRIMARY KEY, t INT NOT NULL, f INT NOT NULL)")
    cur.execute("CREATE TABLE cnt(cT INT, cF INT, cB INT, cN INT)")
    cur.execute("INSERT INTO cnt VALUES(0,0,0,?)", (N,))
    cur.executemany("INSERT INTO s VALUES(?,0,0)", [(i,) for i in range(N)])
    cur.execute("""
      CREATE TRIGGER trg AFTER UPDATE OF t,f ON s
      WHEN OLD.t<>NEW.t OR OLD.f<>NEW.f BEGIN
        UPDATE cnt SET
          cT=cT-(OLD.t=1 AND OLD.f=0)+(NEW.t=1 AND NEW.f=0),
          cF=cF-(OLD.t=0 AND OLD.f=1)+(NEW.t=0 AND NEW.f=1),
          cB=cB-(OLD.t=1 AND OLD.f=1)+(NEW.t=1 AND NEW.f=1),
          cN=cN-(OLD.t=0 AND OLD.f=0)+(NEW.t=0 AND NEW.f=0);
      END""")
    con.commit()
    load = time.perf_counter() - t0
    counts = None
    t0 = time.perf_counter()
    for idx, val in batches:
        cur.executemany(
            "UPDATE s SET t=t|?, f=f|? WHERE id=?",
            [(int((v >> 1) & 1), int(v & 1), int(i)) for i, v in zip(idx, val)])
        con.commit()
        counts = cur.execute("SELECT cT,cF,cB,cN FROM cnt").fetchone()
    dt = time.perf_counter() - t0
    con.close()
    return load, dt, tuple(counts)

def run_sqlite(batches):
    con = sqlite3.connect(":memory:")
    cur = con.cursor()
    t0 = time.perf_counter()
    cur.execute("CREATE TABLE s(id INTEGER PRIMARY KEY, t INT NOT NULL, f INT NOT NULL)")
    cur.executemany("INSERT INTO s VALUES(?,0,0)", [(i,) for i in range(N)])
    cur.execute("CREATE INDEX idx_tf ON s(t,f)")
    con.commit()
    load = time.perf_counter() - t0
    counts = None
    t0 = time.perf_counter()
    for idx, val in batches:
        cur.executemany(
            "UPDATE s SET t=t|?, f=f|? WHERE id=?",
            [(int((v >> 1) & 1), int(v & 1), int(i)) for i, v in zip(idx, val)])
        con.commit()
        rows = dict()
        for tt, ff, c in cur.execute("SELECT t,f,COUNT(*) FROM s GROUP BY t,f"):
            rows[(tt, ff)] = c
        counts = (rows.get((1, 0), 0), rows.get((0, 1), 0),
                  rows.get((1, 1), 0), rows.get((0, 0), 0))
    dt = time.perf_counter() - t0
    con.close()
    return load, dt, counts

if __name__ == "__main__":
    for n_batches, k in ((100, 1_000), (20, 10_000), (10, 100_000)):
        batches = make_batches(n_batches, k)
        rl, rt, rc = run_runtime(batches)
        sl, st, sc = run_sqlite(batches)
        print(f"batches={n_batches} x K={k} updates, counts after each batch")
        print(f"  runtime-planar  load {rl*1e3:8.1f} ms  stream {rt*1e3:9.1f} ms  "
              f"total {(rl+rt)*1e3:9.1f} ms  counts={rc}")
        print(f"  sqlite          load {sl*1e3:8.1f} ms  stream {st*1e3:9.1f} ms  "
              f"total {(sl+st)*1e3:9.1f} ms  counts={sc}  match={rc==sc}")
        print(f"  full-cost ratio sqlite/runtime = {(sl+st)/(rl+rt):.1f}x")
        tl, tt, tc = run_sqlite_trigger(batches)
        print(f"  sqlite+trigger  load {tl*1e3:8.1f} ms  stream {tt*1e3:9.1f} ms  "
              f"total {(tl+tt)*1e3:9.1f} ms  counts={tc}  match={rc==tc}")
        print(f"  full-cost ratio sqlite+trigger/runtime = {(tl+tt)/(rl+rt):.1f}x")
