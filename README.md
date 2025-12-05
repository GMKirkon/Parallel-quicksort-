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

Updated results:
THREADS 1
Average over 5 runs:
std::sort: 6.95346 s
baseline (seq_partition + random + Seq + ScanSeq): 4.91764 s

seq_partition + random + Seq + ScanSeq : 4.91764 s   (x1 vs baseline, x1.41398 vs std::sort)

seq_partition + random + Seq + ScanPar : 4.87602 s   (x1.00854 vs baseline, x1.42605 vs std::sort)

seq_partition + random + ParTwo + ScanSeq : 5.04988 s   (x0.973812 vs baseline, x1.37695 vs std::sort)

seq_partition + random + ParTwo + ScanPar : 5.14604 s   (x0.955615 vs baseline, x1.35122 vs std::sort)

seq_partition + random + ParOne + ScanSeq : 5.07137 s   (x0.969686 vs baseline, x1.37112 vs std::sort)

seq_partition + random + ParOne + ScanPar : 5.03548 s   (x0.976599 vs baseline, x1.38089 vs std::sort)

seq_partition + Med3 + Seq + ScanSeq : 4.49774 s   (x1.09336 vs baseline, x1.54599 vs std::sort)

seq_partition + Med3 + Seq + ScanPar : 4.50193 s   (x1.09234 vs baseline, x1.54455 vs std::sort)

seq_partition + Med3 + ParTwo + ScanSeq : 4.60809 s   (x1.06717 vs baseline, x1.50897 vs std::sort)

seq_partition + Med3 + ParTwo + ScanPar : 4.62823 s   (x1.06253 vs baseline, x1.5024 vs std::sort)

seq_partition + Med3 + ParOne + ScanSeq : 4.63258 s   (x1.06153 vs baseline, x1.50099 vs std::sort)

seq_partition + Med3 + ParOne + ScanPar : 4.61333 s   (x1.06596 vs baseline, x1.50725 vs std::sort)

std_partition + random + Seq + ScanSeq : 6.89715 s   (x0.712996 vs baseline, x1.00816 vs std::sort)

std_partition + random + Seq + ScanPar : 6.90135 s   (x0.712562 vs baseline, x1.00755 vs std::sort)

std_partition + random + ParTwo + ScanSeq : 7.0645 s   (x0.696105 vs baseline, x0.984281 vs std::sort)

std_partition + random + ParTwo + ScanPar : 7.0577 s   (x0.696777 vs baseline, x0.985231 vs std::sort)

std_partition + random + ParOne + ScanSeq : 7.09189 s   (x0.693418 vs baseline, x0.980481 vs std::sort)

std_partition + random + ParOne + ScanPar : 7.03934 s   (x0.698593 vs baseline, x0.987799 vs std::sort)

std_partition + Med3 + Seq + ScanSeq : 7.03099 s   (x0.699423 vs baseline, x0.988972 vs std::sort)

std_partition + Med3 + Seq + ScanPar : 7.03118 s   (x0.699404 vs baseline, x0.988945 vs std::sort)

std_partition + Med3 + ParTwo + ScanSeq : 7.18783 s   (x0.684162 vs baseline, x0.967393 vs std::sort)

std_partition + Med3 + ParTwo + ScanPar : 7.1935 s   (x0.683622 vs baseline, x0.96663 vs std::sort)

std_partition + Med3 + ParOne + ScanSeq : 7.176 s   (x0.68529 vs baseline, x0.968988 vs std::sort)

std_partition + Med3 + ParOne + ScanPar : 7.1772 s   (x0.685175 vs baseline, x0.968826 vs std::sort)

ParallelPart + random + Seq + ScanSeq : 5.5421 s   (x0.887323 vs baseline, x1.25466 vs std::sort)

ParallelPart + random + Seq + ScanPar : 5.54385 s   (x0.887045 vs baseline, x1.25427 vs std::sort)

ParallelPart + random + ParTwo + ScanSeq : 5.65737 s   (x0.869244 vs baseline, x1.2291 vs std::sort)

ParallelPart + random + ParTwo + ScanPar : 5.65277 s   (x0.869952 vs baseline, x1.2301 vs std::sort)

ParallelPart + random + ParOne + ScanSeq : 5.59362 s   (x0.879151 vs baseline, x1.2431 vs std::sort)

ParallelPart + random + ParOne + ScanPar : 5.59784 s   (x0.878489 vs baseline, x1.24217 vs std::sort)

ParallelPart + Med3 + Seq + ScanSeq : 4.99162 s   (x0.985179 vs baseline, x1.39303 vs std::sort)

ParallelPart + Med3 + Seq + ScanPar : 5.00355 s   (x0.982829 vs baseline, x1.3897 vs std::sort)

ParallelPart + Med3 + ParTwo + ScanSeq : 5.10079 s   (x0.964094 vs baseline, x1.36321 vs std::sort)

ParallelPart + Med3 + ParTwo + ScanPar : 5.10738 s   (x0.96285 vs baseline, x1.36145 vs std::sort)

ParallelPart + Med3 + ParOne + ScanSeq : 5.10533 s   (x0.963236 vs baseline, x1.362 vs std::sort)

ParallelPart + Med3 + ParOne + ScanPar : 5.10714 s   (x0.962894 vs baseline, x1.36152 vs std::sort)


THREADS 4
Average over 5 runs:
std::sort: 6.93263 s
baseline (seq_partition + random + Seq + ScanSeq): 4.94076 s

seq_partition + random + Seq + ScanSeq : 4.94076 s   (x1 vs baseline, x1.40315 vs std::sort)

seq_partition + random + Seq + ScanPar : 4.92532 s   (x1.00314 vs baseline, x1.40755 vs std::sort)

seq_partition + random + ParTwo + ScanSeq : 1.4795 s   (x3.33948 vs baseline, x4.68579 vs std::sort)

seq_partition + random + ParTwo + ScanPar : 1.48251 s   (x3.33269 vs baseline, x4.67627 vs std::sort)

seq_partition + random + ParOne + ScanSeq : 1.46579 s   (x3.37071 vs baseline, x4.72961 vs std::sort)

seq_partition + random + ParOne + ScanPar : 1.46537 s   (x3.37168 vs baseline, x4.73097 vs std::sort)

seq_partition + Med3 + Seq + ScanSeq : 4.45724 s   (x1.10848 vs baseline, x1.55536 vs std::sort)

seq_partition + Med3 + Seq + ScanPar : 4.46983 s   (x1.10536 vs baseline, x1.55098 vs std::sort)

seq_partition + Med3 + ParTwo + ScanSeq : 1.35637 s   (x3.64264 vs baseline, x5.11117 vs std::sort)

seq_partition + Med3 + ParTwo + ScanPar : 1.37454 s   (x3.59448 vs baseline, x5.04361 vs std::sort)

seq_partition + Med3 + ParOne + ScanSeq : 1.35307 s   (x3.65151 vs baseline, x5.12362 vs std::sort)

seq_partition + Med3 + ParOne + ScanPar : 1.35064 s   (x3.65808 vs baseline, x5.13284 vs std::sort)

std_partition + random + Seq + ScanSeq : 6.83878 s   (x0.722462 vs baseline, x1.01372 vs std::sort)

std_partition + random + Seq + ScanPar : 6.85226 s   (x0.721041 vs baseline, x1.01173 vs std::sort)

std_partition + random + ParTwo + ScanSeq : 2.04463 s   (x2.41646 vs baseline, x3.39066 vs std::sort)

std_partition + random + ParTwo + ScanPar : 2.03162 s   (x2.43193 vs baseline, x3.41236 vs std::sort)

std_partition + random + ParOne + ScanSeq : 2.03793 s   (x2.4244 vs baseline, x3.4018 vs std::sort)

std_partition + random + ParOne + ScanPar : 2.03174 s   (x2.43179 vs baseline, x3.41217 vs std::sort)

std_partition + Med3 + Seq + ScanSeq : 7.03376 s   (x0.702435 vs baseline, x0.985623 vs std::sort)

std_partition + Med3 + Seq + ScanPar : 7.06308 s   (x0.699519 vs baseline, x0.981531 vs std::sort)

std_partition + Med3 + ParTwo + ScanSeq : 2.14392 s   (x2.30454 vs baseline, x3.23362 vs std::sort)

std_partition + Med3 + ParTwo + ScanPar : 2.14332 s   (x2.30518 vs baseline, x3.23452 vs std::sort)

std_partition + Med3 + ParOne + ScanSeq : 2.12472 s   (x2.32536 vs baseline, x3.26284 vs std::sort)

std_partition + Med3 + ParOne + ScanPar : 2.1245 s   (x2.32561 vs baseline, x3.26318 vs std::sort)

ParallelPart + random + Seq + ScanSeq : 4.72847 s   (x1.0449 vs baseline, x1.46615 vs std::sort)

ParallelPart + random + Seq + ScanPar : 4.71665 s   (x1.04751 vs baseline, x1.46982 vs std::sort)

ParallelPart + random + ParTwo + ScanSeq : 1.55437 s   (x3.17863 vs baseline, x4.46009 vs std::sort)

ParallelPart + random + ParTwo + ScanPar : 1.55614 s   (x3.17502 vs baseline, x4.45503 vs std::sort)

ParallelPart + random + ParOne + ScanSeq : 1.53212 s   (x3.22478 vs baseline, x4.52485 vs std::sort)

ParallelPart + random + ParOne + ScanPar : 1.53427 s   (x3.22027 vs baseline, x4.51853 vs std::sort)

ParallelPart + Med3 + Seq + ScanSeq : 4.31701 s   (x1.14449 vs baseline, x1.60589 vs std::sort)

ParallelPart + Med3 + Seq + ScanPar : 4.33588 s   (x1.1395 vs baseline, x1.5989 vs std::sort)

ParallelPart + Med3 + ParTwo + ScanSeq : 1.41245 s   (x3.49801 vs baseline, x4.90824 vs std::sort)

ParallelPart + Med3 + ParTwo + ScanPar : 1.41001 s   (x3.50407 vs baseline, x4.91674 vs std::sort)

ParallelPart + Med3 + ParOne + ScanSeq : 1.3975 s   (x3.53543 vs baseline, x4.96074 vs std::sort)

ParallelPart + Med3 + ParOne + ScanPar : 1.40716 s   (x3.51116 vs baseline, x4.92668 vs std::sort)
