# tldr:

## std::sort: 7.14794s

## best solution: 1.34027s

# Explanation

The customisation points are:
* Partitioning method
  * Handwritten sequential
  * std::partition
  * parallel partition
* Parallelization
  * Full sequential
  * Spawn two tbb tasks for two branches
  * Spawn only one new tbb task for smaller branch 
* Pivot choosing algorithm
  * Random
  * Median of three random
* Scan
  * sequential
  * parallel


Also, some constants for block sizes per task are a point of interest, current parameters near 2^16 might be not optimal

# Full log of solutions
baseline (seq_partition + random + Seq + ScanSeq): 7.31478 s

seq_partition + random + Seq + ScanSeq : 7.31478 s   (x1 vs baseline, x0.977191 vs std::sort)

seq_partition + random + Seq + ScanPar : 7.30364 s   (x1.00153 vs baseline, x0.978681 vs std::sort)

seq_partition + random + ParTwo + ScanSeq : 2.08385 s   (x3.51023 vs baseline, x3.43017 vs std::sort)

seq_partition + random + ParTwo + ScanPar : 2.07977 s   (x3.51711 vs baseline, x3.43689 vs std::sort)

seq_partition + random + ParOne + ScanSeq : 2.13084 s   (x3.43282 vs baseline, x3.35452 vs std::sort)

seq_partition + random + ParOne + ScanPar : 2.12776 s   (x3.43778 vs baseline, x3.35937 vs std::sort)

seq_partition + Med3 + Seq + ScanSeq : 7.55738 s   (x0.967899 vs baseline, x0.945822 vs std::sort)

seq_partition + Med3 + Seq + ScanPar : 7.56932 s   (x0.966373 vs baseline, x0.94433 vs std::sort)

seq_partition + Med3 + ParTwo + ScanSeq : 2.24797 s   (x3.25394 vs baseline, x3.17972 vs std::sort)

seq_partition + Med3 + ParTwo + ScanPar : 2.25874 s   (x3.23843 vs baseline, x3.16457 vs std::sort)

seq_partition + Med3 + ParOne + ScanSeq : 2.26421 s   (x3.23061 vs baseline, x3.15692 vs std::sort)

seq_partition + Med3 + ParOne + ScanPar : 2.23112 s   (x3.27853 vs baseline, x3.20375 vs std::sort)

std_partition + random + Seq + ScanSeq : 7.12832 s   (x1.02616 vs baseline, x1.00275 vs std::sort)

std_partition + random + Seq + ScanPar : 7.15802 s   (x1.0219 vs baseline, x0.998591 vs std::sort)

std_partition + random + ParTwo + ScanSeq : 2.04343 s   (x3.57966 vs baseline, x3.49801 vs std::sort)

std_partition + random + ParTwo + ScanPar : 2.05338 s   (x3.56232 vs baseline, x3.48106 vs std::sort)

std_partition + random + ParOne + ScanSeq : 2.05739 s   (x3.55536 vs baseline, x3.47427 vs std::sort)

std_partition + random + ParOne + ScanPar : 2.0569 s   (x3.55622 vs baseline, x3.47511 vs std::sort)

std_partition + Med3 + Seq + ScanSeq : 7.34121 s   (x0.9964 vs baseline, x0.973672 vs std::sort)

std_partition + Med3 + Seq + ScanPar : 7.37433 s   (x0.991925 vs baseline, x0.969299 vs std::sort)

std_partition + Med3 + ParTwo + ScanSeq : 2.17516 s   (x3.36286 vs baseline, x3.28616 vs std::sort)

std_partition + Med3 + ParTwo + ScanPar : 2.17735 s   (x3.35949 vs baseline, x3.28286 vs std::sort)

std_partition + Med3 + ParOne + ScanSeq : 2.15773 s   (x3.39004 vs baseline, x3.31272 vs std::sort)

std_partition + Med3 + ParOne + ScanPar : 2.1554 s   (x3.3937 vs baseline, x3.31629 vs std::sort)

ParallelPart + random + Seq + ScanSeq : 4.70643 s   (x1.55421 vs baseline, x1.51876 vs std::sort)

ParallelPart + random + Seq + ScanPar : 4.71961 s   (x1.54987 vs baseline, x1.51452 vs std::sort)

ParallelPart + random + ParTwo + ScanSeq : 1.49166 s   (x4.9038 vs baseline, x4.79194 vs std::sort)

ParallelPart + random + ParTwo + ScanPar : 1.48503 s   (x4.92568 vs baseline, x4.81333 vs std::sort)

ParallelPart + random + ParOne + ScanSeq : 1.51583 s   (x4.8256 vs baseline, x4.71553 vs std::sort)

ParallelPart + random + ParOne + ScanPar : 1.4855 s   (x4.92412 vs baseline, x4.8118 vs std::sort)

ParallelPart + Med3 + Seq + ScanSeq : 4.32189 s   (x1.6925 vs baseline, x1.65389 vs std::sort)

ParallelPart + Med3 + Seq + ScanPar : 4.28946 s   (x1.70529 vs baseline, x1.6664 vs std::sort)

ParallelPart + Med3 + ParTwo + ScanSeq : 1.34521 s   (x5.43764 vs baseline, x5.31361 vs std::sort)

ParallelPart + Med3 + ParTwo + ScanPar : 1.34606 s   (x5.4342 vs baseline, x5.31025 vs std::sort)

ParallelPart + Med3 + ParOne + ScanSeq : 1.34027 s   (x5.45769 vs baseline, x5.3332 vs std::sort)

ParallelPart + Med3 + ParOne + ScanPar : 1.33579 s   (x5.476 vs baseline, x5.3511 vs std::sort)
