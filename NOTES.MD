# READ/WRITE
In the PIMKernel.cpp, addTransactionAll(readWrite, bg, bank, row, col, burst, repetitions)

the transactions passed all the way down to MemoryController::updateTransactionQueue

also, this is the direct way to read/write from an exact memory location. 'repetitions' (default 1) is just a for loop, and each
 iteration, col has 1 added to it. quick way to write a bunch of consecutive data.
 
burst is the data for the transaction

in the transactionQueue function, you'll find 'addressMapping' function. it's just formatting the data depending on the architecture prob
 doesn't look important. im sick of reading this codebase.


after a transaction is parsed down it becomes a bus packet. bus packets r for command queue. bus packets are NOT either read or write. theres many types.


# QUBIT REPRESENTATION

with regards to "QQ: Is 2-bit Enough? Exploiting Quantization to Enhance Computation and Memory Efficiency in Quantum Simulation" from Seo et. al

multiple all amplitudes by 2^(n-1) - 1, where n is bit fidelity of amplitude.
[-1, 1] --> [-2^(n-1) + 1, 2^(n-1) - 1] scale quantization

for the 2x2 hadamard gate, instead of multiplying by (1/sqrt(2)), multiply by round([1/sqrt(2)][2^(n-1) - 1])
for example, with a 16-bit amplitude fidelity, use 23170[1, 1, / 1, -1] as the hadamard gate, instead of (1/sqrt(2))[1, 1, / 1, -1]

all amplitudes in the state vector are multiplied by [2^(n-1) - 1], are rounded to an integer, and are restricted to [-2^(n-1) + 1, 2^(n-1) - 1] per operation
for dequantization, simply divide by the scale factor