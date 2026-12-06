# READ/WRITE
In the PIMKernel.cpp, addTransactionAll(readWrite, bg, bank, row, col, burst, repetitions)

the transactions passed all the way down to MemoryController::updateTransactionQueue

also, this is the direct way to read/write from an exact memory location. 'repetitions' (default 1) is just a for loop, and each
 iteration, col has 1 added to it. quick way to write a bunch of consecutive data.
 
burst is the data for the transaction

in the transactionQueue function, you'll find 'addressMapping' function. it's just formatting the data depending on the architecture prob
 doesn't look important. im sick of reading this codebase.


after a transaction is parsed down it becomes a bus packet. bus packets r for command queue. bus packets are NOT either read or write. theres many types.