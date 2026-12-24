#include <darlingserver/process-facts.hpp>
#include <darlingserver/utility.hpp>

#include <fcntl.h>
#include <mutex>

namespace {
	struct Table {
		dserver_process_facts_t* entries = nullptr;
		int fd;
		std::mutex mutex; // writers

		Table() {
			void* mapping = nullptr;
			fd = DarlingServer::createSharedObject("darling-process-facts", DSERVER_PROCESS_FACTS_SIZE,
				F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_FUTURE_WRITE | F_SEAL_SEAL, &mapping);
			entries = static_cast<dserver_process_facts_t*>(mapping);
		}
	};

	Table& table() {
		static Table instance;
		return instance;
	}

	template<class Change> void write(dserver_process_facts_t* entry, Change change) {
		const auto seq = entry->seq;
		__atomic_store_n(&entry->seq, seq + 1, __ATOMIC_RELAXED);
		__atomic_thread_fence(__ATOMIC_RELEASE);
		change();
		__atomic_store_n(&entry->seq, seq + 2, __ATOMIC_RELEASE);
	}
};

int DarlingServer::ProcessFacts::tableDescriptor() {
	return table().fd;
};

void DarlingServer::ProcessFacts::publish(int32_t pid, int32_t uid, int32_t gid, uint32_t darlingFlags, bool is64Bit, const std::string& path) {
	if (path.empty() || path.size() >= DSERVER_PROCESS_FACTS_PATH || pid <= 0 || !table().entries) {
		withdraw();
		return;
	}
	std::unique_lock lock(table().mutex);
	if (!_entry) {
		auto set = &table().entries[(static_cast<uint32_t>(pid) % DSERVER_PROCESS_FACTS_SETS) * DSERVER_PROCESS_FACTS_WAYS];
		for (int way = 0; way < DSERVER_PROCESS_FACTS_WAYS && !_entry; way++) {
			if (set[way].pid == 0) {
				_entry = &set[way];
			}
		}
		if (!_entry) {
			return;
		}
	}
	write(_entry, [&]() {
		_entry->pid = pid;
		_entry->uid = uid;
		_entry->gid = gid;
		_entry->darling_flags = darlingFlags;
		_entry->is_64_bit = is64Bit;
		_entry->path_size = path.size() + 1;
		memcpy(_entry->path, path.c_str(), path.size() + 1);
	});
};

void DarlingServer::ProcessFacts::withdraw() {
	if (_entry) {
		std::unique_lock lock(table().mutex);
		write(_entry, [&]() { _entry->pid = 0; });
		_entry = nullptr;
	}
};
