// Leak detection off for every fuzz/standalone binary (leaks are not the fuzzed bug class).
extern "C" int __lsan_is_turned_off() { return 1; }
