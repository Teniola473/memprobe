# Superseded stride-sweep data (measure run 2, 2026-11-29, commit 83bc1c1)

These `line.csv` files came from the first version of `cmd_line`, which visited
nodes sequentially inside random 1 KiB blocks. They were moved out of `data/`
because the measurement method changed in commit 95121c1, and pooling two
different methods would distort the stride figure. The `levels.csv` and
`machine.txt` files from run 2 are unchanged and remain in `data/`.

Kept, not deleted, as evidence for the method change discussed in REPORT.md.
