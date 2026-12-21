# TODO 1
Global are looked up at runtime, which can be slow even though its complexity is constant time. Global can be resolved to an index during compile time so that in runtime, the vm only handles a simple array of value using index. I think this requires that migrating the hash table in the vm to compiler to handle the mapping from global variable name to index.

# TODO 2
variable initialise problem, where local variable is declared like var a = a;

# TODO 3
runtime error

# TODO 4
logical operator