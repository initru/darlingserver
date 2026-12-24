#ifndef _DARLINGSERVER_PROCESS_FACTS_H_
#define _DARLINGSERVER_PROCESS_FACTS_H_

// What processes ask darlingserver about each other (and themselves) all the time, in one table of shared memory: the
// server writes it, every process maps it read-only (sealed against writable mappings) and reads it without a call.
// An entry says what the calls would answer: get_executable_path, process_uidgid, task_is_64_bit and the
// darling_flags of cs_get_state. A process without an entry (it has no path yet, its set is full, its path is too
// long, it is gone) is asked about with those calls.
// Test: darling/tests/process-facts.c in darling-xnu

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DSERVER_PROCESS_FACTS_SETS 512 // a pid's entry is in set pid % SETS
#define DSERVER_PROCESS_FACTS_WAYS 4
#define DSERVER_PROCESS_FACTS_PATH 1000

typedef struct dserver_process_facts {
	uint32_t seq; // odd while the server writes the entry
	int32_t pid;  // 0: unused
	int32_t uid;
	int32_t gid;
	uint32_t darling_flags; // DSERVER_CS_*
	uint16_t is_64_bit;
	uint16_t path_size; // with the terminator
	char path[DSERVER_PROCESS_FACTS_PATH];
} dserver_process_facts_t;

#define DSERVER_PROCESS_FACTS_SIZE (DSERVER_PROCESS_FACTS_SETS * DSERVER_PROCESS_FACTS_WAYS * sizeof(dserver_process_facts_t))

// Copies the entry of `pid`; `out->path` only if `with_path`. False: no entry, ask the server.
static inline bool dserver_process_facts_read(const dserver_process_facts_t* table, int32_t pid, bool with_path,
		dserver_process_facts_t* out)
{
	const dserver_process_facts_t* set = &table[((uint32_t)pid % DSERVER_PROCESS_FACTS_SETS) * DSERVER_PROCESS_FACTS_WAYS];
	if (pid <= 0)
		return false;
	for (int way = 0; way < DSERVER_PROCESS_FACTS_WAYS; way++) {
		const dserver_process_facts_t* entry = &set[way];
		// a few tries: the server may be writing this very entry
		for (int attempt = 0; attempt < 16; attempt++) {
			const uint32_t seq = __atomic_load_n(&entry->seq, __ATOMIC_ACQUIRE);
			if (__atomic_load_n(&entry->pid, __ATOMIC_RELAXED) != pid)
				break;
			memcpy(out, entry, __builtin_offsetof(dserver_process_facts_t, path));
			if (with_path && out->path_size <= sizeof(out->path))
				memcpy(out->path, entry->path, out->path_size);
			__atomic_thread_fence(__ATOMIC_ACQUIRE);
			if (!(seq & 1) && __atomic_load_n(&entry->seq, __ATOMIC_RELAXED) == seq)
				return out->pid == pid;
		}
	}
	return false;
}

#ifdef __cplusplus
}
#endif

#endif // _DARLINGSERVER_PROCESS_FACTS_H_
