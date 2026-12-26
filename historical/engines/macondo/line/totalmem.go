// stands in for pbnjay/memory in 0.8.5 only: that release always takes a quarter of the machine's memory for each solver's table, and clears it at each search.
// It is told that the machine has 4 GB.
package memory

func sysTotalMemory() uint64 { return 4 << 30 }

func sysFreeMemory() uint64 { return 4 << 30 }
