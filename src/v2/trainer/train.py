"""Recurrent PPO for the actual Godot simulator. Python 3 + NumPy only."""
from pathlib import Path
import argparse
import csv
import os
import subprocess
import tempfile
import time

for key in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[key] = "1"
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
I, H, A, T, N = 96, 12, 38, 32, 64
L = (I+H+1)*3*H
SIZE = L+(H+1)*(A+1)


def split(p):
    return p[:L].reshape(I+H+1, 3*H), p[L:].reshape(H+1, A+1)


def initial(seed):
    gen = np.random.default_rng(seed)
    p = gen.normal(0, .14, SIZE).astype("f")
    w, u = split(p)
    w[-1] = 0
    u *= .4
    u[-1] = 0
    return p


def forward(p, x):
    w, u = split(p)
    t, n, _ = x.shape
    h = np.zeros((t+1, n, H), dtype=p.dtype)
    g = np.empty((t, n, 3*H), dtype=p.dtype)
    v = (x.reshape(-1, I) @ w[:I] + w[-1]).reshape(t, n, 3*H)
    for k in range(t):
        zr = 1 / (1 + np.exp(-np.clip(v[k, :, :2*H] + h[k] @ w[I:-1, :2*H], -30, 30)))
        z, r = zr[:, :H], zr[:, H:]
        c = np.tanh(v[k, :, 2*H:] + (h[k]*r) @ w[I:-1, 2*H:])
        g[k, :, :2*H], g[k, :, 2*H:] = zr, c
        h[k+1] = h[k]*z+c*(1-z)
    y = (h[1:].reshape(-1, H) @ u[:-1] + u[-1]).reshape(t, n, A+1)
    return y, (x, h, g)


def backward(p, cache, dy):
    x, h, g = cache
    w, u = split(p)
    dp = np.zeros_like(p)
    dw, du = split(dp)
    out = dy.reshape(-1, A+1)
    du[:-1] = h[1:].reshape(-1, H).T @ out
    du[-1] = out.sum(axis=0)
    dh = (out @ u[:-1].T).reshape(h[1:].shape)
    dg = np.empty_like(g)
    carry = 0
    for k in reversed(range(len(x))):
        z, r, c = g[k, :, :H], g[k, :, H:2*H], g[k, :, 2*H:]
        d = dh[k]+carry
        dc = d*(1-z)*(1-c*c)
        drh = dc @ w[I:-1, 2*H:].T
        dg[k, :, :H] = d*(h[k]-c)*z*(1-z)
        dg[k, :, H:2*H] = drh*h[k]*r*(1-r)
        dg[k, :, 2*H:] = dc
        carry = d*z+drh*r+dg[k, :, :2*H] @ w[I:-1, :2*H].T
    flat = dg.reshape(-1, 3*H)
    dw[:I] = x.reshape(-1, I).T @ flat
    dw[-1] = flat.sum(axis=0)
    dw[I:-1, :2*H] = h[:-1].reshape(-1, H).T @ flat[:, :2*H]
    dw[I:-1, 2*H:] = (h[:-1]*g[:, :, H:2*H]).reshape(-1, H).T @ flat[:, 2*H:]
    return dp


def check_gradient():
    rng = np.random.default_rng(123)
    p = initial(123).astype(float)
    x = rng.normal(size=(6, 4, I))
    y, cache = forward(p, x)
    dy = rng.normal(size=y.shape)
    grad = backward(p, cache, dy)
    for _ in range(5):
        h = rng.normal(size=p.shape)
        approx = ((forward(p+1e-6*h, x)[0]-forward(p-1e-6*h, x)[0])*dy).sum()/2e-6
        np.testing.assert_allclose(approx, grad @ h, rtol=1e-6, atol=1e-6)


def train_step(p, data, state, eta, epochs, entropy, verify=True):
    x = np.ascontiguousarray(data[:-1, :, :I])
    m = data[:-1, :, I:I+A]
    choice, v, oldlog, valid, reward, pair = np.moveaxis(data[:, :, -6:], -1, 0)
    steps = x.shape[0]
    visit = valid[:-1]
    yold = v[:-1]
    ids = choice[:-1].astype(int)
    index = (np.arange(steps)[:, None], np.arange(x.shape[1])[None, :], ids)
    adv = np.zeros_like(yold)
    a = 0
    for t in reversed(range(steps)):
        a = visit[t]*(reward[t]-v[t]+.955*valid[t+1]*(v[t+1]+.89*a))
        adv[t] = a
    goal = adv+yold
    adv = (adv-adv[visit == 1].mean())/(adv[visit == 1].std()+1e-6)
    scale = visit/visit.sum()
    for epoch in range(epochs):
        y, cache = forward(p, x)
        scores = y[:, :, :A]+m
        scores -= scores.max(axis=-1, keepdims=True)
        logp = scores-np.log(np.exp(scores).sum(axis=-1, keepdims=True))
        probs = np.exp(logp)
        diff = (logp[index]-oldlog[:-1])*visit
        if epoch == 0 and verify:
            # Checks mask, personal biases and both outputs against GDScript.
            # Single precision BLAS and GDScript accumulate in different orders.
            # Bound both the worst-case relative error and aggregate RMS.
            assert np.abs(diff).max() < .001 and np.sqrt((diff**2).mean()) < 1e-5, (np.abs(diff).max(), np.sqrt((diff**2).mean()))
            assert (np.abs(y[..., A]-yold)*visit).max() < 2e-4
        if epoch and (diff*diff*scale).sum() > .065:
            break
        ratio = np.exp(diff)
        active = np.where(adv > 0, ratio < 1.2, ratio > .8)
        coeff = -active.astype("f")*adv*ratio*scale
        ent = -(probs*logp).sum(axis=-1)
        d = np.empty_like(y)
        d[..., :A] = -probs*coeff[..., None]
        d[index] += coeff
        d[..., :A] += entropy*scale[..., None]*probs*(logp+ent[..., None])
        d[..., A] = .5*(y[..., A]-goal)*scale
        grad = backward(p, cache, d)
        grad /= max(1.0, float(np.linalg.norm(grad))/.6)
        state["n"] += 1
        state["m"] = .9*state["m"]+.1*grad
        state["v"] = .999*state["v"]+.001*grad**2
        p -= eta*(state["m"]/(1-.9**state["n"])) / (np.sqrt(state["v"]/(1-.999**state["n"]))+1e-6)
    assert np.isfinite(p).all()
    return (int(visit.sum()), round(float(reward[:-1].sum()/x.shape[1]), 4),
            int(((reward[:-1] > .055) & (pair[:-1] == 0)).sum()),
            int(pair[:-1].sum())//2, round(float((ent*scale).sum()), 4))


def run(args, work):
    start = initial(args.seed)
    p = np.fromfile(args.resume, dtype="<f4") if args.resume else start.copy()
    assert p.size == SIZE
    stats = ROOT/".lab"/(args.name+".csv")
    state = dict(n=0, m=0, v=0)
    workers = []
    try:
        def launch(i, step):
            cmd = [args.godot, "--headless", "--path", ".", "--log-file", str(work/f"worker{i}.log"),
                   "-s", "tools/rollout.gd", "--", str(work), str(i), str(args.seed), str(step), "delay" if args.delay else "regular", "roam" if args.roam else "plain", "plains" if args.plains else "groves"]
            return subprocess.Popen(cmd, cwd=ROOT, creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
                                            stdout=subprocess.DEVNULL)
        with stats.open("w", newline="") as fp:
            table = csv.writer(fp)
            table.writerow(["round","samples","return_per_rabbit","positive_steps","pairs","entropy"] + (["recall_meals"] if args.delay else []))
            clock = time.monotonic()
            for step in range(args.steps):
                if step%30 == 0:
                    for w in workers:
                        w.wait(timeout=12)
                    workers = [launch(i, step) for i in range(args.workers)]
                wp = work/f"w{step}"
                p.astype("<f4").tofile(work/"tmp")
                (work/"tmp").replace(wp)
                files = [work/f"s{step}_{i}" for i in range(args.workers)]
                until = time.monotonic()+90
                while not all(f.exists() for f in files):
                    if time.monotonic()>until or any(w.poll() is not None and not f.exists() for w,f in zip(workers,files)):
                        raise RuntimeError(str([(w.poll(), f.exists(), (work/f"worker{i}.log").read_text()[-800:]) for i,(w,f) in enumerate(zip(workers,files))]))
                    time.sleep(.005)
                if step%30 == 0:
                    for i in range(args.workers):
                        log = (work/f"worker{i}.log").read_text()
                        if "ERROR:" in log:
                            raise RuntimeError(log[-1200:])
                def retry(fn):
                    for _ in range(30):
                        try:
                            return fn()
                        except PermissionError:
                            time.sleep(.015)
                    return fn()
                raw = [retry(lambda: np.fromfile(f, "<f4")).reshape(-1, I+A+6) for f in files]
                batch = np.concatenate([a[:(T+1)*N].reshape(T+1, N, I+A+6) for a in raw], axis=1)
                drill = raw[0][(T+1)*N:].reshape(4, 128, I+A+6) if args.delay else None
                for f in files+[wp]:
                    retry(f.unlink)
                lr = args.lr*(1-.7*step/args.steps)
                row = train_step(p, batch, state, lr, args.epochs, args.entropy)
                if args.delay:
                    meal_count = int(drill[2, :, -2].sum())
                    if not args.plains or step%3==0:
                        train_step(p, drill, state, lr*.68, 3, .023, verify=False)
                    row = row + (meal_count,)
                table.writerow((step+1,)+row)
                fp.flush()
                if (step+1)%10 == 0 or step in [0, args.steps-1]:
                    print(f"{step+1}  {row}  elapsed={time.monotonic()-clock:.1f}s", flush=True)
                if (step+1)%25 == 0 or step == args.steps-1:
                    p.tofile(ROOT/".lab"/f"{args.name}_{step+1}.f32")
    finally:
        (work/"stop").touch()
        for w in workers:
            try:
                w.wait(timeout=10)
            except subprocess.TimeoutExpired:
                w.terminate()
                w.wait()


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--godot", default=r"D:\tool\GODOT\Godot_v4.8-stable_win64_console.exe")
    ap.add_argument("--steps", type=int, default=200)
    ap.add_argument("--seed", type=int, default=170301)
    ap.add_argument("--workers", type=int, default=3)
    ap.add_argument("--epochs", type=int, default=5)
    ap.add_argument("--lr", type=float, default=.009)
    ap.add_argument("--entropy", type=float, default=.012)
    ap.add_argument("--resume")
    ap.add_argument("--name", default="training")
    ap.add_argument("--plains", action="store_true")
    ap.add_argument("--roam", action="store_true")
    ap.add_argument("--delay", action="store_true")
    args = ap.parse_args()
    if args.steps < 1 or args.workers < 1 or args.epochs < 1 or not args.name.replace("_","").isalnum():
        ap.error("Use positive counts and a simple output name")
    if args.plains and (args.workers < 3 or not args.roam):
        ap.error("--plains uses the third worker and requires --roam")
    check_gradient()
    (ROOT/".lab").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT/".lab") as folder:
        run(args, Path(folder))
