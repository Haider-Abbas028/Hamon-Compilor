# Theory notes (viva ke liye)

Ye chhote notes compiler design ke un topics ko samjhate hain jo Hamon project
me directly dikhte hain. Har example language ka **chhota subset** hai; asli
parser Bison ka LALR(1) parser hai.

| Note | Kya hai |
|---|---|
| [FIRST and FOLLOW](first_follow.md) | LL(1) table banane ke liye sets |
| [LL(1) parsing](ll1.md) | predictive parse table + trace |
| [LR / LALR tables](lr_tables.md) | states, action/goto, Bison report, Hamon ke conflicts |
| [DAG and optimization](dag.md) | common subexpression, folding, basic blocks |

## Command se related

```bash
cd /home/haider/Hamon
bison -v -o /tmp/hamon_check.c src/hamon.y   # /tmp/hamon_check.output report
./hamon tests/opt_demo.hm --opt              # DAG/CSE ka asli effect
./hamon tests/all_features.hm --asm          # CFG ke baad target code
```
