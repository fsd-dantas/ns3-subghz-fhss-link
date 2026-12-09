# Analysis

Figure and table generation for the manuscript. Analysis reads only artifacts recorded in
[`../data/README.md`](../data/README.md) and writes to `out/`, which is not committed:
every figure must be reproducible from a released artifact plus the code here.

## Running

```sh
python -m venv .venv && . .venv/bin/activate
pip install -r requirements.txt
```

## Conventions

- One script per figure or table, named after what it produces
- Scripts take input paths as arguments; no hard-coded absolute paths
- A figure caption states the artifact identifier it was produced from
