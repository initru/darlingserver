#ifndef _DARLINGSERVER_PROCESS_FACTS_HPP_
#define _DARLINGSERVER_PROCESS_FACTS_HPP_

#include <darlingserver/process-facts.h>

#include <string>

namespace DarlingServer {
	/**
	 * One process's entry in the table of darlingserver/process-facts.h. Not synchronized: Process uses its own under
	 * its lock.
	 */
	class ProcessFacts {
	private:
		dserver_process_facts_t* _entry = nullptr;

	public:
		ProcessFacts() = default;
		ProcessFacts(const ProcessFacts&) = delete;
		ProcessFacts& operator=(const ProcessFacts&) = delete;
		~ProcessFacts() { withdraw(); }

		void publish(int32_t pid, int32_t uid, int32_t gid, uint32_t darlingFlags, bool is64Bit, const std::string& path);
		void withdraw();

		/**
		 * The descriptor of the table, or a negative errno value.
		 */
		static int tableDescriptor();
	};
};

#endif // _DARLINGSERVER_PROCESS_FACTS_HPP_
