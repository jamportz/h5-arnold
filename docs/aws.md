# On AWS Deadline Cloud

H5 was rendered this way, with nothing installed locally. It suits final pictures. For quick looks, Arnold on your own machine is far better: a rented one takes minutes to arrive.

**This costs real money from the moment a machine starts.** Set the budget before anything else.

## The pieces

- `farm/farm.yaml` describes the farm: a private bucket, a queue, two kinds of machine, and a budget that cancels all work at 90% of its limit
- `farm/job.yaml` is the job: build the plug-in on the machine, then render lines of `shots.txt`
- `farm/task.sh` runs one line and copies the result to the bucket

## Steps

1. Create the farm from `farm.yaml` with your own `BudgetDollars`, `BudgetStart` and `BudgetEnd`. The dates in the file are only defaults, and with no budget in force the queue starts nothing.
2. Pack the code: `tar czf code.tgz farm plugin scenes first_design shots.txt`, and upload it to the farm's bucket.
3. In `job.yaml`, put a number of cores in place of `@MIN@` and `@MAX@`.
4. Create the job with the bucket, the file's key, and which lines of `shots.txt` to render.
5. When the last job is done, set every fleet's maximum to 0 and check that no machine is running.

**`farm.yaml` as a whole hasn't been run.** The farm that rendered H5 had the same settings, made by direct calls. The job and scripts are the ones that were used.

## What it cost

In London, in December 2026: a 16-core machine was $1.17 an hour on demand, and Arnold's licence $0.66 an hour on a machine of any size.

| Picture | Render | Cost |
|---|---|---|
| Portrait, 1200 × 1500 | 3 min 29 s | $0.11 |
| Portrait, 8K | 30 min 36 s | $0.97 |
| Taken apart, 8K | 19 min 29 s | $0.64 |
| Iced water, 8K | 46 min 51 s | $1.47 |
| The first 2,046, 8K | 78 min 44 s | $2.43 |

## Learned the hard way

- The cheapest machines (wait-and-save) were taken back within minutes, twice out of twice. On demand was worth it.
- Make the budget before the queue. A queue made first stayed blocked until it was changed.
- Each new machine spends about a minute installing Arnold and building the plug-in, so give it several shots.
- Machines waiting for work cost $3.23 of the $27.53. Shorten the idle time.
